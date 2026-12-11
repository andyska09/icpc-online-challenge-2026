#define main solver_main
#include "main.cpp"
#undef main

#include <cstring>

vector<int> orig_lo, orig_hi;
vector<pair<int, int>> edges;

void load(const char* path) {
    if (!freopen(path, "r", stdin)) fprintf(stderr, "cannot open %s\n", path), exit(2);
    read_input();
    orig_lo = lo, orig_hi = hi;
    edges.clear();
    for (int u = 0; u < n; ++u)
        for (int v : succ[u]) edges.push_back({u, v});
    tighten();
    Q_SUM = 0;
    for (ll q : Q) Q_SUM += q;
}

Delta full(const vector<int>& order) {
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

bool valid(const vector<int>& order) {
    vector<int> at(n, -1);
    for (int k = 0; k < n; ++k) {
        const int a = order[k];
        if (at[a] >= 0 || k < orig_lo[a] || k > orig_hi[a]) return false;
        at[a] = k;
    }
    for (auto [u, v] : edges)
        if (at[u] >= at[v]) return false;
    return true;
}

struct Move {
    int i, j, k;
};

Move random_move(mt19937& rng) {
    auto below = [&](int m) { return int(rng() % unsigned(m)); };
    auto spot = [&] { return below(4) == 0 ? (below(2) ? 0 : n - 1) : below(n); };
    for (;;) {
        const int type = below(3);
        if (type == 0) {
            int i = spot(), j = below(3) == 0 ? i + (below(2) ? 1 : -1) : spot();
            if (j < 0 || j >= n || i == j) continue;
            if (i > j) swap(i, j);
            return {i, j, -1};
        }
        if (type == 1) {
            const int len = 1 + below(3);
            if (len >= n) continue;
            const int from = below(4) == 0 ? (below(2) ? 0 : n - len) : below(n - len + 1);
            const int to = below(2) ? (below(4) == 0 ? (below(2) ? 0 : n - len) : below(n - len + 1)) : from + below(33) - 16;
            if (to < 0 || to > n - len || to == from) continue;
            if (to > from) return {from, from + len - 1, to + len - 1};
            return {to, from - 1, from + len - 1};
        }
        int i = spot(), k = spot();
        if (i > k) swap(i, k);
        if (i == k) continue;
        return {i, i + below(k - i), k};
    }
}

int check_moves(ll count, unsigned seed, int files, char** paths) {
    ll tried = 0, applied = 0, wrong_delta = 0, wrong_state = 0, wrong_accept = 0, wrong_reject = 0, bad_start = 0;
    ll swaps = 0, blocks = 0;
    int shown = 0;
    auto show = [&](const char* what, const char* path, const Move& m) {
        if (shown++ < 20) fprintf(stderr, "%s: %s n=%d move %d %d %d\n", what, path, n, m.i, m.j, m.k);
    };
    for (int f = 0; f < files; ++f) {
        load(paths[f]);
        if (n < 2) continue;
        mt19937 rng(seed + f);
        vector<int> order = build_order();
        if (!valid(order)) {
            ++bad_start;
            fprintf(stderr, "first order not valid: %s\n", paths[f]);
            continue;
        }
        State st;
        st.build(order);
        Delta now = full(st.ord);
        for (ll t = 0; t < count; ++t, ++tried) {
            const Move m = random_move(rng);
            vector<int> next = st.ord;
            Delta d;
            bool says;
            if (m.k < 0) {
                swap(next[m.i], next[m.j]);
                d = swap_change(st, m.i, m.j), says = swap_valid(st, m.i, m.j), ++swaps;
            } else {
                rotate(next.begin() + m.i, next.begin() + m.j + 1, next.begin() + m.k + 1);
                d = block_change(st, m.i, m.j, m.k), says = block_valid(st, m.i, m.j, m.k), ++blocks;
            }
            const Delta after = full(next);
            if (d.g != after.g - now.g || d.e != after.e - now.e || d.c != after.c - now.c) ++wrong_delta, show("delta", paths[f], m);
            const bool truth = valid(next);
            if (says && !truth) ++wrong_accept, show("accepts an invalid move", paths[f], m);
            if (!says && truth) ++wrong_reject, show("rejects a valid move", paths[f], m);
            if (!truth) continue;
            if (m.k < 0) {
                swap(st.ord[m.i], st.ord[m.j]);
                st.refresh(m.i, m.j);
            } else {
                rotate(st.ord.begin() + m.i, st.ord.begin() + m.j + 1, st.ord.begin() + m.k + 1);
                st.refresh(m.i, m.k);
            }
            st.G += d.g, st.E += d.e, st.C += d.c;
            State fresh;
            fresh.build(next);
            if (st.ord != fresh.ord || st.pos != fresh.pos || st.pre_o != fresh.pre_o || st.pre_p != fresh.pre_p ||
                st.G != after.g || st.E != after.e || st.C != after.c || fresh.G != after.g || fresh.E != after.e || fresh.C != after.c)
                ++wrong_state, show("state", paths[f], m);
            now = after;
            ++applied;
        }
    }
    printf("moves tried %lld (swaps %lld, runs %lld), applied %lld\n", tried, swaps, blocks, applied);
    printf("wrong change %lld, wrong state %lld, invalid accepted %lld, valid rejected %lld, invalid first order %lld\n",
           wrong_delta, wrong_state, wrong_accept, wrong_reject, bad_start);
    const bool pass = tried >= 100000 && !wrong_delta && !wrong_state && !wrong_accept && !wrong_reject && !bad_start;
    printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}

int check_points(const char* scorer, const char* list) {
    FILE* in = fopen(list, "r");
    if (!in) fprintf(stderr, "cannot open %s\n", list), exit(2);
    char inst[4096], out[4096];
    int checked = 0, failed = 0;
    double worst = 0;
    while (fscanf(in, "%4095s %4095s", inst, out) == 2) {
        load(inst);
        vector<int> order;
        FILE* o = fopen(out, "r");
        for (int a; o && fscanf(o, "%d", &a) == 1;) order.push_back(a - 1);
        if (o) fclose(o);
        string command = string("'") + scorer + "' '" + inst + "' '" + out + "'";
        FILE* p = popen(command.c_str(), "r");
        char line[512];
        bool ok = false;
        double points = -1;
        while (p && fgets(line, sizeof line, p)) {
            if (!strcmp(line, "valid: yes\n")) ok = true;
            sscanf(line, "points: %lf", &points);
        }
        if (p) pclose(p);
        ++checked;
        if (!ok || int(order.size()) != n) {
            ++failed, fprintf(stderr, "scorer rejects %s\n", out);
            continue;
        }
        State st;
        st.build(order);
        const ll u = Q_SUM + 100000LL * (n - 1);
        const double mine = u ? 100.0 / double(u) * exp(value_of(st.G, st.E, st.C)) : 100.0 * exp(-double(st.C) / double(B));
        const double error = fabs(mine - points);
        if (points > 0) worst = max(worst, error / points);
        if (error > 1e-9 * points + 5e-11) ++failed, fprintf(stderr, "%s: ours %.12f scorer %.12f\n", out, mine, points);
    }
    fclose(in);
    printf("orders %d, failed %d, largest relative error %.2e\n", checked, failed, worst);
    const bool pass = checked >= 50 && !failed;
    printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}

int check_speed(double seconds, int files, char** paths) {
    for (int f = 0; f < files; ++f) {
        load(paths[f]);
        TIME_LIMIT = elapsed() + seconds;
        vector<int> order = build_order();
        if (cost_of(order) > B) order = repair(order);
        if (cost_of(order) > B) continue;
        TIME_LIMIT = elapsed() + seconds;
        const double begin = elapsed();
        anneal(order);
        printf("%s\t%d\t%lld\t%.0f\n", paths[f], n, MOVES, double(MOVES) / (elapsed() - begin));
    }
    return 0;
}

int main(int argc, char** argv) {
    const string mode = argc > 1 ? argv[1] : "";
    if (mode == "moves" && argc > 4) return check_moves(atoll(argv[2]), unsigned(atoi(argv[3])), argc - 4, argv + 4);
    if (mode == "points" && argc == 4) return check_points(argv[2], argv[3]);
    if (mode == "speed" && argc > 3) return check_speed(atof(argv[2]), argc - 3, argv + 3);
    fprintf(stderr, "usage: check moves COUNT SEED FILE... | points SCORER LIST | speed SECONDS FILE...\n");
    return 2;
}
