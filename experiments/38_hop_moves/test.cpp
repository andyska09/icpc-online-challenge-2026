#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main solver_main
#include "main.cpp"
#undef main
#pragma GCC diagnostic pop

vector<int> lo0, hi0;
vector<pair<int, int>> edges;
vector<char> before;

Delta full(const vector<int>& order) {
    Delta f{0, 0, 0};
    ll tokens = L0;
    for (int k = 0; k < n; ++k) {
        const int a = order[k];
        f.c += pin[a] * tokens + pout[a] * O[a], tokens += O[a];
        if (k + 1 < n) f.g += S[a * n + order[k + 1]], f.e += R[a * n + order[k + 1]];
    }
    return f;
}

bool valid(const vector<int>& order) {
    if (int(order.size()) != n) return false;
    vector<int> at(n, -1);
    for (int k = 0; k < n; ++k) {
        if (order[k] < 0 || order[k] >= n || at[order[k]] >= 0) return false;
        at[order[k]] = k;
    }
    for (int a = 0; a < n; ++a)
        if (at[a] < lo0[a] || at[a] > hi0[a]) return false;
    for (auto [a, b] : edges)
        if (at[a] >= at[b]) return false;
    return true;
}

bool same(const State& a, const State& b) {
    bool ok = a.ord == b.ord && a.pos == b.pos && a.pre_o == b.pre_o && a.pre_p == b.pre_p && a.G == b.G && a.E == b.E && a.C == b.C;
    for (int s = 0; s < MAX_RUN; ++s) ok = ok && a.stuck_lo[s] == b.stuck_lo[s] && a.stuck_hi[s] == b.stuck_hi[s];
    return ok;
}

State fresh(const vector<int>& order) {
    State st;
    st.build(order);
    return st;
}

bool reference(const vector<int>& ord, int i, int j, int mode, int cap, vector<int>& out, int& stayers) {
    const int x = ord[i], step = j > i ? 1 : -1;
    stayers = 0;
    if (j == i || j < lo[x] || j > hi[x]) return false;
    for (int t = i + step; t != j + step; t += step)
        if (step > 0 ? before[x * n + ord[t]] : before[ord[t] * n + x]) return false;
    out = ord;
    int free = i;
    for (int t = i + step; t != j + step; t += step) {
        const int y = ord[t];
        bool moves = step > 0 ? lo[y] <= free : hi[y] >= free;
        for (int w = free + step; w != t; w += step)
            if (step > 0 ? before[ord[w] * n + y] : before[y * n + ord[w]]) moves = false;
        if (moves) {
            out[free] = y, free = t;
            continue;
        }
        if ((mode == 0 && lo[y] != hi[y]) || ++stayers > cap) return false;
    }
    if (free != j) return false;
    out[j] = x;
    return true;
}

int main(int argc, char** argv) {
    const int steps = argc > 1 ? atoi(argv[1]) : 20000;
    read_input();
    lo0 = lo, hi0 = hi;
    for (int u = 0; u < n; ++u)
        for (int v : succ[u]) edges.push_back({u, v});
    before.assign(size_t(n) * n, 0);
    for (int u = 0; u < n; ++u) {
        vector<int> todo = succ[u];
        while (!todo.empty()) {
            const int v = todo.back();
            todo.pop_back();
            if (before[u * n + v]) continue;
            before[u * n + v] = 1;
            for (int w : succ[v]) todo.push_back(w);
        }
    }
    tighten();
    vector<int> start = build_order();
    TIME_LIMIT = elapsed() + 0.3;
    if (cost_of(start) > B) start = repair(start);
    reduce_edges();
    for (ll q : Q) Q_SUM += q;
    if (n < 3 || !valid(start)) {
        printf("skip n %d valid start %d\n", n, int(valid(start)));
        return 0;
    }
    int step = 0, fail_i = 0, fail_j = 0;
    auto check = [&](bool ok, const char* what) {
        if (ok) return;
        fprintf(stderr, "FAIL %s: step %d i %d j %d mode %d cap %d\n", what, step, fail_i, fail_j, HOP_MODE, HOP_CAP);
        exit(1);
    };
    State st = fresh(start);
    mt19937_64 rng(20261222);
    const int caps[5] = {1, 2, 4, 8, MAX_HOP};
    ll tries[2] = {}, ok[2] = {}, crossing[2] = {}, clusters[2] = {}, applied = 0, shaken = 0;
    vector<int> want;
    for (; step < steps; ++step) {
        if (rng() % 10 == 0) {
            vector<int> next = st.ord;
            const int i = int(rng() % n), j = int(rng() % n);
            if (rng() % 2) swap(next[i], next[j]);
            else if (i < j) rotate(next.begin() + i, next.begin() + i + 1, next.begin() + j + 1);
            else rotate(next.begin() + j, next.begin() + i, next.begin() + i + 1);
            if (valid(next)) st = fresh(next), ++shaken;
            continue;
        }
        HOP_MODE = int(rng() % 2), HOP_CAP = caps[rng() % 5];
        const int i = int(rng() % n), x = st.ord[i];
        int first = lo[x], last = hi[x];
        for (int p : pred[x]) first = max(first, st.pos[p] + 1);
        for (int s : succ[x]) last = min(last, st.pos[s] - 1);
        const int how = int(rng() % 4);
        int j = how < 2 ? first + int(rng() % uint64_t(last - first + 1)) : how == 2 ? clamp(i + int(rng() % 33) - 16, 0, n - 1) : int(rng() % n);
        fail_i = i, fail_j = j;
        ++tries[HOP_MODE];
        int stayers = 0;
        const bool truth = reference(st.ord, i, j, HOP_MODE, HOP_CAP, want, stayers);
        Delta d{0, 0, 0};
        const bool said = hop_change(st, i, j, d);
        check(said == truth, "hop_change and the reference agree on validity");
        if (!said) continue;
        ++ok[HOP_MODE], crossing[HOP_MODE] += stayers > 0, clusters[HOP_MODE] += hop_count;
        check(hop_count <= stayers && (stayers == 0) == (hop_count == 0), "clusters fit the stayers");
        check(valid(want), "the order after the move is valid");
        const Delta was = full(st.ord), now = full(want);
        check(d.g == now.g - was.g && d.e == now.e - was.e && d.c == now.c - was.c, "the change equals a full recomputation");
        check(was.g == st.G && was.e == st.E && was.c == st.C, "the state holds the totals of its order");
        State next = st;
        hop_move(next, i, j);
        next.G += d.g, next.E += d.e, next.C += d.c;
        check(next.ord == want, "hop_move gives the order of the reference");
        check(same(next, fresh(want)), "the state after the move equals a fresh state");
        if (rng() % 2) st = next, ++applied;
    }
    check(valid(st.ord), "final order valid");
    const bool fits = cost_of(start) <= B;
    for (int mode = 0; mode < 4; ++mode) {
        HOP_SHARE = 60, HOP_MODE = mode % 2, HOP_CAP = 4, HOP_GUIDE = mode / 2;
        TIME_LIMIT = elapsed() + 0.05;
        const vector<int> order = anneal(start);
        check(valid(order) && (!fits || cost_of(order) <= B), "anneal with hops gives a valid order");
    }
    printf("ok tries %lld/%lld valid %lld/%lld crossing %lld/%lld clusters %lld/%lld applied %lld shaken %lld\n", tries[0], tries[1], ok[0], ok[1],
           crossing[0], crossing[1], clusters[0], clusters[1], applied, shaken);
}
