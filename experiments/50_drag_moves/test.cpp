#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main solver_main
#include "main.cpp"
#undef main
#pragma GCC diagnostic pop

vector<pair<int, int>> edges;

vector<int> load(const char* path) {
    if (!freopen(path, "r", stdin)) fprintf(stderr, "cannot open %s\n", path), exit(2);
    read_input();
    given_lo = lo, given_hi = hi;
    edges.clear();
    for (int u = 0; u < n; ++u)
        for (int v : succ[u]) edges.push_back({u, v});
    tighten();
    vector<int> order = build_order();
    if (cost_of(order) > B) order = repair(order, elapsed() + 0.05);
    reduce_edges();
    Q_SUM = 0;
    for (ll q : Q) Q_SUM += q;
    all_full = true;
    for (int a = 0; a < n; ++a) all_full &= full(a);
    drag_on = !edges.empty();
    drag_seg.assign(n, 0), drag_in.assign(n, 0);
    return order;
}

bool precedence_holds(const vector<int>& order) {
    vector<int> at(n);
    for (int k = 0; k < n; ++k) at[order[k]] = k;
    for (auto [u, v] : edges)
        if (at[u] >= at[v]) return false;
    return true;
}

bool valid(const vector<int>& order) {
    for (int k = 0; k < n; ++k)
        if (k < given_lo[order[k]] || k > given_hi[order[k]]) return false;
    return precedence_holds(order);
}

Delta recount(const vector<int>& order) {
    Delta f{0, 0, 0};
    ll tokens = L0;
    for (int k = 0; k < n; ++k) {
        const int a = order[k];
        f.c += pin[a] * tokens + pout[a] * O[a];
        tokens += O[a];
        if (k + 1 < n) f.g += S[a * n + order[k + 1]], f.e += R[a * n + order[k + 1]];
    }
    return f;
}

bool same(const State& a, const State& b) {
    bool ok = a.ord == b.ord && a.pos == b.pos && a.pre_o == b.pre_o && a.pre_p == b.pre_p && a.G == b.G && a.E == b.E && a.C == b.C;
    for (int s = 0; s < MAX_RUN; ++s) ok = ok && a.stuck_lo[s] == b.stuck_lo[s] && a.stuck_hi[s] == b.stuck_hi[s];
    return ok;
}

struct Counts {
    ll tried = 0, by_wall = 0, carried = 0, applied = 0, noop = 0, wrong_delta = 0, broken = 0, wrong_claim = 0, wrong_state = 0;
    ll wrong_target = 0, bad_start = 0, bad_anneal = 0, best = 0, best_found = 0, wrong_best = 0;
    int shown = 0;
    void show(const char* what, const char* path, int i, int j) {
        if (shown++ < 20) fprintf(stderr, "%s: %s n=%d at %d %d\n", what, path, n, i, j);
    }
};

void walk(State& st, ll steps, mt19937_64& g, Counts& c, const char* path) {
    auto below = [&](int m) { return int(g() % uint64_t(m)); };
    for (ll s = 0; s < steps; ++s) {
        const int i = below(n), mode = below(3);
        const bool forward = below(2), by_wall = mode == 0;
        int j;
        Delta chosen{0, 0, 0};
        if (mode == 2) {
            const double inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9), inv_b = 1.0 / double(B);
            j = drag_best(st, i, forward, inv_qg, inv_b, chosen);
            const int x = st.ord[i];
            int wall = forward ? n : -1;
            for (int t = 0; t < n; ++t)
                if (forward ? edge[x * n + st.ord[t]] && t < wall : edge[st.ord[t] * n + x] && t > wall) wall = t;
            const int far = forward ? min(n - 1, i + DRAG_REACH) : max(0, i - DRAG_REACH);
            double top = -1e300;
            for (int t = wall + (forward ? 1 : -1); forward ? t <= far : t >= far; t += forward ? 1 : -1) {
                Delta d;
                if (!drag_change(st, i, t, d) || st.C + d.c > B) continue;
                top = max(top, double(d.g) * inv_qg - 2e-6 * double(d.e) - double(d.c) * inv_b);
            }
            const double got = j < 0 ? -1e300 : double(chosen.g) * inv_qg - 2e-6 * double(chosen.e) - double(chosen.c) * inv_b;
            ++c.best;
            if (fabs(got - top) > 1e-12 * max(1.0, fabs(top))) ++c.wrong_best, c.show("best target", path, i, j);
            if (j < 0) continue;
            ++c.best_found;
        } else if (by_wall) {
            j = drag_target(st, i, forward, below(65536));
            if (j < 0) continue;
            const int x = st.ord[i];
            bool crosses = false;
            for (int t = min(i, j); t <= max(i, j); ++t)
                crosses |= forward ? edge[x * n + st.ord[t]] != 0 : edge[st.ord[t] * n + x] != 0;
            if (!crosses || abs(j - i) > DRAG_REACH || (j > i) != forward) ++c.wrong_target, c.show("target", path, i, j);
            ++c.by_wall;
        } else {
            j = i + (forward ? 1 : -1) * (1 + below(DRAG_REACH));
            if (j < 0 || j >= n) continue;
        }
        ++c.tried;
        Delta d;
        const bool claimed = drag_change(st, i, j, d);
        const int a = min(i, j), b = max(i, j);
        vector<int> next = st.ord;
        copy(drag_seg.begin(), drag_seg.begin() + (b - a + 1), next.begin() + a);
        vector<int> sorted_old(st.ord.begin() + a, st.ord.begin() + b + 1), sorted_new(next.begin() + a, next.begin() + b + 1);
        sort(sorted_old.begin(), sorted_old.end()), sort(sorted_new.begin(), sorted_new.end());
        if (sorted_old != sorted_new) ++c.broken, c.show("not a permutation of the segment", path, i, j);
        const Delta was = recount(st.ord), now = recount(next);
        if (d.g != now.g - was.g || d.e != now.e - was.e || d.c != now.c - was.c) ++c.wrong_delta, c.show("change", path, i, j);
        if (mode == 2 && (!claimed || d.g != chosen.g || d.e != chosen.e || d.c != chosen.c)) ++c.wrong_best, c.show("best change", path, i, j);
        if (!precedence_holds(next)) ++c.broken, c.show("precedence broken", path, i, j);
        const bool truth = next != st.ord && valid(next);
        c.noop += next == st.ord;
        if (claimed != truth) ++c.wrong_claim, c.show(claimed ? "invalid taken" : "valid refused", path, i, j);
        if (!truth) continue;
        int moved_along = 0;
        for (int t = a; t <= b; ++t) moved_along += next[t] != st.ord[i] && (forward ? has(reach_set, st.ord[i], next[t]) : has(reach_set, next[t], st.ord[i]));
        c.carried += moved_along > 0;
        drag_apply(st, i, j, d);
        ++c.applied;
        State fresh;
        fresh.build(next);
        if (!same(st, fresh)) ++c.wrong_state, c.show("state", path, i, j);
    }
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: test STEPS FILE...\n");
        return 2;
    }
    const ll steps = atoll(argv[1]);
    Counts c;
    int files = 0;
    for (int f = 2; f < argc; ++f) {
        vector<int> order = load(argv[f]);
        if (n < 2 || edges.empty()) continue;
        ++files;
        if (!valid(order)) {
            ++c.bad_start, fprintf(stderr, "first order not valid: %s\n", argv[f]);
            continue;
        }
        mt19937_64 g{uint64_t(f)};
        DRAG_REACH = f % 2 ? 16 : 64;
        State st;
        st.build(order);
        walk(st, steps, g, c, argv[f]);
        if (cost_of(order) > B) continue;
        DRAG_SHARE = 50, DRAG_BEST = f % 2;
        TIME_LIMIT = elapsed() + 0.05;
        LIST_SIZE = 8;
        order = anneal(order);
        if (!valid(order) || cost_of(order) > B) ++c.bad_anneal, fprintf(stderr, "anneal order not valid: %s\n", argv[f]);
        st.build(order);
        walk(st, steps / 3, g, c, argv[f]);
    }
    printf("%d files with precedence: %lld drags tried (%lld to a target past the wall), %lld no change, %lld applied (%lld carry an agent along), drags in anneal %lld applied %lld\n",
           files, c.tried, c.by_wall, c.noop, c.applied, c.carried, drags[0], drags[2]);
    printf("best targets %lld (found %lld, wrong %lld), wrong change %lld, precedence broken %lld, wrong validity %lld, wrong state %lld, wrong target %lld, invalid first order %lld, invalid anneal order %lld\n", c.best, c.best_found, c.wrong_best,
           c.wrong_delta, c.broken, c.wrong_claim, c.wrong_state, c.wrong_target, c.bad_start, c.bad_anneal);
    const bool pass = files >= 5 && c.applied >= 1000 && c.carried >= 100 && drags[2] > 0 && !c.wrong_delta && !c.broken && !c.wrong_claim &&
                      !c.wrong_state && !c.wrong_target && !c.bad_start && !c.bad_anneal && c.best_found >= 100 && !c.wrong_best;
    printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
