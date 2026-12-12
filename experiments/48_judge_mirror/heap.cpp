#include <cstdio>
#include <cstdlib>
#include <new>
#include <malloc/malloc.h>

static size_t now_bytes = 0, peak_bytes = 0;
static bool registered = false;

static void report() { fprintf(stderr, "peak_heap %zu end_heap %zu\n", peak_bytes, now_bytes); }

void* operator new(size_t size) {
    if (!registered) registered = true, atexit(report);
    void* p = malloc(size);
    if (!p) throw std::bad_alloc();
    now_bytes += malloc_size(p);
    if (now_bytes > peak_bytes) peak_bytes = now_bytes;
    return p;
}

void operator delete(void* p) noexcept {
    if (!p) return;
    now_bytes -= malloc_size(p);
    free(p);
}

void operator delete(void* p, size_t) noexcept { operator delete(p); }
