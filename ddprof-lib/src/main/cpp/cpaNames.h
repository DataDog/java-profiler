/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _CPA_NAMES_H
#define _CPA_NAMES_H

#include "stringDictionary.h"

// CPA names may grow the shared context-value dictionary only up to this size, so they
// cannot use up the 1 << 16 entries that custom context attributes are allowed.
constexpr int CPA_NAME_DICT_LIMIT = 1 << 14;

// Encoding of a datadog.LogicalTask taskType/poolId, or 0 (a null reference) past the limit.
inline u32 internCpaName(StringDictionary *dict, const char *name, size_t length) {
  return dict->bounded_lookup(name, length, CPA_NAME_DICT_LIMIT);
}

#endif // _CPA_NAMES_H
