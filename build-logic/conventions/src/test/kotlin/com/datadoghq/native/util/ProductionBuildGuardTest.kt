// Copyright 2026, Datadog, Inc.

package com.datadoghq.native.util

import com.datadoghq.native.model.Platform
import org.junit.jupiter.api.Assertions.assertEquals
import org.junit.jupiter.api.Assertions.assertNotEquals
import org.junit.jupiter.api.Assertions.assertTrue
import org.junit.jupiter.api.Test
import java.io.File

/** Compiles the test-only feature TUs with the compiler the native build would pick. */
class ProductionBuildGuardTest {

    private val cppDir = File(
        checkNotNull(System.getProperty("ddprof.cppSourceDir")) { "ddprof.cppSourceDir is not set by build-logic's test task" }
    )

    // Same auto-detection order as PlatformUtils.findCompiler.
    private val compiler = listOf("clang++", "g++", "c++").firstOrNull { PlatformUtils.isCompilerAvailable(it) }
        ?: error("No C++ compiler found")

    private fun compile(file: String, vararg defines: String): Pair<Int, String> {
        val platformArgs = if (PlatformUtils.currentPlatform == Platform.MACOS) {
            listOf("-D_XOPEN_SOURCE", "-D_DARWIN_C_SOURCE")
        } else {
            emptyList()
        }
        val cmd = listOf(compiler, "-std=c++17", "-fsyntax-only", "-I", cppDir.path) +
            PlatformUtils.jniIncludePaths().flatMap { listOf("-I", it) } +
            platformArgs + defines.map { "-D$it" } + File(cppDir, file).path
        val process = ProcessBuilder(cmd).redirectErrorStream(true).start()
        val output = process.inputStream.bufferedReader().use { it.readText() }
        return process.waitFor() to output
    }

    private fun assertRejected(file: String, macro: String) {
        val (exit, output) = compile(file, "__PRODUCTION_BUILD__", macro)
        assertNotEquals(0, exit, output)
        assertTrue(output.contains("$macro must not be compiled into a production build"), output)
    }

    private fun assertCompiles(file: String) {
        val (exit, output) = compile(file, "__PRODUCTION_BUILD__")
        assertEquals(0, exit, output)
    }

    @Test
    fun `faultInjection cpp rejects fault injection in a production build`() =
        assertRejected("faultInjection.cpp", "__FAULT_INJECTION__")

    @Test
    fun `samplerPerf cpp rejects sampler perf in a production build`() =
        assertRejected("samplerPerf.cpp", "__SAMPLER_PERF__")

    @Test
    fun `both compile in a production build without the features`() {
        assertCompiles("faultInjection.cpp")
        assertCompiles("samplerPerf.cpp")
    }
}
