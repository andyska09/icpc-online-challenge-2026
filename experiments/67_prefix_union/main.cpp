#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#ifdef __clang__
#pragma clang diagnostic ignored "-Wunqualified-std-cast-call"
#endif
#define main v63_main
#include "../63_selective/main.cpp"
#undef main
#pragma GCC diagnostic pop

#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>

using Order = vector<int>;

Order read_order(istream& in) {
    Order p(n);
    for (int& x : p) {
        in >> x;
        --x;
    }
    assert(in && placed_ok(p));
    return p;
}

Order load(const string& path) {
    ifstream in(path);
    return read_order(in);
}

struct Label {
    double score;
    ll sum;
    int last, from, next, length;
};

struct Union {
    Order best;
    double exact, lambda, anchor, upper;
    ll fixed = 0;
    vector<int> head;
    vector<Label> labels;

    explicit Union(const Order& p) : best(p), exact(points_of(p)) {
        State st;
        st.build(p);
        for (int x : p) fixed += L0 * pin[x] + O[x] * pout[x];
        lambda = 1.0 / max(double(Q_SUM + st.G), 1.0);
        upper = anchor = tangent(st);
        labels.reserve(2 * (n + 1) * (n + 1) + 1);
    }

    double tangent(const State& st) const {
        return lambda * st.G - 2e-6 * st.E - double(st.C - fixed) / B;
    }

    double edge_score(int a, int b) const {
        if (a < 0 || b < 0) return 0;
        return lambda * S[a * n + b] - 2e-6 * R[a * n + b];
    }

    void solve(Order a, Order b, bool backward) {
        if (backward) reverse(a.begin(), a.end()), reverse(b.begin(), b.end());
        Order pa(n), pb(n);
        for (int i = 0; i < n; ++i) pa[a[i]] = pb[b[i]] = i;
        const int stride = n + 1;
        head.assign(stride * stride, -1);
        labels.clear();
        labels.push_back({0, 0, -1, -1, -1, 0});
        head[0] = 0;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) {
                const int start = head[i * stride + j];
                if (start < 0) continue;
                const int k = labels[start].length;
                const int slot = backward ? n - 1 - k : k;
                auto append = [&](int x) {
                    if (slot < lo[x] || slot > hi[x]) return;
                    int u = i + (x == a[i]), v = j + (x == b[j]);
                    while (u < n && pb[a[u]] < v) ++u;
                    while (v < n && pa[b[v]] < u) ++v;
                    int& next = head[u * stride + v];
                    double score = -HUGE_VAL;
                    int from = -1;
                    for (int t = start; t >= 0; t = labels[t].next) {
                        const int y = labels[t].last;
                        const double z = labels[t].score + (backward ? edge_score(x, y) : edge_score(y, x));
                        if (z > score) score = z, from = t;
                    }
                    const ll sum = labels[start].sum;
                    score -= double(sum * (backward ? O[x] : pin[x])) / B;
                    labels.push_back({score, sum + (backward ? pin[x] : O[x]), x, from, next, k + 1});
                    next = int(labels.size()) - 1;
                };
                append(a[i]);
                if (a[i] != b[j]) append(b[j]);
            }
        double bound = -HUGE_VAL;
        for (int t = head.back(); t >= 0; t = labels[t].next) {
            bound = max(bound, labels[t].score);
            if (labels[t].score < anchor - 1e-10) continue;
            Order order;
            for (int h = t; h > 0; h = labels[h].from) order.push_back(labels[h].last);
            if (!backward) reverse(order.begin(), order.end());
            assert(placed_ok(order));
            State st;
            st.build(order);
            assert(abs(tangent(st) - labels[t].score) < 1e-9);
            const double score = value_of(st.G, st.E, st.C);
            if (st.C <= B && score > exact) exact = score, best = order;
        }
        assert(isfinite(bound));
        upper = max(upper, bound);
        if (n <= 8) {
            double brute = -HUGE_VAL;
            Order p;
            auto walk = [&](auto&& recurse) -> void {
                if (int(p.size()) == n) {
                    Order order = p;
                    if (backward) reverse(order.begin(), order.end());
                    if (!placed_ok(order)) return;
                    State st;
                    st.build(order);
                    brute = max(brute, tangent(st));
                    return;
                }
                for (const Order* parent : {&a, &b}) {
                    for (int x : *parent)
                        if (find(p.begin(), p.end(), x) == p.end()) {
                            p.push_back(x);
                            recurse(recurse);
                            p.pop_back();
                            break;
                        }
                }
            };
            walk(walk);
            assert(abs(brute - bound) < 1e-9);
        }
    }
};

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    read_input();
    given_lo = lo, given_hi = hi;
    for (ll q : Q) Q_SUM += q;
    const string src = argv[1], dst = argv[2];
    const Order base = load(src + ".base"), longer = load(src + ".long");
    ifstream pool(src + ".pool");
    ofstream stats(dst + ".stats");
    for (string group : {"raw", "priced", "long"}) {
        Order anchor = base;
        const int count = group == "priced" ? 24 : 1;
        vector<Order> parents;
        for (int i = 0; i < count; ++i) {
            parents.push_back(group == "long" ? longer : read_order(pool));
            if (points_of(parents.back()) > points_of(anchor)) anchor = parents.back();
        }
        Union dp(anchor);
        for (const Order& other : parents) {
            dp.solve(base, other, false);
            dp.solve(base, other, true);
        }
        assert(dp.exact - points_of(anchor) <= dp.upper - dp.anchor + 1e-9);
        stats << group << ' ' << setprecision(16) << dp.upper - dp.anchor << '\n';
        ofstream order(dst + "." + group);
        for (int x : dp.best) order << x + 1 << ' ';
        order << '\n';
        assert(order && stats);
    }
}
