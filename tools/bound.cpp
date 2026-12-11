// Upper bound on the points of one instance: bound INSTANCE.
// The proof is in research/notes/points_bound.md.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <vector>

constexpr double INF = std::numeric_limits<double>::infinity();

// Hungarian method on a square cost matrix a (1-indexed, row-major, size (m+1)^2).
// Returns row[j]: the row that column j gets, for the least total cost.
std::vector<int> least_cost_assignment(const std::vector<double>& a, int m) {
    std::vector<double> u(m + 1), v(m + 1), minv(m + 1);
    std::vector<int> row(m + 1), way(m + 1);
    std::vector<char> used(m + 1);
    for (int i = 1; i <= m; ++i) {
        row[0] = i;
        int j0 = 0;
        std::fill(minv.begin(), minv.end(), INF);
        std::fill(used.begin(), used.end(), 0);
        do {
            used[j0] = 1;
            const int i0 = row[j0];
            const double* line = &a[i0 * (m + 1)];
            double delta = INF;
            int j1 = 0;
            for (int j = 1; j <= m; ++j) {
                if (used[j]) continue;
                const double cur = line[j] - u[i0] - v[j];
                if (cur < minv[j]) minv[j] = cur, way[j] = j0;
                if (minv[j] < delta) delta = minv[j], j1 = j;
            }
            for (int j = 0; j <= m; ++j) {
                if (used[j]) u[row[j]] += delta, v[j] -= delta;
                else minv[j] -= delta;
            }
            j0 = j1;
        } while (row[j0] != 0);
        do {
            const int j1 = way[j0];
            row[j0] = row[j1];
            j0 = j1;
        } while (j0);
    }
    return row;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: bound INSTANCE\n";
        return 2;
    }
    std::ifstream in(argv[1]);
    int n;
    long long l0, budget;
    if (!(in >> n >> l0 >> budget)) {
        std::cerr << "cannot read instance: " << argv[1] << "\n";
        return 2;
    }
    std::vector<double> q(n);
    std::vector<long long> o(n), pin(n), pout(n);
    double qsum = 0;
    for (int i = 0; i < n; ++i) {
        in >> q[i] >> o[i] >> pin[i] >> pout[i];
        qsum += q[i];
    }
    std::vector<double> s(n * n), r(n * n);
    for (double& x : s) in >> x;
    for (double& x : r) in >> x;

    std::vector<int> smith(n);
    std::iota(smith.begin(), smith.end(), 0);
    std::sort(smith.begin(), smith.end(), [&](int a, int b) { return o[a] * pin[b] < o[b] * pin[a]; });
    long long cost = 0, context = l0;
    for (int a : smith) {
        cost += pin[a] * context + pout[a] * o[a];
        context += o[a];
    }

    // nb is the bound on ln((Q+G)/U) - 0.002 E. With N = 1 it is exactly 0, also when U = 0.
    double nb = 0, g0 = 0, assignment = 0, gap = 0;
    const double u = qsum + 100.0 * (n - 1);
    const bool any_gain = std::any_of(s.begin(), s.end(), [](double x) { return x > 0; });
    if (n >= 2 && qsum == 0 && !any_gain) nb = -INF;
    if (n >= 2 && (qsum > 0 || any_gain)) {
        // F(lam) = -ln lam - 1 + lam Q + A(lam) bounds ln(Q+G) - 0.002 E for every lam = 1/(Q+G0) > 0.
        // The least F lies in [lo, hi]: the note proves it, with the 0.001 step of the input reals.
        const int m = n + 1;
        const double lo = 1 / u, hi = 1 / std::max(qsum, 1e-3);
        struct Line { double c, d; };  // F >= -ln lam - 1 + lam c - d for each assignment found
        std::vector<Line> lines;
        auto model = [&](double lam) {
            double top = -INF;
            for (const Line& line : lines) top = std::max(top, lam * line.c - line.d);
            return -std::log(lam) - 1 + top;
        };
        std::vector<double> a((m + 1) * (m + 1));
        double best = INF, lam = lo;
        for (int iteration = 0; iteration < 200; ++iteration) {
            for (int i = 1; i <= m; ++i)
                for (int j = 1; j <= m; ++j) {
                    double w = 0;
                    if (i == j) w = -1e12;
                    else if (i <= n && j <= n) w = lam * s[(i - 1) * n + j - 1] - 0.002 * r[(i - 1) * n + j - 1];
                    a[i * (m + 1) + j] = -w;
                }
            const std::vector<int> row = least_cost_assignment(a, m);
            double g = 0, e = 0;
            for (int j = 1; j <= n; ++j)
                if (row[j] <= n) g += s[(row[j] - 1) * n + j - 1], e += r[(row[j] - 1) * n + j - 1];
            const double f = -std::log(lam) - 1 + lam * (qsum + g) - 0.002 * e;
            if (f < best) best = f, g0 = 1 / lam - qsum, assignment = lam * g - 0.002 * e;
            lines.push_back({qsum + g, 0.002 * e});

            // The model is convex, so its least value is at a bracket end, at the stationary
            // point 1/c of one line, or where two lines cross.
            std::vector<double> candidates = {lo, hi};
            for (std::size_t x = 0; x < lines.size(); ++x) {
                if (lines[x].c > 0) candidates.push_back(1 / lines[x].c);
                for (std::size_t y = 0; y < x; ++y)
                    if (lines[x].c != lines[y].c)
                        candidates.push_back((lines[x].d - lines[y].d) / (lines[x].c - lines[y].c));
            }
            double low = INF;
            for (double c : candidates) {
                if (!(c >= lo && c <= hi)) continue;
                if (model(c) < low) low = model(c), lam = c;
            }
            gap = best - low;
            if (gap <= 1e-12) break;
        }
        nb = best - std::log(u);
    }
    const double log_points = std::log(100.0) + nb - static_cast<double>(cost) / budget;

    std::cout << std::setprecision(17) << "n: " << n << "\n"
              << "cost_smith: " << cost << "\n"
              << "g0: " << g0 << "\n"
              << "assignment: " << assignment << "\n"
              << "gap: " << gap << "\n"
              << "nb_bound: " << nb << "\n"
              << "log_points_bound: " << log_points << "\n"
              << "points_bound: " << std::exp(log_points) << "\n";
}
