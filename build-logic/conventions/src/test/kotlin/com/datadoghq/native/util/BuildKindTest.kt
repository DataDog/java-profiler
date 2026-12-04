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
import java.util.zip.ZipEntry
import java.util.zip.ZipOutputStream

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
    fun `marker running to end of file without a terminator is rejected`() {
        val file = File(tmp, "libjavaProfiler.so").apply { writeText("junk\u0000DDPROF_BUILD_KIND=production") }
        assertEquals(listOf(BuildKind.UNTERMINATED), BuildKind.scan(file))
        val e = assertThrows<GradleException> { BuildKind.verifyLibrary(file, "production") }
        assertTrue(e.message!!.contains("no NUL terminator"), e.message)
    }

    private fun jar(vararg entries: Pair<String, String>): File = File(tmp, "lib.jar").apply {
        ZipOutputStream(outputStream()).use { zip ->
            entries.forEach { (name, body) ->
                zip.putNextEntry(ZipEntry(name))
                zip.write(body.toByteArray(Charsets.ISO_8859_1))
                zip.closeEntry()
            }
        }
    }

    private fun marked(kind: String) = "junk\u0000DDPROF_BUILD_KIND=$kind\u0000tail"

    // ZipOutputStream rejects duplicate names: write a same-length placeholder name, then
    // rename it in place, so offsets and CRCs stay valid.
    private fun jarWithDuplicate(name: String, firstKind: String, secondKind: String): File {
        val placeholder = name.dropLast(1) + "_"
        val file = jar(name to marked(firstKind), placeholder to marked(secondKind))
        val text = String(file.readBytes(), Charsets.ISO_8859_1).replace(placeholder, name)
        return file.apply { writeBytes(text.toByteArray(Charsets.ISO_8859_1)) }
    }

    @Test
    fun `jar with two library entries at one path fails whichever entry is production`() {
        val name = "META-INF/native-libs/linux-x64/libjavaProfiler.so"
        for ((first, second) in listOf("production" to "dev", "dev" to "production")) {
            val jar = jarWithDuplicate(name, first, second)
            assertEquals(2, java.util.zip.ZipFile(jar).use { zip -> zip.entries().asSequence().count { it.name == name } })
            val e = assertThrows<GradleException> { BuildKind.verifyProductionJar(jar) }
            assertTrue(e.message!!.contains("more than one entry at [$name]"), e.message)
        }
    }

    @Test
    fun `jar with production libraries passes and dSYM and debug entries are skipped`() {
        val jar = jar(
            "com/datadoghq/profiler/JavaProfiler.class" to "DDPROF_BUILD_KIND=dev",
            "META-INF/native-libs/linux-x64/libjavaProfiler.so" to marked("production"),
            "META-INF/native-libs/linux-x64/libjavaProfiler.so.debug" to "no marker",
            "META-INF/native-libs/macos-arm64/libjavaProfiler.dylib" to marked("production"),
            "META-INF/native-libs/macos-arm64/libjavaProfiler.dylib.dSYM/Contents/Resources/DWARF/libjavaProfiler.dylib" to "no marker",
        )
        assertEquals(
            listOf("META-INF/native-libs/linux-x64/libjavaProfiler.so", "META-INF/native-libs/macos-arm64/libjavaProfiler.dylib"),
            BuildKind.verifyProductionJar(jar),
        )
    }

    @Test
    fun `jar with one non-production library fails and names the entry`() {
        val jar = jar(
            "META-INF/native-libs/linux-x64/libjavaProfiler.so" to marked("production"),
            "META-INF/native-libs/linux-arm64/libjavaProfiler.so" to marked("fault-injection"),
        )
        val e = assertThrows<GradleException> { BuildKind.verifyProductionJar(jar) }
        assertTrue(e.message!!.contains("!/META-INF/native-libs/linux-arm64/libjavaProfiler.so is a 'fault-injection' build"), e.message)
    }

    @Test
    fun `jar library without a marker fails`() {
        val jar = jar("META-INF/native-libs/linux-x64/libjavaProfiler.so" to "no marker")
        val e = assertThrows<GradleException> { BuildKind.verifyProductionJar(jar) }
        assertTrue(e.message!!.contains("carries no DDPROF_BUILD_KIND= marker"), e.message)
    }

    @Test
    fun `jar without a native library fails`() {
        val jar = jar(
            "com/datadoghq/profiler/JavaProfiler.class" to "classes",
            "META-INF/native-libs/linux-x64/libjavaProfiler.so.debug" to marked("production"),
        )
        val e = assertThrows<GradleException> { BuildKind.verifyProductionJar(jar) }
        assertTrue(e.message!!.contains("holds no .so or .dylib"), e.message)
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
