// Copyright 2026, Datadog, Inc.

package com.datadoghq.native.util

import org.gradle.testkit.runner.BuildResult
import org.gradle.testkit.runner.GradleRunner
import org.gradle.testkit.runner.TaskOutcome
import org.junit.jupiter.api.Assertions.assertEquals
import org.junit.jupiter.api.Assertions.assertFalse
import org.junit.jupiter.api.Assertions.assertNull
import org.junit.jupiter.api.Assertions.assertTrue
import org.junit.jupiter.api.Test
import org.junit.jupiter.api.io.TempDir
import java.io.File

/** Runs the build-kind gates in fixture builds, the way ddprof-lib wires them. */
class BuildKindWiringTest {

    @TempDir
    lateinit var dir: File

    private fun write(path: String, content: String) {
        dir.resolve(path).apply { parentFile.mkdirs(); writeText(content) }
    }

    private fun lib(path: String, kind: String) = write(path, "junk\u0000DDPROF_BUILD_KIND=$kind\u0000tail")

    private fun run(vararg args: String, fail: Boolean): BuildResult {
        val runner = GradleRunner.create()
            .withProjectDir(dir)
            .withPluginClasspath()
            .withArguments(*args, "--stacktrace", "--max-workers=2", "--no-build-cache")
        return if (fail) runner.buildAndFail() else runner.build()
    }

    private fun nativeBuildFixture() {
        write("settings.gradle.kts", "rootProject.name = \"flags-test\"\n")
        write("build.gradle.kts", "plugins { id(\"com.datadoghq.native-build\") }\n")
    }

    @Test
    fun `production build with fault injection fails at configuration`() {
        nativeBuildFixture()
        val r = run("help", "-PproductionBuild", "-PenableFaultInjection", fail = true)
        assertTrue(r.output.contains("-PproductionBuild cannot be combined with -PenableFaultInjection"), r.output)
    }

    @Test
    fun `production build with sampler perf fails at configuration`() {
        nativeBuildFixture()
        val r = run("help", "-PproductionBuild", "-PenableSamplerPerf", fail = true)
        assertTrue(r.output.contains("-PproductionBuild cannot be combined with -PenableSamplerPerf"), r.output)
    }

    @Test
    fun `assembleRelease verifies the linked library's build kind`() {
        nativeBuildFixture()
        val r = run("assembleRelease", "-m", "-PproductionBuild", fail = false)
        assertTrue(r.output.contains(":verifyReleaseBuildKind SKIPPED"), r.output)
        assertTrue(r.output.indexOf(":linkRelease ") < r.output.indexOf(":verifyReleaseBuildKind "), r.output)
    }

    // A stand-in link task writes the library, so the check's doLast runs on a real file.
    private fun libraryCheckFixture(kind: String) {
        write("settings.gradle.kts", "rootProject.name = \"check-test\"\n")
        write(
            "build.gradle.kts",
            """
            import com.datadoghq.native.util.BuildKind
            plugins { id("com.datadoghq.native-build") apply false }
            val lib = layout.buildDirectory.file("lib/libjavaProfiler.so")
            val linkRelease by tasks.registering {
              outputs.file(lib)
              doLast { lib.get().asFile.writeText("junk\u0000DDPROF_BUILD_KIND=$kind\u0000tail") }
            }
            BuildKind.registerLibraryCheck(project, "Release", lib.map { it.asFile }, "production", linkRelease)
            """.trimIndent() + "\n"
        )
    }

    @Test
    fun `verifyReleaseBuildKind accepts a library with the expected kind`() {
        libraryCheckFixture("production")
        val r = run("verifyReleaseBuildKind", fail = false)
        assertEquals(TaskOutcome.SUCCESS, r.task(":verifyReleaseBuildKind")?.outcome)
        assertTrue(r.output.contains("libjavaProfiler.so: DDPROF_BUILD_KIND=production"), r.output)
    }

    @Test
    fun `verifyReleaseBuildKind fails on a library of another kind`() {
        libraryCheckFixture("dev")
        val r = run("verifyReleaseBuildKind", fail = true)
        assertEquals(TaskOutcome.FAILED, r.task(":verifyReleaseBuildKind")?.outcome)
        assertTrue(r.output.contains("is a 'dev' build; expected 'production'"), r.output)
    }

    private fun externalLibsFixture() {
        write("settings.gradle.kts", "rootProject.name = \"libs-test\"\n")
        write(
            "build.gradle.kts",
            """
            import com.datadoghq.native.util.BuildKind
            plugins { id("com.datadoghq.native-build") apply false }
            BuildKind.registerExternalLibsCopy(project, layout.buildDirectory.dir("out"))
            """.trimIndent() + "\n"
        )
    }

    @Test
    fun `copyExternalLibs packages production libraries`() {
        externalLibsFixture()
        lib("libs/linux-x64/libjavaProfiler.so", "production")
        lib("libs/linux-arm64/libjavaProfiler.so", "production")
        write("libs/linux-x64/libjavaProfiler.so.debug", "no marker")
        val r = run("copyExternalLibs", "-Pwith-libs=libs", fail = false)
        assertEquals(TaskOutcome.SUCCESS, r.task(":verifyExternalLibsBuildKind")?.outcome)
        assertEquals(TaskOutcome.SUCCESS, r.task(":copyExternalLibs")?.outcome)
        assertTrue(dir.resolve("build/out/linux-arm64/libjavaProfiler.so").isFile)
        assertTrue(dir.resolve("build/out/linux-x64/libjavaProfiler.so.debug").isFile)
        assertTrue(r.output.contains("linux-arm64/libjavaProfiler.so: DDPROF_BUILD_KIND=production"), r.output)
    }

    @Test
    fun `copyExternalLibs refuses a non-production library before copying`() {
        externalLibsFixture()
        lib("libs/linux-x64/libjavaProfiler.so", "production")
        lib("libs/linux-arm64/libjavaProfiler.so", "fault-injection")
        val r = run("copyExternalLibs", "-Pwith-libs=libs", fail = true)
        assertEquals(TaskOutcome.FAILED, r.task(":verifyExternalLibsBuildKind")?.outcome)
        assertNull(r.task(":copyExternalLibs"), "copyExternalLibs must not run")
        assertFalse(dir.resolve("build/out").exists())
        assertTrue(r.output.contains("'fault-injection' build"), r.output)
    }

    @Test
    fun `copyExternalLibs without with-libs copies nothing and leaves its directory alone`() {
        externalLibsFixture()
        lib("build/out/linux-x64/libjavaProfiler.so", "dev")
        val r = run("copyExternalLibs", fail = false)
        assertEquals(TaskOutcome.NO_SOURCE, r.task(":copyExternalLibs")?.outcome)
        assertNull(r.task(":verifyExternalLibsBuildKind"), "no gate without -Pwith-libs")
        assertTrue(dir.resolve("build/out/linux-x64/libjavaProfiler.so").isFile)
    }

    // Mirrors ddprof-lib: copyExternalLibs syncs -Pwith-libs into the classes directory, and the
    // jars package that directory plus the native build's own output directory.
    private fun jarFixture() {
        write("settings.gradle.kts", "rootProject.name = \"jar-test\"\n")
        write(
            "build.gradle.kts",
            """
            import com.datadoghq.native.util.BuildKind
            plugins { id("com.datadoghq.native-build") apply false }
            val copyExternalLibs = BuildKind.registerExternalLibsCopy(project, layout.buildDirectory.dir("classes/META-INF/native-libs"))
            fun jar(name: String, compilesProduction: Boolean) {
              val task = tasks.register<Jar>("assemble${'$'}{name}Jar") {
                dependsOn(copyExternalLibs)
                from(layout.buildDirectory.dir("classes"))
                from(layout.buildDirectory.dir("native"))
                archiveFileName.set("${'$'}name.jar")
                destinationDirectory.set(layout.buildDirectory.dir("jars"))
              }
              BuildKind.registerJarGate(project, task, compilesProduction)
            }
            jar("Release", true)
            jar("Debug", false)
            """.trimIndent() + "\n"
        )
    }

    private fun jarEntries(name: String) = java.util.zip.ZipFile(dir.resolve("build/jars/$name.jar")).use { zip ->
        zip.entries().asSequence().map { it.name }.toList()
    }

    @Test
    fun `production jar of production libraries assembles`() {
        jarFixture()
        lib("libs/linux-x64/libjavaProfiler.so", "production")
        val r = run("assembleReleaseJar", "-PproductionBuild", "-Pwith-libs=libs", fail = false)
        assertEquals(TaskOutcome.SUCCESS, r.task(":assembleReleaseJar")?.outcome)
        assertTrue(dir.resolve("build/jars/Release.jar").isFile)
    }

    // .gitlab/scripts/build.sh: the release jar packages its own production library, no -Pwith-libs.
    @Test
    fun `production release jar of its own native output assembles without prebuilt libraries`() {
        jarFixture()
        lib("build/native/META-INF/native-libs/linux-x64/libjavaProfiler.so", "production")
        val r = run("assembleReleaseJar", "-PproductionBuild", fail = false)
        assertEquals(TaskOutcome.SUCCESS, r.task(":assembleReleaseJar")?.outcome)
    }

    @Test
    fun `production jar drops a production library that an earlier with-libs run copied`() {
        jarFixture()
        write("build/classes/com/example/A.class", "classes")
        lib("libs-a/linux-arm64/libjavaProfiler.so", "production")
        run("copyExternalLibs", "-Pwith-libs=libs-a", fail = false)
        assertTrue(dir.resolve("build/classes/META-INF/native-libs/linux-arm64/libjavaProfiler.so").isFile)
        lib("libs-b/linux-x64/libjavaProfiler.so", "production")
        val r = run("assembleReleaseJar", "-PproductionBuild", "-Pwith-libs=libs-b", fail = false)
        assertEquals(TaskOutcome.SUCCESS, r.task(":assembleReleaseJar")?.outcome)
        val entries = jarEntries("Release")
        assertTrue("META-INF/native-libs/linux-x64/libjavaProfiler.so" in entries, entries.toString())
        assertFalse(entries.any { it.contains("linux-arm64") }, entries.toString())
        assertTrue("com/example/A.class" in entries, "the sync must leave the rest of the classes directory alone")
    }

    // Under -Pskip-native, a library an earlier build left in the native output directory is packaged too.
    @Test
    fun `production jar refuses a stale non-production library in the native output directory`() {
        jarFixture()
        lib("libs/linux-x64/libjavaProfiler.so", "production")
        lib("build/native/META-INF/native-libs/macos-arm64/libjavaProfiler.dylib", "fault-injection")
        val r = run("assembleReleaseJar", "-PproductionBuild", "-Pwith-libs=libs", fail = true)
        assertEquals(TaskOutcome.FAILED, r.task(":assembleReleaseJar")?.outcome)
        assertTrue(r.output.contains("macos-arm64/libjavaProfiler.dylib is a 'fault-injection' build"), r.output)
        assertFalse(dir.resolve("build/jars/Release.jar").exists(), "a jar that fails the scan must be deleted")
    }

    @Test
    fun `production jar without a native library fails`() {
        jarFixture()
        write("build/classes/com/example/A.class", "classes")
        val r = run("assembleReleaseJar", "-PproductionBuild", fail = true)
        assertEquals(TaskOutcome.FAILED, r.task(":assembleReleaseJar")?.outcome)
        assertTrue(r.output.contains("holds no .so or .dylib"), r.output)
    }

    @Test
    fun `jar built without productionBuild is rebuilt and scanned once the flag is set`() {
        jarFixture()
        lib("build/native/META-INF/native-libs/linux-x64/libjavaProfiler.so", "dev")
        val dev = run("assembleReleaseJar", fail = false)
        assertEquals(TaskOutcome.SUCCESS, dev.task(":assembleReleaseJar")?.outcome)
        val r = run("assembleReleaseJar", "-PproductionBuild", fail = true)
        assertEquals(TaskOutcome.FAILED, r.task(":assembleReleaseJar")?.outcome)
        assertTrue(r.output.contains("is a 'dev' build"), r.output)
    }

    @Test
    fun `non-release production jar without prebuilt libraries fails before any task runs`() {
        jarFixture()
        lib("libs/linux-x64/libjavaProfiler.so", "production")
        for (args in listOf(arrayOf<String>(), arrayOf("-Pwith-libs=libs"), arrayOf("-Pskip-native"))) {
            val r = run("assembleDebugJar", "-PproductionBuild", *args, fail = true)
            assertTrue(r.output.contains(":assembleDebugJar under -PproductionBuild"), r.output)
            assertTrue(r.output.contains("needs -Pskip-native -Pwith-libs=<dir>"), r.output)
            assertTrue(r.tasks.isEmpty(), "no task may run: ${r.tasks}")
        }
    }

    @Test
    fun `non-release production jar of prebuilt libraries assembles`() {
        jarFixture()
        lib("libs/linux-x64/libjavaProfiler.so", "production")
        val r = run("assembleDebugJar", "-PproductionBuild", "-Pskip-native", "-Pwith-libs=libs", fail = false)
        assertEquals(TaskOutcome.SUCCESS, r.task(":assembleDebugJar")?.outcome)
    }

    private fun publishFixture() {
        write("settings.gradle.kts", "rootProject.name = \"publish-test\"\n")
        write(
            "build.gradle.kts",
            """
            import com.datadoghq.native.util.BuildKind
            plugins { java; `maven-publish`; id("com.datadoghq.native-build") apply false }
            group = "com.example"
            version = "1.0"
            publishing {
              publications { create<MavenPublication>("lib") { from(components["java"]) } }
              repositories { maven { name = "remote"; url = uri(layout.buildDirectory.dir("repo")) } }
            }
            BuildKind.registerPublishGate(project)
            """.trimIndent() + "\n"
        )
    }

    // -m (dry run) builds the task graph, so the gate fires, without writing to ~/.m2.
    @Test
    fun `publishToMavenLocal fails without productionBuild`() {
        publishFixture()
        val r = run("publishToMavenLocal", "-m", fail = true)
        assertTrue(r.output.contains("requires -PproductionBuild"), r.output)
    }

    @Test
    fun `publishToMavenLocal passes with the opt-out`() {
        publishFixture()
        val r = run("publishToMavenLocal", "-m", "-PallowNonProductionPublish", fail = false)
        assertTrue(r.output.contains("Publishing a non-production build to Maven local"), r.output)
    }

    @Test
    fun `remote publish ignores the opt-out`() {
        publishFixture()
        val r = run("publishAllPublicationsToRemoteRepository", "-m", "-PallowNonProductionPublish", fail = true)
        assertTrue(r.output.contains("requires -PproductionBuild"), r.output)
    }

    @Test
    fun `remote publish passes with productionBuild`() {
        publishFixture()
        val r = run("publishAllPublicationsToRemoteRepository", "-m", "-PproductionBuild", fail = false)
        assertFalse(r.output.contains("requires -PproductionBuild"), r.output)
    }
}
