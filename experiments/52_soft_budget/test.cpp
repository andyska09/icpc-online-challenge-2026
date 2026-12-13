#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main solver_main
#include SOLVER
#undef main
#pragma GCC diagnostic pop

#include <cstring>

void load(const char* path) {
    if (!freopen(path, "r", stdin)) fprintf(stderr, "cannot open %s\n", path), exit(2);
    read_input();
    given_lo = lo, given_hi = hi;
    tighten();
    reduce_edges();
    Q_SUM = 0;
    for (ll q : Q) Q_SUM += q;
    LIST_SIZE = min(8, n - 1);
}

bool same_state(const State& a, const State& b) {
    bool ok = a.ord == b.ord && a.pos == b.pos && a.pre_o == b.pre_o && a.pre_p == b.pre_p && a.G == b.G && a.E == b.E && a.C == b.C;
    for (int s = 0; s < MAX_RUN; ++s)
        ok = ok && a.stuck_lo[s] == b.stuck_lo[s] && a.stuck_hi[s] == b.stuck_hi[s] && a.any_lo[s] == b.any_lo[s] && a.any_hi[s] == b.any_hi[s];
    return ok;
}

struct Tally {
    ll moves = 0, applied = 0, wrong_value = 0, wrong_bound = 0, wrong_state = 0;
    ll windows = 0, taken = 0, wrong_window = 0, anneals = 0, bad_anneal = 0, over_runs = 0;
    int shown = 0;
    void show(const char* what, const char* path, int i, int j, int k) {
        if (shown++ < 20) fprintf(stderr, "%s: %s n=%d at %d %d %d\n", what, path, n, i, j, k);
    }
};

double fresh_search(const vector<int>& order) {
    State st;
    st.build(order);
    return search_value(st.G, st.E, st.C);
}

void check_window(State& st, bool chain, double target, Tally& c, const char* path, uint64_t r, int t) {
    const State before = st;
    const bool took = chain ? chain_move(st, t, target, 1.0 / double(B)) : pair_move(st, r, 1.0 / double(B), target);
    ++c.windows;
    State fresh;
    fresh.build(st.ord);
    bool ok = same_state(st, fresh) && placed_ok(st.ord);
    if (took) ok = ok && st.C <= CAP && search_value(st.G, st.E, st.C) >= target, ++c.taken;
    else ok = ok && same_state(st, before);
    if (!ok) ++c.wrong_window, c.show(chain ? "chain move" : "pair window", path, t, int(took), 0), st = fresh;
}

void walk(const char* path, ll steps, mt19937_64& g, Tally& c) {
    State st;
    st.build(build_order());
    if (!placed_ok(st.ord)) return;
    const ll saved_b = B;
    B = max<ll>(1, st.C / 2 + ll(g() % uint64_t(st.C)));
    CAP = B + ll(g() % uint64_t(B / 2 + 1));
    build_penalty();
    build_lists(st);
    double scale = 0;
    auto below = [&](int m) { return int(g() % uint64_t(m)); };
    for (ll s = 0; s < steps; ++s) {
        PRICE = (s % 3 == 0 ? 0 : 1.0 / double(B)) * pow(10.0, below(9) - 4);
        if (s % 40 == 0) {
            const double now = search_value(st.G, st.E, st.C), slack = scale * log((below(1000) + 0.5) / 1000.0);
            check_window(st, s % 80 == 0, now + slack, c, path, g(), below(n - 1));
            continue;
        }
        int i, j, k = -1;
        if (below(2)) {
            i = below(n - 1), j = below(n - 1);
            if (i > j) swap(i, j);
            k = j + 1 + below(below(4) ? min(4, n - 1 - j) : n - 1 - j);
            if (below(2)) j = i + below(min(4, k - i));
            if (!block_valid(st, i, j, k)) continue;
        } else {
            i = below(n), j = below(n);
            if (i == j) continue;
            if (i > j) swap(i, j);
            if (!swap_valid(st, i, j)) continue;
        }
        ++c.moves;
        const ll cost = k < 0 ? swap_cost(st, i, j) : block_cost(st, i, j, k);
        if (st.C + cost > CAP) continue;
        const Delta d = k < 0 ? swap_change(st, i, j, cost) : block_change(st, i, j, k, cost);
        vector<int> next = st.ord;
        if (k < 0) swap(next[i], next[j]);
        else rotate(next.begin() + i, next.begin() + j + 1, next.begin() + k + 1);
        const double inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9), inv_b = 1.0 / double(B);
        const double extra = PRICE > 0 ? PRICE * (over(st.C + cost) - over(st.C)) : 0.0;
        const double bound = double(d.g) * inv_qg - 2e-6 * double(d.e) - double(d.c) * inv_b - extra;
        const double change = search_value(st.G + d.g, st.E + d.e, st.C + d.c) - search_value(st.G, st.E, st.C);
        const double truth = fresh_search(next) - fresh_search(st.ord);
        if (fabs(change - truth) > 1e-9 * max(1.0, fabs(truth))) ++c.wrong_value, c.show("value change", path, i, j, k);
        if (bound < truth - 1e-9 * max(1.0, fabs(truth))) ++c.wrong_bound, c.show("bound below the change", path, i, j, k);
        scale = 0.99 * scale + 0.01 * fabs(truth);
        if (k < 0) swap(st.ord[i], st.ord[j]), st.refresh(i, j);
        else rotate_blocks(st.ord, i, j, k), st.refresh(i, k);
        st.G += d.g, st.E += d.e, st.C += d.c;
        ++c.applied;
        State fresh;
        fresh.build(st.ord);
        if (!same_state(st, fresh)) ++c.wrong_state, c.show("state", path, i, j, k), st = fresh;
    }
    B = saved_b, CAP = B, PRICE = 0;
}

void run_anneal(const char* path, double seconds, double tighter, Tally& c) {
    vector<int> order = build_order();
    if (!placed_ok(order)) return;
    const ll saved_b = B;
    B = max(cost_of(order), ll(double(cost_of(order)) * tighter));
    OVER = 0;
    const vector<int> out = anneal(order, elapsed() + seconds);
    ++c.anneals, c.over_runs += OVER;
    const bool ok = placed_ok(out) && cost_of(out) <= B && CAP == B && PRICE == 0;
    if (!ok) ++c.bad_anneal, c.show("anneal", path, SOFT_SHARE, int(RETURN_SHARE * 100), int(tighter * 1000));
    B = saved_b, CAP = B;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: test STEPS FILE...\n");
        return 2;
    }
    const ll steps = atoll(argv[1]);
    Tally c;
    for (int f = 2; f < argc; ++f) {
        load(argv[f]);
        if (n < 4) continue;
        mt19937_64 g(f * 7 + 1);
        walk(argv[f], steps, g, c);
        const int shares[3] = {50, 100, 50};
        const double returns[3] = {0.05, 0.05, 0}, tighter[3] = {1.0005, 1.01, 1.0};
        for (int v = 0; v < 3; ++v) {
            SOFT = 1, SOFT_SHARE = shares[v], RETURN_SHARE = returns[v], LIMIT = 1.2;
            run_anneal(argv[f], 0.01, tighter[v], c);
        }
        SOFT = 1, SOFT_SHARE = 50, RETURN_SHARE = 0.05, LIMIT = 1.05;
    }
    printf("moves %lld, applied %lld, wrong value change %lld, prefilter bound below the change %lld, wrong state %lld\n",
           c.moves, c.applied, c.wrong_value, c.wrong_bound, c.wrong_state);
    printf("chain moves and pair windows %lld, taken %lld, wrong %lld; soft anneals %lld, over the budget in the search %lld, invalid or over the budget at the end %lld\n",
           c.windows, c.taken, c.wrong_window, c.anneals, c.over_runs, c.bad_anneal);
    const bool pass = c.applied >= 10000 && c.taken > 0 && c.over_runs > 0 && !c.wrong_value && !c.wrong_bound && !c.wrong_state && !c.wrong_window && !c.bad_anneal;
    printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
