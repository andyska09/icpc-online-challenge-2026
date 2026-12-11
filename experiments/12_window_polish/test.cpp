#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main solver_main
#include "main.cpp"
#undef main
#pragma GCC diagnostic pop

vector<int> lo0, hi0;
vector<pair<int, int>> edges;

ll full_cost(const vector<int>& order) {
    ll tokens = L0, cost = 0;
    for (int a : order) cost += pin[a] * tokens + pout[a] * O[a], tokens += O[a];
    return cost;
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
    return full_cost(order) <= B;
}

double log_points(const vector<int>& order) {
    ll g = 0, e = 0;
    for (int k = 0; k + 1 < n; ++k) g += S[order[k] * n + order[k + 1]], e += R[order[k] * n + order[k + 1]];
    ll q = 0;
    for (ll x : Q) q += x;
    return log(max(double(q + g), 1e-9)) - 2e-6 * double(e) - double(full_cost(order)) / double(B);
}

double linear(const vector<int>& order, int s, int w, double gain_weight, ll tokens) {
    double value = 0;
    for (int k = max(s - 1, 0); k <= min(s + w - 1, n - 2); ++k)
        value += gain_weight * double(S[order[k] * n + order[k + 1]]) - 2e-6 * double(R[order[k] * n + order[k + 1]]);
    for (int k = s; k < s + w; ++k) value -= double(pin[order[k]]) * double(tokens) / double(B), tokens += O[order[k]];
    return value;
}

bool window_fits(const vector<int>& order, int s, int w) {
    for (int k = s; k < s + w; ++k) {
        const int a = order[k];
        if (k < lo0[a] || k > hi0[a]) return false;
        for (int t = k + 1; t < s + w; ++t)
            if (edge[order[t] * n + a]) return false;
    }
    return true;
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
    const int steps = argc > 1 ? atoi(argv[1]) : 3000;
    read_input();
    lo0 = lo, hi0 = hi;
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
            if (edge[a * n + b]) edges.push_back({a, b});
    tighten();
    vector<int> start = build_order();
    TIME_LIMIT = elapsed() + 0.3;
    if (cost_of(start) > B) start = repair(start);
    reduce_edges();
    for (ll q : Q) Q_SUM += q;
    if (n < 3 || full_cost(start) > B) {
        printf("skip n %d cost %lld budget %lld\n", n, full_cost(start), B);
        return 0;
    }
    const vector<int> greedy = greedy_order(1.0 / max(double(Q_SUM + fresh(start).G), 1.0));
    if (!greedy.empty() && points_of(greedy) > points_of(start)) start = greedy;

    int step = 0, s = 0, w = 0;
    auto check = [&](bool ok, const string& what) {
        if (ok) return;
        fprintf(stderr, "FAIL %s: step %d s %d w %d\n", what.c_str(), step, s, w);
        exit(1);
    };
    auto same = [&](const State& a, const State& b, const string& what) {
        const char* field = first_difference(a, b);
        check(!field, what + ": " + (field ? field : "") + " differs");
    };
    check(valid(start), "start order valid");
    State st = fresh(start);
    const double inv_b = 1.0 / double(B);
    mt19937 rng(20261222);
    int windows = 0, changed = 0, demanded = 0, shaken = 0;
    for (; step < steps; ++step) {
        if (rng() % 3 == 0) {
            vector<int> next = st.ord;
            const int i = int(rng() % n), j = clamp(i + int(rng() % 21) - 10, 0, n - 1);
            if (rng() % 2) swap(next[i], next[j]);
            else if (i < j) rotate(next.begin() + i, next.begin() + i + 1, next.begin() + j + 1);
            else rotate(next.begin() + j, next.begin() + i, next.begin() + i + 1);
            if (valid(next)) st = fresh(next), ++shaken;
            continue;
        }
        w = min(n, 2 + int(rng() % 6));
        const int edge_pick = int(rng() % 8);
        s = edge_pick == 0 ? 0 : edge_pick == 1 ? n - w : int(rng() % (n - w + 1));
        const State before = st;
        const double cur = log_points(before.ord);
        ll g = 0;
        for (int k = 0; k + 1 < n; ++k) g += S[before.ord[k] * n + before.ord[k + 1]];
        ll q = 0;
        for (ll x : Q) q += x;
        const double gain_weight = 1.0 / max(double(q + g), 1e-9);
        ll tokens = L0;
        for (int k = 0; k < s; ++k) tokens += O[before.ord[k]];
        vector<int> trial = before.ord, best_order;
        sort(trial.begin() + s, trial.begin() + s + w);
        double best_linear = -HUGE_VAL;
        do {
            if (!window_fits(trial, s, w)) continue;
            const double value = linear(trial, s, w, gain_weight, tokens);
            if (value > best_linear) best_linear = value, best_order = trial;
        } while (next_permutation(trial.begin() + s, trial.begin() + s + w));
        check(!best_order.empty(), "brute force finds the current order");

        const bool moved = window_best(st, s, w, inv_b);
        ++windows, changed += moved;
        check(valid(st.ord), "order after window valid");
        same(st, fresh(st.ord), "state after window");
        for (int k = 0; k < n; ++k)
            if (k < s || k >= s + w) check(st.ord[k] == before.ord[k], "outside the window stays");
        const double after = log_points(st.ord);
        check(after >= cur, "value never goes down");
        if (moved) {
            check(st.ord != before.ord, "a change changes the order");
            check(after > cur, "a change raises the value");
            check(fabs(linear(st.ord, s, w, gain_weight, tokens) - best_linear) <= 1e-9, "new window has the best linear value");
        } else {
            same(st, before, "state without change");
        }
        if (full_cost(best_order) <= B && log_points(best_order) > cur + 1e-9) {
            ++demanded;
            check(moved, "better order in budget is applied");
        }
    }
    const State before = st;
    WINDOW = 8, TIME_LIMIT = elapsed() + 0.5;
    const vector<int> polished = polish(st.ord);
    check(valid(polished), "polished order valid");
    check(log_points(polished) >= log_points(before.ord), "polish never lowers the value");
    printf("ok windows %d changed %d demanded %d shaken %d\n", windows, changed, demanded, shaken);
}
