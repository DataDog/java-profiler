/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.native

import com.datadoghq.native.config.ConfigurationPresets
import com.datadoghq.native.model.Architecture
import com.datadoghq.native.model.BuildConfiguration
import com.datadoghq.native.model.Platform
import com.datadoghq.native.tasks.NativeCompileTask
import com.datadoghq.native.tasks.NativeLinkTask
import com.datadoghq.native.util.BuildKind
import com.datadoghq.native.util.PlatformUtils
import org.gradle.api.Plugin
import org.gradle.api.Project

/**
 * Gradle plugin that provides native C++ build configuration management.
 *
 * This plugin:
 * 1. Creates a `nativeBuild` extension for configuring build configurations
 * 2. Automatically generates compile, link, and assemble tasks for each configuration
 * 3. Provides standard configuration presets (release, debug, asan, tsan, fuzzer)
 * 4. Handles platform-specific compiler and linker flags
 *
 * Usage example:
 * ```
 * plugins {
 *     id("com.datadoghq.native-build")
 * }
 *
 * nativeBuild {
 *     buildConfigurations {
 *         register("release") {
 *             platform.set(Platform.LINUX)
 *             architecture.set(Architecture.X64)
 *             compilerArgs.set(listOf("-O3", "-DNDEBUG"))
 *         }
 *     }
 * }
 * ```
 */
class NativeBuildPlugin : Plugin<Project> {
    override fun apply(project: Project) {
        // Create the extension
        val extension = project.extensions.create(
            "nativeBuild",
            NativeBuildExtension::class.java,
            project,
            project.objects
        )

        // Setup standard configurations after project evaluation
        project.afterEvaluate {
            setupStandardConfigurations(project, extension)
            createTasks(project, extension)
        }
    }

    private fun setupStandardConfigurations(project: Project, extension: NativeBuildExtension) {
        ConfigurationPresets.setupStandardConfigurations(extension, project)
    }

    private fun createTasks(project: Project, extension: NativeBuildExtension) {
        val currentPlatform = PlatformUtils.currentPlatform
        val currentArch = PlatformUtils.currentArchitecture

        // Get active configurations for current platform
        val activeConfigs = extension.getActiveConfigurations(currentPlatform, currentArch)

        project.logger.lifecycle("Active configurations: ${activeConfigs.map { it.name }.joinToString(", ")}")

        // Create tasks for each active configuration
        activeConfigs.forEach { config ->
            createConfigurationTasks(project, extension, config)
        }

        // Create aggregation tasks
        createAggregationTasks(project, activeConfigs)
    }

    private fun createConfigurationTasks(
        project: Project,
        extension: NativeBuildExtension,
        config: BuildConfiguration
    ) {
        val configName = config.capitalizedName()
        val platform = config.platform.get()
        val arch = config.architecture.get()

        // Define paths
        val objDir = project.file("build/obj/main/${config.name}")
        val libDir = project.file("build/lib/main/${config.name}/$platform/$arch")
        val libName = "libjavaProfiler.${PlatformUtils.sharedLibExtension()}"
        val outputLib = project.file("$libDir/$libName")

        // Create compile task
        val compileTask = project.tasks.register("compile$configName", NativeCompileTask::class.java) {
            group = "build"
            description = "Compiles C++ sources for ${config.name} configuration"

            // Find compiler
            val compilerPath = findCompiler(project)
            compiler.set(compilerPath)
            compilerArgs.set(config.compilerArgs.get())

            // Set sources - default to src/main/cpp
            val srcDirs = extension.cppSourceDirs.get()
            sources.from(srcDirs.map { dir ->
                project.fileTree(dir) {
                    include("**/*.cpp", "**/*.cc", "**/*.c")
                }
            })

            // Set includes - default + JNI
            val includeList = extension.includeDirectories.get().toMutableList()
            includeList.addAll(PlatformUtils.jniIncludePaths())
            includes.from(includeList)

            objectFileDir.set(objDir)
        }

        // Create link task
        val linkTask = project.tasks.register("link$configName", NativeLinkTask::class.java) {
            group = "build"
            description = "Links ${config.name} shared library"
            dependsOn(compileTask)

            val compilerPath = findCompiler(project)
            linker.set(compilerPath)
            linkerArgs.set(config.linkerArgs.get())
            objectFiles.from(project.fileTree(objDir) {
                include("*.o")
            })
            outputFile.set(outputLib)

            // Enable debug symbol extraction for release builds
            if (config.name == "release") {
                extractDebugSymbols.set(true)
                stripSymbols.set(true)
                debugSymbolsDir.set(project.file("$libDir/debug"))
            }
        }

        // The release library is the one production ships; check that the build-kind
        // marker survived stripping and matches the defines it was compiled with.
        val verifyTask = if (config.name == "release") {
            BuildKind.registerLibraryCheck(
                project, configName, project.provider { outputLib },
                BuildKind.expectedKind(config.compilerArgs.get()), linkTask
            )
        } else {
            null
        }

        // Create assemble task
        project.tasks.register("assemble$configName") {
            group = "build"
            description = "Assembles ${config.name} configuration"
            dependsOn(linkTask)
            if (verifyTask != null) dependsOn(verifyTask)
        }

        project.logger.debug("Created tasks for configuration: ${config.name}")
    }

    private fun findCompiler(project: Project): String = PlatformUtils.findCompiler(project)

    private fun createAggregationTasks(
        project: Project,
        activeConfigs: List<BuildConfiguration>
    ) {
        // Create assembleAll task that depends on all assemble tasks
        project.tasks.register("assembleAll") {
            group = "build"
            description = "Assembles all active build configurations"
            // Depend on all individual assemble tasks
            activeConfigs.forEach { config ->
                val configName = config.capitalizedName()
                dependsOn("assemble$configName")
            }
        }

        project.logger.lifecycle("Created assembleAll task")
    }
}
