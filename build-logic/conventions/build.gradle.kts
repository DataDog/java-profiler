// Copyright 2026, Datadog, Inc.

plugins {
    `kotlin-dsl`
}

repositories {
    val mavenRepositoryProxy = providers.gradleProperty("mavenRepositoryProxy").orNull
    if (mavenRepositoryProxy != null) {
        maven { url = uri(mavenRepositoryProxy) }
    }
    gradlePluginPortal()
    mavenCentral()
}

dependencies {
    implementation("org.jetbrains.kotlin:kotlin-stdlib")
    implementation("com.diffplug.spotless:spotless-plugin-gradle:8.12.0")

    testImplementation(gradleTestKit())
    testImplementation("org.junit.jupiter:junit-jupiter-api:6.1.3")
    testRuntimeOnly("org.junit.jupiter:junit-jupiter-engine:6.1.3")
    testRuntimeOnly("org.junit.platform:junit-platform-launcher:6.1.3")
}

tasks.test {
    useJUnitPlatform()
    // ProductionBuildGuardTest compiles ddprof-lib's feature TUs; track them as inputs.
    val cppSourceDir = layout.projectDirectory.dir("../../ddprof-lib/src/main/cpp").asFile.canonicalFile
    inputs.dir(cppSourceDir).withPropertyName("cppSourceDir").withPathSensitivity(PathSensitivity.RELATIVE)
    systemProperty("ddprof.cppSourceDir", cppSourceDir.path)
    // ProductionBuildGuardTest picks its compiler as the native build does (PlatformUtils.findCompiler).
    val forcedCompiler = findProperty("native.forceCompiler") as String?
    if (forcedCompiler != null) systemProperty("ddprof.forceCompiler", forcedCompiler)
}

gradlePlugin {
    plugins {
        create("nativeBuild") {
            id = "com.datadoghq.native-build"
            implementationClass = "com.datadoghq.native.NativeBuildPlugin"
        }
        create("nativeRoot") {
            id = "com.datadoghq.native-root"
            implementationClass = "com.datadoghq.native.RootProjectPlugin"
        }
        create("gtest") {
            id = "com.datadoghq.gtest"
            implementationClass = "com.datadoghq.native.gtest.GtestPlugin"
        }
        create("scanbuild") {
            id = "com.datadoghq.scanbuild"
            implementationClass = "com.datadoghq.native.scanbuild.ScanBuildPlugin"
        }
        create("profilerTest") {
            id = "com.datadoghq.profiler-test"
            implementationClass = "com.datadoghq.profiler.ProfilerTestPlugin"
        }
        create("spotlessConvention") {
            id = "com.datadoghq.spotless-convention"
            implementationClass = "com.datadoghq.profiler.SpotlessConventionPlugin"
        }
        create("javaConventions") {
            id = "com.datadoghq.java-conventions"
            implementationClass = "com.datadoghq.profiler.JavaConventionsPlugin"
        }
        create("fuzzTargets") {
            id = "com.datadoghq.fuzz-targets"
            implementationClass = "com.datadoghq.native.fuzz.FuzzTargetsPlugin"
        }
        create("simpleNativeLib") {
            id = "com.datadoghq.simple-native-lib"
            implementationClass = "com.datadoghq.native.SimpleNativeLibPlugin"
        }
        create("versionedSources") {
            id = "com.datadoghq.versioned-sources"
            implementationClass = "com.datadoghq.java.versionedsources.VersionedSourcesPlugin"
        }
    }
}
