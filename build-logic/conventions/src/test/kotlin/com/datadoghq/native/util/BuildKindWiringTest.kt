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

    private fun externalLibsFixture() {
        write("settings.gradle.kts", "rootProject.name = \"libs-test\"\n")
        write(
            "build.gradle.kts",
            """
            import com.datadoghq.native.util.BuildKind
            plugins { id("com.datadoghq.native-build") apply false }
            val copyExternalLibs by tasks.registering(Copy::class) {
              from("libs") { include("**/*.so", "**/*.dylib", "**/*.debug") }
              into(layout.buildDirectory.dir("out"))
            }
            BuildKind.registerExternalLibsGate(project, copyExternalLibs, file("libs"))
            """.trimIndent() + "\n"
        )
    }

    @Test
    fun `copyExternalLibs packages production libraries`() {
        externalLibsFixture()
        lib("libs/linux-x64/libjavaProfiler.so", "production")
        lib("libs/linux-arm64/libjavaProfiler.so", "production")
        write("libs/linux-x64/libjavaProfiler.so.debug", "no marker")
        val r = run("copyExternalLibs", fail = false)
        assertEquals(TaskOutcome.SUCCESS, r.task(":verifyExternalLibsBuildKind")?.outcome)
        assertEquals(TaskOutcome.SUCCESS, r.task(":copyExternalLibs")?.outcome)
        assertTrue(dir.resolve("build/out/linux-arm64/libjavaProfiler.so").isFile)
        assertTrue(r.output.contains("linux-arm64/libjavaProfiler.so: DDPROF_BUILD_KIND=production"), r.output)
    }

    @Test
    fun `copyExternalLibs refuses a non-production library before copying`() {
        externalLibsFixture()
        lib("libs/linux-x64/libjavaProfiler.so", "production")
        lib("libs/linux-arm64/libjavaProfiler.so", "fault-injection")
        val r = run("copyExternalLibs", fail = true)
        assertEquals(TaskOutcome.FAILED, r.task(":verifyExternalLibsBuildKind")?.outcome)
        assertNull(r.task(":copyExternalLibs"), "copyExternalLibs must not run")
        assertFalse(dir.resolve("build/out").exists())
        assertTrue(r.output.contains("'fault-injection' build"), r.output)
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
