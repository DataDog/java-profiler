/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.native.util

import org.gradle.api.GradleException
import org.gradle.api.Project
import org.gradle.api.Task
import org.gradle.api.provider.Provider
import org.gradle.api.publish.maven.tasks.AbstractPublishToMaven
import org.gradle.api.publish.maven.tasks.PublishToMavenLocal
import org.gradle.api.tasks.TaskProvider
import java.io.File

/**
 * The production-build gate. Every libjavaProfiler embeds one `DDPROF_BUILD_KIND=<kind>`
 * string (`buildKind.cpp`); only a library that proves it is `production` may be packaged
 * from `-Pwith-libs`, and the publish tasks need `-PproductionBuild`.
 */
object BuildKind {
    const val PRODUCTION_PROPERTY = "productionBuild"
    const val FAULT_INJECTION_PROPERTY = "enableFaultInjection"
    const val SAMPLER_PERF_PROPERTY = "enableSamplerPerf"
    const val ALLOW_NON_PRODUCTION_PUBLISH_PROPERTY = "allowNonProductionPublish"

    const val PRODUCTION_DEFINE = "-D__PRODUCTION_BUILD__"
    const val FAULT_INJECTION_DEFINE = "-D__FAULT_INJECTION__"
    const val SAMPLER_PERF_DEFINE = "-D__SAMPLER_PERF__"

    const val PRODUCTION = "production"
    const val MARKER_PREFIX = "DDPROF_BUILD_KIND="

    // Longer than any kind buildKind.cpp writes; a marker without a NUL within it is malformed.
    private const val MAX_KIND_LENGTH = 64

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

    /** Every `DDPROF_BUILD_KIND=` marker in [file], in file order, as the kind text up to its NUL. */
    fun scan(file: File): List<String> {
        val bytes = file.readBytes()
        val prefix = MARKER_PREFIX.toByteArray(Charsets.US_ASCII)
        val kinds = mutableListOf<String>()
        var i = indexOf(bytes, prefix, 0)
        while (i >= 0) {
            val start = i + prefix.size
            var end = start
            while (end < bytes.size && end - start < MAX_KIND_LENGTH && bytes[end] != 0.toByte()) end++
            kinds += String(bytes, start, end - start, Charsets.ISO_8859_1)
            i = indexOf(bytes, prefix, start)
        }
        return kinds
    }

    /** Throws unless [file] carries exactly one marker and it is [expected]. */
    fun verifyLibrary(file: File, expected: String) {
        val kinds = scan(file)
        when {
            kinds.isEmpty() -> throw GradleException("$file carries no $MARKER_PREFIX marker; expected $expected")
            kinds.size > 1 -> throw GradleException("$file carries ${kinds.size} $MARKER_PREFIX markers $kinds; expected one")
            kinds[0] != expected -> throw GradleException("$file is a '${kinds[0]}' build; expected '$expected'")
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
