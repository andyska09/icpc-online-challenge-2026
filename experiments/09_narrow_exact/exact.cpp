#define main solver_main
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#include "../../solver/main.cpp"
#pragma GCC diagnostic pop
#undef main

#include <cstring>

struct Node {
    uint64_t mask;
    int last, parent;
    ll osum;
    double value;
};

constexpr size_t MAX_STATES = 6'000'000;

bool solve(double lam, double mu, vector<int>& order, double& value, int& widest) {
    vector<vector<int>> open(n + 1);
    vector<ll> closed_o(n + 1, 0);
    for (int k = 0; k <= n; ++k)
        for (int a = 0; a < n; ++a) {
            if (lo[a] < k && hi[a] >= k) open[k].push_back(a);
            if (hi[a] < k) closed_o[k] += O[a];
        }
    widest = 0;
    for (int k = 0; k <= n; ++k) widest = max(widest, int(open[k].size()));
    if (widest > 62) return false;
    vector<vector<Node>> layer(n + 1);
    layer[0].push_back({0, -1, -1, 0, 0.0});
    vector<int> index(n), next_index(n);
    const double cost_weight = (1 + mu) / double(B);
    for (int k = 0; k < n; ++k) {
        fill(index.begin(), index.end(), -1), fill(next_index.begin(), next_index.end(), -1);
        for (size_t b = 0; b < open[k].size(); ++b) index[open[k][b]] = int(b);
        for (size_t b = 0; b < open[k + 1].size(); ++b) next_index[open[k + 1][b]] = int(b);
        vector<int> arrive, due;
        for (int a = 0; a < n; ++a) {
            if (lo[a] == k) arrive.push_back(a);
            if (hi[a] == k) due.push_back(a);
        }
        vector<Node> out;
        for (int s = 0; s < int(layer[k].size()); ++s) {
            const Node& st = layer[k][s];
            auto placed = [&](int a) { return hi[a] < k || (index[a] >= 0 && (st.mask >> index[a] & 1)); };
            uint64_t carried = 0;
            for (size_t b = 0; b < open[k].size(); ++b)
                if ((st.mask >> b & 1) && next_index[open[k][b]] >= 0) carried |= 1ULL << next_index[open[k][b]];
            auto place = [&](int v) {
                for (int d : due)
                    if (d != v && !placed(d)) return;
                for (int p : pred[v])
                    if (!placed(p)) return;
                Node nx;
                nx.mask = carried | (next_index[v] >= 0 ? 1ULL << next_index[v] : 0);
                nx.last = v, nx.parent = s;
                nx.osum = st.osum + O[v];
                nx.value = st.value - cost_weight * double(pin[v]) * double(L0 + closed_o[k] + st.osum);
                if (st.last >= 0) nx.value += lam * double(S[st.last * n + v]) - 2e-6 * double(R[st.last * n + v]);
                out.push_back(nx);
            };
            for (int v : open[k])
                if (!(st.mask >> index[v] & 1)) place(v);
            for (int v : arrive) place(v);
        }
        ll leaving_fix = closed_o[k + 1] - closed_o[k];
        for (Node& nx : out) nx.osum -= leaving_fix;
        sort(out.begin(), out.end(), [](const Node& a, const Node& b) {
            return a.mask != b.mask ? a.mask < b.mask : a.last != b.last ? a.last < b.last : a.value > b.value;
        });
        vector<Node>& keep = layer[k + 1];
        for (const Node& nx : out)
            if (keep.empty() || keep.back().mask != nx.mask || keep.back().last != nx.last) keep.push_back(nx);
        if (keep.empty() || keep.size() > MAX_STATES) return false;
    }
    int best = 0;
    for (int s = 1; s < int(layer[n].size()); ++s)
        if (layer[n][s].value > layer[n][best].value) best = s;
    value = layer[n][best].value;
    order.assign(n, 0);
    for (int k = n, s = best; k > 0; --k) order[k - 1] = layer[k][s].last, s = layer[k][s].parent;
    return true;
}

struct Terms {
    ll G, E, C;
};

Terms terms(const vector<int>& order) {
    Terms t{0, 0, cost_of(order)};
    for (int k = 0; k + 1 < n; ++k) t.G += S[order[k] * n + order[k + 1]], t.E += R[order[k] * n + order[k + 1]];
    return t;
}

int main(int argc, char** argv) {
    if (argc < 2 || !freopen(argv[1], "r", stdin)) return 2;
    read_input();
    tighten();
    for (ll q : Q) Q_SUM += q;
    ll fixed_cost = 0;
    for (int a = 0; a < n; ++a) fixed_cost += pout[a] * O[a];
    ll U = Q_SUM;
    U += 100000LL * (n - 1);
    auto points = [&](double log_value) { return 100.0 * exp(log_value) / double(U); };

    double g0 = 50000.0 * (n - 1), mu = 0, mu_lo = 0, mu_hi = -1, bound = 1e300;
    vector<int> order, best_order;
    double best_points = -1;
    int widest = 0;
    for (int round = 0; round < 60; ++round) {
        const double lam = 1.0 / (double(Q_SUM) + g0);
        double value;
        if (!solve(lam, mu, order, value, widest)) {
            printf("%d %d too wide\n", n, widest);
            return 0;
        }
        const Terms t = terms(order);
        bound = min(bound, log(double(Q_SUM) + g0) - lam * g0 + value + mu - (1 + mu) * double(fixed_cost) / double(B));
        const bool fits = t.C <= B;
        if (fits) {
            const double p = points(value_of(t.G, t.E, t.C));
            if (p > best_points) best_points = p, best_order = order;
        }
        fprintf(stderr, "round %d g0 %.0f mu %.6f: G %lld E %lld C/B %.6f fits %d bound %.6f\n", round, g0, mu, t.G, t.E,
                double(t.C) / double(B), int(fits), points(bound));
        if (!fits) {
            mu_lo = mu;
            mu = mu_hi < 0 ? max(2 * mu, 1e-3) : 0.5 * (mu_lo + mu_hi);
        } else if (fabs(double(t.G) - g0) > 0.5) {
            g0 = double(t.G);
        } else if (mu > 0 && mu - mu_lo > 1e-7 * max(1.0, mu)) {
            mu_hi = mu;
            mu = 0.5 * (mu_lo + mu_hi);
        } else {
            break;
        }
    }
    const Terms t = best_order.empty() ? Terms{0, 0, 0} : terms(best_order);
    printf("%d %d %.10f %.10f %.6g %.6f\n", n, widest, best_points, points(bound), mu, double(t.C) / double(B));
    if (argc > 2 && !best_order.empty()) {
        FILE* f = fopen(argv[2], "w");
        for (int k = 0; k < n; ++k) fprintf(f, "%d%c", best_order[k] + 1, k + 1 < n ? ' ' : '\n');
        fclose(f);
    }
    return 0;
}
