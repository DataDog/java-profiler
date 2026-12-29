/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _MEMORYACCESS_H
#define _MEMORYACCESS_H

// How an accessor reads memory that may fault. SAFE_ACCESS goes through SafeAccess
// and yields a fallback on a fault; DIRECT_ACCESS is a plain load, legal only inside
// a sigsetjmp window that recovers the fault (asserted in debug builds).
enum MemoryAccess : bool { DIRECT_ACCESS = false, SAFE_ACCESS = true };

#endif // _MEMORYACCESS_H
