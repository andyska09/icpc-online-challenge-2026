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
#include <numeric>

constexpr double BIG = 1e15;

struct Matching {
    vector<double> u, v, dist;
    vector<int> row, dest, via, active;
    vector<char> seen;
    vector<vector<double>> cost;

    explicit Matching(vector<vector<double>> a)
        : u(n + 1), v(n + 2), dist(n + 1), row(n + 2, -1), dest(n + 1, -1),
          via(n + 1), active(n + 1), seen(n + 2), cost(std::move(a)) {
        iota(active.begin(), active.end(), 0);
        for (int i = 0; i <= n; ++i) augment(i);
    }

    void augment(int i) {
        if (dest[i] >= 0) row[dest[i]] = -1;
        int j = n + 1;
        row[j] = i;
        fill(dist.begin(), dist.end(), HUGE_VAL);
        fill(seen.begin(), seen.end(), 0);
        do {
            seen[j] = true;
            const int a = row[j];
            double delta = HUGE_VAL;
            int next = -1;
            for (int b : active) {
                if (seen[b]) continue;
                const double reduced = cost[a][b] - u[a] - v[b];
                if (reduced < dist[b]) dist[b] = reduced, via[b] = j;
                if (dist[b] < delta) delta = dist[b], next = b;
            }
            u[i] += delta;
            for (int b : active) {
                if (seen[b]) u[row[b]] += delta, v[b] -= delta;
                else dist[b] -= delta;
            }
            j = next;
        } while (row[j] >= 0);
        do {
            row[j] = row[via[j]];
            dest[row[j]] = j;
            j = via[j];
        } while (j != n + 1);
        assert(cost[i][dest[i]] < BIG / 2);
    }

    void check() const {
        for (int j : active) {
            const int i = row[j];
            assert(dest[i] == j && abs(cost[i][j] - u[i] - v[j]) < 1e-5);
            for (int b : active) assert(cost[i][b] - u[i] - v[b] >= -1e-5);
        }
    }
};

struct Prices {
    ll floor = 0;
    vector<vector<int>> chains;
    vector<int> id, index, offset;
    vector<vector<ll>> step;
    vector<ll> price4;

    void merge_grid(int a, int b) {
        const auto& x = chains[a];
        const auto& y = chains[b];
        const int h = int(x.size()), w = int(y.size()), stride = w + 1;
        vector<ll> px(h + 1), py(w + 1), f((h + 1) * stride, INVALID), g(f);
        for (int i = 0; i < h; ++i) px[i + 1] = px[i] + O[x[i]];
        for (int j = 0; j < w; ++j) py[j + 1] = py[j] + O[y[j]];
        f[0] = g.back() = 0;
        for (int i = 0; i <= h; ++i)
            for (int j = 0; j <= w; ++j) {
                const int t = i * stride + j;
                if (i) f[t] = min(f[t], f[t - stride] + pin[x[i - 1]] * py[j]);
                if (j) f[t] = min(f[t], f[t - 1] + pin[y[j - 1]] * px[i]);
            }
        floor += f.back();
        for (int i = h; i >= 0; --i)
            for (int j = w; j >= 0; --j) {
                const int t = i * stride + j;
                if (i < h) g[t] = min(g[t], g[t + stride] + pin[x[i]] * py[j]);
                if (j < w) g[t] = min(g[t], g[t + 1] + pin[y[j]] * px[i]);
                auto excess = [&](int to, ll c) {
                    return 2 * c + f[t] - f[to] + g[to] - g[t];
                };
                if (i < h) step[x[i]][offset[b] + j] = excess(t + stride, pin[x[i]] * py[j]);
                if (j < w) step[y[j]][offset[a] + i] = excess(t + 1, pin[y[j]] * px[i]);
            }
        assert(g[0] == f.back());
    }

    explicit Prices(const vector<int>& ref) : id(n), index(n), price4(n * n) {
        for (int x : ref) {
            int a = -1;
            for (int p : pred[x])
                if (chains[id[p]].back() == p) a = id[p];
            if (a < 0) a = int(chains.size()), chains.emplace_back();
            id[x] = a;
            index[x] = int(chains[a].size());
            chains[a].push_back(x);
        }
        const int count = int(chains.size());
        int size = 0;
        for (const auto& chain : chains) {
            offset.push_back(size);
            size += int(chain.size()) + 1;
            ll tokens = L0;
            for (int x : chain) {
                floor += tokens * pin[x] + O[x] * pout[x];
                tokens += O[x];
            }
        }
        step.assign(n, vector<ll>(size));
        for (int a = 0; a < count; ++a)
            for (int b = 0; b < a; ++b) merge_grid(a, b);
        for (int x : ref)
            for (int y : ref) {
                if (!arc_ok[x * n + y]) continue;
                const int a = id[x], b = id[y];
                ll sum = 0;
                if (a != b) sum = step[x][offset[b] + index[y]] + step[y][offset[a] + index[x] + 1];
                for (int c = 0; c < count; ++c) {
                    if (c == a || c == b) continue;
                    ll best = INVALID;
                    const int end = offset[c] + int(chains[c].size());
                    for (int k = offset[c]; k <= end; ++k)
                        best = min(best, step[x][k] + step[y][k]);
                    sum += best;
                }
                price4[x * n + y] = sum;
            }
    }
};

struct Projection {
    vector<int> order, cover;
    int cycles = 0, conflicts = 0, blocked = 0;
    double gap = 0;

    int kept(const vector<int>& path) const {
        int count = 0;
        for (int i = 1; i < n; ++i) count += cover[path[i - 1]] == path[i];
        return count;
    }
};

struct Search {
    State ref;
    Prices prices;
    vector<double> feedback;
    double lambda, scale;

    explicit Search(const vector<int>& start) : prices(start), feedback(n * n) {
        ref.build(start);
        lambda = 1.0 / max(1.0, double(Q_SUM + ref.G));
        scale = 1e6 * (lambda * 100000 + 0.002);
    }

    double adjacency(int a, int b) const {
        return 1e6 * lambda * S[a * n + b] - 2.0 * R[a * n + b];
    }

    void conflicts(Projection& p, const vector<int>& left, const vector<int>& right) {
        const auto& to = p.cover;
        vector<char> seen(n + 1);
        auto charge = [&](int x, int length) {
            for (int k = 0; k < length; ++k, x = to[x])
                feedback[x * n + to[x]] += 0.1 * scale / length;
        };
        for (int a = n; a >= 0; --a) {
            if (seen[a]) continue;
            int length = 0;
            for (int x = a; !seen[x]; x = to[x]) seen[x] = true, ++length;
            if (a != n) charge(a, length), ++p.cycles;
        }
        vector<uint64_t> prefix(words);
        for (int a = 0; a < n; ++a) {
            fill(prefix.begin(), prefix.end(), 0);
            int l = left[a], r = right[a], x = a;
            for (int d = 1; to[x] != n && to[x] != a; ++d) {
                prefix[x >> 6] |= 1ULL << (x & 63);
                x = to[x];
                l = max(l, left[x] - d), r = min(r, right[x] - d);
                bool clash = l > r;
                for (int i = 0; i < words; ++i) clash |= bool(prefix[i] & reach_set[x * words + i]);
                if (clash) {
                    charge(a, d);
                    ++p.conflicts;
                    break;
                }
            }
        }
    }

    Projection project(int radius, double token, bool check = false) {
        const bool priced = token > 0;
        vector<int> left(n), right(n), waiting(n), due(n);
        for (int a = 0; a < n; ++a) {
            left[a] = max(lo[a], ref.pos[a] - radius);
            right[a] = min(hi[a], ref.pos[a] + radius);
            waiting[a] = int(pred[a].size());
            ++due[right[a]];
        }
        vector<vector<double>> cost(n + 1, vector<double>(n + 1, BIG));
        for (int a = 0; a < n; ++a) {
            if (!left[a] && pred[a].empty()) cost[n][a] = 0;
            if (right[a] == n - 1 && succ[a].empty()) cost[a][n] = 0;
            for (int b = 0; b < n; ++b) {
                const int e = a * n + b;
                if (!arc_ok[e] || max(left[a], left[b] - 1) > min(right[a], right[b] - 1)) continue;
                cost[a][b] = -adjacency(a, b);
                if (priced) {
                    const double dist = double(ref.pos[b] - ref.pos[a] - 1) / radius;
                    cost[a][b] += feedback[e] + 0.04 * scale * dist * dist + token * 250000 * prices.price4[e] / B;
                }
            }
        }
        Matching m(std::move(cost));
        if (check) m.check();
        Projection p;
        p.cover = m.dest;
        for (int a = 0; a < n; ++a)
            if (p.cover[a] != n) p.gap += adjacency(a, p.cover[a]);
        p.gap = p.gap / 1e6 - lambda * ref.G + 2e-6 * ref.E;
        for (double& f : feedback) f *= 0.75;
        conflicts(p, left, right);
        vector<char> placed(n);
        int tail = n;
        ll delta = 0;
        for (int k = 0; k < n; ++k) {
            int last = k;
            for (int total = 0; last < n; ++last)
                if ((total += due[last]) == last - k + 1) break;
            ll o = 0, price = 0;
            vector<ll> change(n);
            auto& line = m.cost[tail];
            line[n] = BIG;
            for (int x : ref.ord) {
                if (placed[x]) continue;
                change[x] = O[x] * price - pin[x] * o;
                o += O[x], price += pin[x];
                if (waiting[x] || left[x] > k || right[x] > last) line[x] = BIG;
                else if (priced) {
                    const double dist = double(ref.pos[x] - k) / radius;
                    line[x] += token * 1e6 * change[x] / B + 0.12 * scale * dist * dist;
                }
            }
            p.blocked += line[m.dest[tail]] >= BIG / 2;
            m.augment(tail);
            if (check) m.check();
            const int x = m.dest[tail];
            assert(x < n && left[x] <= k && k <= right[x]);
            erase(m.active, x);
            placed[x] = true;
            --due[right[x]];
            for (int b : succ[x]) --waiting[b];
            delta += change[x];
            p.order.push_back(x);
            tail = x;
        }
        assert(placed_ok(p.order) && cost_of(p.order) == ref.C + delta);
        return p;
    }
};

void write_order(ostream& out, const vector<int>& order) {
    for (int x : order) out << x + 1 << ' ';
    out << '\n';
}

void test(Search& s) {
    assert(n <= 8);
    auto raw = s.project(n, 0, true);
    s.project(n, 1, true);
    s.project(2, 1, true);
    vector<int> p(n);
    iota(p.begin(), p.end(), 0);
    do {
        if (!placed_ok(p)) continue;
        ll price4 = 0;
        double sum = 0;
        for (int k = 1; k < n; ++k) {
            const int a = p[k - 1], b = p[k], e = a * n + b;
            assert(arc_ok[e] && s.prices.price4[e] >= 0);
            price4 += s.prices.price4[e];
            sum += s.adjacency(a, b);
        }
        assert(price4 <= 4 * (cost_of(p) - s.prices.floor));
        assert(sum / 1e6 - s.lambda * s.ref.G + 2e-6 * s.ref.E <= raw.gap + 1e-10);
    } while (next_permutation(p.begin(), p.end()));
}

void reconstruct(Search& s, const string& prefix) {
    ofstream stats(prefix + ".stats"), raw(prefix + ".raw"), pool(prefix + ".pool");
    stats << setprecision(14);
    const auto& base = s.ref;
    auto record = [&](const Projection& p, int radius, double token) {
        write_order(pool, p.order);
        State st;
        st.build(p.order);
        const double adj = log(double(Q_SUM + st.G) / (Q_SUM + base.G)) - 2e-6 * (st.E - base.E);
        int changed = 0;
        for (int k = 1; k < n; ++k) changed += base.pos[p.order[k]] != base.pos[p.order[k - 1]] + 1;
        stats << radius << ' ' << token << ' ' << p.gap << ' ' << p.cycles << ' ' << p.conflicts
              << ' ' << p.blocked << ' ' << p.kept(p.order) << ' ' << changed << ' ' << adj
              << ' ' << double(st.C - base.C) / B << ' ' << (st.C <= B) << ' ' << elapsed() << '\n';
    };
    auto unpriced = s.project(n, 0);
    assert(unpriced.gap >= -1e-9);
    record(unpriced, n, 0);
    write_order(raw, unpriced.order);
    double best = -HUGE_VAL;
    int winner = -1, trial = 0;
    vector<int> order;
    for (int radius : {n, 96, 32, 12}) {
        fill(s.feedback.begin(), s.feedback.end(), 0);
        for (double token : {1., 1., 1., 0.5, 2., 4.}) {
            auto p = s.project(radius, token);
            record(p, radius, token);
            ++trial;
            const double score = points_of(p.order);
            if (score > best) best = score, order = p.order, winner = trial;
        }
    }
    if (order.empty()) order = base.ord;
    stats << winner << '\n';
    assert(stats && raw && pool);
    write_order(cout, order);
}

int main(int argc, char** argv) {
    if (argc != 4) return 2;
    read_input();
    given_lo = lo, given_hi = hi;
    all_full = true;
    for (int a = 0; a < n; ++a) drag_on |= !succ[a].empty(), all_full &= full(a);
    drag_seg.resize(n), drag_in.resize(n);
    tighten();
    reduce_edges();
    for (ll q : Q) Q_SUM += q;
    vector<int> order(n);
    ifstream in(argv[1]);
    for (int& x : order) {
        if (!(in >> x)) return 2;
        --x;
    }
    if (!placed_ok(order) || cost_of(order) > B) return 2;
    const string mode = argv[2];
    if (mode == "refine") {
        reach_lists = only_precedence();
        slow = drag_on || !all_full;
        const double seconds = atof(argv[3]), end = elapsed() + seconds;
        order = anneal(order, end - (slow ? 0.07 * seconds : 0), HOT2);
        if (slow) order = improve(std::move(order), end);
        write_order(cout, order);
    } else {
        Search s(order);
        if (mode == "check") test(s);
        else if (mode == "project") reconstruct(s, argv[3]);
        else return 2;
    }
}
