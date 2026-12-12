#include <chrono>
#include <cstdio>
namespace count {
inline long long iterations = 0, chains = 0;
inline const auto begin = std::chrono::steady_clock::now();
struct Report {
    ~Report() {
        const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
        fprintf(stderr, "%lld %lld %.3f\n", iterations, chains, seconds);
    }
};
inline Report report;
}
