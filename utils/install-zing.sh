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

  # One ownership protocol for hosts with and without flock, so mixed
  # environments cannot race: ownership is the lock path's last line carrying
  # this installer's pid, claimed by atomic noclobber create and re-verified
  # after every disruption. Reclamation moves the name aside with mv; moved
  # bytes that no longer match the observed owner are RESTORED, so a claimant
  # whose pid was displaced re-reads and yields instead of installing over a
  # live owner. flock (present in every CI image) only serializes claimants
  # that have it, around the claim itself.
  lock_file="${PARENT_DIR}/.${dest_base}.zing.lock"
  # The pid must be captured outside the noclobber subshell: that subshell
  # exits immediately, and a dead recorded pid lets a concurrent waiter
  # reclaim the lock while the download is still running.
  lock_owner_pid="${BASHPID:-$$}"
  lock_owned=""
  ownerless_since=""
  heartbeat_pid=""
  # The last line is the current owner: claim writes replace the content via
  # noclobber create, never an in-place write through a reopened path.
  pid_of() { tail -n 1 "${lock_file}" 2>/dev/null || true; }
  # A pid number can be reused by an unrelated process after a successful
  # install left it behind; only a live process whose command line is this
  # installer counts as a holder, on both lock paths.
  # An owner heartbeat keeps the lock file's mtime fresh while its installer
  # runs, so a caller in another pid namespace — where kill -0 cannot see
  # the owner — can still tell a live install from a crashed one.
  lock_recently_touched() {
    local mtime
    mtime=$(stat -c %Y "${lock_file}" 2>/dev/null || stat -f %m "${lock_file}" 2>/dev/null) || return 1
    [ $(( $(date +%s) - mtime )) -lt 30 ]
  }
  # Judge the liveness of ONE record: callers pass the pid they read so the
  # verdict and the reclaimed bytes are the same observation — a fallback
  # publisher that lands between the read and the mv changes the content and
  # the rename-verify restores it instead of deleting a live claim.
  record_live() {
    local h="$1"
    [[ "${h}" =~ ^[0-9]+$ ]] || return 1
    # 0 is the released marker: no holder, immediately reclaimable.
    [[ "${h}" == "0" ]] && return 1
    if [[ "${h}" == "${lock_owner_pid}" ]]; then
      # A record of our own pid is either pid reuse of a dead prior run or a
      # foreign installer with the same number in another pid namespace — ps
      # cannot tell them apart, so the heartbeat decides: a recently touched
      # lock has a live owner we must wait for.
      lock_recently_touched
      return
    fi
    if kill -0 "${h}" 2>/dev/null; then
      ps -ww -p "${h}" -o command= 2>/dev/null | grep -q "install-zing.sh" && return 0
    fi
    # The pid is dead here or invisible (foreign pid namespace sharing the
    # cache): the heartbeat decides — a recently touched lock has an owner
    # we cannot see; a stale one belongs to a crashed installer.
    lock_recently_touched
  }
  holder_alive() {
    record_live "$(pid_of)"
  }
  # Linux and macOS stat differ; both print device:inode. -L dereferences
  # the /dev/fd/9 symlink to the open file's inode (plain stat reports the
  # symlink itself). Empty when unavailable.
  inode_of() {
    stat -L -c '%d:%i' "$1" 2>/dev/null || stat -L -f '%d:%i' "$1" 2>/dev/null || true
  }
  # Gate every record read on the path type. A FIFO or directory at the
  # lock path can never become a valid lock (and tail would block on a
  # FIFO): fail promptly. A symlink is retried — another installer may
  # still replace it with the real record. Prints nothing on pass.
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
  # The open on fd 9 is only accepted when it names a non-symlink regular
  # file at the lock path: inode_of follows symlinks on both sides, so the
  # -L/-f checks are what reject a symlinked or replaced pathname.
  lock_fd_valid() {
    [ ! -L "${lock_file}" ] && [ -f "${lock_file}" ] &&
      [[ "$(inode_of /dev/fd/9)" == "$(inode_of "${lock_file}")" ]]
  }
  # Publish the owner record atomically with the name: the pid file goes
  # from nonexistent to complete in one no-replace operation, so a reclaimer
  # never sees an empty in-progress claim and moves a live record aside only
  # to restore it. link(2) fails atomically when the name was taken in the
  # meantime — GNU mv -n only promises check-then-rename, which NFS can
  # interleave.
  publish_claim() {
    # A unique candidate directory per call: pid namespaces can share $$
    # while sharing a destination, and a same-named candidate opened by a
    # second installer would rewrite the first one's published owner record.
    # The candidate is written INSIDE a fresh subdirectory so the published
    # record's permissions derive from ordinary file creation — the umask
    # and the cache directory's default ACL — instead of mktemp's 0600.
    local candidate_dir candidate status=1
    # The umask override is scoped to the mktemp: it keeps the fresh
    # directory owner-traversable under any caller umask, and the directory
    # still inherits the cache directory's group (and setgid bit on Linux),
    # so the published record stays openable by the cache group. The record
    # itself is created with the caller's umask and the directory's
    # inherited default ACL.
    candidate_dir=$(umask 077; mktemp -d "${lock_file}.claim.XXXXXXXX") || return 1
    candidate="${candidate_dir}/owner"
    # Set permissions before linking so other cache users can open the
    # published record read-write even after a restrictive caller umask
    # (g+rw, not just g+w: liveness checks need READ too).
    if printf '%s\n' "${lock_owner_pid}" > "${candidate}" &&
       chmod g+rw "${candidate}" &&
       ln -- "${candidate}" "${lock_file}" 2>/dev/null; then
      status=0
    fi
    rm -f -- "${candidate}"
    rmdir -- "${candidate_dir}"
    return "${status}"
  }
  try_claim_lock() {
    # Returns 0 when this process now owns the lock name, 1 to retry.
    local owner_pid tpid
state=0
lock_path_state || state=$?
    case ${state} in
      0|1) : ;;  # regular/missing: the record-read paths below handle them
      2) return 1 ;;  # symlink: never read through it; caller retries
      *) return 1 ;;  # other invalid types never become a lock
    esac
    # An unreadable EXISTING record cannot be judged (an empty read looks
    # ownerless): never reclaim it on that evidence alone.
    if [ -e "${lock_file}" ] && [ ! -r "${lock_file}" ]; then
      return 1
    fi
    owner_pid="$(pid_of)"
    if record_live "${owner_pid}"; then
      return 1
    fi
    if [ ! -e "${lock_file}" ]; then
      publish_claim && return
      return 1
    fi
    # Dead numeric owner, or empty/corrupt content: grace first for the
    # non-numeric case (a racing creator whose write has not landed), then
    # reclaim by atomic rename-verify.
    if [[ ! "${owner_pid}" =~ ^[0-9]+$ ]]; then
      if [[ -z "${ownerless_since}" ]]; then
        ownerless_since="${SECONDS}"
        return 1
      elif [[ $((SECONDS - ownerless_since)) -lt 5 ]]; then
        return 1
      else
        ownerless_since=""
      fi
    fi
    trash="${lock_file}.stale.$$"
    if ! mv "${lock_file}" "${trash}" 2>/dev/null; then
      return 1
    fi
    tpid="$(tail -n 1 "${trash}" 2>/dev/null || true)"
    if [ "${tpid}" != "${owner_pid}" ] && [[ "${tpid}" =~ ^[0-9]+$ ]]; then
      # A new acquirer's pid landed between our read and the mv: give the
      # name back with its bytes. The acquirer's own claim re-verification
      # (last line == its pid) catches any residual swap. ln is an atomic
      # no-replace operation, so a third installer claiming the vacant name
      # keeps its record and ours is discarded with ours-yields semantics.
      if ln -- "${trash}" "${lock_file}" 2>/dev/null; then
        rm -f "${trash}"
      fi
      return 1
    fi
    rm -f "${trash}"
    publish_claim
  }
  # Acquire the destination lock with whichever protocol this host
  # supports. Returns with the owner record written for this process.
  acquire_lock() {
    if command -v flock >/dev/null 2>&1; then
      # With flock the kernel lock is the liveness oracle: a holder keeps it
      # for its whole install, a dead one loses it. Pid records are advisory
      # for no-flock hosts only — a foreign pid namespace reports live
      # installers as dead, so an existing file's pid is never trusted for
      # reclamation once the kernel lock is held.
      while :; do
        if [[ "${SECONDS}" -ge "${deadline}" ]]; then
          echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
          exit 1
        fi
        # Type check BEFORE any record read (holder_alive tails the file).
        state=0
lock_path_state || state=$?
        case ${state} in
          0|1) : ;;  # regular/missing: the record-read paths handle them
          2) sleep 0.2; continue ;;  # symlink: never read through it
          *) echo "ERROR: Lock path is not a regular file: ${lock_file}" >&2; exit 1 ;;
        esac
        # Route by state (reuse the status captured by the guarded call
        # above — a second bare call would trip set -e on a missing lock):
        # missing → fresh-claim publish (the atomic creator); unreadable
        # existing → wait (cannot judge); readable existing → the open
        # below (reclamation handled on open failure).
        case ${state} in
          0|2|3) : ;;
          1) if publish_claim; then
               # Read-write open + flock + validate the claimed inode.
               if ! { exec 9<>"${lock_file}"; } 2>/dev/null; then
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
               lock_owned=1
               break
             fi
             sleep 0.2
             continue ;;
        esac
        if [ -e "${lock_file}" ] && [ ! -r "${lock_file}" ]; then
          # Unreadable record: cannot judge — wait.
          sleep 0.2
          continue
        fi
        # Cheap gate for no-flock holders, which the kernel lock cannot see.
        # holder_alive tails the PATH; when fd 9 is open on a validated
        # descriptor, read the record through it instead so a concurrent
        # pathname replacement cannot leave the read blocked on a FIFO.
        if { exec 9<>"${lock_file}"; } 2>/dev/null && lock_fd_valid; then
          # Kernel lock BEFORE judging the record: a live holder keeps the
          # lock for its whole install, so this flock blocks until it dies
          # or releases; a stale-heartbeat holder in another pid namespace
          # still holds it, and reclamation never proceeds while its lock
          # is held.
          if ! flock -w "$((deadline - SECONDS))" 9; then
            echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
            exit 1
          fi
          # A cross-namespace installer may have replaced the file between
          # the open and this flock: only the current inode may stand guard.
          if ! lock_fd_valid; then
            { exec 9>&-; } 2>/dev/null   # close releases the flock
            sleep 0.2
            continue
          fi
          holder_pid=$(tail -n 1 <&9 2>/dev/null || true)
          if record_live "${holder_pid}"; then
            # Live no-flock peer: the kernel lock was free but the record
            # names a live installer — do not reclaim under it.
            { exec 9>&-; } 2>/dev/null
            sleep 0.2
            continue
          fi
          # Holder is dead or unjudgeable. KEEP the kernel lock held through
          # the reclaim: releasing it first would let a stale-heartbeat
          # holder in another pid namespace reacquire a different inode while
          # we replace the record. Reclaim by rename-verify (writable here;
          # read-only records fall through to the wait below), then re-open
          # and re-flock the claimed inode.
          if [ -w "${lock_file}" ] && try_claim_lock; then
            if ! { exec 9<>"${lock_file}"; } 2>/dev/null; then
              # Re-open failed (e.g. permissions changed mid-reclaim): fd 9
              # still holds the old inode's lock — close it so peers are
              # unblocked, then retry.
              { exec 9>&-; } 2>/dev/null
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
            lock_owned=1
            break
          fi
          # Reclaim failed (lost race) or the pathname turned unwritable:
          # close fd 9 unconditionally before waiting — an open descriptor
          # retains the old inode's kernel lock and would block peers that
          # already opened it, even when this caller cannot proceed.
          { exec 9>&-; } 2>/dev/null
          # Wait for release or death.
          sleep 0.2
          continue
        fi
        # Never follow a symlinked lock path into an unrelated writable file.
        if [ -L "${lock_file}" ]; then
          echo "ERROR: Lock path is a symlink: ${lock_file}" >&2
          exit 1
        fi
        # A directory (or symlink) at the lock path is a corrupted cache,
        # not a lock: reject before any open or reclamation can touch it. A
        # missing file is the normal fresh-claim case and passes through.
        if [ -e "${lock_file}" ] && { [ -L "${lock_file}" ] || [ ! -f "${lock_file}" ]; }; then
          echo "ERROR: Lock path is not a regular file: ${lock_file}" >&2
          exit 1
        fi
        if [ ! -e "${lock_file}" ]; then
          # Fresh claim: atomic publish, then take the kernel lock on the
          # claimed inode and hold it for the whole install.
          if publish_claim; then
            # Narrow the open-to-validation window: re-check the type right
            # before the open.
            if [ -L "${lock_file}" ] || [ ! -f "${lock_file}" ]; then
              sleep 0.2
              continue
            fi
            # Read-write: NFS with server-side locking rejects exclusive flock
            # on a read-only fd. <> creates when missing (an empty record is
            # handled by the grace protocol) and never truncates. The grouped
            # redirection scopes the stderr suppression to this open; a bare
            # exec would silence stderr for the whole installer.
            if ! { exec 9<>"${lock_file}"; } 2>/dev/null; then
              echo "ERROR: Cannot open lock file for writing: ${lock_file}" >&2
              exit 1
            fi
            if ! flock -w "$((deadline - SECONDS))" 9; then
              echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
              exit 1
            fi
            # A cross-namespace installer may have replaced the file after our
            # open but before this flock: only the current inode may stand
            # guard, otherwise release and re-poll.
            if ! lock_fd_valid; then
              flock -u 9
              sleep 0.2
              continue
            fi
            lock_owned=1
            break
          fi
          sleep 0.2
          continue
        fi
        # Existing file: wait for the kernel lock, which its owner (if any)
        # holds for the whole install and loses on death.
        # Read-write: NFS with server-side locking rejects exclusive flock on
        # a read-only fd; <> never truncates an existing record. A record we
        # cannot open read-write (a peer's restrictive-mode file) cannot be
        # judged or flocked: wait for its holder to release or die.
        if ! { exec 9<>"${lock_file}"; } 2>/dev/null; then
          # READABLE but unwritable records can still be reclaimed safely by
          # rename-verify — but only with the kernel lock taken on the new
          # inode before proceeding.
          if [ -r "${lock_file}" ] && try_claim_lock; then
            if [ -L "${lock_file}" ] || [ ! -f "${lock_file}" ]; then
              sleep 0.2
              continue
            fi
            if ! { exec 9<>"${lock_file}"; } 2>/dev/null; then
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
            lock_owned=1
            break
          fi
          sleep 0.2
          continue
        fi
        # A symlink or a replacement may have appeared between the pre-open
        # validation and this open: only an open onto a non-symlink regular
        # file at the lock path is accepted; anything else is retried like
        # any other transient displacement.
        if ! lock_fd_valid; then
          sleep 0.2
          continue
        fi
        if ! flock -w "$((deadline - SECONDS))" 9; then
          echo "ERROR: Timed out waiting for Zing install lock on ${DEST}" >&2
          exit 1
        fi
        # The kernel lock guards an inode, not the name: if the file was
        # replaced while we waited, our lock is on a retired inode and must
        # not authorize reclaiming the current one — release and re-poll, the
        # next round locks the current inode and waits on its holder.
        if ! lock_fd_valid; then
          flock -u 9
          sleep 0.2
          continue
        fi
        # A no-flock acquirer may have created the file while we waited on the
        # kernel lock; yield back if one is live.
        if holder_alive; then
          flock -u 9
          sleep 0.2
          continue
        fi
        # Take the name: judge the record we are about to remove with one
        # read, then rename aside and restore any content that grew a new
        # numeric owner between that read and the mv.
        owner_pid="$(pid_of)"
        if record_live "${owner_pid}"; then
          flock -u 9
          sleep 0.2
          continue
        fi
        trash="${lock_file}.stale.$$"
        if ! mv "${lock_file}" "${trash}" 2>/dev/null; then
          flock -u 9
          sleep 0.2
          continue
        fi
        tpid="$(tail -n 1 "${trash}" 2>/dev/null || true)"
        if [ "${tpid}" != "${owner_pid}" ] && [[ "${tpid}" =~ ^[0-9]+$ ]]; then
          if ln -- "${trash}" "${lock_file}" 2>/dev/null; then
            rm -f "${trash}"
          fi
          flock -u 9
          sleep 0.2
          continue
        fi
        rm -f "${trash}"
        if ! publish_claim; then
          # A no-flock acquirer created the name between our mv and our
          # publish; its pid is live for the next round's gate.
          flock -u 9
          sleep 0.2
          continue
        fi
        # Re-lock the CLAIMED inode: the retired one must not stand guard for
        # an install performed under the new file's name. The grouped open
        # scopes its stderr suppression and survives failure gracefully.
        if ! { exec 9<>"${lock_file}"; } 2>/dev/null; then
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
        lock_owned=1
        break
      done
    else
      while :; do
        # Type check BEFORE any record read (try_claim_lock tails the file).
        state=0
lock_path_state || state=$?
        case ${state} in
          0|1) : ;;  # regular/missing: the record-read paths handle them
          2) : ;;  # symlink: never read through it; the deadline gate below
          *) echo "ERROR: Lock path is not a regular file: ${lock_file}" >&2; exit 1 ;;
        esac
        # Symlink retries skip the claim (state 2) but always reach the
        # deadline check, so a persistent symlink ends in the budget timeout.
        if [ "${state}" != "2" ] && try_claim_lock; then
          # shellcheck disable=SC2034  # acquisition marker for this subshell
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
  # Ownership re-verification: a waiter's recovery can displace a fresh
  # claim (its record is discarded when a third installer takes the vacant
  # name first), and the displaced claimant must not proceed to replace
  # the destination — re-acquire like any other waiter until the record
  # is ours again.
  acquire_lock
  until [ "$(pid_of)" = "${lock_owner_pid}" ]; do
    lock_owned=""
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
      # A setgid cache shares the JDK with its group: a restrictive caller
      # umask would publish an owner-only tree (dirs 0700, marker 0600) that
      # group members cannot enter or read, defeating the chgrp above. Grant
      # group read+traverse for the publication step only; other umask
      # restrictions are kept, and inherited ACLs are unaffected (umask only
      # masks modes the creators request).
      pub_umask=""
      if [[ -g "${PARENT_DIR}" ]]; then
        pub_umask=$(umask)
        umask "$(printf '%04o' "$(( pub_umask & ~0050 ))")"
      fi
      mkdir -- "${publishable}"
      tar xzf "${archive}" -C "${publishable}" --strip-components=1
      if [[ ! -x "${publishable}/bin/java" ]]; then
        [ -z "${pub_umask}" ] || umask "${pub_umask}"
        echo "ERROR: Zing archive does not contain an executable JDK (missing bin/java): ${DOWNLOAD_URL}" >&2
        exit 1
      fi
      printf '%s\n' "${ZING_SHA256}" > "${publishable}/.zing-sha256"
      [ -z "${pub_umask}" ] || umask "${pub_umask}"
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
