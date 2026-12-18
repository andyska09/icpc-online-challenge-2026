#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main cooling_main
#include "../54_cooling/main.cpp"
#undef main
#pragma GCC diagnostic pop

vector<int> improve(vector<int> order, int width, double seconds) {
    if (n < 4) return order;
    State st;
    st.build(order);
    Rng rng;
    const int w = min(n, width), steps = 1500 * w;
    const double inv = 1.0 / B;
    double best = value_of(st.G, st.E, st.C);
    double log_u[4096];
    for (int i = 0; i < 4096; ++i) log_u[i] = log((i + 0.5) / 4096);
    const double until = elapsed() + seconds;
    while (elapsed() < until) {
        const int low = rng.below(n - w + 1), high = low + w;
        double cur = best, scale = 0, temp = 0;
        int count = 0;
        for (int it = -1024; it < steps; ++it) {
            if (it >= 0 && !(it & 511)) {
                if (!count) break;
                if (elapsed() >= until) return order;
                temp = 0.085 * scale / count * pow(0.03, double(it) / steps);
            }
            const uint64_t r = rng.next();
            int i, j, k = -1;
            if ((r >> 32) % 10 < 3) {
                i = low + rng.below(w);
                j = low + rng.below(w);
                if (i > j) swap(i, j);
                if (i == j || !swap_valid(st, i, j)) continue;
            } else {
                const int len = (r >> 16) % 4 ? 1 : 2 + int(r >> 63);
                const int from = low + rng.below(w + 1 - len);
                int a, b;
                run_range(st, from, len, a, b);
                a = max(a, low), b = min(b, high - len);
                if (a >= b) continue;
                int to = a + rng.below(b - a);
                if (to >= from) ++to;
                if (to > from) i = from, j = from + len - 1, k = to + len - 1;
                else i = to, j = from - 1, k = from + len - 1;
            }
            const Delta d = k < 0 ? swap_change(st, i, j) : block_change(st, i, j, k);
            if (st.C + d.c > B) continue;
            const double bound = double(d.g) / max(1.0, double(Q_SUM + st.G)) - 2e-6 * d.e - inv * d.c;
            if (it < 0) {
                scale += fabs(bound);
                ++count;
                continue;
            }
            const double target = temp * log_u[r & 4095];
            if (bound < target) continue;
            double v = value_of(st.G + d.g, st.E + d.e, st.C + d.c);
            if (v - cur < target) continue;
            if (k < 0) swap(st.ord[i], st.ord[j]);
            else rotate_blocks(st.ord, i, j, k);
            st.refresh(i, k < 0 ? j : k);
            st.G += d.g, st.E += d.e, st.C += d.c;
            cur = v;
            if (v > best) best = v, order = st.ord;
        }
        st.build(order);
    }
    return order;
}
int main(int argc, char** argv) {
    if (argc != 4) return 2;
    read_input();
    given_lo = lo, given_hi = hi;
    tighten();
    reduce_edges();
    for (ll q : Q) Q_SUM += q;
    vector<int> order(n);
    FILE* f = fopen(argv[1], "r");
    if (!f) return 2;
    for (int& v : order) {
        if (fscanf(f, "%d", &v) != 1) return 2;
        --v;
    }
    fclose(f);
    if (!placed_ok(order) || cost_of(order) > B) return 2;
    order = improve(order, atoi(argv[2]), atof(argv[3]));
    for (int a : order) printf("%d ", a + 1);
    puts("");
    return 0;
}
