/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _HOTSPOT_INLINECHAIN_H
#define _HOTSPOT_INLINECHAIN_H

// Leaf-frame logic of a compiled nmethod, free of VM access. An interrupted pc rarely has its
// own PcDesc and the next one by address may belong to another inlined method, so only the
// outer methods shared with the PcDesc below are reported. Scope is ScopeDesc or a test fake.

// MaxInlineLevel (15) plus the root; a longer chain is reported untrimmed.
constexpr int kMaxLeafChain = 16;

struct InlineFrame {
    void* method;
    int bci;
};

// Appends the chain starting at offset to out, innermost first. Returns its length, or -1 when
// it is longer than cap: the loop is bounded by cap, whatever the scope stream holds.
template <typename Scope>
int collectInlineChain(Scope& scope, int offset, InlineFrame* out, int cap) {
    int n = 0;
    while (offset > 0) {
        if (n == cap) return -1;
        offset = scope.decode(offset);
        out[n].method = scope.method();
        out[n].bci = scope.bci();
        n++;
    }
    return n;
}

// Length of the common outer part of two innermost-first chains, compared by method and bci.
inline int sharedOuterFrames(const InlineFrame* a, int na, const InlineFrame* b, int nb) {
    int k = 0;
    while (k < na && k < nb && a[na - 1 - k].method == b[nb - 1 - k].method
           && a[na - 1 - k].bci == b[nb - 1 - k].bci) {
        k++;
    }
    return k;
}

// Slice [first, first + count) of the chain at next_offset to report. Without a shared outer
// frame it is the root frame alone, with root_bci_unknown set.
struct LeafChainSlice {
    int first;
    int count;
    bool root_bci_unknown;
};

// Returns false when nothing is dropped (the whole next chain is shared) or a chain is too long
// to compare: the caller reports the chain at next_offset unchanged. before_offset <= 0 (no
// scope) is an empty chain.
template <typename Scope>
bool trimLeafChain(Scope& scope, int next_offset, int before_offset, InlineFrame* next,
                   LeafChainSlice& slice) {
    InlineFrame before[kMaxLeafChain];
    int nn = collectInlineChain(scope, next_offset, next, kMaxLeafChain);
    int nb = collectInlineChain(scope, before_offset, before, kMaxLeafChain);
    if (nn <= 0 || nb < 0) return false;
    int k = sharedOuterFrames(next, nn, before, nb);
    if (k == nn) return false;
    slice.root_bci_unknown = k == 0;
    slice.count = k == 0 ? 1 : k;
    slice.first = nn - slice.count;
    return true;
}

#endif // _HOTSPOT_INLINECHAIN_H
