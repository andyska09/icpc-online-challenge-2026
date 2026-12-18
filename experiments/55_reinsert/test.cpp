#define TEST_MERGE
#include "main.cpp"

int main(int argc, char** argv) {
    Rng rng;
    int tests = 0;
    for (int file = 1; file < argc; ++file) {
        if (!freopen(argv[file], "r", stdin)) return 2;
        read_input();
        if (n > 8) continue;
        given_lo = lo, given_hi = hi;
        tighten();
        reduce_edges();
        Q_SUM = 0;
        for (ll q : Q) Q_SUM += q;
        State st;
        st.build(build_order());
        if (!placed_ok(st.ord)) return 2;
        auto linear = [&](const vector<int>& order) {
            double v = -double(cost_of(order)) / B;
            for (int i = 1; i < n; ++i) {
                int e = order[i - 1] * n + order[i];
                v += S[e] / max(double(Q_SUM + st.G), 1.0) - 2e-6 * R[e];
            }
            return v;
        };
        for (int d = 2; d <= D; ++d) {
            vector<int> group(n, -1), perm = st.ord;
            for (int a : perm)
                if (lo[a] < hi[a]) group[a] = rng.below(d);
            auto legal = [&](const vector<int>& order) {
                if (!placed_ok(order)) return false;
                int count[D] = {};
                for (int a : order)
                    if (group[a] >= 0) {
                        if (count[group[a]] > st.pos[a]) return false;
                        count[group[a]] = st.pos[a] + 1;
                    }
                return true;
            };
            const auto cand = merge_order(st, group, d);
            if (!legal(cand)) return 1;
            double top = linear(cand);
            sort(perm.begin(), perm.end());
            do {
                if (legal(perm) && linear(perm) > top + 1e-10) return 1;
            } while (next_permutation(perm.begin(), perm.end()));
            ++tests;
        }
    }
    printf("Passed %d merges against enumeration\n", tests);
    return tests ? 0 : 1;
}
