/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _BUILDKIND_H
#define _BUILDKIND_H

// The "DDPROF_BUILD_KIND=<kind>" string embedded once in the library. The packaging
// and publish gate (build-logic BuildKind.kt) accepts only kind "production".
const char *buildKindMarker();

#endif // _BUILDKIND_H
