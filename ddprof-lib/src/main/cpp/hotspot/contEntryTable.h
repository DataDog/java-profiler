/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _HOTSPOT_CONTENTRYTABLE_H
#define _HOTSPOT_CONTENTRYTABLE_H

#include <stdint.h>
#include "hotspot/hotspotStackFrame.h"

// Per-PC layout of the generated enterSpecial wrapper, decoded once per JVM.
// The first walker to see the wrapper runs the code decoders of HotspotStackFrame at
// every instruction offset and publishes the result; later samples only look it up.
class ContEntryTable {
public:
    // Covers code() up to this many bytes; PCs beyond it, or in another nmethod, have no entry.
    static constexpr int MAX_CODE_BYTES = 1024;

    // Lookups build the table for nm on first use. While it is unpublished (another thread
    // builds it, or a build was interrupted), they decode the code at pc directly. Any other
    // PC without an entry, or a different nm, is "unknown".
    static int frameWords(VMNMethod* nm, const void* pc);
#ifdef __x86_64__
    static bool exceptionLayout(VMNMethod* nm, const void* pc, bool return_address,
                                HotspotStackFrame::ContinuationEntryLayout& layout);
#endif
#ifdef __aarch64__
    static int spillWords(VMNMethod* nm, const void* pc);
#endif

    // Test-only: forgets the published table so a fixture can install another wrapper.
    static void resetForTesting();

protected:
    struct Entry {
        int16_t frame_words;        // -1: unknown phase
#ifdef __x86_64__
        int16_t exception_words[2]; // [sampled PC, return PC]; -1: not an exception phase
        uint8_t exception_saved_fp; // bit i: exception_words[i] uses the saved FP
#endif
#ifdef __aarch64__
        int16_t spill_words;        // -1: a live spill with an unknown call sequence
#endif
    };

    enum State : int { EMPTY, BUILDING, READY };

    static int _state;
    static VMNMethod* _nm;
    static const char* _code;
    static int _entries_count;
    static Entry _entries[];

    // pending: no entry because the table is not published yet.
    static const Entry* entryAt(VMNMethod* nm, const void* pc, bool& pending);
    static void build(VMNMethod* nm);
};

#endif // _HOTSPOT_CONTENTRYTABLE_H
