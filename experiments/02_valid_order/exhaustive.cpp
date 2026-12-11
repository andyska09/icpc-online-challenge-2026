#define main solver_main
#include "../../solver/main.cpp"
#undef main

#include <cstdint>

int checked = 0, feasible = 0, wrong = 0;
vector<pair<int, int>> edges_now;
vector<int> l_now, r_now;

bool exists_valid() {
    vector<int> need(n, 0);
    for (auto [u, v] : edges_now) need[v] |= 1 << u;
    auto dfs = [&](auto& self, int used, int k) -> bool {
        if (k == n) return true;
        for (int a = 0; a < n; ++a)
            if (!(used >> a & 1) && (need[a] & ~used) == 0 && l_now[a] <= k && k <= r_now[a] && self(self, used | 1 << a, k + 1))
                return true;
        return false;
    };
    return dfs(dfs, 0, 0);
}

bool is_valid(const vector<int>& order) {
    vector<int> pos(n, -1);
    for (int k = 0; k < n; ++k) {
        if (order[k] < 0 || order[k] >= n || pos[order[k]] >= 0 || k < l_now[order[k]] || k > r_now[order[k]]) return false;
        pos[order[k]] = k;
    }
    for (auto [u, v] : edges_now)
        if (pos[u] >= pos[v]) return false;
    return true;
}

void check(mt19937_64& rng) {
    const bool ok = exists_valid();
    for (int mode = 0; mode < 2; ++mode) {
        O.assign(n, 0), pin.assign(n, 1), pout.assign(n, 1);
        if (mode)
            for (int i = 0; i < n; ++i) O[i] = rng() % 6, pin[i] = 1 + rng() % 6;
        succ.assign(n, {}), pred.assign(n, {}), edge.assign(size_t(n) * n, 0);
        for (auto [u, v] : edges_now) succ[u].push_back(v), pred[v].push_back(u), edge[u * n + v] = 1;
        lo = l_now, hi = r_now;
        tighten();
        bool sane = true;
        for (int i = 0; i < n; ++i) sane = sane && lo[i] <= hi[i] && hi[i] >= 0 && lo[i] < n;
        const bool got = sane && is_valid(build_order());
        ++checked, feasible += ok;
        if (got != ok) {
            if (++wrong <= 5) printf("mismatch n=%d m=%zu exists=%d greedy=%d mode=%d\n", n, edges_now.size(), ok, got, mode);
        }
    }
}

int main() {
    mt19937_64 rng(2);
    for (n = 1; n <= 4; ++n) {
        vector<pair<int, int>> pairs;
        for (int u = 0; u < n; ++u)
            for (int v = 0; v < n; ++v)
                if (u != v) pairs.push_back({u, v});
        vector<pair<int, int>> spans;
        for (int a = 0; a < n; ++a)
            for (int b = a; b < n; ++b) spans.push_back({a, b});
        long total_spans = 1;
        for (int i = 0; i < n; ++i) total_spans *= long(spans.size());
        for (uint32_t mask = 0; mask < (1u << pairs.size()); ++mask) {
            edges_now.clear();
            for (size_t e = 0; e < pairs.size(); ++e)
                if (mask >> e & 1) edges_now.push_back(pairs[e]);
            vector<int> indeg(n, 0), stack;
            for (auto [u, v] : edges_now) ++indeg[v];
            for (int v = 0; v < n; ++v)
                if (!indeg[v]) stack.push_back(v);
            int seen = 0;
            while (!stack.empty()) {
                const int u = stack.back();
                stack.pop_back(), ++seen;
                for (auto [a, b] : edges_now)
                    if (a == u && !--indeg[b]) stack.push_back(b);
            }
            if (seen < n) continue;
            for (long code = 0; code < total_spans; ++code) {
                l_now.resize(n), r_now.resize(n);
                for (long c = code, i = 0; i < n; ++i, c /= long(spans.size()))
                    l_now[i] = spans[c % spans.size()].first, r_now[i] = spans[c % spans.size()].second;
                check(rng);
            }
        }
        printf("n=%d exhaustive: %d checks so far, %d with a valid order, %d wrong\n", n, checked, feasible, wrong);
    }
    for (int t = 0; t < 1000000; ++t) {
        n = 5 + int(rng() % 4);
        vector<int> p(n);
        iota(p.begin(), p.end(), 0);
        shuffle(p.begin(), p.end(), rng);
        const int density = int(rng() % 60);
        edges_now.clear();
        for (int i = 0; i < n; ++i)
            for (int j = i + 1; j < n; ++j)
                if (int(rng() % 100) < density) edges_now.push_back({p[i], p[j]});
        l_now.resize(n), r_now.resize(n);
        const int width = int(rng() % n);
        for (int a = 0; a < n; ++a) {
            const int c = int(rng() % n), x = c - int(rng() % (width + 1)), y = c + int(rng() % (width + 1));
            l_now[a] = max(0, x), r_now[a] = min(n - 1, y);
        }
        check(rng);
    }
    printf("total: %d checks, %d with a valid order, %d wrong\n", checked, feasible, wrong);
    return wrong != 0;
}
