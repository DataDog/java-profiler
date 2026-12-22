#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Install digest-pinned parser packages for the local guard hooks and CI."""

import argparse
import base64
import hashlib
import io
import os
from pathlib import Path, PurePosixPath
import sys
import tarfile
import tempfile
import threading
import time
import socket
from urllib.request import urlopen


WHEELS = (
    ("https://files.pythonhosted.org/packages/18/9e/fe8e0e95757f448e97099819bdfcd0efeea28b85abb4944c13fa9165fe16/markdown_it_py-4.4.0-py3-none-any.whl",
     "54aabf22be5c222fb6267aa11bed4c616658c7cee1ba0dc9bd87a1e3258395ad"),
    ("https://files.pythonhosted.org/packages/b3/38/89ba8ad64ae25be8de66a6d463314cf1eb366222074cfda9ee839c56a4b4/mdurl-0.1.2-py3-none-any.whl",
     "84008a41e51615a49fc9966191ff91509e3c40b939176e643fd50a5c2196b8f8"),
)
SHELL_URL = "https://registry.npmjs.org/sh-syntax/-/sh-syntax-0.8.7.tgz"
SHELL_SHA512 = "zaJUdXFCbDFgtREm3KiqvX3dBlngGY0tumPzHvC5RqX67UuaBLIIZqb16MCbYLGyk5rPYrM+5FlghF+w6WdVUw=="
ASSET_LIMIT = 8 << 20
# A socket timeout bounds one read, not the transfer: a response dripping bytes every
# few seconds would hold the installer open forever. The watchdog closes the response
# when the whole download exceeds this budget.
DOWNLOAD_BUDGET = 120
COMPARE_CHUNK = 1 << 20


def _interrupt_read(sock, expired, response):
    """Flag the budget expiry and interrupt a blocked body read.

    response.close() blocks on the buffered reader's lock while a read holds it, so
    for an HTTP body the watchdog closes the raw socket instead — the blocked read
    raises without that lock. A body without a raw socket (file://, wrappers) has no
    reader lock to hold, so closing the response interrupts it. Safe from the timer
    thread; the main thread's own close afterwards tolerates an already-closed body.
    """
    expired.set()
    if sock is not None:
        # shutdown wakes a blocked recv on every platform (a close alone does
        # not on macOS); the expiry already surfaced through `expired`, so a
        # close race with the main thread must not escape into the timer thread
        try:
            sock.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass  # already detached: the expiry surfaced through `expired`
        try:
            sock.close()
        except OSError:
            pass  # the main thread's close below tolerates an already-closed socket
    elif response is not None:
        try:
            response.close()
        except OSError:
            pass


def download(url, algorithm, digest, budget=DOWNLOAD_BUDGET):
    """Check bytes before installing or unpacking anything from the response."""
    # the whole-download budget starts before urlopen: connection setup, redirects
    # and response headers all spend it, not only the body read. The watchdog is
    # armed before urlopen and the expiry is re-checked once the response exists, so
    # setup spending past the budget fails the download. The watchdog cannot
    # interrupt a stalled DNS resolution (no socket to close yet) — the timeout=30
    # socket timeout bounds every phase after name resolution.
    deadline = time.monotonic() + budget
    expired = threading.Event()
    holder = {}

    def _watchdog():
        _interrupt_read(holder.get("sock"), expired, holder.get("response"))

    watchdog = threading.Timer(max(0.1, deadline - time.monotonic()), _watchdog)
    watchdog.daemon = True
    watchdog.start()
    response = None
    try:
        response = urlopen(url, timeout=30)
        fp = getattr(response, "fp", None)
        sock = getattr(getattr(fp, "raw", None), "_sock", None)
        holder["sock"] = sock
        holder["response"] = response
        if expired.is_set() or time.monotonic() >= deadline:
            raise ValueError(f"download exceeded its {budget}s budget for {url}")
        data = bytearray()
        while len(data) <= ASSET_LIMIT:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise ValueError(f"download exceeded its {budget}s budget for {url}")
            if sock is not None:
                try:
                    sock.settimeout(min(30.0, remaining))
                except OSError:
                    pass  # a non-socket body: the deadline checks still bound it
            try:
                chunk = response.read(COMPARE_CHUNK)
            except OSError as exc:
                # a mid-read failure the watchdog did not cause is a transfer
                # error, not a budget expiry
                if not expired.is_set():
                    raise ValueError(f"download failed for {url}: {exc}") from exc
                raise ValueError(f"download exceeded its {budget}s budget for {url}") from exc
            if not chunk:
                break
            data.extend(chunk)
    finally:
        watchdog.cancel()
        if response is not None:
            response.close()
    data = bytes(data)
    if len(data) > ASSET_LIMIT or hashlib.new(algorithm, data).digest() != digest:
        raise ValueError(f"size or digest mismatch for {url}")
    return data


def files_match(left, right):
    """Bounded-chunk comparison: a damaged or oversized cached file is reported as a
    mismatch instead of being read whole into memory."""
    with left.open("rb") as a, right.open("rb") as b:
        while True:
            ca = a.read(COMPARE_CHUNK)
            cb = b.read(COMPARE_CHUNK)
            if ca != cb:
                return False
            if not ca:
                return True


def wheel_matches(wheel, digest):
    if not wheel.is_file():
        return False
    with wheel.open("rb") as fh:
        data = fh.read(ASSET_LIMIT + 1)
    return len(data) <= ASSET_LIMIT and hashlib.sha256(data).digest() == digest


def installed_matches(installation, pinned_archive):
    """Verify an existing installation against a manifest of its file digests; the
    manifest is written by a previous successful install, so a warm runner skips the
    download entirely and a damaged cache reports the normal mismatch diagnostic.
    The manifest names the archive digest it mirrors; a manifest claiming any other
    archive fails the check, so the warm path stays tied to the pinned download."""
    manifest = installation / ".ddprof-verified"
    if not manifest.is_file():
        return False
    try:
        lines = [line for line in manifest.read_text(encoding="utf-8").splitlines() if line]
        # the manifest lives beside the parsers it verifies: a writer who can rewrite
        # either already controls what the hooks execute, so the pin documents which
        # archive the manifest claims to mirror rather than defending against that
        if lines[0] != f"archive {pinned_archive[0]} {pinned_archive[1]}":
            return False
        expected = {name: digest for name, digest in
                    (line.rsplit(" ", 1) for line in lines[1:])}
    except (OSError, ValueError, IndexError):
        return False
    installed = {p.relative_to(installation).as_posix() for p in installation.rglob("*")
                 if p.is_file() and p.name != ".ddprof-verified"}
    if installed != set(expected):
        return False
    for name, digest in expected.items():
        path = installation / name
        if path.is_symlink():
            return False
        # a bounded read: an oversized or damaged cached file is a mismatch, never a
        # full read into memory
        with path.open("rb") as fh:
            data = fh.read(ASSET_LIMIT + 1)
        if len(data) > ASSET_LIMIT or hashlib.sha256(data).hexdigest() != digest:
            return False
    return True


def write_manifest(installation, stage, pinned_archive):
    lines = [f"archive {pinned_archive[0]} {pinned_archive[1]}"]
    for path in sorted(stage.rglob("*")):
        # the manifest never lists itself: the verification compares the installed
        # set against the expected names
        if path.is_file() and path.name != ".ddprof-verified":
            rel = path.relative_to(stage).as_posix()
            lines.append(f"{rel} {hashlib.sha256(path.read_bytes()).hexdigest()}")
    (installation / ".ddprof-verified").write_text("\n".join(lines) + "\n", encoding="utf-8")


def shell_destination(root):
    name = "sh-syntax-" + SHELL_URL.rsplit("sh-syntax-", 1)[1].removesuffix(".tgz")
    return root / name


def install_shell(data, root, temporary):
    """Publish only a complete npm package; never run npm lifecycle scripts."""
    stage = temporary / "shell"
    stage.mkdir()
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:gz") as archive:
        for member in archive:
            parts = PurePosixPath(member.name).parts
            if (not member.isfile() or len(parts) < 2 or parts[0] != "package" or
                    ".." in parts or member.size > ASSET_LIMIT):
                raise ValueError(f"unexpected package member: {member.name}")
            target = stage.joinpath(*parts[1:])
            target.parent.mkdir(parents=True, exist_ok=True)
            with archive.extractfile(member) as source, target.open("xb") as output:
                output.write(source.read())
    name = "sh-syntax-" + SHELL_URL.rsplit("sh-syntax-", 1)[1].removesuffix(".tgz")
    destination = root / name
    if destination.exists():
        expected = {p.relative_to(stage) for p in stage.rglob("*") if p.is_file()}
        installed = {p.relative_to(destination) for p in destination.rglob("*")
                     if p.is_file() and p.name != ".ddprof-verified"}
        if (expected != installed or any((destination / p).is_symlink() or
                not files_match(destination / p, stage / p) for p in expected)):
            raise ValueError(f"installed package differs; move {destination} aside and retry")
    else:
        stage.rename(destination)
    # the manifest enumerates the installed directory: after the rename the stage
    # path no longer exists, and a fresh install must not leave an empty manifest
    write_manifest(destination, destination, ("sha512", SHELL_SHA512))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--markdown-only", action="store_true", help="omit the Pi shell parser")
    args = parser.parse_args()
    root = Path.home() / ".local/share/ddprof/guard-parsers"
    try:
        root.mkdir(parents=True, exist_ok=True, mode=0o700)
        with tempfile.TemporaryDirectory(prefix="install-", dir=root) as path:
            temporary = Path(path)
            for url, digest in WHEELS:
                wheel = root / url.rsplit("/", 1)[1]
                # a warm runner re-verifies the pinned digest of the installed wheel
                # instead of reaching for the registry again
                if not wheel_matches(wheel, bytes.fromhex(digest)):
                    staged = temporary / wheel.name
                    staged.write_bytes(download(url, "sha256", bytes.fromhex(digest)))
                    os.replace(staged, wheel)
            if not args.markdown_only:
                # a manifest from a previous install re-verifies without any registry
                # request; otherwise the archive is fetched and compared as before
                if not installed_matches(shell_destination(root), ("sha512", SHELL_SHA512)):
                    data = download(SHELL_URL, "sha512", base64.b64decode(SHELL_SHA512))
                    install_shell(data, root, temporary)
    except (OSError, ValueError, tarfile.TarError) as exc:
        print(f"guard parser setup: {exc}", file=sys.stderr)
        return 2
    print(f"Guard parsers installed in {root}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
