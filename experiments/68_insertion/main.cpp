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

using Order = vector<int>;

struct Witness {
    int i, j;
    bool exchange;
    int join[4];
    double score;
};

struct Plan {
    Order fixed, gap, left, right, load;

    explicit Plan(const Order& p, const vector<char>& removed)
        : gap(n + 1), left(n, -1), right(n, -1), load(n + 1) {
        for (int i = 0; i < n; ++i) {
            gap[i] = int(fixed.size());
            if (removed[i]) {
                left[p[i]] = right[p[i]] = gap[i];
                ++load[gap[i]];
            } else fixed.push_back(p[i]);
        }
        gap[n] = int(fixed.size());
    }

    bool fits(int x, int g) const {
        return left[x] >= 0 && left[x] <= g && g <= right[x];
    }

    void extend(int x, int g) {
        while (left[x] > g) ++load[--left[x]];
        while (right[x] < g) ++load[++right[x]];
    }

    int target(const Witness& w) const {
        return gap[w.j + (!w.exchange && w.i < w.j)];
    }

    bool contains(const Order& p, const Witness& w) const {
        return fits(p[w.i], target(w)) && (!w.exchange || fits(p[w.j], gap[w.i]));
    }
};

struct Pool {
    State st;
    double lambda;
    vector<Witness> moves;
    int targets = 0;

    double arc(int a, int b) const {
        return a < 0 || b < 0 ? 0 : lambda * S[a * n + b] - 2e-6 * R[a * n + b];
    }

    double tangent(const State& s) const {
        return lambda * s.G - 2e-6 * s.E - double(s.C) / B;
    }

    explicit Pool(const Order& p) {
        st.build(p);
        lambda = 1.0 / max(1LL, Q_SUM + st.G);
        vector<char> seen(n * n);
        auto at = [&](int i) { return i < 0 || i >= n ? -1 : p[i]; };
        auto join = [&](int a, int b) {
            if (a < 0 || b < 0 || abs(st.pos[a] - st.pos[b]) <= 7) return -1;
            double old = arc(a, at(st.pos[a] + 1)) + arc(at(st.pos[b] - 1), b);
            return 2 * arc(a, b) > old ? a * n + b : -1;
        };
        auto add = [&](int i, int j, bool both, Delta d) {
            if (st.C + d.c > B) return;
            int k = j + (i < j && !both);
            Witness w{i, j, both, {join(at(k - 1), p[i]), join(p[i], at(k + both)), -1, -1},
                      lambda * d.g - 2e-6 * d.e - double(d.c) / B};
            if (both) w.join[2] = join(at(i - 1), p[j]), w.join[3] = join(p[j], at(i + 1));
            if (*max_element(w.join, w.join + 4) < 0) return;
            for (int e : w.join)
                if (e >= 0 && !seen[e]) seen[e] = 1, ++targets;
            moves.push_back(w);
        };
        for (int i = 0; i < n; ++i) {
            int a, b;
            run_range(st, i, 1, a, b);
            for (int j = a; j <= b; ++j)
                if (abs(i - j) > 7)
                    add(i, j, false, i < j ? block_change(st, i, i, j) : block_change(st, j, i - 1, i));
            for (int j = i + 8; j <= hi[p[i]]; ++j)
                if (swap_valid(st, i, j)) add(i, j, true, swap_change(st, i, j));
        }
    }

    Plan choose(int width, int share, Rng& rng) const {
        const Order& p = st.ord;
        vector<pair<double, int>> ranked;
        const double noise = (0.25 + rng.below(5) * 0.25) / n;
        for (int t = 0; t < int(moves.size()); ++t) {
            const Witness& w = moves[t];
            double score = w.score + noise * rng.below(65536) / 65536;
            ranked.emplace_back(-score + noise * log(1 + abs(w.j - w.i) / 24.), t);
        }
        sort(ranked.begin(), ranked.end());
        vector<char> removed(n);
        int room = n * share / 100;
        auto take = [&](int i) {
            int a = i, b = i;
            while (a && removed[a - 1]) --a;
            while (b + 1 < n && removed[b + 1]) ++b;
            if (b - a >= width) return false;
            removed[i] = 1;
            return true;
        };
        Order first;
        for (auto [rank, t] : ranked) {
            const Witness& w = moves[t];
            if (!room) break;
            if (removed[w.i] || (w.exchange && (removed[w.j] || room < 2))) continue;
            if (!take(w.i)) continue;
            if (w.exchange && !take(w.j)) {
                removed[w.i] = 0;
                continue;
            }
            room -= 1 + w.exchange;
            first.push_back(t);
        }
        Plan plan(p, removed);
        auto allow = [&](const Witness& w) {
            if (!removed[w.i] || (w.exchange && !removed[w.j])) return;
            int x = p[w.i], y = p[w.j], a = plan.gap[w.i], b = plan.target(w);
            for (int g = min(a, b); g <= max(a, b); ++g)
                if (plan.load[g] + !plan.fits(x, g) + (w.exchange && !plan.fits(y, g)) > width) return;
            plan.extend(x, b);
            if (w.exchange) plan.extend(y, a);
        };
        for (int t : first) allow(moves[t]);
        for (auto [rank, t] : ranked) allow(moves[t]);
        Order extra;
        for (int i = 0; i < n; ++i)
            if (removed[i]) extra.push_back(p[i]);
        for (int r = 0; r < 2; ++r)
            for (int x : extra) {
                int a = plan.left[x] - 1, b = plan.right[x] + 1;
                if (a >= 0 && plan.load[a] < width && !has(reach_set, plan.fixed[a], x))
                    plan.extend(x, a);
                if (b <= int(plan.fixed.size()) && plan.load[b] < width && !has(reach_set, x, plan.fixed[b - 1]))
                    plan.extend(x, b);
            }
        assert(*max_element(plan.load.begin(), plan.load.end()) <= width);
        return plan;
    }

    void coverage(ostream& out) const {
        const Order& p = st.ord;
        for (int share : {20, 35, 50})
            for (int width : {8, 12, 16}) {
                Rng rng;
                for (int r = 0; r < 8; ++r) {
                    Plan plan = choose(width, share, rng);
                    vector<char> seen(n * n), active(n);
                    int kept = 0, distant = 0;
                    for (const Witness& w : moves)
                        if (plan.contains(p, w))
                            for (int k = 0; k < 4; ++k) {
                                int e = w.join[k];
                                if (e < 0) continue;
                                active[k < 2 ? w.i : w.j] = 1;
                                if (seen[e]) continue;
                                seen[e] = 1;
                                ++kept;
                                distant += abs(st.pos[e / n] - st.pos[e % n]) > 15;
                            }
                    out << width << ' ' << share << ' ' << n << ' ' << n - int(plan.fixed.size()) << ' '
                        << count(active.begin(), active.end(), 1) << ' ' << targets << ' ' << kept << ' ' << distant << '\n';
                }
            }
    }
};


bool member(const Order& p, const Plan& plan) {
    int g = 0;
    for (int x : p) {
        if (plan.left[x] >= 0) {
            if (!plan.fits(x, g)) return false;
        } else {
            if (g == int(plan.fixed.size()) || plan.fixed[g++] != x) return false;
        }
    }
    return g == int(plan.fixed.size());
}

void test_moves(const Pool& pool) {
    Rng rng;
    const Order& p = pool.st.ord;
    for (int width : {8, 12, 16}) {
        Plan plan = pool.choose(width, 50, rng);
        assert(member(p, plan));
        for (const Witness& w : pool.moves) {
            Order q = p;
            if (w.exchange) swap(q[w.i], q[w.j]);
            else insert_move(q, w.i, w.j);
            assert(plan.contains(p, w) == (member(q, plan) && plan.left[p[w.i]] >= 0 &&
                   (!w.exchange || plan.left[p[w.j]] >= 0)));
            if (!plan.contains(p, w)) continue;
            State st;
            st.build(q);
            assert(placed_ok(q) && st.C <= B);
            assert(abs(pool.tangent(st) - pool.tangent(pool.st) - w.score) < 1e-10);
            for (int e : w.join)
                if (e >= 0) assert(st.pos[e / n] + 1 == st.pos[e % n]);
        }
    }
}

struct Layer {
    Order active;
    vector<uint8_t> parent, close;

    uint8_t& previous(int mask, int x) {
        int low = (1 << x) - 1;
        return parent[((mask & low) | ((mask >> 1) & ~low)) * active.size() + x];
    }
};

Order solve(const Pool& pool, const Plan& plan) {
    const int m = int(plan.fixed.size());
    vector<Layer> layers(m + 1);
    Order carried;
    vector<double> entry(1, 0), best;
    Order seen, output;
    vector<char> past(n);
    ll context = L0;
    int position = 0;
    for (int g = 0; g <= m; ++g) {
        Layer& layer = layers[g];
        Order& active = layer.active;
        active = carried;
        for (int x : pool.st.ord)
            if (plan.left[x] == g) active.push_back(x);
        const int k = int(active.size()), fixed = 1 << k, all = fixed - 1;
        assert(k == plan.load[g] && k <= 16);
        const int before = g ? plan.fixed[g - 1] : -1;
        const int after = g < m ? plan.fixed[g] : -1;
        carried.clear();
        int due = 0, need[17] = {}, allowed[17] = {};
        double arc[17][17], price[17] = {}, extra[17] = {};
        for (int j = 0; j <= k; ++j) {
            int x = j < k ? active[j] : after;
            if (j < k) {
                if (plan.right[x] == g) due |= 1 << j;
                else carried.push_back(x);
            }
            if (x >= 0) {
                for (int y : pred[x]) {
                    if (past[y]) continue;
                    auto it = find(active.begin(), active.end(), y);
                    need[j] |= 1 << (it - active.begin());
                }
                price[j] = double(pin[x]) / B;
                extra[j] = double(pout[x] * O[x]) / B;
            }
            for (int h = 0; h <= k; ++h) {
                arc[j][h] = pool.arc(h == k ? before : active[h], x);
                if (x < 0 || (lo[x] <= position + h && position + h <= hi[x]))
                    allowed[h] |= 1 << j;
            }
        }
        need[k] |= due;
        layer.parent.resize(k * (fixed / 2));
        layer.close.resize(fixed);
        seen.assign(fixed, 0);
        output.resize(fixed);
        output[0] = 0;
        best.resize(fixed * (k + 1));
        for (int mask = 0; mask < int(entry.size()); ++mask)
            if (entry[mask] != -HUGE_VAL)
                best[mask * (k + 1) + k] = entry[mask], seen[mask] = fixed;
        entry.assign(1 << carried.size(), -HUGE_VAL);
        int compact = 0;
        for (int mask = 0; mask <= all; ++mask) {
            if (mask) output[mask] = output[mask & (mask - 1)] + int(O[active[countr_zero(unsigned(mask))]]);
            int index = compact;
            compact += (mask & due) == due;
            if (!seen[mask]) continue;
            const double* here = &best[mask * (k + 1)];
            int open = allowed[popcount(unsigned(mask))] & ~mask;
            for (; open; open &= open - 1) {
                int j = countr_zero(unsigned(open));
                if (need[j] & ~mask) continue;
                int lasts = seen[mask], arg = countr_zero(unsigned(lasts));
                double top = here[arg] + arc[j][arg];
                for (lasts &= lasts - 1; lasts; lasts &= lasts - 1) {
                    int h = countr_zero(unsigned(lasts));
                    double value = here[h] + arc[j][h];
                    if (value > top) top = value, arg = h;
                }
                top -= price[j] * double(context + output[mask]) + extra[j];
                if (j == k) {
                    entry[index] = top;
                    layer.close[mask] = uint8_t(arg);
                } else {
                    int dest = mask | 1 << j;
                    seen[dest] |= 1 << j;
                    best[dest * (k + 1) + j] = top;
                    layer.previous(dest, j) = uint8_t(arg);
                }
            }
        }
        assert(compact == int(entry.size()));
        auto finish = [&](int x) { past[x] = 1; context += O[x]; ++position; };
        if (after >= 0) finish(after);
        for (int x : active)
            if (plan.right[x] == g) finish(x);
    }
    assert(entry.size() == 1 && entry[0] >= pool.tangent(pool.st) - 1e-9);
    Order result;
    for (int g = m; g >= 0; --g) {
        Layer& layer = layers[g];
        const Order& active = layer.active;
        int mask = 0;
        for (int j = 0; j < int(active.size()); ++j)
            if (past[active[j]]) mask |= 1 << j;
        int j = layer.close[mask];
        while (j < int(active.size())) {
            int x = active[j], prev = layer.previous(mask, j);
            assert(past[x]);
            result.push_back(x);
            past[x] = 0;
            mask ^= 1 << j;
            j = prev;
        }
        if (g) result.push_back(plan.fixed[g - 1]);
    }
    reverse(result.begin(), result.end());
    assert(member(result, plan));
    State st;
    st.build(result);
    assert(abs(pool.tangent(st) - entry[0]) < 1e-9);
    return result;
}

void exhaustive(const Pool& pool) {
    const Order& p = pool.st.ord;
    vector<Plan> plans;
    Rng rng;
    for (int t = 0; t < 12; ++t) {
        vector<char> removed(n);
        for (char& r : removed) r = t < 2 ? t : rng.below(2);
        Plan plan(p, removed);
        for (int x : p)
            if (plan.left[x] >= 0 && t != 2) {
                plan.extend(x, rng.below(plan.left[x] + 1));
                plan.extend(x, plan.right[x] + rng.below(int(plan.fixed.size()) - plan.right[x] + 1));
            }
        plans.push_back(plan);
    }
    auto objective = [&](const Order& q) {
        __int128 gain = 0, risk = 0, denom = max(1LL, Q_SUM + pool.st.G);
        ll tokens = L0, cost = 0;
        for (int i = 0; i < n; ++i) {
            int x = q[i];
            if (i) gain += S[q[i - 1] * n + x], risk += R[q[i - 1] * n + x];
            cost += tokens * pin[x] + O[x] * pout[x];
            tokens += O[x];
        }
        return 500000 * gain * B - denom * risk * B - 500000 * denom * cost;
    };
    vector<__int128> opt(plans.size(), objective(p));
    Order q(n);
    iota(q.begin(), q.end(), 0);
    do {
        if (!placed_ok(q)) continue;
        auto value = objective(q);
        for (int t = 0; t < int(plans.size()); ++t)
            if (value > opt[t] && member(q, plans[t])) opt[t] = value;
    } while (next_permutation(q.begin(), q.end()));
    for (int t = 0; t < int(plans.size()); ++t) {
        Order best = solve(pool, plans[t]);
        assert(placed_ok(best) && objective(best) == opt[t]);
    }
}

void search(const Order& start, int width, double seconds, ostream& stats) {
    double begin = elapsed();
    Rng rng;
    Pool pool(start);
    const Order original = pool.st.pos;
    const double base = points_of(start);
    double best = base;
    int passes = 0, wins = 0, budget = 0, hits = 0, moved = 0;
    do {
        int share = 20 + 15 * (passes % 3);
        Plan plan = pool.choose(width, share, rng);
        Order q = solve(pool, plan);
        ++passes;
        if (q == pool.st.ord) continue;
        assert(placed_ok(q));
        if (cost_of(q) > B) {
            ++budget;
            continue;
        }
        double score = points_of(q);
        if (score <= best + 1e-13) continue;
        best = score;
        ++wins;
        vector<char> target(n * n);
        for (const Witness& w : pool.moves)
            if (plan.contains(pool.st.ord, w))
                for (int e : w.join)
                    if (e >= 0) target[e] = 1;
        int g = 0;
        for (int i = 0; i < n; ++i) {
            if (i) hits += target[q[i - 1] * n + q[i]];
            if (plan.left[q[i]] < 0) ++g;
            else moved += g != plan.gap[pool.st.pos[q[i]]];
        }
        pool = Pool(q);
    } while (passes < 3 || elapsed() - begin < seconds);
    const Order& p = pool.st.ord;
    int changed = 0, distant = 0, far = 0, displaced = 0;
    for (int i = 0; i < n; ++i) {
        displaced += abs(original[p[i]] - i) > 7;
        if (!i) continue;
        int delta = original[p[i]] - original[p[i - 1]];
        changed += delta != 1;
        distant += abs(delta) > 7;
        far += abs(delta) > 15;
    }
    stats << setprecision(16) << best - base << ' ' << elapsed() - begin << ' ' << passes << ' '
          << wins << ' ' << budget << ' ' << hits << ' ' << moved << ' ' << changed << ' '
          << distant << ' ' << far << ' ' << displaced << ' ' << pool.st.C << '\n';
    for (int x : p) cout << x + 1 << ' ';
    cout << '\n';
}

int main(int argc, char** argv) {
    if (argc < 3) return 0;
    read_input();
    given_lo = lo, given_hi = hi;
    tighten();
    reduce_edges();
    Q_SUM = accumulate(Q.begin(), Q.end(), 0LL);
    ifstream in(argv[1]);
    Order p(n);
    for (int& x : p) in >> x, --x;
    assert(in && placed_ok(p) && cost_of(p) <= B);
    if (string(argv[2]) == "cover") Pool(p).coverage(cout);
    else if (string(argv[2]) == "test") {
        Pool pool(p);
        if (n <= 8) exhaustive(pool);
        else {
            test_moves(pool);
            Rng rng;
            for (int width : {8, 12, 16})
                assert(placed_ok(solve(pool, pool.choose(width, 35, rng))));
        }
    } else {
        assert(argc == 5);
        ofstream stats(argv[4]);
        search(p, atoi(argv[2]), atof(argv[3]), stats);
        assert(stats);
    }
}
