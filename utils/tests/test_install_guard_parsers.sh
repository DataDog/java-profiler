#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.
set -euo pipefail

ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
python3 -I - "$ROOT/utils/install-guard-parsers.py" <<'PY'
import hashlib
import io
from pathlib import Path
import runpy
import sys
import tarfile
import tempfile
from unittest.mock import patch

installer = runpy.run_path(sys.argv[1])
download = installer["download"]
content = b"fixture"
digest = hashlib.sha256(content).digest()
with patch.dict(download.__globals__, urlopen=lambda *a, **kw: io.BytesIO(content)):
    assert download("https://example.invalid/fixture", "sha256", digest) == content
    try:
        download("https://example.invalid/fixture", "sha256", bytes(len(digest)))
    except ValueError as exc:
        assert "digest mismatch" in str(exc)
    else:
        raise AssertionError("the installer accepted an unverified payload")

# The size cap is inclusive: a payload of exactly ASSET_LIMIT bytes with its correct
# digest installs, one byte more is rejected even though its digest matches.
limit = installer["ASSET_LIMIT"]
for size, accepted in ((limit, True), (limit + 1, False)):
    blob = bytes(size)
    with patch.dict(download.__globals__, urlopen=lambda *a, **kw: io.BytesIO(blob)):
        try:
            result = download("https://example.invalid/cap", "sha256", hashlib.sha256(blob).digest())
        except ValueError as exc:
            assert not accepted, f"a {size}-byte payload at the cap was rejected: {exc}"
        else:
            assert accepted, f"a {size}-byte payload above the cap was accepted"
            assert result == blob

# The wall-clock budget closes the response even when each socket read keeps making
# slow progress: a fake response that blocks in read() is closed by the watchdog and
# the download fails with a budget diagnostic instead of hanging.
import threading


class SlowResponse:
    def __init__(self):
        self.closed = threading.Event()

    def read(self, n):
        # each read returns a byte after a nap; only close() breaks the loop
        while not self.closed.wait(timeout=0.05):
            pass
        raise OSError("response closed by watchdog")

    def close(self):
        self.closed.set()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()
        return False


slow = SlowResponse()
with patch.dict(download.__globals__, urlopen=lambda *a, **kw: slow):
    try:
        download("https://example.invalid/slow", "sha256", digest, budget=0.2)
    except ValueError as exc:
        assert "budget" in str(exc), f"unexpected budget failure: {exc}"
        assert slow.closed.is_set(), "the watchdog did not close the response"
    else:
        raise AssertionError("the installer hung on a slow-drip response")

# A real buffered reader holds its lock during read(), so a watchdog calling
# response.close() would wait out the very read it must interrupt; the watchdog
# closes the raw socket instead and the blocked read raises without that lock.
import time
import types


class FakeSocket:
    def __init__(self):
        self.closed = threading.Event()
        self.was_closed = False
        self.was_shutdown = False

    def shutdown(self, how):
        # the shutdown is what wakes a blocked read on every platform
        self.was_shutdown = True

    def close(self):
        self.was_closed = True
        self.closed.set()

    def settimeout(self, timeout):
        pass


class LockHoldingResponse:
    def __init__(self):
        self.lock = threading.Lock()
        self.sock = FakeSocket()
        self.fp = types.SimpleNamespace(raw=types.SimpleNamespace(_sock=self.sock))

    def read(self, n):
        with self.lock:  # response.close() would block on this lock
            while not self.sock.closed.wait(timeout=0.05):
                pass
        raise OSError("interrupted by socket close")

    def close(self):
        pass  # a real close would block on self.lock

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()
        return False


locked = LockHoldingResponse()
with patch.dict(download.__globals__, urlopen=lambda *a, **kw: locked):
    try:
        download("https://example.invalid/locked", "sha256", digest, budget=0.2)
    except ValueError as exc:
        assert "budget" in str(exc), f"unexpected budget failure: {exc}"
        assert locked.sock.was_shutdown, "the watchdog did not shutdown the socket"
        assert locked.sock.was_closed, "the watchdog did not close the raw socket"
    else:
        raise AssertionError("the watchdog could not interrupt a read holding the lock")

# The deadline is also enforced between reads: a response that returns a chunk
# every few seconds runs past the budget even though no single read blocks.
class DripResponse:
    def read(self, n):
        time.sleep(0.05)
        return b"x"

    def close(self):
        pass

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()
        return False


drip = DripResponse()
with patch.dict(download.__globals__, urlopen=lambda *a, **kw: drip):
    try:
        download("https://example.invalid/drip", "sha256", digest, budget=0.2)
    except ValueError as exc:
        assert "budget" in str(exc), f"unexpected budget failure: {exc}"
    else:
        raise AssertionError("dripping reads ran past the download budget")

# Response setup alone can outlast the budget: the watchdog is armed before
# urlopen, so a setup that returns after the deadline fails the download even
# though nothing was read yet.
class SetupResponse:
    def __init__(self):
        self.closed = threading.Event()

    def read(self, n):
        while not self.closed.wait(timeout=0.05):
            pass
        raise OSError("response closed by watchdog")

    def close(self):
        self.closed.set()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()
        return False


setup = SetupResponse()


def slow_setup_urlopen(*args, **kwargs):
    time.sleep(0.5)  # connection plus headers outlast the 0.2s budget
    return setup


with patch.dict(download.__globals__, urlopen=slow_setup_urlopen):
    try:
        download("https://example.invalid/setup", "sha256", digest, budget=0.2)
    except ValueError as exc:
        assert "budget" in str(exc), f"unexpected setup failure: {exc}"
    else:
        raise AssertionError("a slow response setup ran past the download budget")

# A fast download inside the budget is unaffected by the watchdog.
with patch.dict(download.__globals__, urlopen=lambda *a, **kw: io.BytesIO(content)):
    assert download("https://example.invalid/fixture", "sha256", digest, budget=30) == content


def tarball(member, data=content):
    payload = io.BytesIO()
    with tarfile.open(fileobj=payload, mode="w:gz") as archive:
        entry = tarfile.TarInfo(member)
        entry.size = len(data)
        archive.addfile(entry, io.BytesIO(data))
    return payload.getvalue()


install_shell = installer["install_shell"]
installed_matches = installer["installed_matches"]
shell_destination = installer["shell_destination"]
with tempfile.TemporaryDirectory() as path:
    root = Path(path)
    good = tarball("package/lib/index.js")
    for attempt in range(2):
        with tempfile.TemporaryDirectory(dir=root) as stage:
            install_shell(good, root, Path(stage))
    installed, = root.glob("sh-syntax-*/lib/index.js")
    assert installed.read_bytes() == content
    # a manifest from the successful install lets a warm run verify without fetching
    installer["write_manifest"](shell_destination(root), shell_destination(root),
                                ("sha512", installer["SHELL_SHA512"]))
    assert installed_matches(shell_destination(root), ("sha512", installer["SHELL_SHA512"]))
    # a manifest claiming a different archive fails the warm check
    (shell_destination(root) / ".ddprof-verified").write_text(
        "archive sha512 wrong\n", encoding="utf-8")
    assert not installed_matches(shell_destination(root), ("sha512", installer["SHELL_SHA512"]))
    # a damaged cached file reports the mismatch instead of reading it whole
    installed.write_bytes(b"x" * (installer["ASSET_LIMIT"] + 10))
    assert not installed_matches(shell_destination(root), ("sha512", installer["SHELL_SHA512"]))
    with tempfile.TemporaryDirectory(dir=root) as stage:
        try:
            install_shell(good, root, Path(stage))
        except ValueError as exc:
            assert "installed package differs" in str(exc)
        else:
            raise AssertionError("the installer accepted a changed installation")
    # a missing manifest never verifies
    (shell_destination(root) / ".ddprof-verified").unlink()
    assert not installed_matches(shell_destination(root), ("sha512", installer["SHELL_SHA512"]))
    with tempfile.TemporaryDirectory(dir=root) as stage:
        try:
            install_shell(good, root, Path(stage))
        except ValueError as exc:
            assert "installed package differs" in str(exc)
        else:
            raise AssertionError("the installer accepted a changed installation")
    with tempfile.TemporaryDirectory(dir=root) as stage:
        try:
            install_shell(tarball("outside/lib/index.js"), root, Path(stage))
        except ValueError as exc:
            assert "unexpected package member" in str(exc)
        else:
            raise AssertionError("the installer accepted an unexpected archive layout")
# Archive members share the inclusive cap: exactly ASSET_LIMIT bytes unpack, one more
# byte is an unexpected member.
for size, accepted in ((limit, True), (limit + 1, False)):
    with tempfile.TemporaryDirectory() as path:
        root = Path(path)
        with tempfile.TemporaryDirectory(dir=root) as stage:
            try:
                install_shell(tarball("package/lib/index.js", bytes(size)), root, Path(stage))
            except ValueError as exc:
                assert not accepted, f"a {size}-byte member at the cap was rejected: {exc}"
                assert "unexpected package member" in str(exc)
            else:
                assert accepted, f"a {size}-byte member above the cap was accepted"
                installed, = root.glob("sh-syntax-*/lib/index.js")
                assert installed.stat().st_size == size
print("Guard parser installation fixtures passed")
PY
