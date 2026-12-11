#define main solver_main
#include "main.cpp"
#undef main

#include <cstring>
#include <numeric>

double linear(const vector<int>& order, double lambda) {
    ll G = 0, E = 0;
    for (int k = 0; k + 1 < n; ++k) G += S[order[k] * n + order[k + 1]], E += R[order[k] * n + order[k + 1]];
    return lambda * double(G) - 2e-6 * double(E) - double(cost_of(order)) / double(B);
}

bool valid(const vector<int>& order) {
    vector<int> at(n);
    for (int k = 0; k < n; ++k) at[order[k]] = k;
    for (int a = 0; a < n; ++a) {
        if (at[a] < lo[a] || at[a] > hi[a]) return false;
        for (int b = 0; b < n; ++b)
            if (edge[a * n + b] && at[a] >= at[b]) return false;
    }
    return cost_of(order) <= B;
}

void features() {
    vector<vector<char>> after(n, vector<char>(n, 0));
    vector<int> waiting(n), topo;
    for (int v = 0; v < n; ++v) for (int u = 0; u < n; ++u) waiting[v] += edge[u * n + v];
    for (int v = 0; v < n; ++v) if (!waiting[v]) topo.push_back(v);
    for (size_t k = 0; k < topo.size(); ++k)
        for (int v = 0; v < n; ++v)
            if (edge[topo[k] * n + v] && !--waiting[v]) topo.push_back(v);
    for (auto u = topo.rbegin(); u != topo.rend(); ++u)
        for (int v = 0; v < n; ++v)
            if (edge[*u * n + v]) {
                after[*u][v] = 1;
                for (int w = 0; w < n; ++w) after[*u][w] |= after[v][w];
            }
    double closure = 0, fixed = 0, arcs = 0, width = 0, pinned = 0;
    for (int a = 0; a < n; ++a) {
        width += hi[a] - lo[a] + 1, pinned += lo[a] == hi[a];
        for (int b = 0; b < n; ++b) {
            if (a == b) continue;
            arcs += arc_ok[a * n + b];
            if (a < b) closure += after[a][b] || after[b][a];
            if (a < b) fixed += after[a][b] || after[b][a] || hi[a] < lo[b] || hi[b] < lo[a];
        }
    }
    const double pairs = max(1.0, n * (n - 1) / 2.0);
    printf("%d %.4f %.4f %.4f %.4f %.4f\n", n, closure / pairs, fixed / pairs, arcs / max(1.0, 2 * pairs), width / n / n, pinned / n);
}

int main(int argc, char** argv) {
    if (argc > 1 && !strcmp(argv[1], "stats")) {
        const int code = solver_main(argc - 1, argv + 1);
        for (auto [w, seconds] : BEAM_ROUNDS) fprintf(stderr, "%d %.4f\n", w, seconds);
        return code;
    }
    read_input();
    tighten();
    vector<int> first = build_order();
    reduce_edges();
    for (ll q : Q) Q_SUM += q;
    if (argc > 1 && !strcmp(argv[1], "features")) {
        features();
        return 0;
    }
    prepare_beam();
    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    bool ok = true;
    for (double lambda : {1.0 / max(double(Q_SUM + gain_of(first)), 1.0), 1.0 / max(double(Q_SUM) + 50000.0 * (n - 1), 1.0)}) {
        double best = -HUGE_VAL;
        sort(order.begin(), order.end());
        do
            if (valid(order)) best = max(best, linear(order, lambda));
        while (next_permutation(order.begin(), order.end()));
        set_weights(lambda);
        printf("lambda %.6g brute %.12f", lambda, best);
        for (auto [merge, guess] : {pair{true, false}, pair{false, false}, pair{true, true}}) {
            const Round round = beam_round(merge ? 20000 : 400000, merge, guess, 1e9);
            const double got = round.linear_order.empty() ? -HUGE_VAL : linear(round.linear_order, lambda);
            const bool same = got == best || fabs(got - best) <= 1e-9 * max(1.0, fabs(best));
            ok &= round.finished && round.exact && same && (round.linear_order.empty() || valid(round.linear_order));
            printf(" | merge %d guess %d exact %d beam %.12f", merge, guess, round.exact, got);
        }
        printf("\n");
    }
    printf("%s\n", ok ? "ok" : "FAIL");
    return ok ? 0 : 1;
}
