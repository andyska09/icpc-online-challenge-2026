#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main solver_main
#include "main.cpp"
#undef main
#pragma GCC diagnostic pop

vector<int> lo0, hi0;
vector<pair<int, int>> edges;
vector<vector<int>> must_before, must_after;
ll q_sum;

struct Totals {
    ll g, e, c;
};

Totals totals(const vector<int>& order) {
    Totals t{0, 0, 0};
    ll tokens = L0;
    for (int k = 0; k < n; ++k) {
        const int a = order[k];
        t.c += pin[a] * tokens + pout[a] * O[a], tokens += O[a];
        if (k + 1 < n) t.g += S[a * n + order[k + 1]], t.e += R[a * n + order[k + 1]];
    }
    return t;
}

double log_points(const Totals& t) { return log(max(double(q_sum + t.g), 1e-9)) - 2e-6 * double(t.e) - double(t.c) / double(B); }

double linear(const Totals& t, double gain_weight) { return gain_weight * double(t.g) - 2e-6 * double(t.e) - double(t.c) / double(B); }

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
    return totals(order).c <= B;
}

bool moved_fit(const vector<int>& order, const vector<int>& at, const vector<int>& place) {
    for (int p : place) {
        const int a = order[p];
        if (p < lo0[a] || p > hi0[a]) return false;
        for (int b : must_before[a])
            if (at[b] >= p) return false;
        for (int b : must_after[a])
            if (at[b] <= p) return false;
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

const char* SHAPES[5] = {"run", "far", "one_between", "scattered", "edge"};

int main(int argc, char** argv) {
    const int steps = argc > 1 ? atoi(argv[1]) : 2000;
    read_input();
    lo0 = lo, hi0 = hi;
    must_before.assign(n, {}), must_after.assign(n, {});
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
            if (edge[a * n + b]) edges.push_back({a, b}), must_after[a].push_back(b), must_before[b].push_back(a);
    tighten();
    vector<int> start = build_order();
    TIME_LIMIT = elapsed() + 0.3;
    if (cost_of(start) > B) start = repair(start);
    reduce_edges();
    for (ll q : Q) Q_SUM += q;
    q_sum = 0;
    for (ll q : Q) q_sum += q;
    if (n < 3 || totals(start).c > B) {
        printf("skip n %d cost %lld budget %lld\n", n, totals(start).c, B);
        return 0;
    }
    const vector<int> greedy = greedy_order(1.0 / max(double(Q_SUM + fresh(start).G), 1.0));
    if (!greedy.empty() && points_of(greedy) > points_of(start)) start = greedy;

    int step = 0;
    vector<int> place;
    double target = 0;
    auto check = [&](bool ok, const string& what) {
        if (ok) return;
        fprintf(stderr, "FAIL %s: step %d target %s places", what.c_str(), step, target == -HUGE_VAL ? "-inf" : "cur");
        for (int p : place) fprintf(stderr, " %d", p);
        fprintf(stderr, "\n");
        exit(1);
    };
    auto same = [&](const State& a, const State& b, const string& what) {
        const char* field = first_difference(a, b);
        check(!field, what + ": " + (field ? field : "") + " differs");
    };
    check(valid(start), "start order valid");
    State st = fresh(start);
    LIST_SIZE = min(LIST_SIZE, n - 1);
    build_penalty();
    build_lists(st.G);
    const double inv_b = 1.0 / double(B);
    mt19937_64 rng(20261222);
    int calls[5][2] = {}, changed[5][2] = {}, demanded = 0, pair_calls[2] = {}, pair_changed[2] = {}, shaken = 0;
    for (; step < steps; ++step) {
        place.clear();
        target = 0;
        if (step % 300 == 0) build_lists(st.G);
        const int kind = int(rng() % 8);
        if (kind == 0) {
            vector<int> next = st.ord;
            const int i = int(rng() % n), j = clamp(i + int(rng() % 21) - 10, 0, n - 1);
            if (rng() % 2) swap(next[i], next[j]);
            else if (i < j) rotate(next.begin() + i, next.begin() + i + 1, next.begin() + j + 1);
            else rotate(next.begin() + j, next.begin() + i, next.begin() + i + 1);
            if (valid(next)) st = fresh(next), ++shaken;
            continue;
        }
        if (kind == 1) {
            PAIR_SIZE = 3 + int(rng() % 2);
            const double cur = log_points(totals(st.ord));
            target = rng() % 2 ? cur + 1e-12 : -HUGE_VAL;
            const State before = st;
            const bool moved = pair_move(st, rng(), inv_b, target);
            check(valid(st.ord), "order after pair_move valid");
            same(st, fresh(st.ord), "state after pair_move");
            if (!moved) same(st, before, "state after pair_move without change");
            if (moved && target > -HUGE_VAL) check(log_points(totals(st.ord)) > cur, "pair_move raises the value");
            ++pair_calls[PAIR_SIZE - 3], pair_changed[PAIR_SIZE - 3] += moved;
            continue;
        }
        int shape = int(rng() % 4), k = 2 + int(rng() % 6);
        const bool touch = rng() % 4 == 0;
        vector<int> offset;
        const int k1 = 1 + int(rng() % (k - 1));
        if (shape == 0) {
            for (int j = 0; j < k; ++j) offset.push_back(j);
        } else if (shape == 1 || shape == 2) {
            const int between = shape == 2 ? 1 : 2 + int(rng() % max(1, n / 2));
            for (int j = 0; j < k1; ++j) offset.push_back(j);
            for (int j = 0; j < k - k1; ++j) offset.push_back(k1 + between + j);
        } else {
            for (int j = 0, o = 0; j < k; ++j, o += 2 + int(rng() % 10)) offset.push_back(o);
        }
        if (offset.back() + 1 > n) {
            shape = 0, k = min(k, n), offset.clear();
            for (int j = 0; j < k; ++j) offset.push_back(j);
        }
        const int span = offset.back() + 1;
        const int s = touch ? (rng() % 2 ? 0 : n - span) : int(rng() % (n - span + 1));
        for (int o : offset) place.push_back(s + o);
        const int group = place.front() == 0 || place.back() == n - 1 ? 4 : shape;

        const State before = st;
        const Totals t0 = totals(before.ord);
        const double cur = log_points(t0), gain_weight = 1.0 / max(double(q_sum + t0.g), 1e-9);
        vector<int> agents, trial = before.ord, at(n);
        for (int p : place) agents.push_back(before.ord[p]);
        sort(agents.begin(), agents.end());
        for (int p = 0; p < n; ++p) at[before.ord[p]] = p;
        double best_linear = -HUGE_VAL, best_true_in_budget = -HUGE_VAL;
        Totals best_totals{0, 0, 0};
        do {
            for (int j = 0; j < k; ++j) trial[place[j]] = agents[j], at[agents[j]] = place[j];
            if (!moved_fit(trial, at, place)) continue;
            const Totals t = totals(trial);
            const double value = linear(t, gain_weight);
            if (value > best_linear) best_linear = value, best_totals = t;
            if (t.c <= B) best_true_in_budget = max(best_true_in_budget, log_points(t));
        } while (next_permutation(agents.begin(), agents.end()));
        check(best_linear > -HUGE_VAL, "brute force finds the current order");
        const bool best_fits = best_totals.c <= B, best_better = best_fits && log_points(best_totals) > cur + 1e-9;
        demanded += best_better;

        State after[2];
        for (int pass = 0; pass < 2; ++pass) {
            target = pass == 0 ? cur + 1e-12 : -HUGE_VAL;
            State& trial_state = after[pass];
            trial_state = before;
            const bool moved = places_best(trial_state, place.data(), k, inv_b, target);
            ++calls[group][pass], changed[group][pass] += moved;
            check(valid(trial_state.ord), "order valid");
            same(trial_state, fresh(trial_state.ord), "state");
            for (int p = 0, j = 0; p < n; ++p) {
                if (j < k && place[j] == p) {
                    ++j;
                    continue;
                }
                check(trial_state.ord[p] == before.ord[p], "agents outside the places stay");
            }
            const Totals t = totals(trial_state.ord);
            if (pass == 0) check(log_points(t) >= cur - 1e-13, "value never goes down");
            if (moved) {
                check(trial_state.ord != before.ord, "a change changes the order");
                if (pass == 0) check(log_points(t) > cur, "a change raises the value");
                check(fabs(linear(t, gain_weight) - best_linear) <= 1e-9, "new order has the best linear value");
            } else {
                same(trial_state, before, "state without change");
            }
            if (best_better) check(moved, "better order in budget is applied");
            if (pass == 1 && !moved) {
                check(!best_fits || best_linear <= linear(t0, gain_weight) + 1e-9, "no change only if the current order is best or the best is over budget");
                check(!best_fits || best_true_in_budget <= cur + 1e-9, "no change only if no order in budget is better or the best is over budget");
            }
        }
        st = rng() % 4 ? after[0] : after[1];
    }
    const vector<int> final_order = st.ord;
    check(valid(final_order), "final order valid");
    printf("ok demanded %d shaken %d", demanded, shaken);
    for (int g = 0; g < 5; ++g) printf(" %s %d/%d,%d/%d", SHAPES[g], changed[g][0], calls[g][0], changed[g][1], calls[g][1]);
    printf(" pair3 %d/%d pair4 %d/%d\n", pair_changed[0], pair_calls[0], pair_changed[1], pair_calls[1]);
}
