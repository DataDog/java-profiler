/*
 * Copyright 2026, Datadog, Inc.
 */

package com.datadoghq.native.util

import com.datadoghq.native.model.Architecture
import com.datadoghq.native.model.Platform
import com.datadoghq.profiler.ProfilerTestPlugin
import java.nio.file.Files
import java.nio.file.Path
import org.junit.jupiter.api.Assertions.assertEquals
import org.junit.jupiter.api.Assertions.assertFalse
import org.junit.jupiter.api.Assertions.assertTrue
import org.junit.jupiter.api.Test
import org.junit.jupiter.api.io.TempDir

class PlatformUtilsTest {

    @Test
    fun `gcc driver on macOS gets no arch flag`() {
        assertEquals(
            emptyList<String>(),
            PlatformUtils.macosArchitectureArgsFor(Platform.MACOS, Architecture.X64, "gcc")
        )
    }

    @Test
    fun `versioned g++ driver on macOS gets no arch flag`() {
        assertEquals(
            emptyList<String>(),
            PlatformUtils.macosArchitectureArgsFor(Platform.MACOS, Architecture.ARM64, "g++-13")
        )
    }

    @Test
    fun `clang++ driver on macOS gets x86_64 arch flag`() {
        assertEquals(
            listOf("-arch", "x86_64"),
            PlatformUtils.macosArchitectureArgsFor(Platform.MACOS, Architecture.X64, "clang++")
        )
    }

    @Test
    fun `cc driver on macOS gets arm64 arch flag`() {
        assertEquals(
            listOf("-arch", "arm64"),
            PlatformUtils.macosArchitectureArgsFor(Platform.MACOS, Architecture.ARM64, "cc")
        )
    }

    @Test
    fun `clang-like driver on linux gets no arch flag`() {
        assertEquals(
            emptyList<String>(),
            PlatformUtils.macosArchitectureArgsFor(Platform.LINUX, Architecture.X64, "clang++")
        )
    }

    @Test
    fun `gcc driver on linux gets no arch flag`() {
        assertEquals(
            emptyList<String>(),
            PlatformUtils.macosArchitectureArgsFor(Platform.LINUX, Architecture.X64, "gcc")
        )
    }

    @Test
    fun `isTestJvmZing detects Zing java version output`(@TempDir tempDir: Path) {
        val binDir = Files.createDirectories(tempDir.resolve("bin"))
        val fakeJava = binDir.resolve("java").toFile()
        fakeJava.writeText("#!/bin/sh\necho 'Zing 64-Bit Tiered VM Zing26.01.0.0+11' >&2\n")
        fakeJava.setExecutable(true)
        assertTrue(PlatformUtils.isTestJvmZing(tempDir.toString()))
    }

    @Test
    fun `isTestJvmZing returns false for HotSpot, JAVA_TOOL_OPTIONS noise, and missing executable`(@TempDir tempDir: Path) {
        assertFalse(PlatformUtils.isTestJvmZing(tempDir.toString()))
        val binDir = Files.createDirectories(tempDir.resolve("bin"))
        val fakeJava = binDir.resolve("java").toFile()
        fakeJava.writeText(
            "#!/bin/sh\n" +
                "echo 'Picked up JAVA_TOOL_OPTIONS: -Dapp.name=ZingPlugin' >&2\n" +
                "echo 'OpenJDK 64-Bit Server VM' >&2\n"
        )
        fakeJava.setExecutable(true)
        assertFalse(PlatformUtils.isTestJvmZing(tempDir.toString()))
    }

    @Test
    fun `zingTestJvmArgs raises heap and PermGen only on Zing`() {
        assertEquals(listOf("-Xmx2048m", "-XX:MaxPermSize=512m"), ProfilerTestPlugin.zingTestJvmArgs(true))
        assertEquals(emptyList<String>(), ProfilerTestPlugin.zingTestJvmArgs(false))
    }
}
