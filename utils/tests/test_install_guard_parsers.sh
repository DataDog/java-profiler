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


def tarball(member, data=content):
    payload = io.BytesIO()
    with tarfile.open(fileobj=payload, mode="w:gz") as archive:
        entry = tarfile.TarInfo(member)
        entry.size = len(data)
        archive.addfile(entry, io.BytesIO(data))
    return payload.getvalue()


install_shell = installer["install_shell"]
with tempfile.TemporaryDirectory() as path:
    root = Path(path)
    good = tarball("package/lib/index.js")
    for attempt in range(2):
        with tempfile.TemporaryDirectory(dir=root) as stage:
            install_shell(good, root, Path(stage))
    installed, = root.glob("sh-syntax-*/lib/index.js")
    assert installed.read_bytes() == content
    installed.write_bytes(b"not the package")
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
