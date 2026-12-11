/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "buildKind.h"

// Keep in sync with BuildKind.expectedKind in build-logic: a test-only feature wins
// over __PRODUCTION_BUILD__, so an instrumented library never reads as production.
#if defined(__FAULT_INJECTION__) && defined(__SAMPLER_PERF__)
#define DDPROF_BUILD_KIND "fault-injection+sampler-perf"
#elif defined(__FAULT_INJECTION__)
#define DDPROF_BUILD_KIND "fault-injection"
#elif defined(__SAMPLER_PERF__)
#define DDPROF_BUILD_KIND "sampler-perf"
#elif defined(__PRODUCTION_BUILD__)
#define DDPROF_BUILD_KIND "production"
#else
#define DDPROF_BUILD_KIND "dev"
#endif

// The gate counts markers, so this array must be the only place the full prefix appears.
// Profiler::start() logs it, which keeps it alive through --gc-sections and stripping.
static const char BUILD_KIND_MARKER[] = "DDPROF_BUILD_KIND=" DDPROF_BUILD_KIND;

const char *buildKindMarker() { return BUILD_KIND_MARKER; }
