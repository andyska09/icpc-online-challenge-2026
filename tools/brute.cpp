// Exhaustive search over all orders of an instance with N <= 10: brute INSTANCE.
// The points come from the formulas of research/notes/points_bound.md, not from the scorer.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: brute INSTANCE\n";
        return 2;
    }
    std::ifstream in(argv[1]);
    int n;
    long long l0, budget;
    if (!(in >> n >> l0 >> budget) || n > 10) {
        std::cerr << "cannot read instance, or N > 10: " << argv[1] << "\n";
        return 2;
    }
    std::vector<long double> q(n);
    std::vector<long long> o(n), pin(n), pout(n);
    long double qsum = 0;
    for (int i = 0; i < n; ++i) {
        in >> q[i] >> o[i] >> pin[i] >> pout[i];
        qsum += q[i];
    }
    std::vector<std::vector<long double>> s(n, std::vector<long double>(n)), r = s;
    for (auto& line : s) for (auto& x : line) in >> x;
    for (auto& line : r) for (auto& x : line) in >> x;
    int m;
    in >> m;
    std::vector<std::pair<int, int>> edges(m);
    for (auto& [a, b] : edges) in >> a >> b, --a, --b;
    std::vector<int> left(n), right(n);
    for (int i = 0; i < n; ++i) in >> left[i] >> right[i];

    // Cost = c0 + sum of O_a * pin_b over the pairs with a before b.
    long long c0 = 0;
    for (int i = 0; i < n; ++i) c0 += l0 * pin[i] + pout[i] * o[i];
    const long double u = qsum + 100.0L * (n - 1);

    constexpr long double NEG = -std::numeric_limits<long double>::infinity();
    long long valid_orders = 0, orders_without_budget = 0;
    long long cost_min = std::numeric_limits<long long>::max(), cost_min_all = cost_min, best_cost = 0;
    long double best_points = -1, nb_all = NEG, nb_valid = NEG;
    std::vector<int> best_order;
    struct Sample { bool valid; long long cost; long double points; std::vector<int> order; };
    std::vector<Sample> valid_samples, invalid_samples;
    long long invalid_seen = 0;
    std::mt19937_64 rng(1);
    auto keep = [&](std::vector<Sample>& kept, long long seen, std::size_t size, Sample sample) {
        if (kept.size() < size) kept.push_back(std::move(sample));
        else if (const std::size_t k = rng() % seen; k < size) kept[k] = std::move(sample);
    };

    std::vector<int> order(n), position(n);
    std::iota(order.begin(), order.end(), 0);
    do {
        for (int k = 0; k < n; ++k) position[order[k]] = k + 1;
        bool fits = true;
        for (int i = 0; i < n; ++i) fits = fits && left[i] <= position[i] && position[i] <= right[i];
        for (auto [a, b] : edges) fits = fits && position[a] < position[b];
        long long cost = c0;
        for (int k = 0; k < n; ++k)
            for (int h = k + 1; h < n; ++h) cost += o[order[k]] * pin[order[h]];
        long double g = 0, e = 0;
        for (int k = 0; k + 1 < n; ++k) g += s[order[k]][order[k + 1]], e += r[order[k]][order[k + 1]];
        // With U = 0 the quality factor is 1 by the statement, so its logarithm is 0.
        const long double nb = (u == 0 ? 0 : std::log((qsum + g) / u)) - 0.002L * e;
        nb_all = std::max(nb_all, nb);
        cost_min_all = std::min(cost_min_all, cost);
        orders_without_budget += fits;
        if (fits && cost <= budget) {
            ++valid_orders;
            const long double points = 100 * std::exp(nb - static_cast<long double>(cost) / budget);
            if (points > best_points) best_points = points, best_order = order, best_cost = cost;
            cost_min = std::min(cost_min, cost);
            nb_valid = std::max(nb_valid, nb);
            keep(valid_samples, valid_orders, 2, {true, cost, points, order});
        } else {
            keep(invalid_samples, ++invalid_seen, 1, {false, cost, 0, order});
        }
    } while (std::next_permutation(order.begin(), order.end()));

    auto print_order = [](const std::vector<int>& order) {
        for (int a : order) std::cout << " " << a + 1;
        std::cout << "\n";
    };
    std::cout << std::setprecision(17) << "n: " << n << "\n"
              << "valid_orders: " << valid_orders << "\n"
              << "orders_without_budget: " << orders_without_budget << "\n"
              << "cost_min_all: " << cost_min_all << "\n"
              << "nb_all: " << nb_all << "\n";
    if (valid_orders == 0) return 0;
    std::cout << "best_points: " << best_points << "\n"
              << "best_cost: " << best_cost << "\n"
              << "best_order:";
    print_order(best_order);
    std::cout << "cost_min: " << cost_min << "\n"
              << "nb_valid: " << nb_valid << "\n";
    for (const auto* kept : {&valid_samples, &invalid_samples})
        for (const Sample& sample : *kept) {
            std::cout << "sample: " << sample.valid << " " << sample.cost << " " << sample.points;
            print_order(sample.order);
        }
}
