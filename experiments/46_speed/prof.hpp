#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <signal.h>
#include <sys/time.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <sys/ucontext.h>

namespace prof {
constexpr int DEPTH = 6, MAX_SAMPLES = 1 << 18;
inline uintptr_t frames[MAX_SAMPLES][DEPTH];
inline std::atomic<int> taken{0};

inline void on_signal(int, siginfo_t*, void* context) {
    const int at = taken.fetch_add(1);
    if (at >= MAX_SAMPLES) return;
    const auto* state = &static_cast<ucontext_t*>(context)->uc_mcontext->__ss;
    uintptr_t* out = frames[at];
    out[0] = uintptr_t(state->__pc);
    out[1] = uintptr_t(state->__lr);
    uintptr_t fp = uintptr_t(state->__fp);
    for (int d = 2; d < DEPTH; ++d) {
        if (!fp || fp & 7) { out[d] = 0; continue; }
        const uintptr_t* frame = reinterpret_cast<const uintptr_t*>(fp);
        out[d] = frame[1];
        fp = frame[0];
    }
}

struct Profiler {
    Profiler() {
        struct sigaction action {};
        action.sa_sigaction = on_signal;
        action.sa_flags = SA_SIGINFO | SA_RESTART;
        sigaction(SIGPROF, &action, nullptr);
        itimerval timer{{0, 250}, {0, 250}};
        setitimer(ITIMER_PROF, &timer, nullptr);
    }
    ~Profiler() {
        itimerval off{};
        setitimer(ITIMER_PROF, &off, nullptr);
        const char* path = getenv("PROF_OUT");
        if (!path) return;
        FILE* f = fopen(path, "w");
        const uintptr_t slide = uintptr_t(_dyld_get_image_vmaddr_slide(0));
        const int count = taken.load() < MAX_SAMPLES ? taken.load() : MAX_SAMPLES;
        for (int s = 0; s < count; ++s) {
            for (int d = 0; d < DEPTH; ++d) {
                const uintptr_t a = frames[s][d];
                Dl_info info{};
                const bool mine = a && dladdr(reinterpret_cast<void*>(a), &info) && info.dli_fbase == reinterpret_cast<const void*>(_dyld_get_image_header(0));
                if (mine) fprintf(f, " m%lx", static_cast<unsigned long>(a - slide));
                else fprintf(f, " s:%s", a && info.dli_sname ? info.dli_sname : "?");
            }
            fputc('\n', f);
        }
        fclose(f);
    }
};
inline Profiler profiler;
}
