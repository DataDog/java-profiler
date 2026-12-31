// Copyright 2026, Datadog, Inc.

#define _GNU_SOURCE
#include <dlfcn.h>
#include <jni.h>
#include <stddef.h>

JNIEXPORT jlongArray JNICALL Java_com_datadoghq_profiler_chaos_PulseMain_allocatorStats(JNIEnv *env, jclass cls) {
    (void)cls;
    static const char *const names[] = {
        "generic.current_allocated_bytes", "generic.heap_size", "tcmalloc.pageheap_free_bytes",
        "tcmalloc.pageheap_unmapped_bytes", "tcmalloc.current_total_thread_cache_bytes"
    };
    enum { count = sizeof(names) / sizeof(*names) };
    jlong values[count];
    void *symbol = dlsym(RTLD_DEFAULT, "MallocExtension_GetNumericProperty");
    void *malloc_symbol = dlsym(RTLD_DEFAULT, "malloc");
    Dl_info allocator, malloc_provider;
    // Reject counters from a library that does not provide the process's default malloc.
    int available = symbol != NULL && malloc_symbol != NULL && dladdr(symbol, &allocator) &&
        dladdr(malloc_symbol, &malloc_provider) && allocator.dli_fbase == malloc_provider.dli_fbase;
    int (*query)(const char *, size_t *) = (int (*)(const char *, size_t *))symbol;
    for (int i = 0; i < count; ++i) {
        size_t value;
        values[i] = available && query(names[i], &value) ? (jlong)value : -1;
    }
    jlongArray result = (*env)->NewLongArray(env, count);
    if (result != NULL) {
        (*env)->SetLongArrayRegion(env, result, 0, count, values);
    }
    return result;
}
