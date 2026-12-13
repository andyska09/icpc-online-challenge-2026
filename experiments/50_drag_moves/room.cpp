#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main solver_main
#include "main.cpp"
#undef main
#pragma GCC diagnostic pop

vector<pair<int, int>> edges;

bool valid(const vector<int>& order) {
    vector<int> at(n);
    for (int k = 0; k < n; ++k) {
        at[order[k]] = k;
        if (k < given_lo[order[k]] || k > given_hi[order[k]]) return false;
    }
    for (auto [u, v] : edges)
        if (at[u] >= at[v]) return false;
    return true;
}

double value(const vector<int>& order) {
    State st;
    st.build(order);
    return st.C > B ? -1e300 : value_of(st.G, st.E, st.C);
}

int main(int argc, char** argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: room REACH INSTANCE ORDER [INSTANCE ORDER ...]\n");
        return 2;
    }
    const int reach = atoi(argv[1]);
    for (int f = 2; f + 1 < argc; f += 2) {
        if (!freopen(argv[f], "r", stdin)) return 2;
        read_input();
        given_lo = lo, given_hi = hi;
        edges.clear();
        for (int u = 0; u < n; ++u)
            for (int v : succ[u]) edges.push_back({u, v});
        tighten();
        reduce_edges();
        Q_SUM = 0;
        for (ll q : Q) Q_SUM += q;
        FILE* in = fopen(argv[f + 1], "r");
        vector<int> order(n);
        for (int& a : order)
            if (fscanf(in, "%d", &a) != 1 || --a < 0 || a >= n) return 3;
        fclose(in);
        const double base = value(order);
        int blocked = 0, drag = 0, carry = 0;
        for (int i = 0; i < n; ++i) {
            const int x = order[i];
            for (int step : {1, -1}) {
                bool got[3] = {false, false, false};
                for (int t = i + step; t >= 0 && t < n && abs(t - i) <= reach; t += step) {
                    vector<int> carried, rest;
                    for (int q = min(i, t); q <= max(i, t); ++q)
                        if (order[q] != x && (step > 0 ? has(reach_set, x, order[q]) : has(reach_set, order[q], x))) carried.push_back(order[q]);
                    if (carried.empty() || find(carried.begin(), carried.end(), order[t]) != carried.end()) continue;
                    vector<int> moved = order;
                    moved.erase(moved.begin() + i);
                    moved.insert(moved.begin() + t, x);
                    got[0] |= value(moved) > base + 1e-12;
                    for (int a : order)
                        if (a != x && find(carried.begin(), carried.end(), a) == carried.end()) rest.push_back(a);
                    const int at = int(find(rest.begin(), rest.end(), order[t]) - rest.begin()) + (step > 0);
                    rest.insert(rest.begin() + at, x);
                    for (int s = 0; s <= reach; ++s) {
                        const int place = step > 0 ? at + 1 + s : at - s;
                        if (place < 0 || place > int(rest.size())) break;
                        vector<int> next = rest;
                        next.insert(next.begin() + place, carried.begin(), carried.end());
                        if (!valid(next) || value(next) <= base + 1e-12) continue;
                        got[1] |= s == 0, got[2] = true;
                    }
                }
                blocked += got[0], drag += got[1], carry += got[2];
            }
        }
        printf("%s %d %d %d\n", argv[f], blocked, drag, carry);
    }
}
