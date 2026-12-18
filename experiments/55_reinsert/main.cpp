#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main cooling_main
#include "../54_cooling/main.cpp"
#undef main
#pragma GCC diagnostic pop

constexpr int D = 7;

vector<int> merge_order(const State& st, const vector<int>& group, int d) {
    struct Cell {
        double f[D];
        signed char from[D];
        int live;
    };
    static vector<Cell> dp;
    int index[500], need[500][D] = {}, stride[D];
    vector<int> part[D], slot;
    vector<ll> tokens[D];
    ll p = 0;
    for (int a : st.ord) {
        if (group[a] < 0) p += pin[a];
        else {
            auto& seq = part[group[a]];
            index[a] = int(seq.size());
            seq.push_back(a);
            slot.push_back(st.pos[a]);
        }
    }
    int size = 1;
    for (int h = 0; h < d; ++h) {
        stride[h] = size;
        size *= int(part[h].size()) + 1;
        if (size > 400000) return st.ord;
        tokens[h].push_back(0);
        for (int a : part[h]) {
            tokens[h].push_back(tokens[h].back() + O[a]);
            for (int u : pred[a])
                if (group[u] >= 0) need[a][group[u]] = max(need[a][group[u]], index[u] + 1);
        }
    }
    if (size == 1) return st.ord;
    if (int(dp.size()) < size) dp.resize(size);
    const double w = 1.0 / max(double(Q_SUM + st.G), 1.0), inv = 1.0 / B;
    auto arc = [&](int a, int b) { return w * S[a * n + b] - 2e-6 * R[a * n + b]; };
    vector<int> layer{0}, next;
    ll o = 0;
    int prev = -1;
    for (int pos : slot) {
        for (int j = prev + 1; j < pos; ++j) o += O[st.ord[j]], p -= pin[st.ord[j]];
        next.clear();
        for (int id : layer) {
            Cell& src = dp[id];
            int cnt[D], rem = id;
            ll before = o;
            bool missed = false;
            for (int h = d - 1; h >= 0; --h) {
                cnt[h] = rem / stride[h], rem -= cnt[h] * stride[h];
                before += tokens[h][cnt[h]];
                if (cnt[h] < int(part[h].size()) && hi[part[h][cnt[h]]] < pos) missed = true;
            }
            const unsigned live = src.live;
            src.live = 0;
            if (missed) continue;
            for (int h = 0; h < d; ++h) {
                if (cnt[h] == int(part[h].size())) continue;
                const int a = part[h][cnt[h]];
                if (pos < lo[a]) continue;
                bool ok = true;
                for (int q = 0; q < d; ++q) ok &= cnt[q] >= need[a][q];
                if (!ok) continue;
                double best = id ? -HUGE_VAL : 0;
                int arg = -1;
                for (unsigned bits = live; bits; bits &= bits - 1) {
                    const int q = countr_zero(bits);
                    double score = src.f[q];
                    if (prev + 1 == pos) score += arc(part[q][cnt[q] - 1], a);
                    if (score > best) best = score, arg = q;
                }
                if (prev + 1 < pos) best += arc(st.ord[pos - 1], a);
                if (pos + 1 < n && group[st.ord[pos + 1]] < 0) best += arc(a, st.ord[pos + 1]);
                Cell& dst = dp[id + stride[h]];
                if (!dst.live) next.push_back(id + stride[h]);
                dst.live |= 1 << h;
                dst.f[h] = best - inv * double(pin[a] * before + O[a] * p);
                dst.from[h] = static_cast<signed char>(arg);
            }
        }
        layer.swap(next);
        prev = pos;
    }
    int h = -1, id = size - 1;
    for (int q = 0; q < d; ++q)
        if ((dp[id].live >> q & 1) && (h < 0 || dp[id].f[q] > dp[id].f[h])) h = q;
    dp[id].live = 0;
    if (h < 0) return st.ord;
    vector<int> order = st.ord;
    for (auto it = slot.rbegin(); it != slot.rend(); ++it) {
        order[*it] = part[h].back();
        part[h].pop_back();
        int old = h;
        h = dp[id].from[h];
        id -= stride[old];
    }
    return order;
}

vector<int> improve(vector<int> order, int mode, double seconds) {
    State st;
    st.build(order);
    Rng rng;
    vector<int> movable, group(n, -1), path(n, -1);
    int paths = 0;
    for (int a : order) {
        if (lo[a] < hi[a]) movable.push_back(a);
        if (path[a] < 0) path[a] = paths++;
        for (int b : succ[a])
            if (path[b] < 0) {
                path[b] = path[a];
                break;
            }
    }
    int m = int(movable.size());
    if (m < 6) return order;
    const double until = elapsed() + seconds;
    while (elapsed() < until) {
        int d = 2;
        if (mode == 0) {
            for (int a : movable) group[a] = rng.below(2);
        } else if (mode == 1) {
            for (int a : movable) group[a] = 0;
            d = D;
            for (int h = 1; h < d; ++h) {
                int j = h - 1 + rng.below(m - h + 1);
                swap(movable[h - 1], movable[j]);
                group[movable[h - 1]] = h;
            }
        } else {
            const int a = movable[rng.below(m)], b = movable[rng.below(m)];
            d = 3;
            for (int x : movable) group[x] = path[x] == path[a] ? 1 : path[x] == path[b] ? 2 : 0;
        }
        vector<int> cand = merge_order(st, group, d);
        if (cand != st.ord && points_of(cand) > value_of(st.G, st.E, st.C)) st.build(cand);
    }
    return st.ord;
}

#ifndef TEST_MERGE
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
#endif
