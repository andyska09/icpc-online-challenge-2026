// Random valid orders: a long random walk from a valid start order. Each step moves one
// agent or swaps two, and the walk takes the step only if the order stays valid (precedence,
// intervals, budget). The steps are symmetric, so the walk samples the valid orders that it
// can reach uniformly.
//
// usage: random_valid INSTANCE START_ORDER SEED COUNT
// prints COUNT orders, one per line, 1-based agent ids.
#include <algorithm>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct Instance {
    int n = 0;
    long long l0 = 0, budget = 0;
    std::vector<long long> o, pin, pout;
    std::vector<int> lo, hi;
    std::vector<std::pair<int, int>> edges;
    std::vector<char> adj;  // adj[u * n + v]: u must run before v
};

Instance read_instance(const char* path) {
    std::ifstream in(path);
    Instance a;
    in >> a.n >> a.l0 >> a.budget;
    const int n = a.n;
    a.o.resize(n), a.pin.resize(n), a.pout.resize(n), a.lo.resize(n), a.hi.resize(n);
    std::string skip;
    for (int i = 0; i < n; ++i) in >> skip >> a.o[i] >> a.pin[i] >> a.pout[i];
    for (int i = 0; i < 2 * n * n; ++i) in >> skip;
    int m;
    in >> m;
    a.edges.resize(m);
    a.adj.assign(static_cast<size_t>(n) * n, 0);
    for (auto& [u, v] : a.edges) {
        in >> u >> v;
        --u, --v;
        a.adj[static_cast<size_t>(u) * n + v] = 1;
    }
    for (int i = 0; i < n; ++i) in >> a.lo[i] >> a.hi[i];
    if (!in) throw std::runtime_error("cannot read instance");
    return a;
}

struct Walk {
    const Instance& a;
    std::vector<int> order, pos;  // 0-based agents and indices; position = index + 1
    long long cost = 0;

    bool before(int u, int v) const { return a.adj[static_cast<size_t>(u) * a.n + v]; }
    bool fits(int agent, int index) const { return a.lo[agent] <= index + 1 && index + 1 <= a.hi[agent]; }

    long long full_cost() const {
        long long context = a.l0, total = 0;
        for (int agent : order) {
            total += a.pin[agent] * context + a.pout[agent] * a.o[agent];
            context += a.o[agent];
        }
        return total;
    }

    bool valid() const {
        for (int k = 0; k < a.n; ++k) if (!fits(order[k], k)) return false;
        for (auto [u, v] : a.edges) if (pos[u] >= pos[v]) return false;
        return full_cost() <= a.budget;
    }

    void place(int from, int to) {
        for (int k = from; k <= to; ++k) pos[order[k]] = k;
    }

    // Move the agent at index p to index q; the agents between shift by one.
    bool try_move(int p, int q) {
        const int x = order[p];
        if (!fits(x, q)) return false;
        long long sum_o = 0, sum_pin = 0;
        const int step = p < q ? 1 : -1;
        for (int k = p + step; k != q + step; k += step) {
            const int y = order[k];
            if (!fits(y, k - step)) return false;
            if (p < q ? before(x, y) : before(y, x)) return false;
            sum_o += a.o[y], sum_pin += a.pin[y];
        }
        const long long delta = step * (a.pin[x] * sum_o - a.o[x] * sum_pin);
        if (cost + delta > a.budget) return false;
        cost += delta;
        if (p < q) {
            for (int k = p; k < q; ++k) order[k] = order[k + 1];
        } else {
            for (int k = p; k > q; --k) order[k] = order[k - 1];
        }
        order[q] = x;
        place(std::min(p, q), std::max(p, q));
        return true;
    }

    // Swap the agents at indices p < q.
    bool try_swap(int p, int q) {
        const int x = order[p], y = order[q];
        if (!fits(x, q) || !fits(y, p) || before(x, y)) return false;
        long long sum_o = 0, sum_pin = 0;
        for (int k = p + 1; k < q; ++k) {
            const int z = order[k];
            if (before(x, z) || before(z, y)) return false;
            sum_o += a.o[z], sum_pin += a.pin[z];
        }
        const long long span = a.o[x] + sum_o;
        const long long delta = -a.pin[y] * span + a.pin[x] * (span - a.o[x] + a.o[y])
                              + (a.o[y] - a.o[x]) * sum_pin;
        if (cost + delta > a.budget) return false;
        cost += delta;
        std::swap(order[p], order[q]);
        pos[x] = q, pos[y] = p;
        return true;
    }
};

int main(int argc, char** argv) {
    if (argc != 5) {
        std::cerr << "usage: random_valid INSTANCE START_ORDER SEED COUNT\n";
        return 2;
    }
    const Instance a = read_instance(argv[1]);
    const int n = a.n;
    Walk w{a, std::vector<int>(n), std::vector<int>(n, -1)};
    std::ifstream start(argv[2]);
    for (int k = 0; k < n; ++k) {
        int agent;
        if (!(start >> agent) || agent < 1 || agent > n || w.pos[agent - 1] != -1) {
            std::cerr << "start order is not a permutation\n";
            return 1;
        }
        w.order[k] = agent - 1, w.pos[agent - 1] = k;
    }
    w.cost = w.full_cost();
    if (!w.valid()) {
        std::cerr << "start order is not valid\n";
        return 1;
    }

    std::mt19937_64 rng(std::stoull(argv[3]));
    const int count = std::stoi(argv[4]);
    const int near = 3;
    auto attempt = [&]() {
        const int p = static_cast<int>(rng() % n);
        const int q = rng() % 2 ? static_cast<int>(rng() % n)
                                : p + static_cast<int>(rng() % (2 * near + 1)) - near;
        if (q < 0 || q >= n || q == p) return false;
        return rng() % 2 ? w.try_move(p, q) : w.try_swap(std::min(p, q), std::max(p, q));
    };
    // Between two printed orders: n accepted steps, or at most 50 n tries.
    auto advance = [&]() {
        long long accepted = 0;
        for (long long tries = 0; tries < 50LL * n && accepted < n; ++tries) accepted += attempt();
    };
    for (int i = 0; i < 20; ++i) advance();
    for (int s = 0; s < count; ++s) {
        advance();
        if (w.cost != w.full_cost() || !w.valid()) {
            std::cerr << "internal error: the walk left the valid orders\n";
            return 1;
        }
        for (int k = 0; k < n; ++k) std::cout << w.order[k] + 1 << (k + 1 < n ? ' ' : '\n');
    }
}
