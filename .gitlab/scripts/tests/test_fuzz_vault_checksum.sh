#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.

set -euo pipefail

python3 <<'PYTHON'
import hashlib
import os
from pathlib import Path
import re
import subprocess
import tempfile

config = Path(".gitlab/fuzzing/.gitlab-ci.yml").read_text().splitlines()
blocks = []
index = 0
while index < len(config):
    if config[index].strip() == "- >-":
        index += 1
        block = []
        while index < len(config) and config[index].startswith("      "):
            block.append(config[index].strip())
            index += 1
        command = " ".join(block)
        if "releases.hashicorp.com/vault/" in command:
            blocks.append(command)
        continue
    index += 1

assert len(blocks) == 1, f"expected one Vault install block, found {len(blocks)}"
command_template = blocks[0]
assert "sha256sum -c -" in command_template, "Vault archive checksum guard is missing"
checksum_match = re.search(r'echo "([a-f0-9]{64})  /tmp/vault.zip"', command_template)
assert checksum_match, "Vault archive checksum is not pinned"

with tempfile.TemporaryDirectory() as temporary:
    temp = Path(temporary)
    fake_bin = temp / "bin"
    install_dir = temp / "install"
    fake_bin.mkdir()
    install_dir.mkdir()
    archive = temp / "vault.zip"
    marker = temp / "unzip-ran"

    curl = fake_bin / "curl"
    curl.write_text("""#!/usr/bin/env bash
set -eu
output=""
while (($#)); do
    if [[ "$1" == "-o" ]]; then
        output="$2"
        shift 2
    else
        shift
    fi
done
if [[ "$DOWNLOAD_MODE" == "curl-failure" ]]; then
    exit 22
fi
if [[ "$DOWNLOAD_MODE" == "checksum-failure" ]]; then
    printf 'modified archive' > "$output"
else
    printf 'valid test archive' > "$output"
fi
""")
    curl.chmod(0o755)

    unzip = fake_bin / "unzip"
    unzip.write_text("""#!/usr/bin/env bash
touch "$UNZIP_MARKER"
""")
    unzip.chmod(0o755)

    for mode in ("valid", "checksum-failure", "curl-failure"):
        marker.unlink(missing_ok=True)
        archive.unlink(missing_ok=True)
        command = command_template.replace("/tmp/vault.zip", str(archive))
        command = command.replace("/usr/local/bin", str(install_dir))
        if mode == "valid":
            digest = hashlib.sha256(b"valid test archive").hexdigest()
            command = command.replace(checksum_match.group(1), digest, 1)

        result = subprocess.run(
            ["bash", "--noprofile", "--norc", "-e", "-o", "pipefail", "-c", command],
            env={
                **os.environ,
                "PATH": f"{fake_bin}:/usr/bin:/bin",
                "DOWNLOAD_MODE": mode,
                "UNZIP_MARKER": str(marker),
            },
            capture_output=True,
            text=True,
        )
        if mode == "valid":
            assert result.returncode == 0, result.stderr
            assert marker.exists(), "valid archive did not reach unzip"
        else:
            assert result.returncode != 0, f"{mode} unexpectedly succeeded"
            assert not marker.exists(), f"{mode} reached unzip"
        print(f"PASS: {mode}")
PYTHON
