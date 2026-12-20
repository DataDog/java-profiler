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


def download(url, algorithm, digest):
    """Check bytes before installing or unpacking anything from the response."""
    with urlopen(url, timeout=30) as response:
        data = response.read(ASSET_LIMIT + 1)
    if len(data) > ASSET_LIMIT or hashlib.new(algorithm, data).digest() != digest:
        raise ValueError(f"size or digest mismatch for {url}")
    return data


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
        installed = {p.relative_to(destination) for p in destination.rglob("*") if p.is_file()}
        if (expected != installed or any((destination / p).is_symlink() or
                (destination / p).read_bytes() != (stage / p).read_bytes() for p in expected)):
            raise ValueError(f"installed package differs; move {destination} aside and retry")
    else:
        stage.rename(destination)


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
                wheel = temporary / url.rsplit("/", 1)[1]
                wheel.write_bytes(download(url, "sha256", bytes.fromhex(digest)))
                os.replace(wheel, root / wheel.name)
            if not args.markdown_only:
                data = download(SHELL_URL, "sha512", base64.b64decode(SHELL_SHA512))
                install_shell(data, root, temporary)
    except (OSError, ValueError, tarfile.TarError) as exc:
        print(f"guard parser setup: {exc}", file=sys.stderr)
        return 2
    print(f"Guard parsers installed in {root}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
