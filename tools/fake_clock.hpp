#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace fake_chrono {
using namespace std::chrono;
struct steady_clock {
    static inline long long ticks = 0;
    static std::chrono::steady_clock::time_point now() { return std::chrono::steady_clock::time_point(std::chrono::microseconds(ticks++)); }
};
}

#define chrono fake_chrono
