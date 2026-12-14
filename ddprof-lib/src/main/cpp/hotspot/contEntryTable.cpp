/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "hotspot/contEntryTable.h"
#include "counters.h"
#include "hotspot/vmStructs.inline.h"

static constexpr int MAX_ENTRIES = ContEntryTable::MAX_CODE_BYTES / sizeof(instruction_t);

int ContEntryTable::_state = ContEntryTable::EMPTY;
VMNMethod* ContEntryTable::_nm = nullptr;
const char* ContEntryTable::_code = nullptr;
int ContEntryTable::_entries_count = 0;
ContEntryTable::Entry ContEntryTable::_entries[MAX_ENTRIES];

// Runs once, on the thread that won the EMPTY -> BUILDING transition. A fault while
// decoding leaves the state BUILDING, so every later lookup decodes the code directly.
void ContEntryTable::build(VMNMethod* nm) {
    const HotspotStackFrame::ContinuationEntryCode wrapper(nm);
    const char* code = wrapper.code;
    int count = wrapper.end > code ? static_cast<int>((wrapper.end - code) / sizeof(instruction_t)) : 0;
    if (count > MAX_ENTRIES) count = MAX_ENTRIES;
    for (int i = 0; i < count; i++) {
        const void* pc = code + i * sizeof(instruction_t);
        Entry& entry = _entries[i];
        entry.frame_words = static_cast<int16_t>(HotspotStackFrame::continuationEntryFrameWords(wrapper, pc));
#ifdef __x86_64__
        entry.exception_saved_fp = 0;
        for (int return_address = 0; return_address < 2; return_address++) {
            HotspotStackFrame::ContinuationEntryLayout layout;
            bool found = HotspotStackFrame::continuationEntryExceptionLayout(wrapper, pc, return_address != 0, layout);
            entry.exception_words[return_address] = static_cast<int16_t>(found ? layout.words : -1);
            if (found && layout.saved_fp) entry.exception_saved_fp |= 1 << return_address;
        }
#endif
#ifdef __aarch64__
        entry.spill_words = static_cast<int16_t>(HotspotStackFrame::continuationEntrySpillWords(wrapper, pc));
#endif
    }
    // An unrecognized prologue at the verified entry, or a wrapper longer than the table,
    // leaves part of the layout unknown; counted once per JVM.
    if (wrapper.end - code > MAX_CODE_BYTES ||
            HotspotStackFrame::continuationEntryFrameWords(wrapper, wrapper.entry) < 0) {
        Counters::increment(WALKVM_CONT_ENTRY_LAYOUT_UNKNOWN);
    }
    _nm = nm;
    _code = code;
    _entries_count = count;
    __atomic_store_n(&_state, READY, __ATOMIC_RELEASE);
}

const ContEntryTable::Entry* ContEntryTable::entryAt(VMNMethod* nm, const void* pc, bool& pending) {
    pending = false;
    if (nm == nullptr) return nullptr;
    int state = __atomic_load_n(&_state, __ATOMIC_ACQUIRE);
    if (state == EMPTY) {
        int expected = EMPTY;
        if (__atomic_compare_exchange_n(&_state, &expected, static_cast<int>(BUILDING), false,
                                        __ATOMIC_ACQUIRE, __ATOMIC_ACQUIRE)) {
            build(nm);
            state = READY;
        } else {
            state = expected; // the failed exchange loads with acquire, so a READY table is visible
        }
    }
    if (state == BUILDING) {
        // Briefly while another thread builds; on every lookup after an interrupted build.
        Counters::increment(WALKVM_CONT_ENTRY_TABLE_PENDING);
        pending = true;
        return nullptr;
    }
    if (_nm != nm) return nullptr;
    uintptr_t offset = reinterpret_cast<uintptr_t>(pc) - reinterpret_cast<uintptr_t>(_code);
    if (reinterpret_cast<uintptr_t>(pc) < reinterpret_cast<uintptr_t>(_code) ||
        offset % sizeof(instruction_t) != 0 || offset / sizeof(instruction_t) >= static_cast<uintptr_t>(_entries_count)) {
        return nullptr;
    }
    return &_entries[offset / sizeof(instruction_t)];
}

int ContEntryTable::frameWords(VMNMethod* nm, const void* pc) {
    bool pending;
    const Entry* entry = entryAt(nm, pc, pending);
    if (entry != nullptr) return entry->frame_words;
    return pending ? HotspotStackFrame::continuationEntryFrameWords(HotspotStackFrame::ContinuationEntryCode(nm), pc) : -1;
}

#ifdef __x86_64__
bool ContEntryTable::exceptionLayout(VMNMethod* nm, const void* pc, bool return_address,
                                     HotspotStackFrame::ContinuationEntryLayout& layout) {
    bool pending;
    const Entry* entry = entryAt(nm, pc, pending);
    if (entry == nullptr) {
        return pending && HotspotStackFrame::continuationEntryExceptionLayout(
                HotspotStackFrame::ContinuationEntryCode(nm), pc, return_address, layout);
    }
    int mode = return_address ? 1 : 0;
    if (entry->exception_words[mode] < 0) return false;
    layout = {entry->exception_words[mode], (entry->exception_saved_fp & (1 << mode)) != 0};
    return true;
}
#endif

#ifdef __aarch64__
int ContEntryTable::spillWords(VMNMethod* nm, const void* pc) {
    bool pending;
    const Entry* entry = entryAt(nm, pc, pending);
    if (entry != nullptr) return entry->spill_words;
    return pending ? HotspotStackFrame::continuationEntrySpillWords(HotspotStackFrame::ContinuationEntryCode(nm), pc) : -1;
}
#endif

void ContEntryTable::resetForTesting() {
    __atomic_store_n(&_state, static_cast<int>(EMPTY), __ATOMIC_RELEASE);
    _nm = nullptr;
    _code = nullptr;
    _entries_count = 0;
}
