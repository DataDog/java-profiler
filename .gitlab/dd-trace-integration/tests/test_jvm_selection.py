#!/usr/bin/env python3
# Copyright 2026, Datadog, Inc.
"""Exercise the GitLab integration selector without installing packages or JDKs."""

import hashlib
import io
import os
from pathlib import Path
import re
import subprocess
import tarfile
import tempfile
import textwrap
import unittest


ROOT = Path(__file__).resolve().parents[3]
SCRIPTS = ROOT / ".gitlab/dd-trace-integration"
VERSIONS = {8: "8.0.512.0", 11: "11.0.33.0", 17: "17.0.21.0", 21: "21.0.13.0", 25: "25.0.5.0"}

# Published release assets, independent of the installer's tag/archive selection.
SEMERU_URLS = {
    (8, "x64"): "https://github.com/ibmruntimes/semeru8-binaries/releases/download/jdk-8.0.512.0/ibm-semeru-open-jdk_x64_linux_8.0.512.0.tar.gz",
    (8, "arm64"): "https://github.com/ibmruntimes/semeru8-binaries/releases/download/jdk-8.0.512.0/ibm-semeru-open-jdk_aarch64_linux_8.0.512.0.tar.gz",
    (11, "x64"): "https://github.com/ibmruntimes/semeru11-binaries/releases/download/jdk-11.0.33.0/ibm-semeru-open-jdk_x64_linux_11.0.33.0.tar.gz",
    (11, "arm64"): "https://github.com/ibmruntimes/semeru11-binaries/releases/download/jdk-11.0.33.0/ibm-semeru-open-jdk_aarch64_linux_11.0.33.0.tar.gz",
    (17, "x64"): "https://github.com/ibmruntimes/semeru17-binaries/releases/download/jdk-17.0.21.0/ibm-semeru-open-jdk_x64_linux_17.0.21.0.tar.gz",
    (17, "arm64"): "https://github.com/ibmruntimes/semeru17-binaries/releases/download/jdk-17.0.21.0/ibm-semeru-open-jdk_aarch64_linux_17.0.21.0.tar.gz",
    (21, "x64"): "https://github.com/ibmruntimes/semeru21-binaries/releases/download/jdk-21.0.13.0/ibm-semeru-open-jdk_x64_linux_21.0.13.0.tar.gz",
    (21, "arm64"): "https://github.com/ibmruntimes/semeru21-binaries/releases/download/jdk-21.0.13.0/ibm-semeru-open-jdk_aarch64_linux_21.0.13.0.tar.gz",
    (25, "x64"): "https://github.com/ibmruntimes/semeru25-binaries/releases/download/jdk-25.0.5.0/ibm-semeru-open-jdk_x64_linux_25.0.5.0.tar.gz",
    (25, "arm64"): "https://github.com/ibmruntimes/semeru25-binaries/releases/download/jdk-25.0.5.0/ibm-semeru-open-jdk_aarch64_linux_25.0.5.0.tar.gz",
}

# Upstream <archive>.sha256.txt for each asset above.
SEMERU_SHA256 = {
    (8, "x64"): "bd45587130f56feb746056e30d1fa1ebe5dd0ef44ec7b496e8aa072201981f8e",
    (8, "arm64"): "2090ee80f0a05889c62dae44c0479687bff9ad606ead0e367cde496c9ffcadb2",
    (11, "x64"): "dc4c3d88a1e2d64152e5c14109b5fbf35a1654d45b92b3419a2325c91ab15013",
    (11, "arm64"): "25947aef6c52a1ada2f53d73d8e71ee2e79398977f2f6f46e9f95886a917b085",
    (17, "x64"): "854268feba1ebddcad42cf97915b3c48e44a543bbbe8f43e587a722921a16c42",
    (17, "arm64"): "9e92ab55b5088d6f8f9170b4f4e70baff7d39416e454583306e6b576c2262e67",
    (21, "x64"): "0c92b61ea02efe73a7b6d346f1d8324efd50fe1fb848bf3a031a577dc1181d45",
    (21, "arm64"): "c8730b3746f3c2e5eb5ce7cc4415d4b86260cf7e9b12de469607c0c9c3c32dfb",
    (25, "x64"): "cb52686cd841bb76b55b66dabcbf890a303169158aa4bb10fa61040bf462f9b1",
    (25, "arm64"): "0d011789093c1e5e4da6843a8f40947a36c2f0af0199e6be64590d279e37e7cc",
}


ZING_VERSIONS = {17: "17.0.17.0.101", 21: "21.0.9.0.101"}
ZING_URLS = {
    (17, "x64"): "https://cdn.azul.com/zing/releases/tgz/zing26.01.0.0-11-jdk17.0.17.0.101-linux_x64.tar.gz",
    (17, "arm64"): "https://cdn.azul.com/zing/releases/tgz/zing26.01.0.0-11-jdk17.0.17.0.101-linux_aarch64.tar.gz",
    (21, "x64"): "https://cdn.azul.com/zing/releases/tgz/zing26.01.0.0-11-jdk21.0.9.0.101-linux_x64.tar.gz",
    (21, "arm64"): "https://cdn.azul.com/zing/releases/tgz/zing26.01.0.0-11-jdk21.0.9.0.101-linux_aarch64.tar.gz",
}
ZING_SHA256 = {
    (17, "x64"): "e34d1949c1d2144152b2f4cd3c47ee63de2f0c4a050d12ac2ee6083d4ccaf018",
    (17, "arm64"): "fa030a57d535342817965cead8ba2d117770c1c817823fb49c351a6eaee00fbf",
    (21, "x64"): "b0d835077d4b5cf2c3951280cb68e2d7bff1de7ddf637d7f6ff57a277b1d2bf7",
    (21, "arm64"): "0fc556dce8449e350173376e8151c48d46c717e7e31328ddfbea6df812c97867",
}


def integration_script():
    config = (SCRIPTS / ".gitlab-ci.yml").read_text()
    base = config.split(".integration_test_base:\n", 1)[1].split("\n  artifacts:", 1)[0]
    script = textwrap.dedent(base.split("  script:\n    - |\n", 1)[1])
    # Stop before networked agent prerequisites, after the real selection and assertion.
    return script.split(".gitlab/dd-trace-integration/install-prerequisites.sh", 1)[0]


class JvmSelectionTest(unittest.TestCase):
    def setUp(self):
        self.work = tempfile.TemporaryDirectory()
        self.addCleanup(self.work.cleanup)
        self.path = Path(self.work.name)
        self.bin = self.path / "bin"
        self.bin.mkdir()
        self.calls = self.path / "calls"
        self.calls.touch()
        self.jdk = self.path / "fixture-jdk"
        (self.jdk / "bin").mkdir(parents=True)
        self.java = self.executable(
            self.jdk / "bin/java",
            'echo "java $*" >> "$CALLS"\n'
            'printf "    java.vm.name = %s\\n    java.version = %s\\n" '
            '"$FIXTURE_VM_NAME" "$FIXTURE_JAVA_VERSION" >&2\n'
            'exit "${JAVA_EXIT:-0}"\n',
        )
        self.executable(self.jdk / "bin/javac", "exit 0\n")
        self.archive = self.path / "jdk.tar.gz"
        with tarfile.open(self.archive, "w:gz") as archive:
            archive.add(self.jdk, arcname="semeru-jdk")
        # Requests in order: CURL_FAILURES exit CURL_FAILURE_EXIT after CURL_FAILURE_SECONDS (a cut-off
        # or stalled transfer), HTTP_ERRORS answer HTTP_ERROR_CODE, BAD_BODIES answer a 200 error page.
        self.executable(
            self.bin / "curl",
            'echo "curl $*" >> "$CALLS"\n'
            'out=""; prev=""\n'
            'for arg in "$@"; do [ "$prev" = --output ] && out="$arg"; prev="$arg"; done\n'
            '[ -n "$out" ] || { echo "curl stub: --output required" >&2; exit 2; }\n'
            'served=$(grep -c "^curl " "$CALLS")\n'
            'if [ "$served" -le "${CURL_FAILURES:-0}" ]; then\n'
            '  /bin/sleep "${CURL_FAILURE_SECONDS:-0}"; exit "$CURL_FAILURE_EXIT"\n'
            'fi\n'
            'served=$((served - ${CURL_FAILURES:-0}))\n'
            'if [ "$served" -le "${HTTP_ERRORS:-0}" ]; then\n'
            '  echo "error page" > "$out"; printf %s "$HTTP_ERROR_CODE"; exit 0\n'
            'fi\n'
            'served=$((served - ${HTTP_ERRORS:-0}))\n'
            'if [ "$served" -le "${BAD_BODIES:-0}" ]; then\n'
            '  echo "<html>proxy error</html>" > "$out"; printf 200; exit 0\n'
            'fi\n'
            'cat "$ARCHIVE" > "$out"; printf 200\n',
        )
        self.executable(self.bin / "sleep", 'echo "sleep $*" >> "$CALLS"\n')
        # The fixture archive cannot match a pinned digest: record the digest checked, exit SHA_EXIT.
        self.executable(
            self.bin / "sha256sum",
            'read -r digest file\n'
            'echo "sha256sum $* $digest" >> "$CALLS"\n'
            '[ -f "$file" ] || exit 1\n'
            'exit "${SHA_EXIT:-0}"\n',
        )
        self.tmp = self.path / "tmp"
        self.tmp.mkdir()
        self.executable(self.bin / "apt-get", 'echo "apt-get $*" >> "$CALLS"\n')
        self.executable(self.bin / "find", 'printf "%s\\n" "$FIXTURE_JDK"\n')
        self.env = dict(
            os.environ,
            PATH=f"{self.bin}:{os.environ['PATH']}",
            CALLS=str(self.calls),
            ARCHIVE=str(self.archive),
            FIXTURE_JDK=str(self.jdk),
            FIXTURE_VM_NAME="Eclipse OpenJ9 VM",
            FIXTURE_JAVA_VERSION="17.0.21",
            JAVA_HOME=str(self.jdk),
            JVM_TYPE="openj9",
            JAVA_VERSION="17",
            ARCH="x64",
            LIBC_VARIANT="glibc",
            INSTALL_ROOT=str(self.path / "installed"),
            JAVA_INSTALL_ROOT=str(self.path / "installed"),
            ZING_HOST_OS="Linux",
            TMPDIR=str(self.tmp),
        )

    def executable(self, path, body):
        path.write_text("#!/bin/bash\nset -eu\n" + body)
        path.chmod(0o755)
        return path

    def run_bash(self, script, **env):
        return subprocess.run(
            ["bash", "-euo", "pipefail", "-c", script],
            cwd=ROOT,
            env=dict(self.env, **env),
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
        )

    def run_cell(self, **env):
        # Redirect only the install destination; execute the checked-in CI script body.
        prefix = 'source() { builtin source "$1" "$INSTALL_ROOT"; }\n'
        return self.run_bash(prefix + integration_script(), **env)

    def checked_digests(self):
        return [line.split()[-1] for line in self.calls.read_text().splitlines() if line.startswith("sha256sum ")]

    def curl_urls(self):
        return [line.split()[-1] for line in self.calls.read_text().splitlines() if line.startswith("curl ")]

    def assert_failed(self, result, message):
        self.assertNotEqual(result.returncode, 0, result.stdout)
        self.assertIn(message, result.stdout)
        self.assertNotIn("Verified integration JVM:", result.stdout)

    def test_all_glibc_openj9_cells_download_semeru_not_apt_hotspot(self):
        for arch in ("x64", "arm64"):
            for major, version in VERSIONS.items():
                with self.subTest(arch=arch, major=major):
                    self.calls.write_text("")
                    runtime_version = "1.8.0_512" if major == 8 else version
                    result = self.run_cell(ARCH=arch, JAVA_VERSION=str(major), FIXTURE_JAVA_VERSION=runtime_version)
                    self.assertEqual(result.returncode, 0, result.stdout)
                    calls = self.calls.read_text()
                    self.assertEqual(self.curl_urls(), [SEMERU_URLS[major, arch]])
                    self.assertEqual(self.checked_digests(), [SEMERU_SHA256[major, arch]])
                    self.assertNotIn("openjdk-", calls)
                    self.assertIn(f"Using JAVA_HOME: {self.path}/installed/openj9-{major}", result.stdout)
                    self.assertIn("Verified integration JVM:", result.stdout)
                    self.assertIn("java.vm.name=Eclipse OpenJ9 VM", result.stdout)

    def test_all_glibc_zing_cells_download_zing_and_are_verified(self):
        for arch in ("x64", "arm64"):
            for major, version in ZING_VERSIONS.items():
                with self.subTest(arch=arch, major=major):
                    self.calls.write_text("")
                    result = self.run_cell(
                        JVM_TYPE="zing",
                        ARCH=arch,
                        JAVA_VERSION=str(major),
                        FIXTURE_VM_NAME="Zing 64-Bit Tiered VM",
                        FIXTURE_JAVA_VERSION=version,
                    )
                    self.assertEqual(result.returncode, 0, result.stdout)
                    calls = self.calls.read_text()
                    self.assertEqual(self.curl_urls(), [ZING_URLS[major, arch]])
                    self.assertEqual(self.checked_digests(), [ZING_SHA256[major, arch]])
                    self.assertNotIn("openjdk-", calls)
                    self.assertIn(f"Using JAVA_HOME: {self.path}/installed/zing-{major}", result.stdout)
                    self.assertIn("Verified integration JVM: JVM_TYPE=zing", result.stdout)

    def test_direct_musl_zing_provisioning_fails_closed_without_downloading(self):
        result = self.run_cell(JVM_TYPE="zing", LIBC_VARIANT="musl", JAVA_VERSION="21")
        self.assert_failed(result, "Zing requires glibc")
        self.assertEqual(self.curl_urls(), [])

    def test_hotspot_cells_keep_apt_selection_and_are_verified(self):
        for major in VERSIONS:
            with self.subTest(major=major):
                self.calls.write_text("")
                result = self.run_cell(
                    JVM_TYPE="hotspot", JAVA_VERSION=str(major), FIXTURE_VM_NAME="OpenJDK 64-Bit Server VM",
                    FIXTURE_JAVA_VERSION="1.8.0_512" if major == 8 else f"{major}.0.1",
                )
                self.assertEqual(result.returncode, 0, result.stdout)
                self.assertIn(f"openjdk-{major}-jdk", self.calls.read_text())
                self.assertNotIn("\ncurl ", self.calls.read_text())
                self.assertIn("Verified integration JVM: JVM_TYPE=hotspot", result.stdout)

    def test_direct_musl_openj9_provisioning_still_fails_closed_without_downloading(self):
        for arch in ("x64", "arm64"):
            for major in VERSIONS:
                with self.subTest(arch=arch, major=major):
                    self.calls.write_text("")
                    result = self.run_cell(ARCH=arch, JAVA_VERSION=str(major), LIBC_VARIANT="musl")
                    self.assert_failed(result, "no OpenJ9 musl runtime is configured")
                    self.assertNotIn("\ncurl ", self.calls.read_text())
                    self.assertNotIn("java ", self.calls.read_text())

    def test_unknown_jvm_type_fails_without_jdk_selection(self):
        result = self.run_cell(JVM_TYPE="unknown")
        self.assert_failed(result, "Unsupported JVM_TYPE: unknown")
        self.assertNotIn("\ncurl ", self.calls.read_text())

    def test_unsupported_openj9_architecture_and_version_fail_before_download(self):
        for env, message in (({"ARCH": "sparc"}, "Unsupported OpenJ9 architecture"),
                             ({"JAVA_VERSION": "7"}, "Unsupported OpenJ9 JDK version")):
            with self.subTest(env=env):
                result = self.run_cell(**env)
                self.assert_failed(result, message)
                self.assertNotIn("\ncurl ", self.calls.read_text())

    def test_client_http_error_fails_closed_without_another_attempt(self):
        for code in ("403", "404"):
            with self.subTest(http_code=code):
                self.calls.write_text("")
                result = self.run_cell(HTTP_ERRORS="1", HTTP_ERROR_CODE=code)
                self.assert_failed(result, f"ERROR: Semeru download failed with HTTP {code}")
                self.assertNotIn("java ", self.calls.read_text())
                self.assertEqual(len(self.curl_urls()), 1)
                self.assertEqual(self.checked_digests(), [])

    def test_transient_http_error_is_downloaded_again(self):
        for code in ("408", "429", "500", "503"):
            with self.subTest(http_code=code):
                self.calls.write_text("")
                result = self.run_cell(HTTP_ERRORS="1", HTTP_ERROR_CODE=code)
                self.assertEqual(result.returncode, 0, result.stdout)
                self.assertIn(f"attempt 1/5 got HTTP {code}", result.stdout)
                self.assertEqual(self.curl_urls(), [SEMERU_URLS[17, "x64"]] * 2)
                self.assertEqual(self.checked_digests(), [SEMERU_SHA256[17, "x64"]])

    def test_interrupted_transfer_is_downloaded_again(self):
        for code in ("18", "56"):
            with self.subTest(curl_exit=code):
                self.calls.write_text("")
                result = self.run_cell(CURL_FAILURES="1", CURL_FAILURE_EXIT=code)
                self.assertEqual(result.returncode, 0, result.stdout)
                self.assertIn(f"attempt 1/5 failed with curl exit {code}", result.stdout)
                self.assertEqual(self.curl_urls(), [SEMERU_URLS[17, "x64"]] * 2)
                self.assertEqual(self.calls.read_text().count("sleep 5\n"), 1)
                self.assertEqual(self.checked_digests(), [SEMERU_SHA256[17, "x64"]])
                self.assertIn("Verified integration JVM:", result.stdout)

    def test_every_attempt_is_bounded_by_the_shared_deadline_and_retried_only_here(self):
        result = self.run_cell(BAD_BODIES="1")
        self.assertEqual(result.returncode, 0, result.stdout)
        attempts = [line.split() for line in self.calls.read_text().splitlines() if line.startswith("curl ")]
        self.assertEqual(len(attempts), 2)
        for args in attempts:
            for flag, value in (("--connect-timeout", "30"), ("--speed-limit", "102400"),
                                ("--speed-time", "30")):
                with self.subTest(flag=flag):
                    self.assertIn(flag, args)
                    self.assertEqual(args[args.index(flag) + 1], value)
            self.assertIn("--max-time", args)
            self.assertTrue(0 < int(args[args.index("--max-time") + 1]) <= 300, args)
            # curl's own retry would append a retried body to the partial one.
            self.assertNotIn("--retry", args)
            self.assertNotIn("--fail", args)

    def test_spent_download_budget_fails_closed_before_another_attempt(self):
        result = self.run_cell(SEMERU_DOWNLOAD_BUDGET_SECONDS="0")
        self.assert_failed(result, "ERROR: Semeru download did not finish within 0 s")
        self.assertEqual(self.curl_urls(), [])
        self.assertFalse((self.path / "installed/openj9-17/bin").exists())
        self.assertEqual(list(self.tmp.iterdir()), [])

    def test_attempts_share_one_deadline(self):
        # Each real 2 s stall advances SECONDS by at least 2, so a 7 s budget stops retries before
        # the fifth attempt; a second attempt runs while the first stall counts under 7 s.
        result = self.run_cell(SEMERU_DOWNLOAD_BUDGET_SECONDS="7", CURL_FAILURES="5",
                               CURL_FAILURE_EXIT="28", CURL_FAILURE_SECONDS="2")
        self.assert_failed(result, "ERROR: Semeru download did not finish within 7 s")
        max_times = [int(line.split()[line.split().index("--max-time") + 1])
                     for line in self.calls.read_text().splitlines() if line.startswith("curl ")]
        self.assertTrue(2 <= len(max_times) < 5, max_times)
        # A whole-second tick between setting the deadline and the first check makes it 6.
        self.assertTrue(0 < max_times[0] <= 7, max_times)
        self.assertTrue(all(later < earlier for earlier, later in zip(max_times, max_times[1:])), max_times)

    def test_five_failed_transfers_fail_closed(self):
        result = self.run_cell(CURL_FAILURES="5", CURL_FAILURE_EXIT="28")
        self.assert_failed(result, "ERROR: Could not download a valid Semeru archive after 5 attempts")
        self.assertEqual(len(self.curl_urls()), 5)
        self.assertEqual(self.calls.read_text().count("sleep 5\n"), 4)
        self.assertEqual(self.checked_digests(), [])
        self.assertFalse((self.path / "installed/openj9-17/bin").exists())
        self.assertEqual(list(self.tmp.iterdir()), [])

    def test_invalid_archive_body_is_downloaded_again(self):
        result = self.run_cell(BAD_BODIES="1")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("attempt 1/5 is not a gzip tar archive", result.stdout)
        self.assertEqual(self.curl_urls(), [SEMERU_URLS[17, "x64"]] * 2)
        self.assertEqual(self.calls.read_text().count("sleep 5\n"), 1)
        self.assertIn("Verified integration JVM:", result.stdout)
        self.assertEqual(list(self.tmp.iterdir()), [])

    def test_digest_mismatch_fails_closed_without_retry_or_extraction(self):
        result = self.run_cell(SHA_EXIT="1")
        self.assert_failed(result, "ERROR: Semeru archive SHA-256 does not match the pinned "
                           + SEMERU_SHA256[17, "x64"])
        self.assertEqual(len(self.curl_urls()), 1, "a wrong digest is not retried")
        self.assertNotIn("sleep ", self.calls.read_text())
        self.assertNotIn("java ", self.calls.read_text())
        self.assertFalse((self.path / "installed/openj9-17/bin").exists())
        self.assertEqual(list(self.tmp.iterdir()), [])

    def test_installer_digest_check_line_accepts_match_and_rejects_mismatch(self):
        # Runs the installer's own check line with the real sha256sum, not the stub.
        line = next(l.strip() for l in (SCRIPTS / "install-openj9.sh").read_text().splitlines()
                    if "sha256sum -c" in l)
        check = re.fullmatch(r"if ! (.+); then", line)
        self.assertIsNotNone(check, line)
        digest = hashlib.sha256(self.archive.read_bytes()).hexdigest()
        env = dict(os.environ, archive=str(self.archive))
        for pinned, expected in ((digest, 0), ("0" * 64, 1)):
            with self.subTest(pinned=pinned):
                result = subprocess.run(["bash", "-c", check[1]], env=dict(env, SEMERU_SHA256=pinned))
                self.assertEqual(result.returncode, expected)

    def test_five_invalid_archive_bodies_fail_closed(self):
        result = self.run_cell(BAD_BODIES="5")
        self.assert_failed(result, "ERROR: Could not download a valid Semeru archive after 5 attempts")
        self.assertEqual(len(self.curl_urls()), 5)
        self.assertEqual(self.calls.read_text().count("sleep 5\n"), 4)
        self.assertNotIn("java ", self.calls.read_text())
        self.assertFalse((self.path / "installed/openj9-17/bin").exists())
        self.assertEqual(list(self.tmp.iterdir()), [])

    def test_sourced_installer_leaves_no_trap_and_keeps_caller_shell(self):
        prefix = 'source() { builtin source "$1" "$INSTALL_ROOT"; }\n'
        result = self.run_bash(prefix + "source .gitlab/dd-trace-integration/install-openj9.sh\n"
                               'echo "after-source JAVA_HOME=$JAVA_HOME trap=[$(trap -p EXIT)]"')
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn(f"after-source JAVA_HOME={self.path}/installed/openj9-17 trap=[]", result.stdout)

    def test_archive_requires_both_executable_java_and_javac(self):
        for missing in ("java", "javac"):
            with self.subTest(missing=missing):
                archive_path = self.path / f"no-{missing}.tar.gz"
                with tarfile.open(archive_path, "w:gz") as archive:
                    for name in ("java", "javac"):
                        entry = tarfile.TarInfo(f"jdk/bin/{name}")
                        entry.mode = 0o644 if name == missing else 0o755
                        content = b"#!/bin/bash\nexit 0\n"
                        entry.size = len(content)
                        archive.addfile(entry, io.BytesIO(content))
                result = self.run_cell(ARCHIVE=str(archive_path))
                self.assert_failed(result, "Semeru archive does not contain an executable JDK")

    def test_identity_rejects_wrong_vm_in_both_directions(self):
        for expected, actual in (("openj9", "OpenJDK 64-Bit Server VM"),
                                 ("openj9", "Java HotSpot(TM) 64-Bit Server VM"),
                                 ("hotspot", "Eclipse OpenJ9 VM"),
                                 ("hotspot", "Zing 64-Bit Tiered VM"),
                                 ("zing", "OpenJDK 64-Bit Server VM"),
                                 ("zing", "Eclipse OpenJ9 VM"),
                                 ("openj9", ""), ("hotspot", "unknown"), ("zing", "")):
            with self.subTest(expected=expected, actual=actual):
                result = self.run_bash("bash .gitlab/dd-trace-integration/verify-jvm.sh",
                                       JVM_TYPE=expected, FIXTURE_VM_NAME=actual)
                self.assert_failed(result, "JVM identity mismatch")

    def test_identity_accepts_zing_vm_name(self):
        result = self.run_bash("bash .gitlab/dd-trace-integration/verify-jvm.sh",
                               JVM_TYPE="zing", JAVA_VERSION="21",
                               FIXTURE_VM_NAME="Zing 64-Bit Tiered VM",
                               FIXTURE_JAVA_VERSION="21.0.9.0.101")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("Verified integration JVM: JVM_TYPE=zing", result.stdout)

    def test_identity_accepts_hotspot_vendor_name(self):
        result = self.run_bash("bash .gitlab/dd-trace-integration/verify-jvm.sh",
                               JVM_TYPE="hotspot", FIXTURE_VM_NAME="Java HotSpot(TM) 64-Bit Server VM")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("Verified integration JVM:", result.stdout)

    def test_identity_accepts_bare_major_ga_version(self):
        for major in ("17", "25"):
            with self.subTest(major=major):
                result = self.run_bash("bash .gitlab/dd-trace-integration/verify-jvm.sh",
                                       JAVA_VERSION=major, FIXTURE_JAVA_VERSION=major)
                self.assertEqual(result.returncode, 0, result.stdout)
                self.assertIn(f"java.version={major}\n", result.stdout + "\n")

    def test_identity_rejects_wrong_major_missing_version_and_failed_query(self):
        for version in ("11.0.33", "11", "170.0.1", "1", "", "1.8.0_512"):
            with self.subTest(version=version):
                result = self.run_bash("bash .gitlab/dd-trace-integration/verify-jvm.sh",
                                       FIXTURE_JAVA_VERSION=version)
                self.assert_failed(result, "JDK version mismatch")
        result = self.run_bash("bash .gitlab/dd-trace-integration/verify-jvm.sh", JAVA_EXIT="1")
        self.assert_failed(result, "Could not query integration JVM identity")

    def test_cell_rejects_mislabeled_jvm_once_before_prerequisites_and_runner(self):
        result = self.run_cell(FIXTURE_VM_NAME="OpenJDK 64-Bit Server VM")
        self.assert_failed(result, "JVM identity mismatch")
        config = (SCRIPTS / ".gitlab-ci.yml").read_text()
        verify = config.index("bash .gitlab/dd-trace-integration/verify-jvm.sh")
        self.assertLess(verify, config.index(".gitlab/dd-trace-integration/install-prerequisites.sh"))
        self.assertLess(verify, config.index(".gitlab/dd-trace-integration/run-integration-test.sh"))
        self.assertEqual(config.count("verify-jvm.sh"), 1)
        self.assertNotIn("verify-jvm.sh", (SCRIPTS / "run-integration-test.sh").read_text())

    def test_openj9_musl_cells_are_omitted_from_ci_matrices(self):
        config = (SCRIPTS / ".gitlab-ci.yml").read_text()
        expected_versions = sorted(VERSIONS)
        expected_zing_versions = sorted(ZING_VERSIONS)
        omitted = 0
        scheduled = 0
        for arch in ("x64", "arm64"):
            for libc in ("glibc", "musl"):
                job = config.split(f"\nintegration-test-{arch}-{libc}:\n", 1)[1].split("\n\n", 1)[0]
                self.assertNotIn("rules:", job, "Cell job must inherit .integration_test_base rules")
                self.assertIn("extends: .integration_test_base", job)
                self.assertIn(f"LIBC_VARIANT: {libc}", job)
                self.assertIn(f"ARCH: {arch}", job)
                matrix_entries = re.findall(
                    r"- JVM_TYPE: (\w+)\n\s+JAVA_VERSION: \[([^\]]+)\]",
                    job,
                )
                declared = {
                    vm: sorted(int(v.strip()) for v in versions.split(","))
                    for vm, versions in matrix_entries
                }
                self.assertEqual(len(declared), len(matrix_entries), f"Duplicate JVM_TYPE in {arch}-{libc}")
                expected_vms = ["hotspot", "openj9", "zing"] if libc == "glibc" else ["hotspot"]
                self.assertEqual(sorted(declared), sorted(expected_vms))
                for vm in expected_vms:
                    want = expected_zing_versions if vm == "zing" else expected_versions
                    self.assertEqual(declared[vm], want)
                for vm in ("hotspot", "openj9", "zing"):
                    for major in expected_versions:
                        with self.subTest(arch=arch, libc=libc, vm=vm, major=major):
                            in_matrix = major in declared.get(vm, [])
                            expected_in_matrix = (
                                (vm == "hotspot")
                                or (vm == "openj9" and libc == "glibc")
                                or (vm == "zing" and libc == "glibc" and major in expected_zing_versions)
                            )
                            self.assertEqual(in_matrix, expected_in_matrix)
                            platform = f"{libc}-{arch}-{vm}"
                            lib = subprocess.run(
                                ["bash", "-c", '. "$1"; quarantine_cell_not_applicable "$2" "$3"', "_",
                                 str(SCRIPTS / "quarantine-lib.sh"), platform, str(major)])
                            self.assertEqual(lib.returncode == 0, not in_matrix,
                                             f"quarantine-lib.sh disagrees with the CI matrix for {platform}-jdk{major}")
                            omitted += not in_matrix
                            scheduled += in_matrix
        self.assertEqual(omitted, 26)
        self.assertEqual(scheduled, 34)

    def test_integration_base_keeps_pipeline_exclusions_without_cell_filtering(self):
        config = (SCRIPTS / ".gitlab-ci.yml").read_text()
        base = config.split(".integration_test_base:\n", 1)[1].split("\n  script:", 1)[0]
        rules = base.split("  rules:\n", 1)[1].split("\n  interruptible:", 1)[0]
        expected_rules = "\n".join([
            "    - !reference [.skip-on-release, rules]",
            "    - if: '$JDK_VERSION != null || $DEBUG_LEVEL != null || $HASH != null || $DOWNSTREAM != null'\n      when: never",
            '    - if: \'$CI_PIPELINE_SOURCE == "merge_request_event"\'\n      when: never',
            "    - when: on_success",
        ])
        # Cell-level `when: never` rules drop matrix jobs that downstream `needs:` still expand.
        self.assertEqual(rules, expected_rules)
        self.assertRegex(base, r"(?m)^  allow_failure: true$")
        self.assertNotIn("allow_failure: false", base)
        for consumer in ("report-dd-trace-results", "post-pr-comment", "notify-slack-dd-trace-integration"):
            block = config.split(f"\n{consumer}:\n", 1)[1].split("\n\n", 1)[0]
            needs = block.split("  needs:\n", 1)[1].split("\n  rules:", 1)[0]
            for dep in ("integration-test-x64-glibc", "integration-test-x64-musl",
                        "integration-test-arm64-glibc", "integration-test-arm64-musl"):
                self.assertIn(f"- job: {dep}", needs)
            self.assertNotIn("optional:", needs)

    def test_ci_runs_regression_tests(self):
        self.assertIn("python3 .gitlab/dd-trace-integration/tests/test_jvm_selection.py",
                      (ROOT / ".gitlab-ci.yml").read_text())
        self.assertIn("bash .gitlab/dd-trace-integration/verify-jvm.sh", integration_script())

    def test_jbang_tooling_does_not_inherit_openj9_jdk25_java_home(self):
        jbang_calls = self.path / "jbang-calls"
        jbang_calls.touch()
        self.executable(
            self.bin / "jbang",
            'printf "JAVA_HOME=%s args=%s\\n" "${JAVA_HOME:-<unset>}" "$*" >> "$JBANG_CALLS"\n'
            'case "$*" in\n'
            '  "jdk list")\n'
            '    if [ -n "${JAVA_HOME:-}" ]; then\n'
            '      echo "   25 (25.0.5.0.3+1-LTS)"\n'
            '    elif [ -f "$JBANG_JDK25_MARKER" ]; then\n'
            '      echo "   25 (25.0.5.1+2-LTS) <"\n'
            '    else\n'
            '      echo "   21 (21.0.3+9-LTS)"\n'
            '    fi\n'
            '    ;;\n'
            '  "jdk install 25")\n'
            '    touch "$JBANG_JDK25_MARKER"\n'
            '    ;;\n'
            '  run\\ --java\\ 25\\ *)\n'
            '    if [ -n "${JAVA_HOME:-}" ]; then\n'
            '      echo "java.lang.IllegalStateException: Flight Recorder is not supported on this VM" >&2\n'
            '      exit 1\n'
            '    fi\n'
            '    out="${@: -1}"\n'
            '    echo "synthetic-jfr" > "$out"\n'
            '    ;;\n'
            '  --java\\ 25\\ *probe-event-types.jfrs*)\n'
            '    if [ -n "${JAVA_HOME:-}" ]; then\n'
            '      echo "JAVA_HOME leaked to probe" >&2\n'
            '      exit 1\n'
            '    fi\n'
            '    printf "HAS jdk.ExecutionSample 2\\nHAS datadog.ExecutionSample 3\\n'
            'HAS datadog.Endpoint 2\\nHAS jdk.ObjectAllocationSample 0\\n'
            'HAS jdk.ThreadAllocationStatistics 0\\nPROBE_COMPLETE\\n"\n'
            '    ;;\n'
            'esac\n',
        )
        run_dir = self.path / "prereq-work"
        run_dir.mkdir()
        marker = self.path / "jbang-jdk25-installed"
        env = dict(
            self.env,
            JBANG_CALLS=str(jbang_calls),
            JBANG_JDK25_MARKER=str(marker),
            JAVA_VERSION="25",
            FIXTURE_JAVA_VERSION="25.0.5.0.3",
        )
        prereq = subprocess.run(
            ["bash", str(SCRIPTS / "install-prerequisites.sh")],
            cwd=run_dir, env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        )
        self.assertEqual(prereq.returncode, 0, prereq.stdout)
        self.assertTrue(marker.exists(), "install-prerequisites.sh must install jbang JDK 25 instead of reusing JAVA_HOME")
        self.assertIn(f"Java found at JAVA_HOME: {self.jdk}", prereq.stdout)
        probe = subprocess.run(
            ["bash", str(SCRIPTS / "tests/probe_event_types_real_test.sh")],
            cwd=run_dir, env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        )
        self.assertEqual(probe.returncode, 0, probe.stdout)
        lines = jbang_calls.read_text().splitlines()
        for line in lines:
            if any(token in line for token in ("args=jdk ", "args=run ", "args=--java 25 ")):
                self.assertTrue(line.startswith("JAVA_HOME=<unset> "), f"JAVA_HOME leaked to jbang: {line}")


if __name__ == "__main__":
    unittest.main(verbosity=2)
