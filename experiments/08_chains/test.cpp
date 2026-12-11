#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main solver_main
#include "main.cpp"
#undef main
#pragma GCC diagnostic pop

vector<int> lo0, hi0;
vector<pair<int, int>> edges;

bool valid(const vector<int>& order) {
    vector<int> at(n, -1);
    for (int k = 0; k < n; ++k) {
        if (order[k] < 0 || order[k] >= n || at[order[k]] >= 0) return false;
        at[order[k]] = k;
    }
    for (int a = 0; a < n; ++a)
        if (at[a] < lo0[a] || at[a] > hi0[a]) return false;
    for (auto [a, b] : edges)
        if (at[a] >= at[b]) return false;
    return cost_of(order) <= B;
}

Delta totals(const vector<int>& order) {
    Delta d{0, 0, cost_of(order)};
    for (int k = 0; k + 1 < n; ++k) d.g += S[order[k] * n + order[k + 1]], d.e += R[order[k] * n + order[k + 1]];
    return d;
}

int at_of(const vector<int>& order, int a) { return int(find(order.begin(), order.end(), a) - order.begin()); }

bool next_to(const vector<int>& order, int a, int b) {
    const int p = at_of(order, a);
    return p + 1 < n && order[p + 1] == b;
}

const char* first_difference(const State& a, const State& b) {
    if (a.ord != b.ord) return "ord";
    if (a.pos != b.pos) return "pos";
    if (a.pre_o != b.pre_o) return "pre_o";
    if (a.pre_p != b.pre_p) return "pre_p";
    for (int s = 0; s < MAX_RUN; ++s) {
        if (a.stuck_lo[s] != b.stuck_lo[s]) return "stuck_lo";
        if (a.stuck_hi[s] != b.stuck_hi[s]) return "stuck_hi";
    }
    if (a.G != b.G) return "G";
    if (a.E != b.E) return "E";
    if (a.C != b.C) return "C";
    return nullptr;
}

State fresh(const vector<int>& order) {
    State st;
    st.build(order);
    return st;
}

int main(int argc, char** argv) {
    const int steps = argc > 1 ? atoi(argv[1]) : 4000;
    read_input();
    lo0 = lo, hi0 = hi;
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
            if (edge[a * n + b]) edges.push_back({a, b});
    tighten();
    const vector<int> start = build_order();
    reduce_edges();
    for (ll q : Q) Q_SUM += q;
    if (n < 3 || cost_of(start) > B) {
        printf("skip n %d cost %lld budget %lld\n", n, cost_of(start), B);
        return 0;
    }
    State st;
    st.build(start);
    LIST_SIZE = min(LIST_SIZE, n - 1);
    build_penalty();
    build_lists(st.G);
    const double inv_b = 1.0 / double(B);

    int step = 0, t = 0;
    auto check = [&](bool ok, const string& what, const Move* m) {
        if (ok) return;
        fprintf(stderr, "FAIL %s: step %d t %d", what.c_str(), step, t);
        if (m) fprintf(stderr, " i %d j %d k %d", m->i, m->j, m->k);
        fprintf(stderr, "\n");
        exit(1);
    };
    auto same = [&](const State& a, const State& b, const string& what, const Move* m) {
        const char* field = first_difference(a, b);
        check(!field, what + ": " + (field ? field : "") + " differs", m);
    };
    check(valid(start), "start order valid", nullptr);

    mt19937 rng(20261222);
    ll found = 0, kept = 0, undone = 0;
    for (; step < steps; ++step) {
        if (step && step % 300 == 0) build_lists(st.G);
        t = int(rng() % (n - 1));
        if (rng() % 2) {
            const int u = st.ord[t], v = st.ord[t + 1];
            vector<pair<int, int>> keep;
            Move m;
            bool got = false;
            for (int pass = 0; pass < 2; ++pass) {
                if (pass == 1) {
                    if (got)
                        for (int at : {m.i - 1, m.j, m.k})
                            if (at >= 0 && at + 1 < n) keep.push_back({st.ord[at], st.ord[at + 1]});
                    for (int r = 0; r < 2; ++r) {
                        const int at = clamp(t - 8 + int(rng() % 17), 0, n - 2);
                        keep.push_back({st.ord[at], st.ord[at + 1]});
                    }
                }
                if (!(got = best_move_at(st, t, inv_b, keep, m))) continue;
                ++found;
                check(0 <= m.i && m.i <= m.j && m.j < m.k && m.k < n, "range", &m);
                vector<int> next = st.ord;
                rotate(next.begin() + m.i, next.begin() + m.j + 1, next.begin() + m.k + 1);
                check(valid(next), "new order valid", &m);
                const Delta was = totals(st.ord), now = totals(next);
                check(now.g - was.g == m.d.g, "d.g", &m);
                check(now.e - was.e == m.d.e, "d.e", &m);
                check(now.c - was.c == m.d.c, "d.c", &m);
                check(!next_to(next, u, v), "arc at t removed", &m);
                for (auto [a, b] : keep) check((a == u && b == v) || next_to(next, a, b), "keep arc stays", &m);
                const int pu = at_of(next, u), pv = at_of(next, v);
                bool listed = false;
                for (int h = 0; h < next_count[u]; ++h) listed |= pu + 1 < n && next[pu + 1] == next_of[size_t(u) * LIST_SIZE + h];
                for (int h = 0; h < prev_count[v]; ++h) listed |= pv > 0 && next[pv - 1] == prev_of[size_t(v) * LIST_SIZE + h];
                check(listed, "new arc from a list", &m);

                const State before = st;
                apply_block(st, m.i, m.j, m.k, m.d, 1);
                same(st, fresh(st.ord), "state after apply", &m);
                if (pass == 0 || rng() % 2) {
                    apply_block(st, m.i, m.i + (m.k - m.j) - 1, m.k, m.d, -1);
                    same(st, before, "state after undo", &m);
                }
            }
        } else {
            const double cur = value_of(st.G, st.E, st.C);
            const int kind = int(rng() % 3);
            const double target = kind == 0 ? cur - 1e-4 : kind == 1 ? cur + 1e-6 : cur + 1;
            const State before = st;
            if (chain_move(st, t, target, inv_b)) {
                ++kept;
                check(value_of(st.G, st.E, st.C) >= target, "chain reaches its target", nullptr);
                check(valid(st.ord), "order after chain valid", nullptr);
                same(st, fresh(st.ord), "state after chain", nullptr);
            } else {
                ++undone;
                same(st, before, "state after undone chain", nullptr);
            }
        }
    }
    bool full = edges.empty();
    for (int a = 0; a < n; ++a) full &= lo0[a] == 0 && hi0[a] == n - 1;
    check(found || !full, "no move found without constraints", nullptr);
    printf("ok %lld %lld %lld\n", found, kept, undone);
}
