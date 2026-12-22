/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.native.util

import com.datadoghq.native.model.BuildConfiguration
import org.gradle.api.GradleException
import org.gradle.api.Project
import org.gradle.api.Task
import org.gradle.api.provider.Provider
import org.gradle.api.publish.maven.tasks.AbstractPublishToMaven
import org.gradle.api.publish.maven.tasks.PublishToMavenLocal
import org.gradle.api.tasks.Delete
import org.gradle.api.tasks.Sync
import org.gradle.api.tasks.TaskProvider
import org.gradle.jvm.tasks.Jar
import java.io.File
import java.util.zip.ZipFile

/**
 * The production-build gate. Every libjavaProfiler embeds one `DDPROF_BUILD_KIND=<kind>`
 * string (`buildKind.cpp`); only a library that proves it is `production` may be packaged
 * from `-Pwith-libs`, the publish tasks need `-PproductionBuild`, and under that flag every
 * publishable jar must hold only production libraries.
 */
object BuildKind {
    const val PRODUCTION_PROPERTY = "productionBuild"
    const val FAULT_INJECTION_PROPERTY = "enableFaultInjection"
    const val SAMPLER_PERF_PROPERTY = "enableSamplerPerf"
    const val ALLOW_NON_PRODUCTION_PUBLISH_PROPERTY = "allowNonProductionPublish"
    const val WITH_LIBS_PROPERTY = "with-libs"

    const val PRODUCTION_DEFINE = "-D__PRODUCTION_BUILD__"
    const val FAULT_INJECTION_DEFINE = "-D__FAULT_INJECTION__"
    const val SAMPLER_PERF_DEFINE = "-D__SAMPLER_PERF__"

    const val PRODUCTION = "production"
    const val MARKER_PREFIX = "DDPROF_BUILD_KIND="

    // Longer than any kind buildKind.cpp writes; a marker without a NUL within it is malformed.
    private const val MAX_KIND_LENGTH = 64

    /** What [scan] reports for a marker without a NUL terminator; never a valid kind. */
    const val UNTERMINATED = "<unterminated>"

    /** Throws if `-PproductionBuild` is combined with a test-only feature flag, naming that flag. */
    fun checkFlags(production: Boolean, faultInjection: Boolean, samplerPerf: Boolean) {
        if (!production) return
        val conflicts = listOfNotNull(
            if (faultInjection) "-P$FAULT_INJECTION_PROPERTY" else null,
            if (samplerPerf) "-P$SAMPLER_PERF_PROPERTY" else null,
        )
        if (conflicts.isNotEmpty()) {
            throw GradleException(
                "-P$PRODUCTION_PROPERTY cannot be combined with ${conflicts.joinToString(" or ")}: " +
                    "test-only native features must not reach a production build"
            )
        }
    }

    /** The kind `buildKind.cpp` writes for a TU compiled with [compilerArgs]; keep in sync with it. */
    fun expectedKind(compilerArgs: List<String>): String {
        val faultInjection = FAULT_INJECTION_DEFINE in compilerArgs
        val samplerPerf = SAMPLER_PERF_DEFINE in compilerArgs
        return when {
            faultInjection && samplerPerf -> "fault-injection+sampler-perf"
            faultInjection -> "fault-injection"
            samplerPerf -> "sampler-perf"
            PRODUCTION_DEFINE in compilerArgs -> PRODUCTION
            else -> "dev"
        }
    }

    /**
     * Every `DDPROF_BUILD_KIND=` marker in [bytes], in order, as the kind text up to its NUL. A
     * marker with no NUL within [MAX_KIND_LENGTH] bytes, or before the end, reads as [UNTERMINATED].
     */
    fun scan(bytes: ByteArray): List<String> {
        val prefix = MARKER_PREFIX.toByteArray(Charsets.US_ASCII)
        val kinds = mutableListOf<String>()
        var i = indexOf(bytes, prefix, 0)
        while (i >= 0) {
            val start = i + prefix.size
            var end = start
            while (end < bytes.size && end - start < MAX_KIND_LENGTH && bytes[end] != 0.toByte()) end++
            val terminated = end < bytes.size && bytes[end] == 0.toByte()
            kinds += if (terminated) String(bytes, start, end - start, Charsets.ISO_8859_1) else UNTERMINATED
            i = indexOf(bytes, prefix, start)
        }
        return kinds
    }

    fun scan(file: File): List<String> = scan(file.readBytes())

    /** Throws unless [file] carries exactly one marker and it is [expected]. */
    fun verifyLibrary(file: File, expected: String) = verifyKinds(file.path, scan(file), expected)

    private fun verifyKinds(name: String, kinds: List<String>, expected: String) {
        when {
            kinds.isEmpty() -> throw GradleException("$name carries no $MARKER_PREFIX marker; expected $expected")
            kinds.size > 1 -> throw GradleException("$name carries ${kinds.size} $MARKER_PREFIX markers $kinds; expected one")
            kinds[0] == UNTERMINATED -> throw GradleException("$name carries a $MARKER_PREFIX marker with no NUL terminator")
            kinds[0] != expected -> throw GradleException("$name is a '${kinds[0]}' build; expected '$expected'")
        }
    }

    /**
     * The shared libraries `copyExternalLibs` packages from [dir]: every `.so`/`.dylib`. A `.dSYM`
     * bundle holds DWARF files named `*.dylib` and `.debug` files carry no `.rodata`; both are skipped.
     */
    fun librariesIn(dir: File): List<File> = dir.walkTopDown()
        .onEnter { !it.name.endsWith(".dSYM") }
        .filter { it.isFile && (it.name.endsWith(".so") || it.name.endsWith(".dylib")) }
        .sortedBy { it.path }
        .toList()

    /**
     * Throws unless [dir] holds at least one library and every library in it is a production
     * build. Returns the libraries it checked.
     */
    fun verifyProductionLibs(dir: File): List<File> {
        val libs = librariesIn(dir)
        if (libs.isEmpty()) {
            throw GradleException("No .so or .dylib found under $dir; refusing to package it")
        }
        libs.forEach { verifyLibrary(it, PRODUCTION) }
        return libs
    }

    /**
     * Registers `verifyExternalLibsBuildKind`, which runs [verifyProductionLibs] on [libsDir], and
     * makes [copy] depend on it, so nothing from [libsDir] is packaged unless the check passes.
     */
    fun registerExternalLibsGate(project: Project, copy: TaskProvider<out Task>, libsDir: File): TaskProvider<Task> {
        val verify = project.tasks.register("verifyExternalLibsBuildKind") {
            group = "verification"
            description = "Verify that every library under -Pwith-libs is a production build"
            inputs.dir(libsDir)
            doLast {
                verifyProductionLibs(libsDir).forEach { logger.lifecycle("$it: $MARKER_PREFIX$PRODUCTION") }
            }
        }
        copy.configure { dependsOn(verify) }
        return verify
    }

    /**
     * Registers `copyExternalLibs`, which makes [destDir] hold exactly the `-Pwith-libs` libraries:
     * a [Sync] behind [registerExternalLibsGate], or, without the property, a [Delete] of [destDir].
     */
    fun registerExternalLibsCopy(project: Project, destDir: Any): TaskProvider<out Task> {
        val libs = project.findProperty(WITH_LIBS_PROPERTY) as String?
            ?: return project.tasks.register("copyExternalLibs", Delete::class.java) {
                description = "Delete the libraries an earlier -P$WITH_LIBS_PROPERTY build copied"
                delete(destDir)
            }
        val libsDir = externalLibsDir(project, libs)
        val copy = project.tasks.register("copyExternalLibs", Sync::class.java) {
            description = "Copy the -P$WITH_LIBS_PROPERTY libraries, replacing any earlier copy"
            from(libsDir) { include("**/*.so", "**/*.dylib", "**/*.debug", "**/*.dSYM/**") }
            into(destDir)
        }
        registerExternalLibsGate(project, copy, libsDir)
        return copy
    }

    /**
     * The directory `-Pwith-libs=`[value] names. Throws for a blank value, or for a directory that
     * holds the project, since the copy would then package the project's own build output.
     */
    private fun externalLibsDir(project: Project, value: String): File {
        if (value.isBlank()) throw GradleException("-P$WITH_LIBS_PROPERTY needs a directory of prebuilt libraries")
        val dir = project.file(value).canonicalFile
        if (project.projectDir.canonicalFile.startsWith(dir)) {
            throw GradleException(
                "-P$WITH_LIBS_PROPERTY=$value resolves to $dir, which contains the project directory " +
                    "${project.projectDir}; it must name the prebuilt libraries directory"
            )
        }
        return dir
    }

    /** Whether jar entry [name] is a native library: a `.so`/`.dylib` outside a `.dSYM` bundle. */
    private fun isJarLibrary(name: String): Boolean =
        (name.endsWith(".so") || name.endsWith(".dylib")) && !name.contains(".dSYM/")

    /**
     * Throws unless [jar] holds at least one native library, no two library entries share a path,
     * and every one carries exactly one `production` marker. Returns the entries it checked.
     */
    fun verifyProductionJar(jar: File): List<String> = ZipFile(jar).use { zip ->
        val libs = zip.entries().asSequence().filter { isJarLibrary(it.name) }.toList()
        if (libs.isEmpty()) {
            throw GradleException("$jar holds no .so or .dylib; a production jar must carry its native libraries")
        }
        // ZipFile.getInputStream resolves an entry by name, so a duplicate path would go unscanned.
        val duplicates = libs.groupingBy { it.name }.eachCount().filterValues { it > 1 }.keys
        if (duplicates.isNotEmpty()) {
            throw GradleException("$jar holds more than one entry at $duplicates; expected one library per path")
        }
        libs.forEach { entry ->
            val bytes = zip.getInputStream(entry).use { it.readBytes() }
            verifyKinds("$jar!/${entry.name}", scan(bytes), PRODUCTION)
        }
        libs.map { it.name }
    }

    /**
     * Whether this build compiles [config] as `production`: native code is not skipped, so no library
     * of an earlier build is packaged instead, and [config] gets `-D__PRODUCTION_BUILD__` alone.
     */
    private fun compilesProduction(project: Project, config: BuildConfiguration): Boolean =
        !PlatformUtils.isNativeSkipped(project) && expectedKind(config.compilerArgs.get()) == PRODUCTION

    /**
     * Under `-PproductionBuild`, the jar task of a publishable [config] scans its jar with
     * [verifyProductionJar] and deletes it on failure. Unless [compilesProduction], the build fails at
     * task-graph time if the jar is in it and `-Pskip-native -Pwith-libs` supplies no prebuilt libraries.
     */
    fun registerJarGate(project: Project, jarTask: TaskProvider<out Jar>, config: BuildConfiguration) {
        if (!project.hasProperty(PRODUCTION_PROPERTY) || !config.publishable.get()) return
        if (!compilesProduction(project, config)) {
            val prebuilt = PlatformUtils.isNativeSkipped(project) && project.hasProperty(WITH_LIBS_PROPERTY)
            project.gradle.taskGraph.whenReady {
                val jar = allTasks.firstOrNull { it.project == project && it.name == jarTask.name }
                if (jar != null && !prebuilt) {
                    throw GradleException(
                        "${jar.path} under -P$PRODUCTION_PROPERTY: this build compiles no production library for " +
                            "'${config.name}', so a production jar needs -Pskip-native -P$WITH_LIBS_PROPERTY=<dir>"
                    )
                }
            }
        }
        // Task actions are part of the up-to-date check, so a jar built without the flag is
        // rebuilt and scanned, never reused unscanned.
        jarTask.configure {
            doLast {
                val jar = archiveFile.get().asFile
                runCatching { verifyProductionJar(jar) }.onFailure { jar.delete(); throw it }
            }
        }
    }

    /** Registers `verify<Config>BuildKind`, which checks that [library] carries [expected]. */
    fun registerLibraryCheck(
        project: Project,
        configName: String,
        library: Provider<File>,
        expected: String,
        linkTask: TaskProvider<out Task>,
    ): TaskProvider<Task> = project.tasks.register("verify${configName}BuildKind") {
        group = "verification"
        description = "Verify that the linked $configName library carries $MARKER_PREFIX$expected"
        dependsOn(linkTask)
        inputs.file(library)
        doLast {
            verifyLibrary(library.get(), expected)
            logger.lifecycle("${library.get()}: $MARKER_PREFIX$expected")
        }
    }

    /**
     * Throws unless publishing [publishTasks] is allowed: they need `-PproductionBuild`, and
     * `-PallowNonProductionPublish` excuses its absence only when every task publishes to Maven local.
     */
    fun checkPublish(publishTasks: List<Task>, production: Boolean, allowNonProduction: Boolean) {
        if (production || publishTasks.isEmpty()) return
        if (allowNonProduction && publishTasks.all { it is PublishToMavenLocal }) return
        throw GradleException(
            "Publishing (${publishTasks.joinToString { it.path }}) requires -P$PRODUCTION_PROPERTY. " +
                "-P$ALLOW_NON_PRODUCTION_PUBLISH_PROPERTY permits publishToMavenLocal only."
        )
    }

    /** Applies [checkPublish] to the publish tasks of [project] once the task graph is known. */
    fun registerPublishGate(project: Project) {
        val production = project.hasProperty(PRODUCTION_PROPERTY)
        val allowNonProduction = project.hasProperty(ALLOW_NON_PRODUCTION_PUBLISH_PROPERTY)
        project.gradle.taskGraph.whenReady {
            val publishTasks = allTasks.filter { it.project == project && it is AbstractPublishToMaven }
            checkPublish(publishTasks, production, allowNonProduction)
            if (!production && publishTasks.isNotEmpty()) {
                project.logger.warn("Publishing a non-production build to Maven local (-P$ALLOW_NON_PRODUCTION_PUBLISH_PROPERTY)")
            }
        }
    }

    private fun indexOf(haystack: ByteArray, needle: ByteArray, from: Int): Int {
        outer@ for (i in from..haystack.size - needle.size) {
            for (j in needle.indices) {
                if (haystack[i + j] != needle[j]) continue@outer
            }
            return i
        }
        return -1
    }
}
