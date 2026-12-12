#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main solver_main
#include "main.cpp"
#undef main
#pragma GCC diagnostic pop

#include <map>

vector<int> lo0, hi0;
vector<pair<int, int>> edges;

[[noreturn]] void fail(const string& what) {
    printf("FAIL %s\n", what.c_str());
    exit(1);
}

bool fits_rules(const vector<int>& order) {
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

int moved_most(const vector<int>& from, const vector<int>& to) {
    vector<int> at(n);
    for (int k = 0; k < n; ++k) at[from[k]] = k;
    int most = 0;
    for (int k = 0; k < n; ++k) most = max(most, abs(k - at[to[k]]));
    return most;
}

double tangent(const vector<int>& order, double lambda, double cost_weight) {
    double v = 0;
    ll tokens = L0;
    for (int k = 0; k < n; ++k) {
        const int a = order[k];
        if (k) v += lambda * double(S[order[k - 1] * n + a]) - 2e-6 * double(R[order[k - 1] * n + a]);
        v -= cost_weight * double(pin[a]) * double(tokens);
        tokens += O[a];
    }
    return v;
}

ll gain_of(const vector<int>& order) {
    ll g = 0;
    for (int k = 0; k + 1 < n; ++k) g += S[order[k] * n + order[k + 1]];
    return g;
}

double true_value(const vector<int>& order) {
    State st;
    st.build(order);
    return value_of(st.G, st.E, st.C);
}

bool near(double a, double b) { return fabs(a - b) <= 1e-9 * max(1.0, fabs(a)); }

double subset_best(const vector<int>& cur, int d, double lambda, double cost_weight) {
    vector<int> old(n);
    vector<ll> mask_of_pred(n, 0);
    for (int k = 0; k < n; ++k) old[cur[k]] = k;
    for (auto [a, b] : edges) mask_of_pred[b] |= 1LL << a;
    map<pair<ll, int>, double> layer{{{0LL, -1}, 0.0}};
    for (int q = 0; q < n; ++q) {
        map<pair<ll, int>, double> next;
        for (const auto& [key, value] : layer) {
            const auto [set, last] = key;
            ll tokens = L0;
            bool dead = false;
            for (int a = 0; a < n; ++a) {
                if (set >> a & 1) tokens += O[a];
                else dead |= old[a] + d < q;
            }
            if (dead) continue;
            for (int x = 0; x < n; ++x) {
                if ((set >> x & 1) || abs(q - old[x]) > d || q < lo0[x] || q > hi0[x] || (mask_of_pred[x] & ~set)) continue;
                double v = value - cost_weight * double(pin[x]) * double(tokens);
                if (last >= 0) v += lambda * double(S[last * n + x]) - 2e-6 * double(R[last * n + x]);
                const pair<ll, int> to{set | 1LL << x, x};
                const auto it = next.find(to);
                if (it == next.end() || v > it->second) next[to] = v;
            }
        }
        layer.swap(next);
    }
    double best = -HUGE_VAL;
    for (const auto& [key, value] : layer) best = max(best, value);
    return best;
}

vector<int> shaken(vector<int> order, mt19937_64& rng, int moves) {
    for (int t = 0; t < moves; ++t) {
        vector<int> next = order;
        const int i = int(rng() % n), j = clamp(i + int(rng() % 21) - 10, 0, n - 1);
        if (rng() % 2) swap(next[i], next[j]);
        else if (i < j) rotate(next.begin() + i, next.begin() + i + 1, next.begin() + j + 1);
        else rotate(next.begin() + j, next.begin() + i, next.begin() + i + 1);
        if (fits_rules(next)) order = next;
    }
    return order;
}

int checks = 0, better = 0;

void check_dp(const vector<int>& cur, int d, double lambda, double cost_weight, double brute) {
    corridor.setup(d);
    vector<int> out;
    const double dp = corridor.best_order(cur, lambda, cost_weight, HUGE_VAL, out);
    const string tag = " d " + to_string(d);
    if (dp == -HUGE_VAL) fail("no order" + tag);
    if (!fits_rules(out)) fail("order breaks a rule" + tag);
    if (moved_most(cur, out) > d) fail("an agent moves more than d" + tag);
    if (!near(tangent(out, lambda, cost_weight), dp)) fail("value of the order differs from the program" + tag);
    if (dp < tangent(cur, lambda, cost_weight) - 1e-9) fail("value below the start" + tag);
    if (brute > -HUGE_VAL && !near(dp, brute)) fail("value differs from the brute force" + tag + " dp " + to_string(dp) + " brute " + to_string(brute));
    ++checks, better += dp > tangent(cur, lambda, cost_weight) + 1e-9;
}

void exact(mt19937_64& rng, int starts) {
    vector<vector<int>> rules_ok;
    if (n <= 9) {
        vector<int> perm(n);
        for (int k = 0; k < n; ++k) perm[k] = k;
        do
            if (fits_rules(perm)) rules_ok.push_back(perm);
        while (next_permutation(perm.begin(), perm.end()));
    }
    vector<int> base = build_order();
    if (!fits_rules(base)) {
        if (rules_ok.empty()) {
            printf("skip no start\n");
            exit(0);
        }
        base = rules_ok[0];
    }
    int budget_cases = 0;
    for (int t = 0; t < starts; ++t) {
        const vector<int> cur = n <= 9 ? rules_ok[rng() % rules_ok.size()] : shaken(base, rng, 200);
        const double lambda = 1.0 / max(double(Q_SUM + gain_of(cur)), 1e-9);
        for (int round = 0; round < 2; ++round) {
            const double mu = round ? double(rng() % 400) / 100 : 0, cost_weight = (1 + mu) / double(B);
            double by_shift[10], in_budget[10];
            fill(by_shift, by_shift + 10, -HUGE_VAL), fill(in_budget, in_budget + 10, -HUGE_VAL);
            for (const vector<int>& perm : rules_ok) {
                const int shift = min(moved_most(cur, perm), 9);
                const double v = tangent(perm, lambda, cost_weight);
                by_shift[shift] = max(by_shift[shift], v);
                if (cost_of(perm) <= B) in_budget[shift] = max(in_budget[shift], v);
            }
            for (int d = 1; d <= MAX_CORRIDOR; ++d) {
                double brute = -HUGE_VAL, brute_budget = -HUGE_VAL;
                for (int s = 0; s <= d; ++s) brute = max(brute, by_shift[s]), brute_budget = max(brute_budget, in_budget[s]);
                const double by_subsets = subset_best(cur, d, lambda, cost_weight);
                if (n <= 9 && !near(by_subsets, brute)) fail("the two brute forces differ");
                check_dp(cur, d, lambda, cost_weight, by_subsets);
                vector<int> out;
                corridor.best_order(cur, lambda, cost_weight, HUGE_VAL, out);
                if (n <= 9 && cost_of(out) <= B) {
                    if (!near(tangent(out, lambda, cost_weight), brute_budget)) fail("best order in budget differs");
                    ++budget_cases;
                }
            }
        }
    }
    printf("ok exact n %d checks %d better %d in_budget %d\n", n, checks, better, budget_cases);
}

void large(mt19937_64& rng, double anneal_seconds) {
    vector<int> start = build_order();
    if (cost_of(start) > B) start = cheapen(start, elapsed() + 0.2, 1);
    if (cost_of(start) > B) start = repair(start, elapsed() + 0.3);
    if (cost_of(start) > B || !fits_rules(start)) {
        printf("skip no start in budget\n");
        exit(0);
    }
    TIME_LIMIT = elapsed() + anneal_seconds;
    const vector<int> annealed = anneal(start);
    const vector<int> starts[3] = {start, annealed, shaken(start, rng, 3 * n)};
    int gains = 0, over = 0, calls = 0;
    for (const vector<int>& cur : starts) {
        if (!fits_rules(cur)) fail("start breaks a rule");
        const double lambda = 1.0 / max(double(Q_SUM + gain_of(cur)), 1e-9);
        for (int d = 1; d <= MAX_CORRIDOR; ++d) {
            check_dp(cur, d, lambda, 1.0 / double(B), -HUGE_VAL);
            vector<int> out;
            corridor.best_order(cur, lambda, 1.0 / double(B), HUGE_VAL, out);
            over += cost_of(out) > B;
            if (cost_of(cur) > B) continue;
            CORRIDOR = d;
            const vector<int> stepped = corridor_step(cur, elapsed() + 10);
            ++calls;
            if (!fits_rules(stepped) || cost_of(stepped) > B) fail("step order invalid d " + to_string(d));
            const double before = true_value(cur), after = true_value(stepped);
            if (after < before) fail("step lowers the value d " + to_string(d));
            gains += after > before;
        }
    }
    printf("ok large n %d checks %d better %d steps %d gains %d over_budget_at_mu0 %d\n", n, checks, better, calls, gains, over);
}

int main(int argc, char** argv) {
    if (argc < 3) fail("usage: test exact STARTS | test large ANNEAL_SECONDS");
    const string mode = argv[1];
    read_input();
    lo0 = lo, hi0 = hi;
    for (int a = 0; a < n; ++a)
        for (int b : succ[a]) edges.push_back({a, b});
    tighten();
    reduce_edges();
    for (ll q : Q) Q_SUM += q;
    if (n < 3) {
        printf("skip n %d\n", n);
        return 0;
    }
    mt19937_64 rng(20261212);
    if (mode == "exact") exact(rng, atoi(argv[2]));
    else large(rng, atof(argv[2]));
}
