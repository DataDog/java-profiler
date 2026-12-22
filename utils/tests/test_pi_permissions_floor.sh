#!/usr/bin/env bash

# Copyright 2026, Datadog, Inc.

# Tests for .pi/extensions/permissions-floor.ts, the Pi adapter of the permissions
# floor in .claude/settings.json. Cases run in a throwaway repo with a bare origin;
# global git config is ignored. Needs Node.js 22.6+ (--experimental-strip-types).
# Run with: bash utils/tests/test_pi_permissions_floor.sh

set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$SCRIPT_DIR/../.." && pwd)
TESTS=0
FAILED=0
export GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1

if ! node --experimental-strip-types --no-warnings -e '' >/dev/null 2>&1; then
  echo "SKIP: pi permissions-floor tests (node with --experimental-strip-types not found)"
  exit 0
fi

TEMP_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_DIR"' EXIT

pass() { TESTS=$((TESTS + 1)); }
fail() { TESTS=$((TESTS + 1)); FAILED=$((FAILED + 1)); echo "FAIL: $*" >&2; }

# expect <name> <expected-exit> <output-substring-or-empty> <command...>
expect() {
  local name=$1 want=$2 needle=$3; shift 3
  local rc=0
  "$@" >"$TEMP_DIR/out" 2>"$TEMP_DIR/err" || rc=$?
  if [ "$rc" -ne "$want" ]; then
    fail "$name: exit $rc, want $want ($(cat "$TEMP_DIR/err"))"
  elif [ -n "$needle" ] && ! cat "$TEMP_DIR/out" "$TEMP_DIR/err" | grep -qF -- "$needle"; then
    fail "$name: output lacks '$needle': $(cat "$TEMP_DIR/out" "$TEMP_DIR/err")"
  else
    pass
  fi
}

cat > "$TEMP_DIR/pi-driver.mjs" <<'JS'
import { execFileSync } from "node:child_process";

const [ext, cwd, toolName, command, mode] = process.argv.slice(2);
const mod = await import(ext);
const handlers = new Map();
mod.default({ on: (name, fn) => handlers.set(name, fn) });
const ctx = { cwd };
if (mode === "startup") {
  ctx.hasUI = true;
  ctx.ui = { notify: (message) => console.log(message) };
  await handlers.get("session_start")({}, ctx);
}
const invoke = () => handlers.get("tool_call")({ toolName, input: { command } }, ctx);
let result = await invoke();
if (mode === "startup" && !result?.block) result = await invoke();
if (mode === "fetch-between-calls") {
  if (result?.block) throw new Error("floor blocked before origin/main was fetched");
  execFileSync("git", ["fetch", "-q", "origin"], { cwd, stdio: "inherit" });
  // the floor follows review-marker.py's policy-source convention: the dedicated
  // refs/ddprof-policy/main first, so a policy update is published through that ref
  execFileSync("git", ["update-ref", "refs/ddprof-policy/main", "refs/remotes/origin/main"],
    { cwd, stdio: "inherit" });
  result = await invoke();
}
if (result?.block) { console.error(result.reason); process.exit(2); }
JS
EXT="$ROOT/.pi/extensions/permissions-floor.ts"
pi_hook() { node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" "$EXT" "${3:-$TEMP_DIR/repo}" "$1" "$2"; }

git init -q --bare "$TEMP_DIR/origin.git"
mkdir -p "$TEMP_DIR/repo/.claude" "$TEMP_DIR/nofloor" && cd "$TEMP_DIR/repo"
git init -q -b main
git config user.email t@example.com && git config user.name t
cp "$ROOT/.claude/settings.json" .claude/settings.json
git add .claude/settings.json && git commit -q -m floor
git remote add origin "$TEMP_DIR/origin.git" && git push -q origin main && git fetch -q origin
git update-ref refs/ddprof-policy/main refs/remotes/origin/main

BLOCK_MSG="denies Bash("
for c in 'rm -rf build' 'rm' 'sudo ls' 'cd x && rm -f y' 'true; rm y' 'ls | sudo tee f' \
         'FOO=1 rm y' '(rm y)' 'echo $(rm y)' 'echo `rm y`' 'echo $(rm)' 'echo `rm`' $'ls\nrm y' 'false || rm y' \
         'env rm y' 'exec rm y' 'nohup rm y' 'command rm y' 'xargs rm < list' \
         'env -i rm y' 'time -p rm y' 'xargs -0 rm < list' 'nice rm y' 'setsid rm y' \
         'env FOO=1 exec rm y' $'rm \
-rf y' 'env sudo ls' \
         'echo "$( (true); rm y)"' 'if true; then rm y; fi' 'for f in y; do rm "$f"; done' \
         'FOO="two words" rm y' $'# don\'t\nrm y' \
         'echo "$( (echo "$(true)"); rm y)"' 'printf %s foo\ #bar; rm y' \
         $'cat <<\\EOF\nrm y\nEOF\nrm -rf build' \
         $'(( x = 1 << 4 ))\nrm -rf build' \
         $'(cat <<\'EOF\'\ndon\'t\nEOF\n)\nrm y' \
         'rm>/dev/null y' 'rm</dev/null y' 'sudo>/dev/null ls' 'true; rm>out y' 'FOO=1 rm>out y'; do
  expect "floor denies: $c" 2 "$BLOCK_MSG" pi_hook bash "$c"
done
for c in 'ls -la' 'rmdir x' 'grep rm file' 'git rm --cached f' 'echo sudo' 'sudoedit f' '' \
         'times' 'environ x' 'time ls' "grep 'rm;rm y' file" 'echo "a && rm b"' \
         $'cat <<\'EOF\'\nrm -rf build\nEOF' $'cat <<EOF\nrm y\nEOF' 'cat <<< "rm y"' \
         'echo foo#bar' 'git log # rm y' 'rmdir>out x' 'rm2>out y' 'export FOO=1 rm y' \
         'command -v sudo' 'command -V rm' 'command -vp sudo' 'command ls' \
         'su -c "ls -la"' 'flock -c ls' 'env -S "'"'"'A=rm y'"'"' ls"' \
         'busybox --list' 'env FOO=$(whoami) ls' \
         'env -S "a b rm"' 'env -S "a\\_b rm"' 'timeout -- -k 5 rm y' \
         'timeout -- 5 grep rm file'; do
  expect "floor allows: $c" 0 "" pi_hook bash "$c"
done
expect "floor ignores other tools" 0 "" pi_hook read "rm -rf build"

# --- interpreters and shell command strings cannot hide a denied command ---
for c in "bash -c 'rm y'" "sh -c 'rm y'" "zsh -c 'rm y'" "eval 'rm y'" "eval rm y" \
         "su -c 'true;rm y'" "flock -c 'true && rm y'" "bash -c 'echo hi; rm y'"; do
  expect "floor denies inside interpreters and shell strings: $c" 2 "$BLOCK_MSG" pi_hook bash "$c"
done
for c in "bash -c 'ls -la'" "sh -c 'ls'" "eval 'ls -la'" "su -c 'ls -la'"; do
  expect "floor allows harmless interpreters and shell strings: $c" 0 "" pi_hook bash "$c"
done
for c in "dash -c 'rm y'" "ksh -c 'rm y'" "mksh -c 'rm y'" "ash -c 'rm y'" "yash -c 'rm y'" \
         "bash -lc 'rm y'" "bash -lc 'rm y' y" \
         "su -c '\\rm y'" "su -c \"r''m y\"" "bash -c 'true || rm y'" \
         "eval \"\$X\" rm y" "eval \"\$(true)\" rm y" \
         "bash -c 'r\\
m y'"; do
  expect "floor denies escaped/quoted/computed shell strings: $c" 2 "$BLOCK_MSG" pi_hook bash "$c"
done
# the shell-string scan is one-sided on purpose: an argument that merely names a
# denied command is over-blocked, because a missed name is a bypass
for c in "bash -c 'grep rm file'" "bash -c 'echo rm && echo done'" "fish -C 'rm y'" \
         "bash -c 'if rm y; then :; fi'" "bash -c '\\rm y'" "su -c \"r''m y\"" \
         "bash -c \$'r\\x6d y'" "sudo --unknown sh -c 'rm y'" \
         "su --command 'rm y'" "su --session-command='rm y'" \
         "bash --debug -c 'rm y'" "bash --debug eval 'rm y'" \
         "bash -c \$'rm\\0ls'" "su -c \$'rm\\0x'" \
         "bash -O globstar -c 'rm y'" \
         "builtin command rm y" "builtin eval 'rm y'" \
         "bash +m -c 'rm y'" "bash +O globstar -c 'rm y'" \
         "bash -c 'sh -c \"rm y\"'" \
         "fish -p log -c 'rm y'" "fish -d iotrace -c 'rm y'" \
         "fish --debug iotrace -c 'rm y'" "fish --profile log -c 'rm y'" \
         "nsenter -w rm y" "nsenter -U rm y" "nsenter -u rm y" \
         "watch 'rm y'" "watch -n 2 'rm y'" "watch -d 'rm y'" \
         "bash -c 'r\\m y'" "bash -c \$'\\162m y'" \
         "bash -c \$'rm\\0\\q'" \
         "watch --no-wrap 'rm y'" "watch -x rm y" \
         "bash -c \$'# don\\'t\nrm y'" \
         "bash -c 'echo \$#; rm y'" \
         "bash -c \$'true;# don\\'t\nrm y'" \
         "watch -nx 'foo;rm y'"; do
  expect "floor denies every word of a shell string: $c" 2 "$BLOCK_MSG" pi_hook bash "$c"
done
for c in "bash -lc 'ls -la'" "bash -c '\\ls'" "fish -c 'ls -la'" "fish -C 'ls -la'" \
         "builtin pwd" "bash +m ls -la" "nsenter -w /tmp ls" \
         "watch -x grep rm file" "watch --exec grep rm file" "watch -xt grep rm file" \
         "bash -c 'echo hi # comment'" "bash -c 'echo a#b'"; do
  expect "floor allows harmless shell strings: $c" 0 "" pi_hook bash "$c"
done
# An escaped separator joins the one word Bash would run: 'rm\ -rf /' names the
# command "rm -rf", which Bash does not find, so blocking it would only over-block.
for c in "bash -c 'rm\\ -rf /'" "bash -c \$'\\400; rm y'" \
         "bash -O" "bash -O -c 'rm y'" \
         "fish -p log -c 'ls -la'" "watch 'ls -la'" "watch -t df"; do
  expect "floor allows the word Bash would run: $c" 0 "" pi_hook bash "$c"
done
# --- positional launchers must check the program they run ---
for c in "taskset 0x1 rm y" "taskset -c 0-3 rm y" "taskset --cpu-list 0-3 rm y" \
         "chroot /tmp/sandbox rm y" "flock 9 rm y" "flock /tmp/l rm y" \
         "su root rm y" "nsenter -F -t 1 rm y" "nsenter --mount --uts rm y" \
         "busybox rm y" "su -- unknown rm y" \
         "busybox sh -c 'rm y'" "nsenter -t 1 sh -c 'rm y'"; do
  expect "floor denies the program after a positional: $c" 2 "$BLOCK_MSG" pi_hook bash "$c"
done
for c in "taskset 0x1 ls -la" "chroot /tmp/sandbox ls" "flock 9 ls -la" \
         "su root ls -la" "nsenter -t 1 ls" "busybox echo hi" "taskset -p 0x1 1234"; do
  expect "floor allows harmless positional launches: $c" 0 "" pi_hook bash "$c"
done

# Launcher options that take a value skip it, so the denied command after it is still
# found; an option a launcher's table lacks makes every later literal word a candidate.
for c in 'nice -n 5 rm y' 'nice -n5 rm y' 'nice --adjustment 5 rm y' 'nice --adjustment=5 rm y' \
         'env -u V rm y' 'env -uV rm y' 'env --unset V rm y' 'env -C /tmp rm y' \
         'env -i -u V FOO=1 rm y' 'env -- rm y' 'stdbuf -o L rm y' 'stdbuf -oL -e 0 rm y' \
         'xargs -n 1 rm < list' 'xargs -I {} rm {} < list' 'strace -o log rm y' \
         'exec -a name rm y' 'watch -n 1 rm y' 'timeout 5 rm y' 'timeout -s KILL 5 rm y' \
         'timeout --signal=KILL -k 1 5 sudo ls' 'env -S "rm y"' 'env -S "-i rm" y' \
         'env --split-string="FOO=1 rm y"' 'nice --bogus 5 rm y' 'env -Z V rm y' \
         'stdbuf -Q 0 rm y' \
         'timeout 5 -- rm y' 'timeout -- 5 rm y' 'env -- sudo rm y' \
         'command -p rm y' 'command rm y' 'command -- sudo' \
         'env "FOO"=1 rm y' 'env 1=2 rm y' 'env -- FOO=1 rm y' \
         'sudo -u root rm y' 'sudo -n rm y' 'sudo -- rm y' 'doas rm y' 'doas -u root rm y' \
         'su -c "rm y"' 'su user -c "rm y"' 'flock -c "rm y"' 'flock /var/lock rm y' \
         'busybox rm y' 'chroot /srv rm y' 'ionice rm y' 'ionice -c 3 rm y' \
         'taskset -c 0-3 rm y' 'setpriv --reuid 1000 rm y' 'unshare --map-root-user rm y' \
         'nsenter -t 1 rm y' 'sudo FOO=1 rm y' 'env -S "rm a"' \
         'nice -n 5 sudo -V'; do
  expect "floor denies after launcher options: $c" 2 "$BLOCK_MSG" pi_hook bash "$c"
done
for c in 'nice -n 5 ls' 'env -u V grep rm file' 'env -i grep rm file' 'timeout 5 grep rm file' \
         'stdbuf -oL grep rm file' 'xargs -n 1 echo rm < list' 'env -S "grep rm" file'; do
  expect "floor allows after launcher options: $c" 0 "" pi_hook bash "$c"
done

# ANSI-C quoting is static: $'rm' and $'\x72m' decode to the same command word
# without running anything, so every spelling gets the same verdict.
for c in "\$'rm' y" "\$'\\x72m' y" "\$'\\u0072m' y"; do
  expect "floor finds a static ANSI-C command word: $c" 2 "$BLOCK_MSG" pi_hook bash "$c"
done
# An undocumented ANSI-C escape stays outside the floor (literal() fails closed and
# the command name is computed, which the floor never interprets).
expect "floor leaves undocumented ANSI-C escapes alone" 0 "" \
  pi_hook bash "\$'rm \\qy' y"

# Check policy decisions rather than the removed scanner's intermediate segments.
for c in '{ rm y; }' '! rm y' '>out rm y' '"rm" y' '\rm y' '/bin/rm y' \
         $'cat <<\'end(value)\'\nbody\nend(value)\nrm y' \
         $'cat <<"E\\"OF"\nbody\nE"OF\nrm y' \
         $'cat <<\'\'\nbody\n\nrm y' "cat <<\$'end'"$'\nbody\nend\nrm y' $'é; rm y'; do
  expect "floor finds a static command word: $c" 2 "$BLOCK_MSG" pi_hook bash "$c"
done
for c in $'cat <<\'end(value)\'\nrm y\nend(value)\nprintf done' \
         $'cat <<\'\'\nrm y\n\nprintf done' $'printf \'a\\\nb\'' $'echo "x\\\ny"'; do
  expect "floor ignores shell data: $c" 0 "" pi_hook bash "$c"
done
for c in ') cat <<E' ')) cat <<E'; do
  expect "floor rejects incomplete syntax: $c" 2 'Could not parse' pi_hook bash "$c"
done
mkdir "$TEMP_DIR/unconfigured-home"
expect "floor reports missing parser without blocking or installing" 0 'Bash check inactive' \
  env HOME="$TEMP_DIR/unconfigured-home" node --experimental-strip-types --no-warnings \
  "$TEMP_DIR/pi-driver.mjs" "$EXT" "$TEMP_DIR/repo" bash 'echo hello'
expect "one startup hint covers both missing parsers" 0 'not installed: Markdown, Bash' \
  env HOME="$TEMP_DIR/unconfigured-home" node --experimental-strip-types --no-warnings \
  "$TEMP_DIR/pi-driver.mjs" "$EXT" "$TEMP_DIR/repo" bash 'echo hello' startup
if [ "$(grep -c 'install-guard-parsers.py' "$TEMP_DIR/out")" -eq 1 ] &&
   [ ! -s "$TEMP_DIR/err" ] && [ ! -e "$TEMP_DIR/unconfigured-home/.local" ]; then
  pass
else
  fail "startup hint repeated, caused stderr output, or installed something"
fi
expect "configured startup is quiet" 0 '' \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" "$EXT" "$TEMP_DIR/repo" bash 'echo hello' startup
if [ ! -s "$TEMP_DIR/out" ] && [ ! -s "$TEMP_DIR/err" ]; then pass; else fail "unexpected configured startup hint"; fi
partial="$TEMP_DIR/unconfigured-home/.local/share/ddprof/guard-parsers"
mkdir -p "$partial"
cp -R "$HOME/.local/share/ddprof/guard-parsers/sh-syntax-0.8.7" "$partial/"
rm "$partial/sh-syntax-0.8.7/main.wasm"
expect "a missing WASM asset is not a Bash syntax error" 0 'Bash check inactive' \
  env HOME="$TEMP_DIR/unconfigured-home" node --experimental-strip-types --no-warnings \
  "$TEMP_DIR/pi-driver.mjs" "$EXT" "$TEMP_DIR/repo" bash 'echo hello'
expect "floor names the blocked segment" 2 'Blocked `rm -f y`' pi_hook bash 'cd x && rm -f y'

# The checkout's settings never widen or narrow the floor: the canonical policy's
# deny rules apply.
python3 - <<'PY'
import json
p = ".claude/settings.json"
with open(p) as fh:
    d = json.load(fh)
d["permissions"]["deny"] = ["Bash(ls:*)"]
with open(p, "w") as fh:
    json.dump(d, fh)
PY
expect "floor ignores a checkout that drops rm" 2 "$BLOCK_MSG" pi_hook bash 'rm y'
expect "floor ignores a checkout that adds ls" 0 "" pi_hook bash 'ls'
expect "floor allows everything outside a checkout with origin/main" 0 "" pi_hook bash 'rm y' "$TEMP_DIR/nofloor"

# A failed floor read is never cached: once origin/main becomes readable, the floor
# applies in the same cwd whose earlier read failed. A transient git error must
# disable the floor for one call, not for the session.
mkdir -p "$TEMP_DIR/nofetch/.claude" && cd "$TEMP_DIR/nofetch"
git init -q -b main
git config user.email t@example.com && git config user.name t
cp "$ROOT/.claude/settings.json" .claude/settings.json
git add .claude/settings.json && git commit -q -m floor
git remote add origin "$TEMP_DIR/origin.git"
expect "floor retries a failed lookup in the same instance" 2 "$BLOCK_MSG" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$EXT" "$TEMP_DIR/nofetch" bash 'rm y' fetch-between-calls

# A fork is never a policy source: with a fork as origin and no dedicated policy ref,
# the floor is inactive and says so, instead of trusting the fork's origin/main.
mkdir -p "$TEMP_DIR/fork/.claude" && cd "$TEMP_DIR/fork"
git init -q -b main
git config user.email t@example.com && git config user.name t
cp "$ROOT/.claude/settings.json" .claude/settings.json
git add .claude/settings.json && git commit -q -m floor
git remote add origin "$TEMP_DIR/fork-origin.git"
git init -q --bare "$TEMP_DIR/fork-origin.git"
git push -q origin main && git fetch -q origin
expect "a fork's origin/main is not a policy source" 0 "no canonical policy source" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$EXT" "$TEMP_DIR/fork" bash 'rm y'
# Publishing the dedicated policy ref arms the floor in the same checkout, matching
# review-marker.py's supported policy path.
git update-ref refs/ddprof-policy/main refs/remotes/origin/main
expect "the dedicated policy ref arms a fork checkout" 2 "$BLOCK_MSG" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$EXT" "$TEMP_DIR/fork" bash 'rm y'
# Added and removed deny rules both take effect once the policy ref moves: the read
# is not cached across calls.
python3 - <<'PY'
import json
p = ".claude/settings.json"
with open(p) as fh:
    d = json.load(fh)
d["permissions"]["deny"] = ["Bash(rm:*)", "Bash(ls:*)"]
with open(p, "w") as fh:
    json.dump(d, fh)
PY
git add .claude/settings.json && git commit -q -m widen
git push -q origin main && git fetch -q origin
git update-ref refs/ddprof-policy/main refs/remotes/origin/main
expect "a deny rule added on the policy ref applies" 2 "$BLOCK_MSG" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$EXT" "$TEMP_DIR/fork" bash 'ls'
python3 - <<'PY'
import json
p = ".claude/settings.json"
with open(p) as fh:
    d = json.load(fh)
d["permissions"]["deny"] = ["Bash(rm:*)"]
with open(p, "w") as fh:
    json.dump(d, fh)
PY
git add .claude/settings.json && git commit -q -m narrow
git push -q origin main && git fetch -q origin
git update-ref refs/ddprof-policy/main refs/remotes/origin/main
expect "a deny rule removed from the policy ref applies" 0 "" \
  node --experimental-strip-types --no-warnings "$TEMP_DIR/pi-driver.mjs" \
  "$EXT" "$TEMP_DIR/fork" bash 'ls'

echo "$TESTS tests, $FAILED failed"
[ "$FAILED" -eq 0 ]
