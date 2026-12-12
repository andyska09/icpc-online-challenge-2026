#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main solver_main
#include "main.cpp"
#undef main
#pragma GCC diagnostic pop

ll full_dev(const vector<int>& order) {
    ll s = 0;
    for (int t = 0; t < n; ++t) s += dev(order[t], t);
    return s;
}

ll full_broken(const vector<int>& order) {
    vector<int> at(n);
    for (int t = 0; t < n; ++t) at[order[t]] = t;
    ll s = 0;
    for (int u = 0; u < n; ++u)
        for (int v : succ[u]) s += max(at[u] - at[v], 0);
    return s;
}

vector<pair<int, int>> given_edges;

bool keeps_precedence(const vector<int>& order) {
    vector<int> at(n);
    for (int t = 0; t < n; ++t) at[order[t]] = t;
    for (auto [u, v] : given_edges)
        if (at[u] > at[v]) return false;
    return true;
}

Delta full_terms(const vector<int>& order) {
    State st;
    st.build(order);
    return {st.G, st.E, st.C};
}

bool same_walls(const Walls& a, const Walls& b) {
    bool ok = a.DI == b.DI && a.DP == b.DP && a.net == b.net && a.pre_net == b.pre_net;
    for (int e = 0; e < 3; ++e)
        ok = ok && a.near_hi[e] == b.near_hi[e] && a.past_hi[e] == b.past_hi[e] && a.near_lo[e] == b.near_lo[e] && a.past_lo[e] == b.past_lo[e];
    return ok;
}

vector<int> random_start(mt19937_64& g) {
    vector<int> order(n), waiting(n), ready;
    for (int a = 0; a < n; ++a) order[a] = a;
    if (SOFT == 2) {
        shuffle(order.begin(), order.end(), g);
        return order;
    }
    order.clear();
    for (int v = 0; v < n; ++v)
        if (!(waiting[v] = int(pred[v].size()))) ready.push_back(v);
    while (!ready.empty()) {
        const size_t at = g() % ready.size();
        const int u = ready[at];
        ready[at] = ready.back(), ready.pop_back();
        order.push_back(u);
        for (int v : succ[u])
            if (!--waiting[v]) ready.push_back(v);
    }
    return order;
}

struct Tally {
    ll moves = 0, applied = 0, wrong_i = 0, wrong_p = 0, wrong_ok = 0, wrong_terms = 0, wrong_state = 0, ranges = 0, wrong_range = 0;
    int shown = 0;
    void show(const char* what, const char* path, int i, int j, int k) {
        if (shown++ < 20) fprintf(stderr, "%s: %s n=%d soft=%d at %d %d %d\n", what, path, n, SOFT, i, j, k);
    }
};

void check_range(const State& st, int from, int len, Tally& c, const char* path) {
    int first, last;
    soft_range(st, from, len, first, last);
    ++c.ranges;
    auto moved = [&](int to) {
        vector<int> o = st.ord;
        if (to < from) rotate(o.begin() + to, o.begin() + from, o.begin() + from + len);
        else rotate(o.begin() + from, o.begin() + from + len, o.begin() + to + len);
        return o;
    };
    if (first > from || last < from) ++c.wrong_range, c.show("range without its start", path, from, first, last);
    for (int to = first; to <= last; ++to)
        if (!keeps_precedence(moved(to))) ++c.wrong_range, c.show("broken precedence inside the range", path, from, len, to);
    for (int to : {first - 1, last + 1})
        if (OWN < 0 && to >= 0 && to <= n - len && keeps_precedence(moved(to))) ++c.wrong_range, c.show("kept precedence outside the range", path, from, len, to);
}

void walk(const char* path, ll steps, mt19937_64& g, Tally& c) {
    State st;
    st.build(random_start(g));
    Walls wl;
    wl.build(st);
    auto below = [&](int m) { return int(g() % uint64_t(m)); };
    for (ll s = 0; s < steps; ++s) {
        if (SOFT == 1 && s % 50 == 0) check_range(st, below(n - 2), 1 + below(3), c, path);
        const int type = below(3);
        int i, j, k = -1;
        if (type == 0) {
            i = below(n - 1), j = below(n - 1);
            if (i > j) swap(i, j);
            k = j + 1 + below(below(4) ? min(4, n - 1 - j) : n - 1 - j);
            if (below(2)) j = i + below(min(4, k - i));
        } else if (type == 1) {
            i = below(n), j = below(n);
            if (i == j) continue;
            if (i > j) swap(i, j);
        } else {
            const int len = 1 + below(3);
            const int from = below(n - len + 1);
            int first, last;
            soft_range(st, from, len, first, last);
            if (first == last) continue;
            int to = first + below(last - first);
            if (to >= from) ++to;
            if (to > from) i = from, j = from + len - 1, k = to + len - 1;
            else i = to, j = from - 1, k = from + len - 1;
        }
        ++c.moves;
        vector<int> next = st.ord;
        Delta d;
        ll d_i = 0, d_p = 0;
        bool ok;
        if (k < 0) swap(next[i], next[j]), d = swap_change(st, i, j), ok = soft_swap(st, i, j, d_i, d_p);
        else rotate(next.begin() + i, next.begin() + j + 1, next.begin() + k + 1), d = block_change(st, i, j, k), ok = soft_block(st, wl, i, j, k, d_i, d_p);
        const bool truth = SOFT == 2 || keeps_precedence(next);
        if (ok != truth) ++c.wrong_ok, c.show("validity", path, i, j, k);
        if (!ok) continue;
        if (d_i != full_dev(next) - full_dev(st.ord)) ++c.wrong_i, c.show("displacement", path, i, j, k);
        if (d_p != full_broken(next) - full_broken(st.ord)) ++c.wrong_p, c.show("broken edges", path, i, j, k);
        const Delta was = full_terms(st.ord), now = full_terms(next);
        if (d.g != now.g - was.g || d.e != now.e - was.e || d.c != now.c - was.c) ++c.wrong_terms, c.show("terms", path, i, j, k);
        soft_apply(st, wl, i, j, k);
        st.G += d.g, st.E += d.e, st.C += d.c;
        wl.DI += d_i, wl.DP += d_p;
        ++c.applied;
        Walls fresh;
        fresh.build(st);
        if (!same_walls(wl, fresh)) ++c.wrong_state, c.show("state", path, i, j, k), wl = fresh;
    }
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: test STEPS FILE...\n");
        return 2;
    }
    const ll steps = atoll(argv[1]);
    Tally c;
    ll anneals = 0, bad_anneal = 0;
    for (int f = 2; f < argc; ++f) {
        if (!freopen(argv[f], "r", stdin)) return 2;
        read_input();
        given_lo = lo, given_hi = hi;
        given_edges.clear();
        for (int u = 0; u < n; ++u)
            for (int v : succ[u]) given_edges.push_back({u, v});
        tighten();
        vector<int> order = build_order();
        reduce_edges();
        Q_SUM = 0;
        for (ll q : Q) Q_SUM += q;
        if (n < 4) continue;
        LIST_SIZE = 8;
        for (SOFT = 1; SOFT <= 2; ++SOFT) {
            mt19937_64 g(f * 7 + SOFT);
            OWN = -1, walk(argv[f], steps, g, c);
            OWN = 2, walk(argv[f], steps / 2, g, c);
            if (cost_of(order) > B || !placed_ok(order)) continue;
            for (PRICE = 0; PRICE <= 1; ++PRICE) {
                const vector<int> out = soft_anneal(order, elapsed() + 0.02, HOT, 0.01);
                ++anneals;
                if (!placed_ok(out) || cost_of(out) > B) ++bad_anneal, fprintf(stderr, "soft_anneal order not valid: %s soft=%d\n", argv[f], SOFT);
            }
        }
    }
    printf("moves %lld, applied %lld, wrong displacement %lld, wrong broken edges %lld, wrong validity %lld, wrong terms %lld, wrong state %lld\n",
           c.moves, c.applied, c.wrong_i, c.wrong_p, c.wrong_ok, c.wrong_terms, c.wrong_state);
    printf("soft_range: %lld ranges, wrong %lld; soft_anneal: %lld runs, invalid %lld\n", c.ranges, c.wrong_range, anneals, bad_anneal);
    const bool pass = c.applied >= 10000 && !c.wrong_i && !c.wrong_p && !c.wrong_ok && !c.wrong_terms && !c.wrong_state && !c.wrong_range && !bad_anneal;
    printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
