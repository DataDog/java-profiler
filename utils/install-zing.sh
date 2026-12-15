#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.
#
# Installs a pinned Azul Prime (Zing) JDK tarball from Azul's public CDN.
# Shared by bare Linux workspaces, container builds, and GitLab CI jobs so the
# version pins and SHA-256 digests live in one place.
#
# Usage:
#   utils/install-zing.sh [17|21] [dest]
#   utils/install-zing.sh [--version=17|21] [--arch=x64|aarch64] [--dest=<dir>] [--env]
#   utils/install-zing.sh --print-url [--version=17|21] [--arch=x64|aarch64]
#   utils/install-zing.sh --print-sha256 [--version=17|21] [--arch=x64|aarch64]
#
# Stdout is machine-readable: the installed JDK root path (or `export JAVA_TEST_HOME=...`
# with --env). Status and diagnostics go to stderr.
#
# Example on a Linux workspace:
#   zing_env="$(./utils/install-zing.sh --version=21 --env)" && eval "$zing_env" && \
#     ./.claude/commands/build-and-summarize :ddprof-test:testDebug -Ptests='ContendedCallTraceStorageTest' -PtestMaxHeap=2048m
# (the full testDebug suite still carries the known PROF-17119 Zing failures
# until that fix lands; CI quarantines them)

set -euo pipefail

ZING_CDN_BASE="https://cdn.azul.com/zing/releases/tgz"
VERSION="21"
ARCH=""
LIBC="${LIBC_VARIANT:-}"
DEST=""
PRINT_URL=false
PRINT_SHA256=false
PRINT_ENV=false
DEST_EXPLICIT=false

usage() {
  cat >&2 <<'EOF'
Usage: utils/install-zing.sh [OPTIONS] [VERSION] [DEST]

Options:
  --version=17|21        Zing JDK major version (default: 21)
  --arch=x64|aarch64     Target architecture (default: host uname -m; amd64/arm64 accepted)
  --libc=glibc|musl      Target libc check (default: LIBC_VARIANT or detected from host)
  --dest=<dir>           Installation directory (default: ${ZING_CACHE_DIR:-$HOME/.cache/ddprof-jdks}/zing-<ver>-<arch>)
  --env                  Print `export JAVA_TEST_HOME=<dir>` on stdout instead of the bare path
  --print-url            Print the pinned download URL and exit (no download)
  --print-sha256         Print the pinned SHA-256 digest and exit (no download)
  -h, --help             Show this help
EOF
}

POSITIONAL=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --version=*)    VERSION="${1#*=}"; shift ;;
    --arch=*)       ARCH="${1#*=}"; shift ;;
    --libc=*)       LIBC="${1#*=}"; shift ;;
    --dest=*)       DEST="${1#*=}"; DEST_EXPLICIT=true; shift ;;
    --env)          PRINT_ENV=true; shift ;;
    --print-url)    PRINT_URL=true; shift ;;
    --print-sha256) PRINT_SHA256=true; shift ;;
    -h|--help)      usage; exit 0 ;;
    -*)             echo "ERROR: Unknown option: $1" >&2; usage; exit 2 ;;
    *)              POSITIONAL+=("$1"); shift ;;
  esac
done

if [[ ${#POSITIONAL[@]} -ge 1 ]]; then
  VERSION="${POSITIONAL[0]}"
fi
if [[ ${#POSITIONAL[@]} -ge 2 ]]; then
  DEST="${POSITIONAL[1]}"
  DEST_EXPLICIT=true
fi
if [[ ${#POSITIONAL[@]} -gt 2 ]]; then
  echo "ERROR: Too many positional arguments" >&2
  usage
  exit 2
fi

normalize_arch() {
  case "$1" in
    x64|x86_64|amd64) echo "x64" ;;
    aarch64|arm64)    echo "aarch64" ;;
    *)
      echo "ERROR: Unsupported Zing architecture: $1 (supported: x64, aarch64)" >&2
      exit 1
      ;;
  esac
}

if [[ -z "${ARCH}" ]]; then
  ARCH=$(normalize_arch "$(uname -m)")
else
  ARCH=$(normalize_arch "${ARCH}")
fi

case "${VERSION}" in
  17|21) ;;
  *)
    echo "ERROR: Unsupported Zing JDK version: ${VERSION} (supported: 17, 21)" >&2
    exit 1
    ;;
esac

# Archive names and digests for Azul Prime (Zing) 26.01.0.0-11 (public CDN).
case "${VERSION}-${ARCH}" in
  17-x64)
    ZING_ARCHIVE="zing26.01.0.0-11-jdk17.0.17.0.101-linux_x64.tar.gz"
    ZING_SHA256="e34d1949c1d2144152b2f4cd3c47ee63de2f0c4a050d12ac2ee6083d4ccaf018"
    ;;
  17-aarch64)
    ZING_ARCHIVE="zing26.01.0.0-11-jdk17.0.17.0.101-linux_aarch64.tar.gz"
    ZING_SHA256="fa030a57d535342817965cead8ba2d117770c1c817823fb49c351a6eaee00fbf"
    ;;
  21-x64)
    ZING_ARCHIVE="zing26.01.0.0-11-jdk21.0.9.0.101-linux_x64.tar.gz"
    ZING_SHA256="b0d835077d4b5cf2c3951280cb68e2d7bff1de7ddf637d7f6ff57a277b1d2bf7"
    ;;
  21-aarch64)
    ZING_ARCHIVE="zing26.01.0.0-11-jdk21.0.9.0.101-linux_aarch64.tar.gz"
    ZING_SHA256="0fc556dce8449e350173376e8151c48d46c717e7e31328ddfbea6df812c97867"
    ;;
esac

DOWNLOAD_URL="${ZING_CDN_BASE}/${ZING_ARCHIVE}"

if $PRINT_URL; then
  printf '%s\n' "${DOWNLOAD_URL}"
  exit 0
fi

if $PRINT_SHA256; then
  printf '%s\n' "${ZING_SHA256}"
  exit 0
fi

# Verify host/libc before downloading: Zing publishes Linux glibc binaries only.
HOST_OS="${ZING_HOST_OS:-$(uname -s)}"
if [[ "${HOST_OS}" != "Linux" ]]; then
  echo "ERROR: Zing binaries require Linux glibc (current host OS: ${HOST_OS}). Use utils/run-containers-tests.sh --jdk=${VERSION}-zing on macOS." >&2
  exit 1
fi

if [[ -n "${LIBC}" ]]; then
  if [[ "${LIBC}" != "glibc" ]]; then
    echo "ERROR: Zing requires glibc; no Zing ${LIBC} runtime is available" >&2
    exit 1
  fi
else
  if command -v ldd >/dev/null 2>&1; then
    # musl's `ldd --version` prints its banner to stderr and exits 1; mask that
    # exit status so `set -o pipefail` does not hide the grep match.
    if grep -qi musl <<< "$(ldd --version 2>&1 || true)"; then
      echo "ERROR: Zing requires glibc; detected musl libc on this host" >&2
      exit 1
    fi
  elif ls /lib/ld-musl-*.so* >/dev/null 2>&1; then
    echo "ERROR: Zing requires glibc; detected musl loader on this host" >&2
    exit 1
  fi
fi

if ! $DEST_EXPLICIT && [[ -z "${DEST}" ]]; then
  # Digest-qualified: two checkouts pinning different Azul builds for the same
  # version/arch must not share (and replace) one cache directory.
  CACHE_ROOT="${ZING_CACHE_DIR:-${HOME}/.cache/ddprof-jdks}"
  DEST="${CACHE_ROOT}/zing-${VERSION}-${ARCH}-${ZING_SHA256:0:12}"
fi
if [[ "${DEST}" != "/" ]]; then
  DEST="${DEST%/}"
fi
if [[ "${DEST}" == "/" || -z "${DEST}" ]]; then
  echo "ERROR: Invalid destination directory: '${DEST}'" >&2
  exit 1
fi
# Dot destinations resolve before the lock is created: the lock lives in the
# destination's parent, and "."/"dir/." would place it inside the directory
# itself, where the destination-safety check then trips on our own lock.
if [[ "${DEST}" == "." || "${DEST}" == */. ]]; then
  mkdir -p -- "${DEST}"
  DEST="$(CDPATH='' cd -P -- "${DEST}" && pwd -P)"
fi

verify_sha256() {
  local expected=$1 file=$2
  if command -v sha256sum >/dev/null 2>&1; then
    printf '%s  %s\n' "${expected}" "${file}" | sha256sum -c --status -
  elif command -v shasum >/dev/null 2>&1; then
    printf '%s  %s\n' "${expected}" "${file}" | shasum -a 256 -c --status -
  else
    echo "ERROR: Neither sha256sum nor shasum is available to verify ${file}" >&2
    return 1
  fi
}

emit_result() {
  if $PRINT_ENV; then
    # Tests cd into subproject directories before launching: a relative DEST
    # would resolve against the wrong directory, so always export absolute.
    local java_test_home="${DEST}"
    if [[ "${java_test_home}" != /* ]]; then
      java_test_home="$(pwd -P)/${java_test_home}"
    fi
    printf 'export JAVA_TEST_HOME=%q\n' "${java_test_home}"
  else
    printf '%s\n' "${DEST}"
  fi
}

PARENT_DIR=$(dirname "${DEST}")
mkdir -p "${PARENT_DIR}"

# Serialize destination validation, cache check, download, and replacement per
# DEST so concurrent callers cannot delete an in-use JDK or nest staging dirs.
(
  archive=""
  private_stage=""
  old_dest=""
  # Invoked by cleanup's EXIT trap: shellcheck cannot see across the trap
  # indirection inside the install subshell.
  # shellcheck disable=SC2329
  release_lock_record() {
    # Only an acquired lock is released: a timed-out waiter must never
    # truncate the active installer's record, even if it carries this
    # installer's own pid number (a foreign namespace's pid can match).
    [[ -n "${lock_owned:-}" ]] || return 0
    # Write the released marker (pid 0) instead of emptying the file: an
    # empty record reads as an unfinished claim and costs the next caller
    # the ownerless grace period. Only our own record; a displaced claim is
    # left alone. The file (and its inode) stays for holders of flock on it.
    [ "$(tail -n 1 "${lock_file}" 2>/dev/null)" = "${lock_owner_pid}" ] || return 0
    printf '0\n' > "${lock_file}" 2>/dev/null || true
  }
  # shellcheck disable=SC2329  # wired to EXIT via trap below
  cleanup() {
    release_lock_record
    [[ -n "${heartbeat_pid:-}" ]] && kill "${heartbeat_pid}" 2>/dev/null
    [[ -n "${archive}" ]] && rm -f "${archive}"
    [[ -n "${private_stage:-}" ]] && rm -rf "${private_stage}"
    # The aside copy is the only copy of the previous JDK between the
    # rename-aside and the publication: an interrupted run must preserve it
    # (the success path deletes it explicitly once the new tree is in place).
    if [[ -n "${old_dest:-}" && -e "${old_dest}" ]]; then
      echo "WARN: Previous Zing installation preserved at ${old_dest}" >&2
    fi
    # The lock file is never unlinked: keeping the inode stable matters while
    # a waiter holds flock on it; stale pids are reclaimed by liveness on the
    # next run, and the file's pid records are always advisory.
    :
  }
  trap cleanup EXIT

  # Never rm -rf an existing path unless it is an empty directory or a prior
  # install-zing.sh target (marked with .zing-sha256).
  validate_dest_safe() {
    if [[ -e "${DEST}" || -L "${DEST}" ]]; then
      if [[ ! -d "${DEST}" || -L "${DEST}" ]]; then
        echo "ERROR: Destination exists and is not a directory: ${DEST}" >&2
        return 1
      fi
      if [[ ! -f "${DEST}/.zing-sha256" ]]; then
        local dest_entries
        if ! dest_entries=$(ls -Aq -- "${DEST}"); then
          echo "ERROR: Cannot verify that the destination directory is empty: ${DEST}" >&2
          return 1
        fi
        if [[ -n "${dest_entries}" ]]; then
          echo "ERROR: Refusing to overwrite non-empty directory without .zing-sha256 marker: ${DEST}" >&2
          return 1
        fi
      fi
    fi
  }

  budget="${ZING_DOWNLOAD_BUDGET_SECONDS:-300}"
  deadline=$((SECONDS + budget))
  dest_base=$(basename "${DEST}")

  # One stable-inode lock protocol for hosts with and without flock. The
  # lock file is created ONCE (atomic ln publish of the complete owner
  # record) and never renamed or deleted afterwards: every installer opens
  # the same inode, so flock — where available — provides real mutual
  # exclusion, and reclamation REWRITES THE CONTENT under the held kernel
  # lock instead of replacing the file. Ownership is the file's last line:
  # our pid while held, the released marker 0 after a clean release.
  lock_file="${PARENT_DIR}/.${dest_base}.zing.lock"
  lock_owner_pid="${BASHPID:-$$}"
  lock_owned=""
  heartbeat_pid=""
  # Read the owner record through a private descriptor that targets the
  # SAME INODE as the validated fd 9 (via /dev/fd/9 — no pathname traversal,
  # no shared offset with fd 9, and lock_fd_valid has confirmed fd 9 still
  # names the lock path's inode so the held kernel lock protects the read).
  # Outside the flock path (fd 9 closed), fall back to the pathname with
  # the type gate.
  # Owner reads go through the VALIDATED fd 9 (/dev/fd/9) only — no
  # pathname fallback. An empty result means "cannot judge" and every
  # caller treats it as wait/retry.
  pid_of() {
    lock_fd_valid 2>/dev/null || return 0
    tail -n 1 "/dev/fd/9" 2>/dev/null || true
  }
  # A pid number can be reused by an unrelated process after a successful
  # install left it behind; only a live process whose command line is this
  # installer counts as a holder. The owner heartbeat keeps the lock file's
  # mtime fresh while its installer runs, so a caller in another pid
  # namespace — where kill -0 cannot see the owner — can still tell a live
  # install from a crashed one.
  lock_recently_touched() {
    local mtime
    mtime=$(stat -c %Y "${lock_file}" 2>/dev/null || stat -f %m "${lock_file}" 2>/dev/null) || return 1
    [ $(( $(date +%s) - mtime )) -lt 30 ]
  }
  record_live() {
    local h="$1"
    [[ "${h}" =~ ^[0-9]+$ ]] || return 1
    [[ "${h}" == "0" ]] && return 1
    [[ "${h}" == "${lock_owner_pid}" ]] && { lock_recently_touched; return; }
    if kill -0 "${h}" 2>/dev/null; then
      ps -ww -p "${h}" -o command= 2>/dev/null | grep -q "install-zing.sh" && return 0
    fi
    lock_recently_touched
  }
  holder_alive() {
    record_live "$(pid_of)"
  }
  inode_of() {
    stat -L -c '%d:%i' "$1" 2>/dev/null || stat -L -f '%d:%i' "$1" 2>/dev/null || true
  }
  # The open on fd 9 is only accepted when it names a non-symlink regular
  # file at the lock path. The inode comparison uses the INODE NUMBER only:
  # on macOS /dev/fd/9 reports a synthetic device number, so the device
  # component cannot be compared; both fds sit on the same filesystem, where
  # inode numbers are unique. Platforms where either stat fails skip the
  # comparison and rely on the -L/-f checks.
  lock_fd_valid() {
    [ ! -L "${lock_file}" ] && [ -f "${lock_file}" ] || return 1
    local fd_inode path_inode fd_dev fd_ino path_dev path_ino
    fd_inode=$(inode_of /dev/fd/9) || return 1
    path_inode=$(inode_of "${lock_file}") || return 1
    [ -n "${fd_inode}" ] && [ -n "${path_inode}" ] || return 1
    fd_dev=${fd_inode%%:*}; fd_ino=${fd_inode##*:}
    path_dev=${path_inode%%:*}; path_ino=${path_inode##*:}
    if [ "${fd_dev}" = "${path_dev}" ]; then
      [ "${fd_ino}" = "${path_ino}" ]
    else
      # Synthetic /dev/fd device (macOS fdesc): same device number is
      # unobtainable; equal inode numbers on the same underlying filesystem
      # still identify the same file.
      [ "${fd_ino}" = "${path_ino}" ]
    fi
  }
  # Create the lock file once with the complete owner record: the candidate
  # is written inside a private per-call subdirectory (umask/ACL-derived
  # permissions, unique name across pid namespaces) and linked into place —
  # link(2) is an atomic no-replace operation.
  publish_claim() {
    local candidate_dir candidate
    candidate_dir=$(umask 077; mktemp -d "${lock_file}.claim.XXXXXXXX") || return 1
    # mktemp -d already created this directory 0700 for us; the chmod is
    # redundant and dropped (a /dev/fd bind is not portable to macOS).
    candidate="${candidate_dir}/owner"
    printf '%s\n' "${lock_owner_pid}" > "${candidate}" || {
      rm -rf -- "${candidate_dir}"
      return 1
    }
    # The candidate lives inside a 0700-private mktemp directory owned by
    # this process: no other user can rename entries inside it, so a plain
    # pathname chmod is bound to the file we created (a rename of
    # candidate_dir itself only makes this chmod fail harmlessly).
    chmod g+rw "${candidate}" 2>/dev/null || true
    if ln -- "${candidate}" "${lock_file}" 2>/dev/null; then
      rm -rf -- "${candidate_dir}"
      return 0
    fi
    rm -rf -- "${candidate_dir}"
    return 1
  }
  # Reclaim: rewrite the record content THROUGH THE VALIDATED DESCRIPTOR
  # (never rename, never delete, never a pathname write) so the inode — and
  # every flock held or sought on it — stays stable. The write is the
  # no-flock atomic claim: the post-write self-check confirms our pid won;
  # a losing concurrent rewrite is detected and retried by the caller.
  rewrite_record() {
    # Replaces the complete record through a private write-only descriptor
    # opened with O_TRUNC on /dev/fd/9 — the SAME inode the kernel lock is
    # held on, with no pathname traversal. Callers hold the kernel lock on
    # this inode (lock_fd_valid verified it), so no flock user can
    # interleave; no-flock users are bounded by the pid-record check below.
    # O_TRUNC clears longer stale content on Linux; macOS fdesc ignores it
    # (the reopen dups the description), so the previous length is measured
    # first and any surviving content is overwritten with repeats of the
    # owner line — ownership is the file's LAST line, and the trailing
    # self-check plus release's pathname write keep the record well-formed.
    { exec 8>"/dev/fd/9"; } 2>/dev/null || return 1
    local record_size=0
    # Measured AFTER the reopen: 0 when O_TRUNC shrank the file (Linux),
    # the old length when the reopen dup'd the description (macOS fdesc).
    record_size=$(stat -c %s "/dev/fd/9" 2>/dev/null || stat -f %z "/dev/fd/9" 2>/dev/null) || record_size=0
    if [ "${record_size:-0}" -gt 0 ]; then
      local owner_len copies i
      owner_len=$(( ${#lock_owner_pid} + 1 ))
      copies=$(( record_size / owner_len + 1 ))
      for ((i = 0; i < copies; i++)); do
        printf '%s\n' "${lock_owner_pid}" >&8 2>/dev/null || {
          { exec 8>&-; } 2>/dev/null
          return 1
        }
      done
    else
      printf '%s\n' "${lock_owner_pid}" >&8 2>/dev/null || {
        { exec 8>&-; } 2>/dev/null
        return 1
      }
    fi
    printf '%s\n' "${lock_owner_pid}" >&8 2>/dev/null || {
      { exec 8>&-; } 2>/dev/null
      return 1
    }
    { exec 8>&-; } 2>/dev/null
    [ "$(tail -n 1 "/dev/fd/9" 2>/dev/null)" = "${lock_owner_pid}" ]
  }
  # Acquire the destination lock with whichever protocol this host supports.
  acquire_lock() {
  # Gate every record read on the path type. A FIFO or directory at the
  # lock path can never become a valid lock (and tail would block on a
  # FIFO): fail promptly. A symlink is retried — another installer may
  # still replace it with the real record.
  # Returns: 0 readable regular file, 1 missing, 2 symlink, 3 other invalid.
  lock_path_state() {
    # Symlink check BEFORE existence: a dangling symlink must be state 2, or
    # a later read-write open would create a file through it.
    if [ -L "${lock_file}" ]; then
      return 2
    fi
    [ -e "${lock_file}" ] || return 1
    [ -f "${lock_file}" ] || return 3
    return 0
  }
  if command -v flock >/dev/null 2>&1; then
    # With flock the kernel lock is the liveness oracle: a holder keeps it
    # for its whole install and loses it on death. The pid record is
    # advisory for no-flock hosts only.
    while :; do
      if [[ "${SECONDS}" -ge "${deadline}" ]]; then
        echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
        exit 1
      fi
      # Type check BEFORE any record read (holder_alive tails the file).
      state=0
      lock_path_state || state=$?
      case ${state} in
        0) : ;;
        1) # Missing: create the lock file once; the inode is then stable.
           if publish_claim; then
             if ! { exec 9<>"${lock_file}"; } 2>/dev/null; then
               echo "ERROR: Cannot open lock file for writing: ${lock_file}" >&2
               exit 1
             fi
             if ! flock -w "$((deadline - SECONDS))" 9; then
               echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
               exit 1
             fi
             if ! lock_fd_valid; then
               flock -u 9
               sleep 0.2
               continue
             fi
             lock_owned=1
             break
           fi
           sleep 0.2
           continue ;;
        2) sleep 0.2; continue ;;  # symlink: never read through it
        *) echo "ERROR: Lock path is not a regular file: ${lock_file}" >&2; exit 1 ;;
      esac
      # Take the kernel lock on the stable inode first; ownership decisions
      # happen only while it is held.
      if ! { exec 9<>"${lock_file}"; } 2>/dev/null; then
        # Read-write open failed: a peer's restrictive-mode record. If it is
        # readable and released (pid 0) or the holder is dead, recover by
        # mv-verify + rewrite — no flock user holds this inode (pid 0 means
        # released; a dead holder loses its kernel lock).
        if [ -r "${lock_file}" ]; then
          holder_pid=$(tail -n 1 "${lock_file}" 2>/dev/null || true)
          if ! record_live "${holder_pid}"; then
            old_lock="${lock_file}.replaced.$$.$RANDOM"
            if mv -T -- "${lock_file}" "${old_lock}" 2>/dev/null; then
              moved=$(tail -n 1 "${old_lock}" 2>/dev/null || true)
              if [ "${moved}" = "${holder_pid}" ]; then
                rm -f -- "${old_lock}"
                if publish_claim; then
                  exec 9>&- 2>/dev/null || true
                  if { exec 9<>"${lock_file}"; } 2>/dev/null && \
                     lock_fd_valid && [ "$(pid_of)" = "${lock_owner_pid}" ]; then
                    lock_owned=1
                    break
                  fi
                fi
              else
                mv -T -- "${old_lock}" "${lock_file}" 2>/dev/null || true
              fi
            fi
          fi
        fi
        sleep 0.2
        continue
      fi
      if ! flock -w "$((deadline - SECONDS))" 9; then
        echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
        exit 1
      fi
      if ! lock_fd_valid; then
        flock -u 9
        sleep 0.2
        continue
      fi
      # A live no-flock holder (or a foreign-namespace heartbeat): wait.
      if holder_alive; then
        flock -u 9
        sleep 0.2
        continue
      fi
      # Dead owner (or none): rewrite the record under the held lock. The
      # inode never changes, so every flock is on the same object.
      rewrite_record
      lock_owned=1
      break
    done
  else
    while :; do
      # Type check BEFORE any record read (pid_of tails the file). The
      # deadline check runs after the type gate so a persistent symlink
      # cannot skip it, but claimable states (0/1) claim first: an
      # uncontended claim is instant, and a zero budget must still reach
      # the download stage.
      state=0
      lock_path_state || state=$?
      case ${state} in
        0) : ;;
        1) if publish_claim; then
             if ! { exec 9<>"${lock_file}"; } 2>/dev/null; then
               sleep 0.2
               continue
             fi
             if ! lock_fd_valid; then
               sleep 0.2
               continue
             fi
             lock_owned=1
             break
           fi
           if [[ "${SECONDS}" -ge "${deadline}" ]]; then
             echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
             exit 1
           fi
           sleep 0.2
           continue ;;
        2) if [[ "${SECONDS}" -ge "${deadline}" ]]; then
             echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
             exit 1
           fi
           sleep 0.2
           continue ;;  # symlink: never read through it
        *) echo "ERROR: Lock path is not a regular file: ${lock_file}" >&2; exit 1 ;;
      esac
      if [[ "${SECONDS}" -ge "${deadline}" ]]; then
        echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
        exit 1
      fi
      # No flock: ownership is the pid record alone, and this host may not
      # even be able to write it. Open fd 9 on the validated record first so
      # all owner reads go through the descriptor. A live record is waited
      # on; an unreadable record cannot be judged and is waited on too. A
      # dead/absent-owner record is reclaimed by REWRITING THE CONTENT
      # (never renaming), so concurrent observers always see a complete
      # record.
      # Write access is required only for an in-place rewrite; a caller
      # who can merely READ the record still opens fd 9 (read-only) so the
      # owner can be judged — and a released record is recovered below.
      if ! { exec 9<>"${lock_file}"; } 2>/dev/null; then
        if ! { exec 9<"${lock_file}"; } 2>/dev/null; then
          sleep 0.2
          continue
        fi
      fi
      if ! lock_fd_valid; then
        sleep 0.2
        continue
      fi
      if holder_alive; then
        sleep 0.2
        continue
      fi
      # A released record (pid 0) we cannot write: no active holder exists,
      # so the inode can be safely replaced. Move it aside atomically (the
      # unique target name makes a plain mv safe even without -T), verify
      # the moved copy still holds the released marker, then publish ours.
      if [ "$(pid_of)" = "0" ] && [ ! -w "${lock_file}" ]; then
        old_lock="${lock_file}.replaced.$$.$RANDOM"
        mv -- "${lock_file}" "${old_lock}" 2>/dev/null
        released=$(tail -n 1 "${old_lock}" 2>/dev/null || true)
        if [ "${released}" = "0" ]; then
          rm -f -- "${old_lock}"
          if publish_claim; then
            { exec 9>&-; } 2>/dev/null || true
            if { exec 9<>"${lock_file}" || exec 9<"${lock_file}"; } 2>/dev/null && \
               lock_fd_valid && [ "$(pid_of)" = "${lock_owner_pid}" ]; then
              lock_owned=1
              break
            fi
          fi
        else
          # Someone else's claim: restore it and wait.
          mv -- "${old_lock}" "${lock_file}" 2>/dev/null || true
        fi
        if [[ "${SECONDS}" -ge "${deadline}" ]]; then
          echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
          exit 1
        fi
        sleep 0.2
        continue
      fi
      # Open the validated record read-write for the content rewrite (fd 9
      # is the descriptor rewrite_record writes through). If the open fails
      # on a released (pid 0) record the caller cannot write, delete and
      # republish — no active holder exists and ln closes the recreation
      # window.
      if ! { exec 9<>"${lock_file}"; } 2>/dev/null; then
        holder_pid=$(tail -n 1 "${lock_file}" 2>/dev/null || true)
        if [ "${holder_pid}" = "0" ] && rm -f -- "${lock_file}" && publish_claim; then
          lock_owned=1
          break
        fi
        sleep 0.2
        continue
      fi
      if ! lock_fd_valid; then
        sleep 0.2
        continue
      fi
      if rewrite_record && [ "$(pid_of)" = "${lock_owner_pid}" ]; then
        lock_owned=1
        break
      fi
      if [[ "${SECONDS}" -ge "${deadline}" ]]; then
        echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
        exit 1
      fi
      sleep 0.2
    done
  fi
  }
  # Ownership re-verification: acquire_lock runs its type gate before any
  # record read, and the record is only compared after a successful
  # acquisition — a concurrent rewrite won means re-acquire like any other
  # waiter.
  acquire_lock
  until [ "$(pid_of)" = "${lock_owner_pid}" ]; do
    if [[ "${SECONDS}" -ge "${deadline}" ]]; then
      echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
      exit 1
    fi
    acquire_lock
  done
  lock_owned=1

  # Touch the lock file while the install runs so ownership stays visible
  # from other pid namespaces; a subshell child does the touching so a slow
  # download never delays it. cleanup kills it at scope exit.
  (
    while :; do
      sleep 5
      kill -0 "${lock_owner_pid}" 2>/dev/null || exit 0
      touch -c "${lock_file}" 2>/dev/null || exit 0
    done
  # Detached stdio: command substitution captures the installer's stdout,
  # and an inherited pipe would make callers wait out the heartbeat's sleep.
  ) </dev/null >/dev/null 2>&1 9<&- &
  # shellcheck disable=SC2034  # killed by the EXIT trap in cleanup
  heartbeat_pid=$!

  validate_dest_safe || exit 1

  # Reuse a matching cached installation without touching the network.
  if [[ -x "${DEST}/bin/java" && -f "${DEST}/.zing-sha256" ]] && \
     [[ "$(cat "${DEST}/.zing-sha256")" == "${ZING_SHA256}" ]]; then
    echo "Using cached Zing JDK ${VERSION} (${ARCH}) at ${DEST}" >&2
    exit 0
  fi

  # The replacement swaps the destination's inode: if it is the caller's
  # working directory, their shell stays attached to the removed directory
  # and relative paths (./bin/java) break after a "successful" install.
  if [[ "${DEST}" -ef . ]]; then
    echo "ERROR: Cannot replace the current working directory; choose a different --dest: ${DEST}" >&2
    exit 1
  fi

  archive=$(mktemp)
  attempts=5

  # Every retry starts from a truncated archive and shares one deadline so a
  # stalled transfer cannot exhaust a CI job timeout.
  for attempt in $(seq 1 "${attempts}"); do
    remaining=$((deadline - SECONDS))
    if [[ "${remaining}" -le 0 ]]; then
      echo "ERROR: Zing download did not finish within ${budget} s: ${DOWNLOAD_URL}" >&2
      exit 1
    fi

    curl_status=0
    http_code=$(curl --location --silent --show-error --connect-timeout 30 \
      --speed-limit 102400 --speed-time 30 --max-time "${remaining}" \
      --output "${archive}" --write-out '%{http_code}' "${DOWNLOAD_URL}") || curl_status=$?

    if [[ "${curl_status}" -ne 0 ]]; then
      echo "WARN: Zing download attempt ${attempt}/${attempts} failed with curl exit ${curl_status}: ${DOWNLOAD_URL}" >&2
    elif [[ "${http_code}" != "200" ]]; then
      case "${http_code}" in
        408|429|5??)
          echo "WARN: Zing download attempt ${attempt}/${attempts} got HTTP ${http_code}: ${DOWNLOAD_URL}" >&2
          ;;
        *)
          echo "ERROR: Zing download failed with HTTP ${http_code}: ${DOWNLOAD_URL}" >&2
          exit 1
          ;;
      esac
    elif verify_sha256 "${ZING_SHA256}" "${archive}"; then
      # Digest first: an unexpected HTTP 200 body must not be decompressed
      # and parsed before its checksum is checked.
      if ! tar tzf "${archive}" >/dev/null 2>&1; then
        echo "ERROR: Zing archive is not a readable gzip tarball: ${DOWNLOAD_URL}" >&2
        exit 1
      fi
      # The private wrapper (0700) is placed in the destination's parent so
      # it sits on the same filesystem for the final rename, and it carries
      # the cache directory's group (and setgid bit on Linux) so the tree
      # inside inherits them. No other user can touch the verified tree
      # before publication, and no second expanded JDK is ever written.
      private_stage=$(mktemp -d "${PARENT_DIR}/.zing-stage.XXXXXXXX")
      # -L: the cache path may be a symlink whose target carries the setgid
      # bit and group that mktemp's creation actually inherits.
      if cache_gid=$(stat -L -c %g "${PARENT_DIR}" 2>/dev/null || stat -L -f %g "${PARENT_DIR}" 2>/dev/null); then
        wrapper_gid=$(stat -c %g "${private_stage}" 2>/dev/null || stat -f %g "${private_stage}" 2>/dev/null || true)
        if [ "${wrapper_gid}" = "${cache_gid}" ] && [ -g "${private_stage}" ]; then
          # mkdir already inherited the cache group and setgid bit. Leave the
          # permissions untouched: a chmod or chgrp by a user outside the
          # cache group can clear the setgid bit (the kernel strips it from
          # files whose group the caller does not belong to), which would
          # publish the JDK under the installer's group.
          :
        else
          chgrp "${cache_gid}" "${private_stage}" 2>/dev/null || true
          # 2700 = private + setgid, so the wrapper passes the assigned cache
          # group down to the published tree.
          chmod 2700 "${private_stage}" 2>/dev/null || true
        fi
      fi
      publishable="${private_stage}/jdk"
      mkdir -- "${publishable}"
      tar xzf "${archive}" -C "${publishable}" --strip-components=1
      if [[ ! -x "${publishable}/bin/java" ]]; then
        echo "ERROR: Zing archive does not contain an executable JDK (missing bin/java): ${DOWNLOAD_URL}" >&2
        exit 1
      fi
      printf '%s\n' "${ZING_SHA256}" > "${publishable}/.zing-sha256"
      # Final ownership check at the destructive moment: another waiter's
      # recovery can displace our claim while the download ran, and two
      # owners replacing one destination would race the final move. Fail
      # loudly; a retried install re-acquires cleanly.
      if [ "$(pid_of)" != "${lock_owner_pid}" ]; then
        echo "ERROR: Zing install lock was displaced during the download; retry the install: ${DEST}" >&2
        exit 1
      fi
      # Re-check immediately before replacement so unmanaged files created during
      # the download are never deleted.
      validate_dest_safe || exit 1
      # The replacement of CONTENT-BEARING destinations needs the kernel
      # lock: without flock the path-based ownership token can be displaced
      # between the final check and the destructive rename, and two
      # installers would race the replacement. An empty unmanaged directory
      # has nothing to lose and stays installable on any host.
      if ! command -v flock >/dev/null 2>&1 && [[ -e "${DEST}" ]] && \
         { [[ -f "${DEST}/.zing-sha256" ]] || [[ -n "$(ls -Aq -- "${DEST}")" ]]; }; then
        echo "ERROR: Replacing an existing Zing install requires flock(1) on this host; remove ${DEST} manually or install to a fresh --dest: ${DEST}" >&2
        exit 1
      fi
      # Replace by rename-aside, never by deleting the live path: a stale
      # ownership observation must not delete a JDK another caller already
      # received. The old tree is removed only after the new one is in place
      # and no longer reachable at DEST.
      old_dest=""
      # Keep a marker-managed installation aside until the new JDK is in
      # place. For an unmanaged directory, rmdir enforces emptiness
      # atomically at publication time, so files added after the safety
      # check abort the install instead of being deleted with the aside
      # copy.
      if [[ -d "${DEST}" && ! -L "${DEST}" && -f "${DEST}/.zing-sha256" ]]; then
        old_dest="${PARENT_DIR}/.zing-old.$$.$RANDOM"
        if ! mv -T -- "${DEST}" "${old_dest}" 2>/dev/null; then
          # BSD mv lacks -T; the unique target name makes a plain mv safe.
          [ ! -e "${old_dest}" ] || {
            echo "ERROR: Destination changed during install: ${DEST}" >&2
            exit 1
          }
          [ -e "${DEST}" ] || {
            echo "ERROR: Destination changed during install: ${DEST}" >&2
            exit 1
          }
          mv -- "${DEST}" "${old_dest}"
        fi
      fi
      # mv -T replaces the destination atomically and refuses to nest (GNU);
      # BSD mv lacks -T, so there the destination is re-checked before a plain
      # mv — under the install lock only a foreign process could recreate it.
      if ! mv -T -- "${publishable}" "${DEST}" 2>/dev/null; then
        if [ ! -e "${DEST}" ]; then
          if ! mv -- "${publishable}" "${DEST}" 2>/dev/null; then
            # Publication failed with the old tree aside: preserve the backup
            # (cleanup would delete it) and hand the caller a recovery path.
            if [[ -n "${old_dest:-}" && -e "${old_dest}" ]]; then
              echo "WARN: Previous Zing installation preserved at ${old_dest}" >&2
            fi
            old_dest=""
            echo "ERROR: Could not publish the staged Zing install to ${DEST}" >&2
            exit 1
          fi
        elif rmdir "${DEST}" 2>/dev/null; then
          # An unmanaged directory that was empty at the safety check: rmdir
          # enforces emptiness atomically, so files added after the check
          # abort the install here instead of being deleted with an aside
          # copy. mv -T refuses to nest if DEST was recreated between the
          # rmdir and the move.
          if ! mv -T -- "${publishable}" "${DEST}" 2>/dev/null; then
            echo "ERROR: Destination appeared during install: ${DEST}" >&2
            exit 1
          fi
        else
          # A foreign process recreated DEST between the renames: restore the
          # previous content and abort instead of discarding it. If the
          # rollback also fails, keep the aside copy on disk — cleanup must
          # not delete the caller's only recovery path.
          if [ -n "${old_dest}" ] && [ -e "${old_dest}" ] && \
             ! mv -T -- "${old_dest}" "${DEST}" 2>/dev/null; then
            echo "WARN: Previous Zing installation preserved at ${old_dest}" >&2
            old_dest=""
          fi
          echo "ERROR: Destination appeared during install: ${DEST}" >&2
          exit 1
        fi
      fi
      rm -rf -- "${private_stage}"
      private_stage=""
      # A cache-group member replacing another owner's stale JDK can lack
      # permission to remove files inside the aside copy; the new JDK is
      # already published and runnable, so a cleanup failure is a warning,
      # not an install failure.
      if [ -n "${old_dest}" ] && ! rm -rf -- "${old_dest}"; then
        echo "WARN: Could not fully remove the previous Zing installation at ${old_dest}" >&2
      fi
      old_dest=""
      echo "Installed Zing JDK ${VERSION} (${ARCH}) to ${DEST}" >&2
      exit 0
    else
      # Digest first, tarball second: name the reason the attempt is retried.
      if verify_sha256 "${ZING_SHA256}" "${archive}"; then
        echo "WARN: Zing download attempt ${attempt}/${attempts} is not a gzip tar archive: ${DOWNLOAD_URL}" >&2
      else
        echo "WARN: Zing download attempt ${attempt}/${attempts} does not match the pinned SHA-256: ${DOWNLOAD_URL}" >&2
      fi
    fi

    [[ "${attempt}" -eq "${attempts}" ]] || sleep 5
  done

  echo "ERROR: Could not download a valid Zing archive after ${attempts} attempts: ${DOWNLOAD_URL}" >&2
  exit 1
)

emit_result
