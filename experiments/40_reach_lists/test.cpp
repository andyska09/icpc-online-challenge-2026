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
    return true;
}

vector<int> moved(const vector<int>& order, int i, int t) {
    vector<int> next = order;
    if (i < t) rotate(next.begin() + i, next.begin() + i + 1, next.begin() + t + 1);
    else rotate(next.begin() + t, next.begin() + i, next.begin() + i + 1);
    return next;
}

void fail(const string& what) {
    printf("FAIL %s\n", what.c_str());
    exit(1);
}

struct Counts {
    ll pairs = 0, adjacent = 0, reach = 0, by_b = 0, by_a = 0, targets = 0, lists = 0;
};

void check_lists(const State& st, int mode) {
    REACH = mode;
    build_lists(st);
    for (int a = 0; a < n; ++a)
        for (int follower = 0; follower < 2; ++follower) {
            auto score = [&](int b) { return follower ? arc_score(a, b) : arc_score(b, a); };
            auto ok = [&](int b) { return b != a && arc_ok[follower ? a * n + b : b * n + a]; };
            auto near = [&](int b) { return follower ? reachable(st, a, b) : reachable(st, b, a); };
            const int count = follower ? next_count[a] : prev_count[a];
            const int* list = &(follower ? next_of : prev_of)[size_t(a) * LIST_SIZE];
            vector<double> all;
            for (int b = 0; b < n; ++b)
                if (ok(b)) all.push_back(score(b));
            sort(all.rbegin(), all.rend());
            const double head = follower ? out_best[a] : in_best[a];
            if (!all.empty() && fabs(head - all[0]) > 1e-12) fail("the best arc of an agent is not the best of all arcs");
            const double second = all.size() > 1 ? all[1] : all.empty() ? 0 : all[0];
            vector<char> in_list(n, 0);
            int eligible = 0;
            for (int b = 0; b < n; ++b) eligible += ok(b) && (mode == 0 || near(b));
            for (int h = 0; h < count; ++h) {
                const int b = list[h];
                in_list[b] = 1;
                if (!ok(b)) fail("a list holds an arc that arc_ok forbids");
                if ((mode == 1 || mode == 3) && !near(b)) fail("a reachable list holds an arc that is not reachable");
                if (mode == 2 && !near(b) && score(b) < second - 1e-12) fail("a list holds a far arc outside the best 2");
                if (h && score(b) > score(list[h - 1]) + 1e-12) fail("a list is not sorted by score");
            }
            if (count > LIST_SIZE || count < min(LIST_SIZE, eligible) || (mode != 2 && count != min(LIST_SIZE, eligible)))
                fail("a list has the wrong length");
            for (int b = 0; b < n; ++b)
                if (ok(b) && (mode == 0 || near(b)) && !in_list[b] && count && score(b) > score(list[count - 1]) + 1e-12)
                    fail("a list leaves out a better arc");
        }
}

void check_state(const vector<int>& order, Counts& counts) {
    State st;
    st.build(order);
    REACH = 1;
    build_spans(st);
    vector<char> fits(size_t(n) * n, 0), made(size_t(n) * n, 0);
    vector<int> before(size_t(n) * n, -1), after(size_t(n) * n, -1);
    for (int x = 0; x < n; ++x) {
        const int i = st.pos[x];
        if (span_lo[x] > i || span_hi[x] < i) fail("the range of an agent leaves out its own place");
        for (int t = 0; t < n; ++t) {
            if (t == i) continue;
            const vector<int> next = moved(order, i, t);
            const bool ok = valid(next), inside = span_lo[x] <= t && t <= span_hi[x];
            if (ok != inside) fail("run_range differs from a full check of a move of one agent");
            ++counts.targets;
            if (!ok) continue;
            fits[size_t(x) * n + t] = 1;
            if (t > 0) before[size_t(x) * n + t] = next[t - 1], made[size_t(next[t - 1]) * n + x] = 1;
            if (t + 1 < n) after[size_t(x) * n + t] = next[t + 1], made[size_t(x) * n + next[t + 1]] = 1;
        }
    }
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b) {
            if (a == b) continue;
            ++counts.pairs;
            const int pa = st.pos[a], pb = st.pos[b];
            const bool adjacent = pb == pa + 1, brute = adjacent || made[size_t(a) * n + b], rule = reachable(st, a, b);
            if (rule != brute) fail("the rule and the brute force differ for an arc");
            counts.adjacent += adjacent, counts.reach += rule;
            if (adjacent) continue;
            const bool b_moves = pb > pa ? span_lo[b] <= pa + 1 : span_hi[b] >= pa;
            const bool a_moves = pa < pb ? span_hi[a] >= pb - 1 : span_lo[a] <= pb;
            const int to_b = pb > pa ? pa + 1 : pa, to_a = pa < pb ? pb - 1 : pb;
            if (b_moves && !(fits[size_t(b) * n + to_b] && before[size_t(b) * n + to_b] == a)) fail("the move of b does not make the arc");
            if (a_moves && !(fits[size_t(a) * n + to_a] && after[size_t(a) * n + to_a] == b)) fail("the move of a does not make the arc");
            counts.by_b += b_moves, counts.by_a += a_moves;
        }
    vector<char> near(size_t(n) * n);
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b) near[size_t(a) * n + b] = a != b && reachable(st, a, b);
    REACH = 3;
    build_spans(st);
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
            if (near[size_t(a) * n + b] && !reachable(st, a, b)) fail("an arc that one move makes is not reachable without the agents that cannot shift");
    const bool unconstrained = edges.empty() && all_of(lo0.begin(), lo0.end(), [](int v) { return v == 0; }) &&
                               all_of(hi0.begin(), hi0.end(), [](int v) { return v == n - 1; });
    for (int size : {8, 12}) {
        LIST_SIZE = min(size, n - 1);
        vector<int> next0, prev0, nc0, pc0;
        vector<double> out0, in0;
        for (int mode = 0; mode < 4; ++mode) {
            check_lists(st, mode);
            if (mode == 0) next0 = next_of, prev0 = prev_of, nc0 = next_count, pc0 = prev_count, out0 = out_best, in0 = in_best;
            ++counts.lists;
        }
        REACH = 1;
        build_lists(st);
        if (unconstrained && (next0 != next_of || prev0 != prev_of || nc0 != next_count || pc0 != prev_count || out0 != out_best || in0 != in_best))
            fail("without constraints the reachable lists differ from the lists of now");
    }
}

int main(int argc, char** argv) {
    const int states = argc > 1 ? atoi(argv[1]) : 6;
    read_input();
    lo0 = lo, hi0 = hi;
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
            if (edge[a * n + b]) edges.push_back({a, b});
    tighten();
    vector<int> order = build_order();
    reduce_edges();
    for (ll q : Q) Q_SUM += q;
    if (n < 3 || !valid(order)) {
        printf("skip n %d\n", n);
        return 0;
    }
    build_penalty();
    mt19937_64 rng(20261222);
    Counts counts;
    ll walked = 0;
    for (int s = 0; s < states; ++s) {
        for (int step = 0; step < 3 * n; ++step) {
            const int i = int(rng() % n), t = int(rng() % n);
            if (i == t) continue;
            vector<int> next = moved(order, i, t);
            if (valid(next)) order = next, ++walked;
        }
        check_state(order, counts);
    }
    printf("ok n %d states %d walked %lld pairs %lld adjacent %lld reachable %lld by_b %lld by_a %lld targets %lld lists %lld\n", n, states, walked, counts.pairs, counts.adjacent,
           counts.reach, counts.by_b, counts.by_a, counts.targets, counts.lists);
}
