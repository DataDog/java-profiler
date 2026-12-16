#!/bin/bash
# Copyright 2026, Datadog, Inc.
# Runs one S3 command in Bubblewrap: read-only issued clone and trusted helper, writable execution copy
# and scratch, no network, and none of the caller's environment, home directory or credentials.
# Tools that hard-code /tmp get a private tmpfs; it precedes the binds so clones under /tmp stay visible.
set -euo pipefail

[[ $# == 1 ]] || { echo "usage: s3-sandbox.sh <command>" >&2; exit 2; }
mounts=(S3_CLONE S3_EXECUTION S3_SCRATCH S3_HELPER)
[[ -z ${S3_JDK:-} ]] || mounts+=(S3_JDK)
for name in "${mounts[@]}"; do
  value=${!name:-}
  if [[ $value != /* || ! -d $value || $(realpath -e -- "$value") != "$value" ]]; then
    echo "s3-sandbox: $name must name an existing literal absolute directory" >&2
    exit 2
  fi
done
[[ -z ${S3_JDK:-} || -x $S3_JDK/bin/java ]] || { echo "s3-sandbox: S3_JDK must be an absolute JDK" >&2; exit 2; }
# A nested mount would hide or expose part of another, and the scratch mkdir below would write into it.
for outer in "${mounts[@]}"; do
  for inner in "${mounts[@]}"; do
    if [[ $outer != "$inner" && ( ${!inner} == "${!outer}" || ${!inner} == "${!outer%/}"/* ) ]]; then
      echo "s3-sandbox: $outer and $inner must be disjoint directories" >&2
      exit 2
    fi
  done
done
path=/usr/local/bin:/usr/bin
jdk=()
if [[ -n ${S3_JDK:-} ]]; then
  jdk=(--ro-bind "$S3_JDK" "$S3_JDK" --setenv JAVA_HOME "$S3_JDK")
  path=$S3_JDK/bin:$path
fi
mkdir -p -- "$S3_SCRATCH/home" "$S3_SCRATCH/tmp" "$S3_SCRATCH/gradle-home"

exec /usr/bin/bwrap --unshare-all --new-session --die-with-parent --clearenv \
  --ro-bind /usr /usr --symlink usr/bin /bin --symlink usr/sbin /sbin \
  --symlink usr/lib /lib --symlink usr/lib64 /lib64 --proc /proc --dev /dev \
  --ro-bind-try /etc/passwd /etc/passwd --ro-bind-try /etc/group /etc/group \
  --ro-bind-try /etc/nsswitch.conf /etc/nsswitch.conf --ro-bind-try /etc/hosts /etc/hosts \
  --ro-bind-try /etc/ld.so.cache /etc/ld.so.cache --ro-bind-try /etc/alternatives /etc/alternatives \
  --tmpfs /tmp --ro-bind "$S3_CLONE" "$S3_CLONE" --ro-bind "$S3_HELPER" "$S3_HELPER" "${jdk[@]}" \
  --bind "$S3_EXECUTION" "$S3_EXECUTION" --bind "$S3_SCRATCH" "$S3_SCRATCH" \
  --remount-ro / --chdir "$S3_CLONE" \
  --setenv PATH "$path" --setenv HOME "$S3_SCRATCH/home" --setenv TMPDIR "$S3_SCRATCH/tmp" --setenv LANG C.UTF-8 \
  --setenv GRADLE_USER_HOME "$S3_SCRATCH/gradle-home" \
  -- /bin/bash --noprofile --norc -c "$1"
