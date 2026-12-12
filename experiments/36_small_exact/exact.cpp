#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

using namespace std;
using ll = long long;

constexpr int MAX_N = 22;
constexpr double NEG = -numeric_limits<double>::infinity();
constexpr double INF = numeric_limits<double>::infinity();
constexpr ll NO_COST = numeric_limits<ll>::max();
constexpr double MU_MAX = 1e8;
constexpr double PROOF = 1e-9;
constexpr double GAP = 1e-12;
constexpr int MAX_RUNS = 400;
constexpr int GOLDEN_STEPS = 120;
constexpr double SLACK = 1e-9;
constexpr ll MAX_ENUMERATED = 100'000'000;

int n;
ll L0, B, QT, C_S;
double Qr, lam_lo, lam_hi;
vector<ll> O, pin, pout, S, R, excess_to, min_pre;
vector<uint32_t> pred, due;
vector<int> lo, hi;
vector<char> live;
vector<double> dp, arc;
uint32_t full;
int dp_runs = 0;
ll enumerated = 0;
bool cut = false;
double step_weight, shift;

struct Terms {
    ll g, e, cost;
    bool operator==(const Terms&) const = default;
};

struct Mode {
    double base, mu_slope, mu_max;
    bool lex, costed;
};

struct Point {
    double lam, mu, value;
};

struct Found {
    vector<int> order;
    double value;
};

double best_log = NEG, best_nb = NEG;
const double* goal = &best_log;
vector<int> best_order;

ll thousandths(const string& token) {
    ll whole = 0, frac = 0;
    int digits = 0;
    bool point = false;
    for (char c : token) {
        if (c == '.') point = true;
        else if (point) frac = frac * 10 + (c - '0'), ++digits;
        else whole = whole * 10 + (c - '0');
    }
    for (; digits < 3; ++digits) frac *= 10;
    return whole * 1000 + frac;
}

bool allowed(uint32_t placed, int v) {
    const int pos = popcount(placed) + 1;
    return lo[v] <= pos && pos <= hi[v] && !(pred[v] & ~placed) && !(due[pos] & ~(placed | 1u << v));
}

ll excess(uint32_t placed, int v) {
    ll sum = 0;
    for (uint32_t m = placed; m; m &= m - 1) sum += excess_to[v * n + countr_zero(m)];
    return sum;
}

Terms terms(const vector<int>& order) {
    Terms t{0, 0, 0};
    ll context = L0;
    for (int k = 0; k < n; ++k) {
        const int a = order[k];
        t.cost += pin[a] * context + pout[a] * O[a];
        context += O[a];
        if (k + 1 < n) t.g += S[a * n + order[k + 1]], t.e += R[a * n + order[k + 1]];
    }
    return t;
}

double nb_of(const Terms& t) {
    return QT + t.g > 0 ? log(double(QT + t.g) / 1000.0) - 2e-6 * double(t.e) : NEG;
}

double log_points(const Terms& t) {
    const double cost = double(t.cost) / double(B);
    if (n == 1) return log(100.0) - cost;
    if (QT + t.g == 0) return NEG;
    return log(100.0) + log(double(QT + t.g) / double(QT + 100000LL * (n - 1))) - 2e-6 * double(t.e) - cost;
}

void record(const vector<int>& order, const Terms& t) {
    best_nb = max(best_nb, nb_of(t));
    if (t.cost <= B && (best_order.empty() || log_points(t) > best_log)) best_log = log_points(t), best_order = order;
}

Found run_dp(double lam, double wx, bool lex) {
    ++dp_runs;
    arc.assign(size_t(n) * n, 0.0);
    for (int v = 0; v < n; ++v)
        for (int u = 0; u < n; ++u)
            arc[v * n + u] = u == v ? NEG : lam * double(S[u * n + v]) / 1000.0 - 2e-6 * double(R[u * n + v]);
    for (uint32_t mask = 1; mask <= full; ++mask) {
        if (!live[mask]) continue;
        double* row = &dp[size_t(mask) * n];
        for (uint32_t m = mask; m; m &= m - 1) {
            const int v = countr_zero(m);
            const uint32_t p = mask ^ (1u << v);
            row[v] = NEG;
            if (!live[p] || !allowed(p, v)) continue;
            const ll ex = excess(p, v);
            if (lex && min_pre[p] + ex != min_pre[mask]) continue;
            double best = p ? NEG : 0.0;
            const double* prev = &dp[size_t(p) * n];
            const double* in = &arc[v * n];
            if (p)
                for (int u = 0; u < n; ++u) best = max(best, prev[u] + in[u]);
            row[v] = best - wx * double(ex);
        }
    }
    const double* last = &dp[size_t(full) * n];
    const int end = int(max_element(last, last + n) - last);
    if (last[end] == NEG) {
        fprintf(stderr, "no order in the dynamic program\n");
        exit(1);
    }
    Found found{vector<int>(n), last[end]};
    uint32_t mask = full;
    for (int k = n - 1, v = end; k >= 0; --k) {
        found.order[k] = v;
        const uint32_t p = mask ^ (1u << v);
        if (!p) break;
        const double* prev = &dp[size_t(p) * n];
        const double* in = &arc[v * n];
        double best = NEG;
        int from = -1;
        for (int u = 0; u < n; ++u)
            if (prev[u] + in[u] > best) best = prev[u] + in[u], from = u;
        mask = p, v = from;
    }
    return found;
}

void enumerate(uint32_t mask, int v, double suffix, vector<int>& order) {
    order[popcount(mask) - 1] = v;
    const uint32_t p = mask ^ (1u << v);
    if (!p) {
        ++enumerated;
        record(order, terms(order));
        return;
    }
    if (enumerated >= MAX_ENUMERATED) {
        cut = true;
        return;
    }
    const double here = suffix - step_weight * double(excess(p, v));
    for (uint32_t m = p; m; m &= m - 1) {
        const int u = countr_zero(m);
        const double value = here + arc[v * n + u];
        if (shift + dp[size_t(p) * n + u] + value >= *goal - SLACK) enumerate(p, u, value, order);
    }
}

double line_b(const Terms& t, double mu, const Mode& md) {
    return -2e-6 * double(t.e) - (md.costed ? (1 + mu) * double(t.cost - C_S) / double(B) : 0.0);
}

Point inner(const vector<Terms>& lines, double mu, const Mode& md) {
    const size_t count = lines.size();
    vector<double> g(count), b(count);
    for (size_t k = 0; k < count; ++k) g[k] = double(lines[k].g) / 1000.0, b[k] = line_b(lines[k], mu, md);
    Point best{lam_hi, mu, INF};
    for (size_t k = 0; k < count; ++k) {
        double left = lam_lo, right = lam_hi;
        for (size_t j = 0; j < count && left <= right; ++j) {
            if (j == k) continue;
            if (g[j] == g[k]) {
                if (b[j] > b[k] || (b[j] == b[k] && j < k)) left = 1, right = 0;
                continue;
            }
            const double cross = (b[j] - b[k]) / (g[k] - g[j]);
            if (g[k] > g[j]) left = max(left, cross);
            else right = min(right, cross);
        }
        if (left > right) continue;
        const double qg = Qr + g[k];
        const double lam = qg > 0 ? clamp(1 / qg, left, right) : right;
        const double value = -log(lam) + lam * qg + b[k];
        if (value < best.value) best = {lam, mu, value};
    }
    best.value += md.base + md.mu_slope * mu;
    return best;
}

Point minimize_model(const vector<Terms>& lines, const Mode& md) {
    Point best = inner(lines, 0, md);
    if (md.mu_max == 0) return best;
    const double ratio = (sqrt(5.0) - 1) / 2;
    double a = 0, c = log1p(md.mu_max);
    auto at = [&](double t) {
        const Point p = inner(lines, expm1(t), md);
        if (p.value < best.value) best = p;
        return p.value;
    };
    double x1 = c - ratio * (c - a), x2 = a + ratio * (c - a), f1 = at(x1), f2 = at(x2);
    for (int step = 0; step < GOLDEN_STEPS; ++step) {
        if (f1 <= f2) c = x2, x2 = x1, f2 = f1, x1 = c - ratio * (c - a), f1 = at(x1);
        else a = x1, x1 = x2, f1 = f2, x2 = a + ratio * (c - a), f2 = at(x2);
    }
    return best;
}

Point kelley(vector<Terms>& lines, const Mode& md, const double& known) {
    Point bound{0, 0, INF};
    for (int run = 0; run < MAX_RUNS; ++run) {
        const Point p = minimize_model(lines, md);
        if (bound.value - p.value <= GAP || bound.value - known <= GAP) break;
        const Found f = run_dp(p.lam, md.costed ? (1 + p.mu) / double(B) : 0.0, md.lex);
        const Terms t = terms(f.order);
        record(f.order, t);
        const double value = max(f.value, p.lam * double(t.g) / 1000.0 + line_b(t, p.mu, md));
        const double here = md.base + md.mu_slope * p.mu - log(p.lam) + p.lam * Qr + value;
        if (here < bound.value) bound = {p.lam, p.mu, here};
        if (find(lines.begin(), lines.end(), t) != lines.end()) break;
        lines.push_back(t);
    }
    return bound;
}

int main(int argc, char** argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: exact INSTANCE ORDER_OUT\n");
        return 2;
    }
    const auto start = chrono::steady_clock::now();
    ifstream in(argv[1]);
    if (!(in >> n >> L0 >> B) || n < 1 || n > MAX_N) {
        fprintf(stderr, "cannot read instance, or N > %d: %s\n", MAX_N, argv[1]);
        return 2;
    }
    O.resize(n), pin.resize(n), pout.resize(n), S.resize(n * n), R.resize(n * n), lo.resize(n), hi.resize(n);
    pred.assign(n, 0);
    string token;
    QT = 0;
    for (int i = 0; i < n; ++i) in >> token >> O[i] >> pin[i] >> pout[i], QT += thousandths(token);
    for (ll& x : S) in >> token, x = thousandths(token);
    for (ll& x : R) in >> token, x = thousandths(token);
    int m;
    in >> m;
    for (int k = 0, u, v; k < m; ++k) in >> u >> v, pred[v - 1] |= 1u << (u - 1);
    for (int i = 0; i < n; ++i) in >> lo[i] >> hi[i];
    if (!in) {
        fprintf(stderr, "cannot read instance: %s\n", argv[1]);
        return 2;
    }

    full = (1u << n) - 1;
    due.assign(n + 1, 0);
    for (int k = 0; k <= n; ++k)
        for (int a = 0; a < n; ++a)
            if (hi[a] <= k) due[k] |= 1u << a;
    excess_to.assign(n * n, 0);
    C_S = 0;
    for (int a = 0; a < n; ++a) C_S += L0 * pin[a] + pout[a] * O[a];
    for (int v = 0; v < n; ++v)
        for (int a = 0; a < n; ++a) {
            excess_to[v * n + a] = max(0LL, O[a] * pin[v] - O[v] * pin[a]);
            if (a < v) C_S += min(O[a] * pin[v], O[v] * pin[a]);
        }

    min_pre.assign(size_t(full) + 1, NO_COST);
    min_pre[0] = 0;
    for (uint32_t mask = 0; mask < full; ++mask) {
        if (min_pre[mask] == NO_COST) continue;
        for (uint32_t rest = full & ~mask; rest; rest &= rest - 1) {
            const int v = countr_zero(rest);
            if (allowed(mask, v)) min_pre[mask | 1u << v] = min(min_pre[mask | 1u << v], min_pre[mask] + excess(mask, v));
        }
    }
    if (min_pre[full] == NO_COST) {
        fprintf(stderr, "no order keeps the precedence and the intervals: %s\n", argv[1]);
        return 1;
    }
    live.assign(size_t(full) + 1, 0);
    live[full] = 1;
    for (uint32_t mask = full; mask-- > 0;) {
        if (min_pre[mask] == NO_COST) continue;
        for (uint32_t rest = full & ~mask; rest && !live[mask]; rest &= rest - 1) {
            const int v = countr_zero(rest);
            live[mask] = allowed(mask, v) && live[mask | 1u << v];
        }
    }
    vector<int> cheapest(n);
    for (uint32_t mask = full, k = n; k-- > 0;)
        for (uint32_t rest = mask; rest; rest &= rest - 1) {
            const int v = countr_zero(rest);
            const uint32_t p = mask ^ (1u << v);
            if (min_pre[p] != NO_COST && allowed(p, v) && min_pre[p] + excess(p, v) == min_pre[mask]) {
                cheapest[k] = v, mask = p;
                break;
            }
        }
    const Terms cheap = terms(cheapest);
    const ll least_cost = C_S + min_pre[full];
    if (cheap.cost != least_cost || least_cost > B) {
        fprintf(stderr, "least cost %lld, order cost %lld, budget %lld: %s\n", least_cost, cheap.cost, B, argv[1]);
        return 1;
    }
    record(cheapest, cheap);

    Qr = double(QT) / 1000.0;
    const double log_u = n == 1 ? 0.0 : log(double(QT + 100000LL * (n - 1)) / 1000.0);
    lam_lo = n == 1 ? 1.0 : exp(-log_u);
    lam_hi = QT > 0 ? 1000.0 / double(QT) : 1e7;
    double nb_bound = best_nb, bound = best_log;
    Point point{0, 0, 0};
    int nb_runs = 0;
    string mode = n == 1 ? "one" : "zero", proof = "bound", nb_proof = "bound";
    auto prove = [&](const Mode& md, const Point& at, double& target) -> string {
        if (at.value == target || at.value - target <= PROOF) return "bound";
        step_weight = md.costed ? (1 + at.mu) / double(B) : 0.0;
        run_dp(at.lam, step_weight, md.lex);
        shift = md.base + md.mu_slope * at.mu - log(at.lam) + at.lam * Qr;
        goal = &target;
        cut = false;
        vector<int> order(n);
        for (int v = 0; v < n; ++v)
            if (shift + dp[size_t(full) * n + v] >= target - SLACK) enumerate(full, v, 0.0, order);
        return cut ? "none" : "enumeration";
    };
    const bool all_zero = QT == 0 && *max_element(S.begin(), S.end()) == 0;
    if (n > 1 && !all_zero) {
        dp.assign((size_t(full) + 1) * n, NEG);
        vector<Terms> lines{cheap};
        const Mode nb_mode{-1.0, 0.0, 0.0, false, false};
        const Point nb_point = kelley(lines, nb_mode, best_nb);
        nb_bound = nb_point.value, nb_runs = dp_runs;
        nb_proof = prove(nb_mode, nb_point, best_nb);
        const double base = log(100.0) - log_u - 1, c_s = double(C_S) / double(B);
        const Mode md = least_cost == B ? Mode{base - 1, 0.0, 0.0, true, false}
                                        : Mode{base - c_s, 1 - c_s, MU_MAX, false, true};
        mode = md.lex ? "lex" : "full";
        if (md.lex) lines = {cheap};
        point = kelley(lines, md, best_log);
        bound = point.value;
        proof = prove(md, point, best_log);
    }
    if (bound < best_log - GAP || nb_bound < best_nb - GAP) fprintf(stderr, "bound below a found value: %s\n", argv[1]);

    const Terms t = terms(best_order);
    const double seconds = chrono::duration<double>(chrono::steady_clock::now() - start).count();
    printf("n: %d\nmode: %s\nq: %.3f\npoints: %.12f\nbound: %.12f\nproven: %s\nproof: %s\n", n, mode.c_str(), Qr,
           exp(best_log), exp(bound), proof == "none" ? "no" : "yes", proof.c_str());
    printf("cost: %lld\nbudget: %lld\nleast_cost: %lld\nnb_best: %.15f\nnb_max: %.15f\nnb_bound: %.15f\n", t.cost, B,
           least_cost, nb_of(t), best_nb, nb_bound);
    printf("nb_proven: %s\nnb_proof: %s\n", nb_proof == "none" ? "no" : "yes", nb_proof.c_str());
    printf("lambda: %.12g\nmu: %.12g\nnb_runs: %d\nruns: %d\nenumerated: %lld\nseconds: %.3f\n", point.lam, point.mu,
           nb_runs, dp_runs - nb_runs, enumerated, seconds);
    FILE* out = fopen(argv[2], "w");
    if (!out) return 2;
    for (int k = 0; k < n; ++k) fprintf(out, "%d%c", best_order[k] + 1, k + 1 < n ? ' ' : '\n');
    fclose(out);
    return 0;
}
