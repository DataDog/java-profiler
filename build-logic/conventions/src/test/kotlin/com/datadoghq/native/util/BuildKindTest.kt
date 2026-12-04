// Copyright 2026, Datadog, Inc.

package com.datadoghq.native.util

import org.gradle.api.GradleException
import org.gradle.api.publish.maven.tasks.PublishToMavenLocal
import org.gradle.api.publish.maven.tasks.PublishToMavenRepository
import org.gradle.testfixtures.ProjectBuilder
import org.junit.jupiter.api.Assertions.assertEquals
import org.junit.jupiter.api.Assertions.assertTrue
import org.junit.jupiter.api.Test
import org.junit.jupiter.api.assertDoesNotThrow
import org.junit.jupiter.api.assertThrows
import org.junit.jupiter.api.io.TempDir
import java.io.File

class BuildKindTest {

    @TempDir
    lateinit var tmp: File

    private fun lib(path: String, vararg kinds: String): File {
        val body = kinds.joinToString("") { "junk\u0000DDPROF_BUILD_KIND=$it\u0000" } + "tail"
        return File(tmp, path).apply { parentFile.mkdirs(); writeBytes(body.toByteArray(Charsets.ISO_8859_1)) }
    }

    @Test
    fun `production combined with fault injection names the flag`() {
        val e = assertThrows<GradleException> { BuildKind.checkFlags(true, faultInjection = true, samplerPerf = false) }
        assertTrue(e.message!!.contains("-PenableFaultInjection"), e.message)
        assertTrue(!e.message!!.contains("-PenableSamplerPerf"), e.message)
    }

    @Test
    fun `production combined with sampler perf names the flag`() {
        val e = assertThrows<GradleException> { BuildKind.checkFlags(true, faultInjection = false, samplerPerf = true) }
        assertTrue(e.message!!.contains("-PenableSamplerPerf"), e.message)
        assertTrue(!e.message!!.contains("-PenableFaultInjection"), e.message)
    }

    @Test
    fun `feature flags without production and production alone are accepted`() {
        assertDoesNotThrow { BuildKind.checkFlags(false, faultInjection = true, samplerPerf = true) }
        assertDoesNotThrow { BuildKind.checkFlags(true, faultInjection = false, samplerPerf = false) }
    }

    @Test
    fun `expected kind follows the defines and features win over production`() {
        assertEquals("dev", BuildKind.expectedKind(listOf("-O3")))
        assertEquals("production", BuildKind.expectedKind(listOf("-D__PRODUCTION_BUILD__")))
        assertEquals("fault-injection", BuildKind.expectedKind(listOf("-D__PRODUCTION_BUILD__", "-D__FAULT_INJECTION__")))
        assertEquals("sampler-perf", BuildKind.expectedKind(listOf("-D__SAMPLER_PERF__")))
        assertEquals("fault-injection+sampler-perf", BuildKind.expectedKind(listOf("-D__SAMPLER_PERF__", "-D__FAULT_INJECTION__")))
    }

    @Test
    fun `one production marker is accepted`() {
        val file = lib("a/libjavaProfiler.so", "production")
        assertEquals(listOf("production"), BuildKind.scan(file))
        assertDoesNotThrow { BuildKind.verifyLibrary(file, "production") }
    }

    @Test
    fun `wrong kind is rejected`() {
        val e = assertThrows<GradleException> { BuildKind.verifyLibrary(lib("libjavaProfiler.so", "fault-injection"), "production") }
        assertTrue(e.message!!.contains("'fault-injection' build"), e.message)
    }

    @Test
    fun `missing marker is rejected`() {
        val e = assertThrows<GradleException> { BuildKind.verifyLibrary(lib("libjavaProfiler.so"), "production") }
        assertTrue(e.message!!.contains("no DDPROF_BUILD_KIND= marker"), e.message)
    }

    @Test
    fun `two markers are rejected even when both say production`() {
        val e = assertThrows<GradleException> { BuildKind.verifyLibrary(lib("libjavaProfiler.so", "production", "production"), "production") }
        assertTrue(e.message!!.contains("2 DDPROF_BUILD_KIND= markers"), e.message)
    }

    @Test
    fun `marker without a terminator within the kind limit is not production`() {
        val file = File(tmp, "libjavaProfiler.so").apply { writeText("DDPROF_BUILD_KIND=production" + "x".repeat(100)) }
        assertThrows<GradleException> { BuildKind.verifyLibrary(file, "production") }
    }

    @Test
    fun `debug files and dSYM bundles are not scanned`() {
        val so = lib("libs/linux-x64/libjavaProfiler.so", "production")
        lib("libs/linux-x64/libjavaProfiler.so.debug")
        lib("libs/macos-arm64/libjavaProfiler.dylib.dSYM/Contents/Resources/DWARF/libjavaProfiler.dylib")
        val dylib = lib("libs/macos-arm64/libjavaProfiler.dylib", "production")
        val dir = File(tmp, "libs")
        assertEquals(listOf(so, dylib).sortedBy { it.path }, BuildKind.librariesIn(dir))
        assertDoesNotThrow { BuildKind.verifyProductionLibs(dir) }
    }

    @Test
    fun `one non-production library fails the directory`() {
        lib("libs/linux-x64/libjavaProfiler.so", "production")
        lib("libs/linux-arm64/libjavaProfiler.so", "dev")
        val e = assertThrows<GradleException> { BuildKind.verifyProductionLibs(File(tmp, "libs")) }
        assertTrue(e.message!!.contains("linux-arm64") && e.message!!.contains("'dev' build"), e.message)
    }

    @Test
    fun `directory without a library fails`() {
        lib("libs/linux-x64/libjavaProfiler.so.debug")
        val e = assertThrows<GradleException> { BuildKind.verifyProductionLibs(File(tmp, "libs")) }
        assertTrue(e.message!!.startsWith("No .so or .dylib found"), e.message)
    }

    @Test
    fun `publishing needs production, and the opt-out covers Maven local only`() {
        val project = ProjectBuilder.builder().withProjectDir(tmp).build()
        val local = project.tasks.register("toLocal", PublishToMavenLocal::class.java).get()
        val remote = project.tasks.register("toRemote", PublishToMavenRepository::class.java).get()

        assertDoesNotThrow { BuildKind.checkPublish(emptyList(), production = false, allowNonProduction = false) }
        assertDoesNotThrow { BuildKind.checkPublish(listOf(local, remote), production = true, allowNonProduction = false) }
        assertDoesNotThrow { BuildKind.checkPublish(listOf(local), production = false, allowNonProduction = true) }

        val e = assertThrows<GradleException> { BuildKind.checkPublish(listOf(local), production = false, allowNonProduction = false) }
        assertTrue(e.message!!.contains("requires -PproductionBuild"), e.message)
        assertThrows<GradleException> { BuildKind.checkPublish(listOf(remote), production = false, allowNonProduction = true) }
        assertThrows<GradleException> { BuildKind.checkPublish(listOf(local, remote), production = false, allowNonProduction = true) }
    }
}
