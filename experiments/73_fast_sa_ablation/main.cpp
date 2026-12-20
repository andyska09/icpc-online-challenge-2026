#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#ifdef __clang__
#pragma clang diagnostic ignored "-Wunqualified-std-cast-call"
#endif
#define main v63_main
#include "../63_selective/main.cpp"
#undef main
#pragma GCC diagnostic pop

#include <array>
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>

using Order = vector<int>;

constexpr int MAX_S = 8;
constexpr int MAX_K = 14;
constexpr int W_BEAM = 24;
constexpr int FAN = 16;
constexpr double NEG_INF = -1e300;
constexpr double HOT_POLISH = 0.015;

bool active_ok(const Order& order) {
    if (int(order.size()) != n) return false;
    vector<int> at(n, -1);
    for (int k = 0; k < n; ++k) {
        const int a = order[k];
        if (a < 0 || a >= n || at[a] >= 0 || k < lo[a] || k > hi[a]) return false;
        at[a] = k;
    }
    for (int a = 0; a < n; ++a)
        for (int b : succ[a])
            if (at[a] >= at[b]) return false;
    return true;
}

inline bool block_bits_ok(const State& st, int i, int j, int k) {
    const int len_x = j - i + 1, len_y = k - j;
    if (len_y <= MAX_RUN && st.next_set(st.stuck_hi[len_y - 1], st.any_hi[len_y - 1], i) <= j) return false;
    if (len_x <= MAX_RUN && st.next_set(st.stuck_lo[len_x - 1], st.any_lo[len_x - 1], j + 1) <= k) return false;
    return true;
}

bool swap_blocks_valid(const State& st, int i, int j, int len) {
    if (i < 0 || len < 1 || i + len > j || j + len > n) return false;
    for (int t = 0; t < len; ++t)
        if (j + t > hi[st.ord[i + t]] || i + t < lo[st.ord[j + t]]) return false;
    for (int t = 0; t < len; ++t)
        for (int s : succ[st.ord[i + t]])
            if (st.pos[s] >= i + len && st.pos[s] < j + len) return false;
    for (int t = 0; t < len; ++t)
        for (int p : pred[st.ord[j + t]])
            if (st.pos[p] >= i && st.pos[p] < j) return false;
    return true;
}

ll swap_blocks_cost(const State& st, int i, int j, int len) {
    const ll xo = st.pre_o[i + len] - st.pre_o[i];
    const ll xp = st.pre_p[i + len] - st.pre_p[i];
    const ll yo = st.pre_o[j + len] - st.pre_o[j];
    const ll yp = st.pre_p[j + len] - st.pre_p[j];
    const ll mo = st.pre_o[j] - st.pre_o[i + len];
    const ll mp = st.pre_p[j] - st.pre_p[i + len];
    return (xp - yp) * mo + (yo - xo) * mp + yo * xp - xo * yp;
}

Delta swap_blocks_change(const State& st, int i, int j, int len, ll c) {
    const int* ord = st.ord.data();
    const int x0 = ord[i], x1 = ord[i + len - 1], y0 = ord[j], y1 = ord[j + len - 1];
    ll g = 0, e = 0;
    auto arc = [&](int u, int v, int sign) { g += sign * S[u * n + v]; e += sign * R[u * n + v]; };
    if (i > 0) arc(ord[i - 1], x0, -1), arc(ord[i - 1], y0, 1);
    if (j + len < n) arc(y1, ord[j + len], -1), arc(x1, ord[j + len], 1);
    if (j == i + len) {
        arc(x1, y0, -1), arc(y1, x0, 1);
    } else {
        arc(x1, ord[i + len], -1), arc(y1, ord[i + len], 1);
        arc(ord[j - 1], y0, -1), arc(ord[j - 1], x0, 1);
    }
    return {g, e, c};
}

void swap_blocks_apply(State& st, int i, int j, int len, const Delta& d) {
    for (int t = 0; t < len; ++t) swap(st.ord[i + t], st.ord[j + t]);
    st.refresh(i, j + len - 1);
    st.G += d.g, st.E += d.e, st.C += d.c;
}

bool try_cross_pin_swap(State& st, int a, int b, int len, double inv_b, double threshold, double cur, double& next_out) {
    const int pa = st.pos[a], pb = st.pos[b];
    int cands[2][2];
    int nc = 0;
    if (pb > pa + 1) {
        if (pa + 1 + len <= pb && pb + len <= n) {
            cands[nc][0] = pa + 1;
            cands[nc][1] = pb;
            ++nc;
        }
        if (pa - len + 1 >= 0 && pa + 1 <= pb - len) {
            cands[nc][0] = pa - len + 1;
            cands[nc][1] = pb - len;
            ++nc;
        }
    } else if (pb < pa) {
        if (pb + len <= pa + 1 && pa + 1 + len <= n) {
            cands[nc][0] = pb;
            cands[nc][1] = pa + 1;
            ++nc;
        }
        if (pb - len >= 0 && pb <= pa - len + 1) {
            cands[nc][0] = pb - len;
            cands[nc][1] = pa - len + 1;
            ++nc;
        }
    }
    const double inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
    for (int q = 0; q < nc; ++q) {
        int si = cands[q][0], sj = cands[q][1];
        if (!swap_blocks_valid(st, si, sj, len)) continue;
        ll c = swap_blocks_cost(st, si, sj, len);
        if (st.C + c > B) continue;
        Delta d = swap_blocks_change(st, si, sj, len, c);
        if (double(d.g) * inv_qg - 2e-6 * double(d.e) - double(d.c) * inv_b < threshold) continue;
        double nv = value_of(st.G + d.g, st.E + d.e, st.C + d.c);
        if (nv - cur < threshold) continue;
        swap_blocks_apply(st, si, sj, len, d);
        next_out = nv;
        return true;
    }
    return false;
}

bool pair_move_v2(State& st, uint64_t r, double inv_b, double target) {
    const int x = int((r >> 32) * uint64_t(n) >> 32);
    const bool follower = r & 1;
    const int count = follower ? next_count[x] : prev_count[x];
    if (!count) return false;
    const int c = (follower ? next_of : prev_of)[size_t(x) * LIST_SIZE + int((r >> 1 & 255) * count >> 8)];
    const int px = st.pos[x], pc = st.pos[c];
    if (pc == (follower ? px + 1 : px - 1)) return false;
    int place[2 * MAX_PLACES], k = 0;
    auto collect = [&](int center) {
        int got = 0;
        if (lo[st.ord[center]] < hi[st.ord[center]]) {
            place[k++] = center;
            ++got;
        }
        for (int d = 1; d < n && got < PAIR_SIZE && k < 2 * MAX_PLACES; ++d) {
            int l = center - d;
            if (l >= 0 && lo[st.ord[l]] < hi[st.ord[l]]) {
                place[k++] = l;
                ++got;
                if (got >= PAIR_SIZE || k >= 2 * MAX_PLACES) break;
            }
            int ri = center + d;
            if (ri < n && lo[st.ord[ri]] < hi[st.ord[ri]]) {
                place[k++] = ri;
                ++got;
            }
            if (l < 0 && ri >= n) break;
        }
    };
    collect(px);
    collect(pc);
    sort(place, place + k);
    k = int(unique(place, place + k) - place);
    if (k < 2) return false;
    return places_best(st, place, k, inv_b, target);
}

void build_lists_pos(const State& st, bool use_min) {
    const double gain_weight = 1.0 / max(double(Q_SUM + st.G), 1e-9);
    const double unit = weight / double(B);
    arc_value.resize(size_t(n) * n), arc_back.resize(size_t(n) * n);
    const int* pos = st.pos.data();
    const ll* pre_o = st.pre_o.data();
    const ll* pre_p = st.pre_p.data();
    for (int a = 0; a < n; ++a) {
        const int pa = pos[a], loa = lo[a], hia = hi[a];
        const ll oa = O[a], pya = pin[a];
        const ll o_pa = pre_o[pa], o_pa1 = pre_o[pa + 1];
        const ll p_pa = pre_p[pa], p_pa1 = pre_p[pa + 1];
        const char* ok_row = arc_ok.data() + size_t(a) * n;
        for (int b = 0; b < n; ++b) {
            const int e = a * n + b;
            double pen = weight * penalty[e];
            if (ok_row[b]) {
                const int pb = pos[b];
                if (pb == pa + 1) {
                    pen = 0.0;
                } else if (pb > pa + 1) {
                    const bool ok1 = lo[b] <= pa + 1 && pa + 1 <= hi[b];
                    const bool ok2 = loa <= pb - 1 && pb - 1 <= hia;
                    if (ok1 || ok2) {
                        const ll yo = pre_o[pb] - o_pa1;
                        const ll yp = pre_p[pb] - p_pa1;
                        ll best_c = 1LL << 62;
                        if (ok1) best_c = min(best_c, yp * O[b] - yo * pin[b]);
                        if (ok2) best_c = min(best_c, pya * yo - oa * yp);
                        const double pos_pen = unit * max(0.0, double(best_c));
                        pen = use_min ? min(pen, pos_pen) : pos_pen;
                    }
                } else if (pb < pa) {
                    const bool ok1 = lo[b] <= pa && pa <= hi[b] && loa <= pa - 1 && pa - 1 <= hia;
                    const bool ok2 = loa <= pb && pb <= hia && lo[b] <= pb + 1 && pb + 1 <= hi[b];
                    if (ok1 || ok2) {
                        ll best_c = 1LL << 62;
                        if (ok1) best_c = min(best_c, pin[b] * (o_pa1 - pre_o[pb + 1]) - O[b] * (p_pa1 - pre_p[pb + 1]));
                        if (ok2) best_c = min(best_c, (p_pa - pre_p[pb]) * oa - (o_pa - pre_o[pb]) * pya);
                        const double pos_pen = unit * max(0.0, double(best_c));
                        pen = use_min ? min(pen, pos_pen) : pos_pen;
                    }
                }
            }
            arc_back[b * n + a] = arc_value[e] = double(S[e]) * gain_weight - 2e-6 * double(R[e]) - pen;
        }
    }
    out_best.assign(n, 0), in_best.assign(n, 0);
    next_of.assign(size_t(n) * LIST_SIZE, 0), prev_of.assign(size_t(n) * LIST_SIZE, 0);
    next_count.assign(n, 0), prev_count.assign(n, 0);
    vector<int> idx(n);
    const double* w = nullptr;
    span_lo.resize(n), span_hi.resize(n);
    for (int x = 0; reach_lists && x < n; ++x) run_range(st, st.pos[x], 1, span_lo[x], span_hi[x]);
    auto by_score = [&](int x, int y) { return w[x] > w[y]; };
    auto fill = [&](int a, bool follower, int* out, int& count, double& head) {
        const char* ok = (follower ? arc_ok : arc_ok_back).data() + size_t(a) * n;
        w = (follower ? arc_value : arc_back).data() + size_t(a) * n;
        int* list = idx.data();
        int size = 0;
        for (int b = 0; b < n; ++b) list[size] = b, size += ok[b];
        if (!size) return;
        const int top = *min_element(list, list + size, by_score);
        head = follower ? arc_score(a, top) : arc_score(top, a);
        if (reach_lists) size = int(remove_if(list, list + size, [&](int b) { return follower ? !reachable(st, a, b) : !reachable(st, b, a); }) - list);
        count = min(LIST_SIZE, size);
        partial_sort(list, list + count, list + size, by_score);
        copy(list, list + count, out);
    };
    for (int a = 0; a < n; ++a) {
        fill(a, true, &next_of[size_t(a) * LIST_SIZE], next_count[a], out_best[a]);
        fill(a, false, &prev_of[size_t(a) * LIST_SIZE], prev_count[a], in_best[a]);
    }
}

void build_lists_mode(const State& st, int list_mode, bool use_cost_first) {
    if (list_mode == 0 || all_full || use_cost_first) {
        build_lists(st);
        return;
    }
    build_lists_pos(st, list_mode == 1);
}

bool best_move_at_v2(const State& st, int t, double inv_b, const vector<pair<int, int>>& keep, Move& best) {
    const int* ord = st.ord.data();
    const int u = ord[t], v = ord[t + 1];
    const double inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
    best.rank = -1e300;
    auto kept = [&](int at) {
        if (at < 0 || at + 1 >= n || at == t) return false;
        for (const auto& arc : keep)
            if (arc.first == ord[at] && arc.second == ord[at + 1]) return true;
        return false;
    };
    auto loss = [&](int a, int b) { return max(out_best[a], in_best[b]) - arc_value[a * n + b]; };
    auto consider = [&](int i, int j, int k) {
        if (i < 0 || j < i || k <= j || k >= n) return;
        if (!all_full && !block_bits_ok(st, i, j, k)) return;
        const ll c = block_cost(st, i, j, k);
        if (st.C + c > B) return;
        const Delta d = block_change(st, i, j, k, c);
        double worst = loss(ord[k], ord[i]);
        if (i > 0) worst = max(worst, loss(ord[i - 1], ord[j + 1]));
        if (k + 1 < n) worst = max(worst, loss(ord[j], ord[k + 1]));
        const double rank = double(d.g) * inv_qg - 2e-6 * double(d.e) - double(d.c) * inv_b + worst;
        if (rank <= best.rank || kept(i - 1) || kept(j) || kept(k) || !block_valid(st, i, j, k)) return;
        best = {i, j, k, rank, d};
    };
    auto followers = [&](int x, auto&& use) {
        for (int h = 0; h < next_count[x]; ++h) use(st.pos[next_of[size_t(x) * LIST_SIZE + h]]);
    };
    auto leaders = [&](int x, auto&& use) {
        for (int h = 0; h < prev_count[x]; ++h) use(st.pos[prev_of[size_t(x) * LIST_SIZE + h]]);
    };
    followers(u, [&](int pc) {
        if (pc > t + 1) {
            for (int len = 1; len <= 3; ++len) consider(t + 1, pc - 1, pc + len - 1);
            leaders(v, [&](int k) { if (k >= pc) consider(t + 1, pc - 1, k); });
            followers(ord[pc - 1], [&](int q) { if (q - 1 >= pc) consider(t + 1, pc - 1, q - 1); });
        } else if (pc < t) {
            for (int len = 1; len <= 3; ++len) consider(pc, pc + len - 1, t), consider(pc, t - len, t);
            if (pc > 0) followers(ord[pc - 1], [&](int y) { if (y - 1 >= pc && y - 1 < t) consider(pc, y - 1, t); });
            leaders(v, [&](int j) { if (j >= pc && j < t) consider(pc, j, t); });
        }
    });
    leaders(v, [&](int pc) {
        if (pc < t) {
            for (int len = 1; len <= 3; ++len) consider(pc - len + 1, pc, t);
            followers(u, [&](int i) { if (i <= pc) consider(i, pc, t); });
            leaders(ord[pc + 1], [&](int p) { if (p + 1 <= pc) consider(p + 1, pc, t); });
        } else if (pc > t + 1) {
            for (int len = 1; len <= 3; ++len) consider(t + 1, t + len, pc), consider(t + 1, pc - len, pc);
            followers(u, [&](int y) { if (y - 1 >= t + 1 && y - 1 < pc) consider(t + 1, y - 1, pc); });
            if (pc + 1 < n) leaders(ord[pc + 1], [&](int j) { if (j >= t + 1 && j < pc) consider(t + 1, j, pc); });
        }
    });
    return best.rank > -1e299;
}

bool chain_move_v2(State& st, int t, double target, double inv_b) {
    static vector<Move> done;
    static vector<pair<int, int>> keep;
    done.clear(), keep.clear();
    for (int depth = 0; depth < CHAIN_DEPTH; ++depth) {
        Move m;
        if (!best_move_at_v2(st, t, inv_b, keep, m)) break;
        apply_block(st, m.i, m.j, m.k, m.d, 1);
        done.push_back(m);
        const double now = value_of(st.G, st.E, st.C);
        if (now >= target) return true;
        const int places[3] = {m.i - 1, m.i + (m.k - m.j) - 1, m.k};
        double worst = -1;
        for (int at : places) {
            if (at < 0 || at + 1 >= n) continue;
            const int a = st.ord[at], b = st.ord[at + 1];
            keep.push_back({a, b});
            const double loss = regret(a, b);
            if (loss > worst) worst = loss, t = at;
        }
        if (worst < 0 || now + worst < target) break;
    }
    int from = n, to = -1;
    for (size_t h = done.size(); h-- > 0;) {
        const Move& m = done[h];
        rotate_blocks(st.ord, m.i, m.i + (m.k - m.j) - 1, m.k);
        st.G -= m.d.g, st.E -= m.d.e, st.C -= m.d.c;
        from = min(from, m.i), to = max(to, m.k);
    }
    if (to >= 0) st.refresh(from, to);
    return false;
}

struct BucketMask {
    uint64_t w[8] = {};
    bool has(int b) const { return (w[b >> 6] >> (b & 63)) & 1ULL; }
    void set(int b) { w[b >> 6] |= 1ULL << (b & 63); }
    bool overlaps(const BucketMask& o, int nw) const {
        for (int i = 0; i < nw; ++i)
            if (w[i] & o.w[i]) return true;
        return false;
    }
    void merge(const BucketMask& o, int nw) {
        for (int i = 0; i < nw; ++i) w[i] |= o.w[i];
    }
};

struct AdjEdge {
    int to;
    double g_tilde;
};

struct BeamState {
    double score;
    int cur;
    uint8_t len;
    int path[MAX_K] = {};
    BucketMask mask;
};

struct CandCycle {
    double est;
    int len;
    int nodes[MAX_K] = {};
};

struct RoundStats {
    int G = 0;
    int pos_arcs = 0;
    double round_ms = 0;
    int best_k = 0;
    double best_gain = 0;
    int cycles_applied = 0;
    int max_k = 0;
    int sum_k = 0;
    double total_gain = 0;
    int budget_blocked = 0;
    int budget_retries = 0;
    bool improved = false;
    Order best_ord;
    double best_val = NEG_INF;
};

struct BucketVlsn {
    int s_max = 7;
    int G = 0, nw = 0;
    double lambda = 0, inv_b = 0;
    bool prefilter_on = true;
    vector<int> L, R_end, len, left_wall, right_wall, bucket_of, min_b, max_b;
    vector<ll> O_before, P_after, base_Din, base_G, base_E;
    vector<double> base_tang;
    vector<Order> mem;
    vector<double> edge_gain;
    vector<vector<AdjEdge>> adj;
    vector<vector<int>> in_cands;

    double arc_w(int a, int b) const {
        return a < 0 || b < 0 ? 0.0 : lambda * double(S[a * n + b]) - 2e-6 * double(R[a * n + b]);
    }

    void build_partition(const State& st, int smax, Rng& rng, bool randomize = true) {
        s_max = smax;
        vector<char> is_wall(n, 0);
        for (int p = 0; p < n; ++p)
            if (lo[st.ord[p]] == hi[st.ord[p]]) is_wall[p] = 1;

        const double noise = randomize ? 0.004 : 0.0;
        int seg_l = 0;
        while (seg_l < n) {
            if (is_wall[seg_l]) { ++seg_l; continue; }
            int seg_r = seg_l;
            while (seg_r + 1 < n && !is_wall[seg_r + 1]) ++seg_r;
            int cur = seg_l;
            while (seg_r - cur + 1 > s_max) {
                int w_lo = cur + max(1, s_max - 3);
                int w_hi = min(seg_r, cur + s_max);
                int best_w = w_lo;
                double best_sc = NEG_INF;
                for (int w = w_lo; w <= w_hi; ++w) {
                    double sc = arc_w(st.ord[w - 1], st.ord[w]);
                    if (w + 1 < n) sc += arc_w(st.ord[w], st.ord[w + 1]);
                    if (randomize) sc += noise * double(rng.below(65536)) / 65536.0;
                    if (sc > best_sc) best_sc = sc, best_w = w;
                }
                is_wall[best_w] = 1;
                cur = best_w + 1;
            }
            seg_l = seg_r + 1;
        }

        L.clear(), R_end.clear(), len.clear(), left_wall.clear(), right_wall.clear();
        O_before.clear(), P_after.clear(), base_Din.clear(), base_G.clear(), base_E.clear();
        base_tang.clear(), mem.clear();
        bucket_of.assign(n, -1);

        int p = 0;
        while (p < n) {
            if (is_wall[p]) { ++p; continue; }
            int r = p;
            while (r + 1 < n && !is_wall[r + 1]) ++r;
            int g = int(L.size());
            L.push_back(p);
            R_end.push_back(r);
            len.push_back(r - p + 1);
            assert(len.back() >= 1 && len.back() <= s_max);
            int lw = p > 0 ? st.ord[p - 1] : -1;
            int rw = r + 1 < n ? st.ord[r + 1] : -1;
            left_wall.push_back(lw);
            right_wall.push_back(rw);
            O_before.push_back(st.pre_o[p]);
            P_after.push_back(st.pre_p[n] - st.pre_p[r + 1]);
            Order m;
            m.reserve(r - p + 1);
            ll bg = 0, be = 0, bd = 0, os = 0;
            int prev_a = lw;
            for (int k = p; k <= r; ++k) {
                int a = st.ord[k];
                m.push_back(a);
                bucket_of[a] = g;
                if (prev_a >= 0) bg += S[prev_a * n + a], be += R[prev_a * n + a];
                bd += os * pin[a];
                os += O[a];
                prev_a = a;
            }
            if (rw >= 0 && prev_a >= 0) bg += S[prev_a * n + rw], be += R[prev_a * n + rw];
            mem.push_back(std::move(m));
            base_G.push_back(bg);
            base_E.push_back(be);
            base_Din.push_back(bd);
            base_tang.push_back(lambda * double(bg) - 2e-6 * double(be) - inv_b * double(bd));
            p = r + 1;
        }
        G = int(L.size());
        assert(G <= 512);
        nw = (G + 63) / 64;

        vector<int> first_after(n, G), last_before(n, -1), first_r_ge(n, G), last_l_le(n, -1);
        for (int pos = 0; pos < n; ++pos) {
            for (int g = 0; g < G; ++g) {
                if (L[g] > pos && first_after[pos] == G) first_after[pos] = g;
                if (R_end[g] >= pos && first_r_ge[pos] == G) first_r_ge[pos] = g;
                if (R_end[g] < pos) last_before[pos] = g;
                if (L[g] <= pos) last_l_le[pos] = g;
            }
        }
        min_b.assign(n, 0);
        max_b.assign(n, G - 1);
        in_cands.assign(G, {});
        for (int g = 0; g < G; ++g) {
            for (int x : mem[g]) {
                int lo_b = first_r_ge[lo[x]];
                int hi_b = last_l_le[hi[x]];
                for (int u : pred[x]) {
                    if (bucket_of[u] < 0) lo_b = max(lo_b, first_after[st.pos[u]]);
                    else lo_b = max(lo_b, bucket_of[u]);
                }
                for (int v : succ[x]) {
                    if (bucket_of[v] < 0) hi_b = min(hi_b, last_before[st.pos[v]]);
                    else hi_b = min(hi_b, bucket_of[v]);
                }
                assert(lo_b <= g && g <= hi_b);
                min_b[x] = lo_b;
                max_b[x] = hi_b;
                for (int gd = lo_b; gd <= hi_b; ++gd)
                    if (gd != g) in_cands[gd].push_back(x);
            }
        }
    }

    double psi(int a) const {
        int g = bucket_of[a];
        return inv_b * (double(O[a]) * double(P_after[g]) + double(pin[a]) * double(O_before[g]));
    }

    bool solve_bucket_dp(int g, const Order& agents, Order* out_ord, double& out_tang) const {
        const int s = int(agents.size());
        const int full = (1 << s) - 1;
        const int lw = left_wall[g], rw = right_wall[g];
        const int base_pos = L[g];
        if (s == 1) {
            int a = agents[0];
            if (base_pos < lo[a] || base_pos > hi[a]) return false;
            out_tang = arc_w(lw, a) + arc_w(a, rw);
            if (out_ord) *out_ord = agents;
            return true;
        }
        int need[MAX_S] = {};
        double aw[MAX_S][MAX_S], lwt[MAX_S], rwt[MAX_S], pay[MAX_S];
        for (int i = 0; i < s; ++i) {
            int ai = agents[i];
            lwt[i] = arc_w(lw, ai);
            rwt[i] = arc_w(ai, rw);
            pay[i] = double(pin[ai]) * inv_b;
            for (int j = 0; j < s; ++j) {
                if (i != j && has(reach_set, agents[j], ai)) need[i] |= 1 << j;
                aw[j][i] = arc_w(agents[j], ai);
            }
        }
        double val[(1 << MAX_S) * MAX_S];
        uint8_t prev[(1 << MAX_S) * MAX_S];
        int seen[1 << MAX_S] = {};
        ll o_sum[1 << MAX_S];
        o_sum[0] = 0;
        for (int m = 1; m <= full; ++m) o_sum[m] = o_sum[m & (m - 1)] + O[agents[countr_zero(unsigned(m))]];
        for (int i = 0; i < s; ++i) {
            if (!need[i] && lo[agents[i]] <= base_pos && base_pos <= hi[agents[i]]) {
                int m = 1 << i;
                val[m * s + i] = lwt[i];
                seen[m] = m;
                prev[m * s + i] = uint8_t(s);
            }
        }
        for (int m = 1; m < full; ++m) {
            int lasts0 = seen[m];
            if (!lasts0) continue;
            int pos = base_pos + popcount(unsigned(m));
            double om = double(o_sum[m]);
            for (int rest = ~m & full; rest; rest &= rest - 1) {
                int j = countr_zero(unsigned(rest));
                if ((need[j] & ~m) || pos < lo[agents[j]] || pos > hi[agents[j]]) continue;
                int lasts = lasts0, arg = countr_zero(unsigned(lasts));
                double top = val[m * s + arg] + aw[arg][j];
                for (lasts &= lasts - 1; lasts; lasts &= lasts - 1) {
                    int h = countr_zero(unsigned(lasts));
                    double v = val[m * s + h] + aw[h][j];
                    if (v > top) top = v, arg = h;
                }
                int dest = m | (1 << j);
                val[dest * s + j] = top - pay[j] * om;
                seen[dest] |= 1 << j;
                prev[dest * s + j] = uint8_t(arg);
            }
        }
        int lasts = seen[full];
        if (!lasts) return false;
        int best_last = countr_zero(unsigned(lasts));
        double best_v = val[full * s + best_last] + rwt[best_last];
        for (lasts &= lasts - 1; lasts; lasts &= lasts - 1) {
            int h = countr_zero(unsigned(lasts));
            double v = val[full * s + h] + rwt[h];
            if (v > best_v) best_v = v, best_last = h;
        }
        out_tang = best_v;
        if (out_ord) {
            out_ord->resize(s);
            int m = full, cur = best_last;
            for (int t = s - 1; t >= 0; --t) {
                (*out_ord)[t] = agents[cur];
                int pr = prev[m * s + cur];
                m ^= 1 << cur;
                cur = pr;
            }
        }
        return true;
    }

    int build_graph(vector<pair<double, pair<int, Order>>>& internal_wins, double deadline, bool check_time) {
        edge_gain.assign(size_t(n) * n, NEG_INF);
        adj.assign(n, {});
        internal_wins.clear();
        int pos_arcs = 0;

        for (int g = 0; g < G; ++g) {
            if (check_time && elapsed() >= deadline) return -1;
            const Order& b = mem[g];
            const int s = len[g];
            const int full = (1 << s) - 1;
            const int lw = left_wall[g], rw = right_wall[g];
            const int base_pos = L[g];
            if (s == 0) continue;

            ll O_sum[1 << MAX_S], P_sum[1 << MAX_S];
            int sz[1 << MAX_S], anc_union[1 << MAX_S];
            int in_anc[MAX_S] = {}, in_desc[MAX_S] = {};
            double aw[MAX_S][MAX_S], lwt[MAX_S], rwt[MAX_S];
            for (int i = 0; i < s; ++i) {
                lwt[i] = arc_w(lw, b[i]);
                rwt[i] = arc_w(b[i], rw);
                for (int j = 0; j < s; ++j) {
                    if (i != j && has(reach_set, b[j], b[i])) in_anc[i] |= 1 << j;
                    if (i != j && has(reach_set, b[i], b[j])) in_desc[i] |= 1 << j;
                    aw[j][i] = arc_w(b[j], b[i]);
                }
            }
            O_sum[0] = P_sum[0] = 0;
            sz[0] = anc_union[0] = 0;
            for (int m = 1; m <= full; ++m) {
                int j = countr_zero(unsigned(m));
                int pm = m & (m - 1);
                O_sum[m] = O_sum[pm] + O[b[j]];
                P_sum[m] = P_sum[pm] + pin[b[j]];
                sz[m] = sz[pm] + 1;
                anc_union[m] = anc_union[pm] | in_anc[j];
            }

            double F[(1 << MAX_S) * MAX_S], Rdp[(1 << MAX_S) * MAX_S];
            int F_seen[1 << MAX_S] = {}, R_seen[1 << MAX_S] = {};
            for (int i = 0; i < s; ++i) {
                if (lo[b[i]] <= base_pos && base_pos <= hi[b[i]]) {
                    int m = 1 << i;
                    F[m * s + i] = lwt[i];
                    F_seen[m] = m;
                }
                int rpos = base_pos + s - 1;
                if (lo[b[i]] <= rpos && rpos <= hi[b[i]]) {
                    int m = 1 << i;
                    Rdp[m * s + i] = rwt[i];
                    R_seen[m] = m;
                }
            }
            for (int m = 1; m < full; ++m) {
                if (F_seen[m]) {
                    int pos = base_pos + sz[m];
                    double om = double(O_sum[m]);
                    for (int rest = ~m & full; rest; rest &= rest - 1) {
                        int j = countr_zero(unsigned(rest));
                        if ((in_desc[j] & m) || pos < lo[b[j]] || pos > hi[b[j]]) continue;
                        int lasts = F_seen[m], arg = countr_zero(unsigned(lasts));
                        double top = F[m * s + arg] + aw[arg][j];
                        for (lasts &= lasts - 1; lasts; lasts &= lasts - 1) {
                            int h = countr_zero(unsigned(lasts));
                            double v = F[m * s + h] + aw[h][j];
                            if (v > top) top = v;
                        }
                        int dest = m | (1 << j);
                        F[dest * s + j] = top - inv_b * double(pin[b[j]]) * om;
                        F_seen[dest] |= 1 << j;
                    }
                }
                if (R_seen[m]) {
                    int pos = base_pos + s - 1 - sz[m];
                    double pm = double(P_sum[m]);
                    for (int rest = ~m & full; rest; rest &= rest - 1) {
                        int j = countr_zero(unsigned(rest));
                        if ((in_anc[j] & m) || pos < lo[b[j]] || pos > hi[b[j]]) continue;
                        int firsts = R_seen[m], arg = countr_zero(unsigned(firsts));
                        double top = aw[j][arg] + Rdp[m * s + arg];
                        for (firsts &= firsts - 1; firsts; firsts &= firsts - 1) {
                            int h = countr_zero(unsigned(firsts));
                            double v = aw[j][h] + Rdp[m * s + h];
                            if (v > top) top = v;
                        }
                        int dest = m | (1 << j);
                        Rdp[dest * s + j] = top - inv_b * double(O[b[j]]) * pm;
                        R_seen[dest] |= 1 << j;
                    }
                }
            }

            if (s >= 2 && F_seen[full]) {
                int lasts = F_seen[full];
                double best_v = NEG_INF;
                for (; lasts; lasts &= lasts - 1) {
                    int h = countr_zero(unsigned(lasts));
                    best_v = max(best_v, F[full * s + h] + rwt[h]);
                }
                if (best_v > base_tang[g] + 1e-13) {
                    Order ord;
                    double dt;
                    if (solve_bucket_dp(g, b, &ord, dt) && ord != b && dt > base_tang[g] + 1e-13)
                        internal_wins.push_back({dt - base_tang[g], {g, std::move(ord)}});
                }
            }

            const double og_b = double(O_before[g]), pg_a = double(P_after[g]), bg_t = base_tang[g];
            const double max_swing = 3.0 * (lambda * 100000.0 + 0.002) + 0.02;
            const double max_diag = 0.5 * inv_b * 50000.0 * 10000.0;
            double L_val[1 << MAX_S], U_val[1 << MAX_S];
            for (int ain : in_cands[g]) {
                double ain_o = double(O[ain]), ain_p = double(pin[ain]);
                if (prefilter_on) {
                    int g_src = bucket_of[ain];
                    double cost_reloc = inv_b * (ain_o * double(P_after[g_src] - P_after[g])
                                               + ain_p * double(O_before[g_src] - O_before[g]));
                    if (cost_reloc + max_swing + max_diag < -0.02) continue;
                }
                int ain_anc = 0, ain_desc = 0;
                for (int j = 0; j < s; ++j) {
                    if (has(reach_set, b[j], ain)) ain_anc |= 1 << j;
                    if (has(reach_set, ain, b[j])) ain_desc |= 1 << j;
                }
                double psi_in = psi(ain);
                double l_wall_ain = arc_w(lw, ain), ain_r_wall = arc_w(ain, rw);
                double ain_to[MAX_S], to_ain[MAX_S];
                for (int j = 0; j < s; ++j) {
                    to_ain[j] = arc_w(b[j], ain);
                    ain_to[j] = arc_w(ain, b[j]);
                }
                for (int m = 0; m < full; ++m) {
                    if (sz[m] >= s) continue;
                    int pos = base_pos + sz[m];
                    if ((ain_desc & m) || pos < lo[ain] || pos > hi[ain]) {
                        L_val[m] = NEG_INF;
                    } else if (m == 0) {
                        L_val[0] = l_wall_ain;
                    } else {
                        int lasts = F_seen[m];
                        double top = NEG_INF;
                        for (; lasts; lasts &= lasts - 1) {
                            int x = countr_zero(unsigned(lasts));
                            double v = F[m * s + x] + to_ain[x];
                            if (v > top) top = v;
                        }
                        L_val[m] = top;
                    }
                    if (ain_anc & m) {
                        U_val[m] = NEG_INF;
                    } else if (m == 0) {
                        U_val[0] = ain_r_wall;
                    } else {
                        int firsts = R_seen[m];
                        double top = NEG_INF;
                        for (; firsts; firsts &= firsts - 1) {
                            int y = countr_zero(unsigned(firsts));
                            double v = ain_to[y] + Rdp[m * s + y];
                            if (v > top) top = v;
                        }
                        U_val[m] = top;
                    }
                }
                for (int ix = 0; ix < s; ++ix) {
                    int aout = b[ix];
                    int rem = full ^ (1 << ix);
                    double best_int = NEG_INF;
                    for (int m = rem;; m = (m - 1) & rem) {
                        int c = rem ^ m;
                        if (L_val[m] > -1e200 && U_val[c] > -1e200 && !(anc_union[m] & c)) {
                            double v = L_val[m] + U_val[c]
                                     - inv_b * (ain_p * double(O_sum[m]) + (double(O_sum[m]) + ain_o) * double(P_sum[c]));
                            if (v > best_int) best_int = v;
                        }
                        if (!m) break;
                    }
                    if (best_int <= -1e200) continue;
                    double dO = ain_o - double(O[aout]);
                    double dP = ain_p - double(pin[aout]);
                    double g_arc = (best_int - bg_t) - inv_b * (dO * pg_a + dP * og_b - 0.5 * dO * dP);
                    double g_tilde = g_arc + psi_in - psi(aout);
                    edge_gain[size_t(ain) * n + aout] = g_tilde;
                    adj[ain].push_back({aout, g_tilde});
                    if (g_tilde > 0.0) ++pos_arcs;
                }
            }
        }
        for (int a = 0; a < n; ++a)
            sort(adj[a].begin(), adj[a].end(), [](const AdjEdge& x, const AdjEdge& y) { return x.g_tilde > y.g_tilde; });
        return pos_arcs;
    }

    bool verify_cycle_prec(const int* nodes, int k) const {
        int dest[MAX_K];
        for (int r = 0; r < k; ++r) dest[r] = bucket_of[nodes[(r + 1) % k]];
        for (int r = 0; r < k; ++r)
            for (int s = 0; s < k; ++s)
                if (r != s && has(reach_set, nodes[r], nodes[s]) && dest[r] >= dest[s]) return false;
        return true;
    }

    double cycle_dskew(const int* nodes, int k) const {
        int gb[MAX_K];
        double dO[MAX_K], dP[MAX_K];
        for (int r = 0; r < k; ++r) {
            int ain = nodes[r], aout = nodes[(r + 1) % k];
            gb[r] = bucket_of[aout];
            dO[r] = double(O[ain] - O[aout]);
            dP[r] = double(pin[ain] - pin[aout]);
        }
        double sk = 0.0;
        for (int r = 0; r < k; ++r)
            for (int s = 0; s < k; ++s)
                if (gb[r] < gb[s]) sk += dO[r] * dP[s] - dO[s] * dP[r];
        return 0.5 * sk;
    }

    RoundStats run_round(const State& st, int smax, double cost_weight, double mu,
                         Rng& rng, double deadline, bool check_time, bool randomize = true) {
        RoundStats rs;
        double t0 = elapsed();
        rs.best_ord = st.ord;
        const double cur_val = value_of(st.G, st.E, st.C);
        rs.best_val = cur_val;
        lambda = 1.0 / max(1LL, Q_SUM + st.G);
        inv_b = (cost_weight * mu) / double(B);
        build_partition(st, smax, rng, randomize);
        rs.G = G;

        vector<pair<double, pair<int, Order>>> internal_wins;
        int pos = build_graph(internal_wins, deadline, check_time);
        if (pos < 0) {
            rs.round_ms = 1000.0 * (elapsed() - t0);
            return rs;
        }
        rs.pos_arcs = pos;

        vector<CandCycle> cands;
        auto push_cand = [&](double est, const int* nodes, int k) {
            CandCycle cc;
            cc.est = est;
            cc.len = k;
            int best_i = 0;
            for (int i = 1; i < k; ++i)
                if (nodes[i] < nodes[best_i]) best_i = i;
            for (int i = 0; i < k; ++i) cc.nodes[i] = nodes[(best_i + i) % k];
            cands.push_back(cc);
        };

        for (int u = 0; u < n; ++u) {
            for (const AdjEdge& e : adj[u]) {
                if (e.g_tilde <= 0.0) break;
                int v = e.to;
                double rev = edge_gain[size_t(v) * n + u];
                if (rev <= -1e200 || e.g_tilde + rev <= 1e-13) continue;
                int nodes[2] = {u, v};
                if (verify_cycle_prec(nodes, 2)) push_cand(e.g_tilde + rev, nodes, 2);
            }
        }

        vector<BeamState> front, next_front;
        vector<int> seen_ver(n, -1);
        int stamp = 0;
        for (int u0 = 0; u0 < n; ++u0) {
            if (check_time && elapsed() >= deadline) break;
            if (adj[u0].empty() || adj[u0][0].g_tilde <= 0.0) continue;
            int b0 = bucket_of[u0];
            int pushed = 0;
            front.clear();
            for (const AdjEdge& e : adj[u0]) {
                if (e.g_tilde <= 0.0) break;
                if (int(front.size()) >= W_BEAM) break;
                BeamState bs;
                bs.score = e.g_tilde;
                bs.cur = e.to;
                bs.len = 2;
                bs.path[0] = u0;
                bs.path[1] = e.to;
                bs.mask.set(b0);
                bs.mask.set(bucket_of[e.to]);
                front.push_back(bs);
            }
            for (int depth = 2; depth <= MAX_K && !front.empty(); ++depth) {
                for (const BeamState& bs : front) {
                    if (depth >= 3 && pushed < 6) {
                        double cg = edge_gain[size_t(bs.cur) * n + u0];
                        if (cg > -1e200 && bs.score + cg > -5e-5) {
                            double dsk = cycle_dskew(bs.path, bs.len);
                            double est = bs.score + cg - inv_b * dsk;
                            if (est > 1e-12 && verify_cycle_prec(bs.path, bs.len)) {
                                push_cand(est, bs.path, bs.len);
                                ++pushed;
                            }
                        }
                    }
                }
                if (depth == MAX_K) break;
                next_front.clear();
                for (const BeamState& bs : front) {
                    const auto& alist = adj[bs.cur];
                    int lim = min(int(alist.size()), FAN);
                    for (int ei = 0; ei < lim; ++ei) {
                        const AdjEdge& e = alist[ei];
                        if (bs.score + e.g_tilde <= 0.0) break;
                        int nxt = e.to;
                        if (nxt == u0) continue;
                        int bn = bucket_of[nxt];
                        if (bs.mask.has(bn)) continue;
                        bool ok = true;
                        for (int r = 0; r + 1 < bs.len; ++r) {
                            int dr = bucket_of[bs.path[r + 1]];
                            if ((has(reach_set, bs.path[r], bs.cur) && dr >= bn) ||
                                (has(reach_set, bs.cur, bs.path[r]) && bn >= dr)) { ok = false; break; }
                        }
                        if (!ok) continue;
                        BeamState ns = bs;
                        ns.score += e.g_tilde;
                        ns.cur = nxt;
                        ns.path[ns.len++] = nxt;
                        ns.mask.set(bn);
                        next_front.push_back(ns);
                    }
                }
                if (next_front.empty()) break;
                sort(next_front.begin(), next_front.end(), [](const BeamState& a, const BeamState& b) {
                    return a.score > b.score;
                });
                front.clear();
                ++stamp;
                for (const BeamState& ns : next_front) {
                    if (seen_ver[ns.cur] == stamp) continue;
                    seen_ver[ns.cur] = stamp;
                    front.push_back(ns);
                    if (int(front.size()) >= W_BEAM) break;
                }
            }
        }

        Order acc_ord = st.ord;
        double acc_val = cur_val;
        BucketMask used;
        if (!cands.empty()) {
            sort(cands.begin(), cands.end(), [](const CandCycle& a, const CandCycle& b) { return a.est > b.est; });
            vector<uint64_t> seen_hashes;
            vector<int> seen_idx;
            int tried_mat = 0;
            for (int ci = 0; ci < int(cands.size()) && tried_mat < 120; ++ci) {
                const CandCycle& cc = cands[ci];
                uint64_t h = uint64_t(cc.len);
                for (int i = 0; i < cc.len; ++i) h = h * 1315423911ULL ^ uint64_t(cc.nodes[i] + 1);
                bool dup = false;
                for (size_t s = 0; s < seen_hashes.size(); ++s) {
                    if (seen_hashes[s] != h) continue;
                    const CandCycle& oc = cands[seen_idx[s]];
                    if (oc.len == cc.len && equal(oc.nodes, oc.nodes + cc.len, cc.nodes)) { dup = true; break; }
                }
                if (dup) continue;
                seen_hashes.push_back(h);
                seen_idx.push_back(ci);

                BucketMask bm;
                for (int r = 0; r < cc.len; ++r) bm.set(bucket_of[cc.nodes[r]]);
                if (used.overlaps(bm, nw)) continue;
                ++tried_mat;

                Order try_ord = acc_ord;
                bool ok = true;
                for (int r = 0; r < cc.len; ++r) {
                    int ain = cc.nodes[r], aout = cc.nodes[(r + 1) % cc.len];
                    int g = bucket_of[aout];
                    Order buf = mem[g];
                    for (int& a : buf)
                        if (a == aout) { a = ain; break; }
                    Order nord;
                    double dt;
                    if (!solve_bucket_dp(g, buf, &nord, dt)) { ok = false; break; }
                    for (int i = 0; i < len[g]; ++i) try_ord[L[g] + i] = nord[i];
                }
                if (!ok || !active_ok(try_ord)) continue;
                State chk;
                chk.build(try_ord);
                double nv = value_of(chk.G, chk.E, chk.C);
                if (nv <= acc_val + 1e-13) continue;
                if (chk.C > B) {
                    ++rs.budget_blocked;
                    continue;
                }
                acc_ord = std::move(try_ord);
                acc_val = nv;
                used.merge(bm, nw);
                ++rs.cycles_applied;
                rs.max_k = max(rs.max_k, cc.len);
                rs.sum_k += cc.len;
                if (rs.cycles_applied == 1) {
                    rs.best_k = cc.len;
                    rs.best_gain = nv - cur_val;
                }
            }
        }

        if (!internal_wins.empty()) {
            sort(internal_wins.begin(), internal_wins.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
            for (const auto& [dg, pgo] : internal_wins) {
                int g = pgo.first;
                if (used.has(g)) continue;
                Order try_ord = acc_ord;
                for (int i = 0; i < len[g]; ++i) try_ord[L[g] + i] = pgo.second[i];
                if (!active_ok(try_ord)) continue;
                State chk;
                chk.build(try_ord);
                if (chk.C <= B) {
                    double nv = value_of(chk.G, chk.E, chk.C);
                    if (nv > acc_val + 1e-13) {
                        acc_ord = std::move(try_ord);
                        acc_val = nv;
                        used.set(g);
                        ++rs.cycles_applied;
                        if (rs.cycles_applied == 1) {
                            rs.best_k = 1;
                            rs.best_gain = nv - cur_val;
                        }
                    }
                }
                (void)dg;
            }
        }

        if (rs.cycles_applied) {
            rs.improved = true;
            rs.best_ord = std::move(acc_ord);
            rs.best_val = acc_val;
            rs.total_gain = acc_val - cur_val;
        }
        rs.round_ms = 1000.0 * (elapsed() - t0);
        return rs;
    }
};

Order anneal_core(const Order& start, double until, double hot, int swap_on, int list_mode, bool use_cost_first, bool use_slow) {
    State st;
    st.build(start);
    Order best = st.ord;
    if (n < 3) {
        if (n == 2 && swap_valid(st, 0, 1)) {
            const Delta d = swap_change(st, 0, 1);
            if (st.C + d.c <= B && value_of(st.G + d.g, st.E + d.e, st.C + d.c) > value_of(st.G, st.E, st.C))
                swap(best[0], best[1]);
        }
        return best;
    }
    Rng rng;
    vector<double> log_u(1 << 16);
    for (int k = 0; k < (1 << 16); ++k) log_u[k] = log((k + 0.5) / 65536.0);
    LIST_SIZE = min(LIST_SIZE, n - 1);
    if (penalty.size() != size_t(n) * n) build_penalty();
    weight = 1.0;
    build_lists_mode(st, list_mode, use_cost_first);

    const double begin = elapsed(), span = max(until - begin, 1e-3);
    const double list_step = span < 0.5 ? 0.15 : 0.02;
    double next_lists = list_step;

    double inv_b = 1.0 / double(B);
    double inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
    double scale = 0;
    int samples = 0;
    for (int k = 0; k < 20000 && samples < 2000; ++k) {
        const int from = rng.below(n);
        int first, last;
        run_range(st, from, 1, first, last);
        if (first == last) continue;
        int to = first + rng.below(last - first);
        if (to >= from) ++to;
        const Delta d = to > from ? block_change(st, from, from, to) : block_change(st, to, from - 1, from);
        scale += fabs(double(d.g) * inv_qg - 2e-6 * double(d.e) - double(d.c) * inv_b);
        ++samples;
    }
    scale = max(scale / max(samples, 1), 1e-12);
    const double t_hot = hot * scale, t_cold = COLD * scale;
    double temp = t_hot, cur = value_of(st.G, st.E, st.C), best_value = cur;
    double list_share = LIST_SHARE;
    ll tried[2] = {0, 0}, done[2] = {0, 0};
    double chain_share = 0.3, found[2] = {0, 0}, chain_seconds = 0, slice_start = begin;
    auto save = [&](int type) {
        const double real = cur + (weight - 1) * (double(st.C) / B);
        if (real > best_value) found[type] += real - best_value, best_value = real, best = st.ord;
    };
    int chain_every = CHAIN_EVERY;
    ll count[2] = {0, 0};
    bool late = false;

    for (ll& it = MOVES = 0;; ++it) {
        if (!(it & 1023)) {
            const double frac = (elapsed() - begin) / span;
            if (frac >= 1) break;
            late = frac >= 0.5;
            if (use_cost_first && (frac < 0.65 || weight != 1)) {
                weight = 1 + clamp((0.65 - frac) / 0.45, 0.0, 1.0);
                inv_b = weight / B;
                cur = value_of(st.G, st.E, st.C);
            }
            temp = t_hot * pow(t_cold / t_hot, use_slow ? 0.40 * frac + 0.60 * pow(frac, 12) : frac);
            if (frac >= next_lists) {
                build_lists_mode(st, list_mode, use_cost_first);
                next_lists += list_step;
                if (ADAPT) {
                    const double by_list = double(done[1]) / double(max<ll>(tried[1], 1));
                    const double by_plain = double(done[0]) / double(max<ll>(tried[0], 1));
                    if (by_list + by_plain > 0)
                        list_share = 0.5 * list_share + 0.5 * min(90.0, max(5.0, 100 * by_list / (by_list + by_plain)));
                    tried[0] = tried[1] = done[0] = done[1] = 0;
                }
                if (CHAIN_ADAPT && count[1]) {
                    const double now = elapsed(), other_seconds = max(now - slice_start - chain_seconds, 1e-9);
                    chain_seconds = max(chain_seconds, 1e-9);
                    if (found[0] + found[1] > 0) {
                        const double by_chain = found[1] / chain_seconds, by_other = found[0] / other_seconds;
                        chain_share = 0.5 * chain_share + 0.5 * min(0.8, max(0.05, by_chain / (by_chain + by_other)));
                    }
                    const double cost_ratio = chain_seconds / double(count[1]) * double(max<ll>(count[0], 1)) / other_seconds;
                    chain_every = int(min(60000.0, 1 + (1 - chain_share) / chain_share * cost_ratio));
                    found[0] = found[1] = chain_seconds = 0, count[0] = count[1] = 0, slice_start = now;
                }
            }
        }
        const uint64_t r = rng.next();
        const int kind = int((r >> 16) % 100);
        int i, j, k = -1;
        int la = -1, lb = -1, llen = 1;
        bool sure = false;
        if (PAIR_EVERY && int((r >> 30) % PAIR_EVERY) == 0) {
            bool moved = swap_on && !all_full
                ? pair_move_v2(st, rng.next(), inv_b, cur + temp * log_u[r & 65535])
                : pair_move(st, rng.next(), inv_b, cur + temp * log_u[r & 65535]);
            if (moved) {
                cur = value_of(st.G, st.E, st.C);
                inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
                save(0);
            }
            continue;
        }
        if (chain_every && int((r >> 48) % chain_every) == 0) {
            const double before = CHAIN_ADAPT ? elapsed() : 0;
            bool moved = swap_on
                ? chain_move_v2(st, rng.below(n - 1), cur + temp * log_u[r & 65535], inv_b)
                : chain_move(st, rng.below(n - 1), cur + temp * log_u[r & 65535], inv_b);
            if (moved) {
                cur = value_of(st.G, st.E, st.C);
                inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
                save(1);
            }
            if (CHAIN_ADAPT) chain_seconds += elapsed() - before;
            ++count[1];
            continue;
        }
        ++count[0];
        const bool from_list = kind < list_share;
        ++tried[from_list];
        if (from_list) {
            const int a = rng.below(n);
            if (!next_count[a]) continue;
            const int b = next_of[size_t(a) * LIST_SIZE + int(((r >> 24) & 255) * next_count[a] >> 8)];
            const int pa = st.pos[a], pb = st.pos[b];
            if (pb == pa + 1) continue;
            const int len = 1 + int((r >> 32) % 3);
            la = a, lb = b, llen = len;
            const bool second = (r >> 34) & 1, side = (r >> 35) & 1, which = (r >> 36) & 1;
            const int pick = int((r >> 40) & 255);
            auto leader = [&](int x) { return prev_count[x] ? st.pos[prev_of[size_t(x) * LIST_SIZE + (pick * prev_count[x] >> 8)]] : -9; };
            auto follower = [&](int x) { return next_count[x] ? st.pos[next_of[size_t(x) * LIST_SIZE + (pick * next_count[x] >> 8)]] : -9; };
            if (pb > pa) {
                if (side) {
                    i = pa + 1, j = pb - 1;
                    k = !second ? pb + len - 1 : which ? leader(st.ord[i]) : follower(st.ord[j]) - 1;
                    if (k < pb || k >= n) continue;
                } else {
                    j = pa, k = pb - 1;
                    i = !second ? pa - len + 1 : which ? leader(st.ord[j + 1]) + 1 : follower(st.ord[k]);
                    if (i < 0 || i > pa) continue;
                }
            } else {
                i = pb, k = pa;
                if (!second) j = side ? pb + len - 1 : pa - len;
                else if (which) j = i > 0 ? follower(st.ord[i - 1]) - 1 : -1;
                else j = k + 1 < n ? leader(st.ord[k + 1]) : -1;
                if (j < pb || j >= pa) continue;
            }
            if (swap_on && !all_full && !block_bits_ok(st, i, j, k)) {
                double nv = 0;
                if (try_cross_pin_swap(st, la, lb, llen, inv_b, temp * log_u[r & 65535], cur, nv)) {
                    ++done[1];
                    cur = nv;
                    inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
                    save(0);
                }
                continue;
            }
        } else if ((r >> 44) % 10 < 3) {
            i = rng.below(n);
            const int x = st.ord[i];
            int first = lo[x], last = hi[x];
            for (int p : pred[x]) first = max(first, st.pos[p] + 1);
            for (int s : succ[x]) last = min(last, st.pos[s] - 1);
            if ((r >> 32) & 1) first = max(first, i - 16), last = min(last, i + 16);
            if (first == last) continue;
            j = first + rng.below(last - first);
            if (j >= i) ++j;
            if (lo[st.ord[j]] > i || hi[st.ord[j]] < i) continue;
            if (i > j) swap(i, j);
        } else {
            const int len = (r >> 24) % 10 < 7 ? 1 : 2 + int((r >> 28) & 1);
            if (len >= n) continue;
            const int from = rng.below(n - len + 1);
            if (len == 1 && drag_on && rng.below(100) < DRAG_SHARE) {
                const uint64_t q = rng.next();
                Delta d;
                const int to = DRAG_BEST ? drag_best(st, from, q & 1, inv_qg, inv_b, d) : drag_target(st, from, q & 1, int(q >> 8 & 65535));
                if (to >= 0) {
                    ++drags[0];
                    bool ok = DRAG_BEST || drag_change(st, from, to, d);
                    if (st.C + d.c > B) continue;
                    const double threshold = temp * log_u[r & 65535];
                    if (double(d.g) * inv_qg - 2e-6 * double(d.e) - double(d.c) * inv_b < threshold) continue;
                    const double next = value_of(st.G + d.g, st.E + d.e, st.C + d.c);
                    if (next - cur < threshold) continue;
                    ++drags[1];
                    if (DRAG_BEST) ok = drag_change(st, from, to, d);
                    if (!ok) continue;
                    drag_apply(st, from, to, d);
                    ++drags[2], drags[3] += late, ++done[0];
                    cur = next;
                    inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
                    save(0);
                    continue;
                }
            }
            int first, last;
            run_range(st, from, len, first, last);
            if ((r >> 32) & 1) first = max(first, from - 16), last = min(last, from + 16);
            if (first == last) continue;
            int to = first + rng.below(last - first);
            if (to >= from) ++to;
            if (to > from) i = from, j = from + len - 1, k = to + len - 1;
            else i = to, j = from - 1, k = from + len - 1;
            sure = true;
        }
        const ll c = k < 0 ? swap_cost(st, i, j) : block_cost(st, i, j, k);
        if (st.C + c > B) continue;
        const Delta d = k < 0 ? swap_change(st, i, j, c) : block_change(st, i, j, k, c);
        const double threshold = temp * log_u[r & 65535];
        if (double(d.g) * inv_qg - 2e-6 * double(d.e) - double(d.c) * inv_b < threshold) continue;
        const double next = value_of(st.G + d.g, st.E + d.e, st.C + d.c);
        if (next - cur < threshold) continue;
        if (k < 0) {
            if (!swap_valid(st, i, j)) continue;
            swap(st.ord[i], st.ord[j]);
            st.refresh(i, j);
        } else {
            if (!sure && !block_valid(st, i, j, k)) {
                if (swap_on && !all_full && from_list) {
                    double nv = 0;
                    if (try_cross_pin_swap(st, la, lb, llen, inv_b, threshold, cur, nv)) {
                        ++done[1];
                        cur = nv;
                        inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
                        save(0);
                    }
                }
                continue;
            }
            rotate_blocks(st.ord, i, j, k);
            st.refresh(i, k);
        }
        st.G += d.g, st.E += d.e, st.C += d.c;
        ++done[from_list];
        cur = next;
        inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
        save(0);
    }
    weight = 1;
    return best;
}

Order adaptive_late_vlsn(const Order& start, BucketVlsn& bv, double until, double hot, int swap_on, int list_mode) {
    if (all_full || n < 20) return anneal_core(start, until, hot, swap_on, list_mode, cost_first, slow);
    const double begin = elapsed();
    const double span = max(until - begin, 1e-3);
    const double p1_frac = cost_first ? 0.85 : 0.70;
    const double phase1_end = begin + p1_frac * span;
    Order best = anneal_core(start, phase1_end, hot, swap_on, list_mode, cost_first, slow);
    if (elapsed() >= until) return best;

    weight = 1.0;
    State st;
    st.build(best);
    double best_value = value_of(st.G, st.E, st.C);
    Rng rng;
    int dry = 0;

    while (elapsed() < until) {
        const double v_cap = cost_first ? 0.20 : 0.35;
        const double v_dl = min(until, elapsed() + v_cap);
        const int smax = (!cost_first && dry >= 6) ? 8 : 7;
        const int max_r = (!cost_first && dry >= 6) ? 4 : 20;
        bool v_got = false;
        int burst_dry = 0;
        for (int r = 0; r < max_r && elapsed() < v_dl; ++r) {
            RoundStats rs = bv.run_round(st, smax, 1.0, 1.0, rng, v_dl, true, true);
            if (!rs.improved && rs.budget_blocked && elapsed() < v_dl)
                rs = bv.run_round(st, smax, 1.0, 1.6, rng, v_dl, true, true);
            if (rs.improved && rs.best_val > best_value + 1e-13) {
                best_value = rs.best_val;
                best = rs.best_ord;
                st.build(best);
                v_got = true;
                dry = 0;
                burst_dry = 0;
            } else {
                ++dry;
                ++burst_dry;
                if (burst_dry >= 4) break;
                if (!cost_first && dry >= 6 && smax == 7) break;
            }
        }
        if (elapsed() >= until) break;
        const double sa_cap = cost_first ? 0.15 : 0.18;
        const double sa_dl = min(until, elapsed() + sa_cap);
        Order cand = anneal_core(best, sa_dl, HOT_POLISH, swap_on, list_mode, false, false);
        State chk;
        chk.build(cand);
        double cv = value_of(chk.G, chk.E, chk.C);
        bool s_got = false;
        if (chk.C <= B && cv > best_value + 1e-13) {
            best_value = cv;
            best = std::move(cand);
            st.build(best);
            s_got = true;
            dry = 0;
        }
        if (!v_got && !s_got) {
            double rem = until - elapsed();
            if (rem > 0.01) {
                Order imp = improve(best, elapsed() + 0.5 * rem);
                State ichk;
                ichk.build(imp);
                double iv = value_of(ichk.G, ichk.E, ichk.C);
                if (ichk.C <= B && iv > best_value + 1e-13) {
                    best_value = iv;
                    best = std::move(imp);
                    st.build(best);
                }
                while (elapsed() < until) {
                    RoundStats rs = bv.run_round(st, 8, 1.0, 1.0, rng, until, true, true);
                    if (rs.improved && rs.best_val > best_value + 1e-13) {
                        best_value = rs.best_val;
                        best = rs.best_ord;
                        st.build(best);
                    } else {
                        break;
                    }
                }
                if (elapsed() < until) {
                    Order imp2 = improve(best, until);
                    State i2;
                    i2.build(imp2);
                    if (i2.C <= B && value_of(i2.G, i2.E, i2.C) > best_value + 1e-13) {
                        best_value = value_of(i2.G, i2.E, i2.C);
                        best = std::move(imp2);
                    }
                }
            }
            break;
        }
    }
    return best;
}

Order run_stage_body(const Order& start, BucketVlsn& bv, double until, double hot, int swap_on, int list_mode, int vlsn_on) {
    if (vlsn_on) return adaptive_late_vlsn(start, bv, until, hot, swap_on, list_mode);
    return anneal_core(start, until, hot, swap_on, list_mode, cost_first, slow);
}

Order solve_two_stages(const Order& start, BucketVlsn& bv, int swap_on, int list_mode, int vlsn_on) {
    if (!only_pins()) return run_stage_body(start, bv, TIME_LIMIT, HOT, swap_on, list_mode, vlsn_on);
    const vector<int> true_lo = lo, true_hi = hi;
    lo.assign(n, 0), hi.assign(n, n - 1);
    build_arc_ok();
    const bool prev_full = all_full;
    all_full = true;
    const Order first = anneal_core(start, elapsed() + STAGE_SHARE / 100.0 * (TIME_LIMIT - elapsed()), HOT, swap_on, list_mode, false, slow);
    all_full = prev_full;
    lo = true_lo, hi = true_hi;
    build_arc_ok();
    vector<int> rank(n);
    for (int k = 0; k < n; ++k) rank[first[k]] = k;
    Order back = build_order(rank);
    if (placed_ok(back) && cost_of(back) > B) back = cheapen(back, elapsed() + CHEAPEN_FIRST * TIME_LIMIT, 1);
    return placed_ok(back) && cost_of(back) <= B
        ? run_stage_body(back, bv, TIME_LIMIT, HOT2, swap_on, list_mode, vlsn_on)
        : run_stage_body(start, bv, TIME_LIMIT, HOT, swap_on, list_mode, vlsn_on);
}

void run_solve(double seconds, int swap_on, int list_mode, int vlsn_on) {
    TIME_LIMIT = seconds;
    given_lo = lo, given_hi = hi;
    all_full = true;
    for (int a = 0; a < n; ++a) drag_on |= !succ[a].empty(), all_full &= full(a);
    drag_on &= DRAG_SHARE > 0;
    drag_seg.resize(n), drag_in.resize(n);
    tighten();
    Order order = build_order();
    reduce_edges();
    if (cost_of(order) > B) order = cheapen(order, CHEAPEN_FIRST * TIME_LIMIT, 1);
    if (cost_of(order) > B) order = repair(order, REPAIR_END * TIME_LIMIT);
    if (cost_of(order) > B) order = cheapen(order, TIME_LIMIT, CHEAPEN_HEAT);
    Q_SUM = 0;
    for (ll q : Q) Q_SUM += q;
    if (cost_of(order) <= B) {
        if (GREEDY) {
            State st;
            st.build(order);
            const Order greedy = greedy_order(1.0 / max(double(Q_SUM + st.G), 1.0));
            if (!greedy.empty() && points_of(greedy) > points_of(order)) order = greedy;
        }
        reach_lists = REACH && only_precedence();
        slow = drag_on || !all_full;
        cost_first = slow && pinned_chains();
        BucketVlsn bv;
        const double end = TIME_LIMIT;
        if (slow) TIME_LIMIT -= 0.07 * max(0.0, end - elapsed());
        order = STAGE_SHARE
            ? solve_two_stages(order, bv, swap_on, list_mode, vlsn_on)
            : run_stage_body(order, bv, TIME_LIMIT, HOT, swap_on, list_mode, vlsn_on);
        if (slow) order = improve(std::move(order), end);
    }
    string out;
    for (int k = 0; k < n; ++k) out += to_string(order[k] + 1) + (k + 1 < n ? ' ' : '\n');
    fwrite(out.data(), 1, out.size(), stdout);
}

void run_test(const Order& start) {
    all_full = true;
    for (int a = 0; a < n; ++a) drag_on |= !succ[a].empty(), all_full &= full(a);
    drag_on &= DRAG_SHARE > 0;
    drag_seg.resize(n), drag_in.resize(n);
    State st;
    st.build(start);
    Rng rng;
    build_penalty();
    LIST_SIZE = min(LIST_SIZE, n - 1);

    if (n <= 8) {
        for (int i = 0; i < n; ++i)
            for (int j = i; j < n; ++j)
                for (int k = j + 1; k < n; ++k)
                    if (block_valid(st, i, j, k))
                        assert(block_bits_ok(st, i, j, k));

        for (int len = 1; len <= 3; ++len) {
            for (int i = 0; i + 2 * len <= n; ++i) {
                for (int j = i + len; j + len <= n; ++j) {
                    Order q = st.ord;
                    for (int t = 0; t < len; ++t) swap(q[i + t], q[j + t]);
                    bool ok_exp = active_ok(q);
                    bool ok_got = swap_blocks_valid(st, i, j, len);
                    assert(ok_exp == ok_got);
                    if (!ok_got) continue;
                    State chk;
                    chk.build(q);
                    ll c = swap_blocks_cost(st, i, j, len);
                    assert(c == chk.C - st.C);
                    Delta d = swap_blocks_change(st, i, j, len, c);
                    assert(d.g == chk.G - st.G && d.e == chk.E - st.E && d.c == chk.C - st.C);
                    State st2 = st;
                    swap_blocks_apply(st2, i, j, len, d);
                    assert(st2.ord == q && st2.G == chk.G && st2.E == chk.E && st2.C == chk.C);
                }
            }
        }

        const int* pos = st.pos.data();
        const ll* pre_o = st.pre_o.data();
        const ll* pre_p = st.pre_p.data();
        for (int a = 0; a < n; ++a) {
            const int pa = pos[a];
            const ll oa = O[a], pya = pin[a];
            const ll o_pa = pre_o[pa], o_pa1 = pre_o[pa + 1];
            const ll p_pa = pre_p[pa], p_pa1 = pre_p[pa + 1];
            for (int b = 0; b < n; ++b) {
                if (a == b) continue;
                const int pb = pos[b];
                if (pb > pa + 1) {
                    const ll yo = pre_o[pb] - o_pa1;
                    const ll yp = pre_p[pb] - p_pa1;
                    assert(yp * O[b] - yo * pin[b] == block_cost(st, pa + 1, pb - 1, pb));
                    assert(pya * yo - oa * yp == block_cost(st, pa, pa, pb - 1));
                } else if (pb < pa) {
                    assert(pin[b] * (o_pa1 - pre_o[pb + 1]) - O[b] * (p_pa1 - pre_p[pb + 1]) == block_cost(st, pb, pb, pa));
                    assert((p_pa - pre_p[pb]) * oa - (o_pa - pre_o[pb]) * pya == block_cost(st, pb, pa - 1, pa));
                }
            }
        }

        for (int mode : {1, 2}) {
            weight = 1.0;
            build_lists_pos(st, mode == 1);
            for (double v : arc_value) assert(isfinite(v));
            for (int a = 0; a < n; ++a) {
                for (int h = 0; h < next_count[a]; ++h)
                    assert(arc_ok[a * n + next_of[size_t(a) * LIST_SIZE + h]]);
                for (int h = 0; h < prev_count[a]; ++h)
                    assert(arc_ok_back[a * n + prev_of[size_t(a) * LIST_SIZE + h]]);
            }
        }

        double inv_b = 1.0 / double(B);
        double base_v = value_of(st.G, st.E, st.C);
        for (int t = 0; t < 20; ++t) {
            State st2 = st;
            if (pair_move_v2(st2, rng.next(), inv_b, base_v - 1.0)) {
                assert(active_ok(st2.ord) && st2.C <= B);
                State chk;
                chk.build(st2.ord);
                assert(st2.G == chk.G && st2.E == chk.E && st2.C == chk.C);
                for (int p = 0; p < n; ++p)
                    if (lo[st.ord[p]] == hi[st.ord[p]]) assert(st2.ord[p] == st.ord[p]);
            }
        }

        BucketVlsn bv0, bv1;
        bv0.prefilter_on = false;
        bv1.prefilter_on = true;
        for (int smax : {2, 3, 7}) {
            bv0.lambda = bv1.lambda = 1.0 / max(1LL, Q_SUM + st.G);
            bv0.inv_b = bv1.inv_b = 1.0 / double(B);
            Rng r0, r1;
            bv0.build_partition(st, smax, r0, false);
            bv1.build_partition(st, smax, r1, false);
            vector<pair<double, pair<int, Order>>> iw0, iw1;
            assert(bv0.build_graph(iw0, 1e18, false) >= 0);
            assert(bv1.build_graph(iw1, 1e18, false) >= 0);
            for (size_t idx = 0; idx < bv0.edge_gain.size(); ++idx) {
                if (bv0.edge_gain[idx] > -0.01) {
                    assert(fabs(bv0.edge_gain[idx] - bv1.edge_gain[idx]) < 1e-12);
                }
            }
        }
    } else {
        for (int mode : {1, 2}) {
            weight = 1.0;
            build_lists_pos(st, mode == 1);
            for (int a = 0; a < n; ++a) {
                assert(isfinite(out_best[a]) && isfinite(in_best[a]));
                for (int h = 0; h < next_count[a]; ++h)
                    assert(arc_ok[a * n + next_of[size_t(a) * LIST_SIZE + h]]);
            }
        }
        BucketVlsn bv0, bv1;
        bv0.prefilter_on = false;
        bv1.prefilter_on = true;
        bv0.lambda = bv1.lambda = 1.0 / max(1LL, Q_SUM + st.G);
        bv0.inv_b = bv1.inv_b = 1.0 / double(B);
        Rng r0, r1;
        bv0.build_partition(st, 7, r0, true);
        bv1.build_partition(st, 7, r1, true);
        vector<pair<double, pair<int, Order>>> iw0, iw1;
        assert(bv0.build_graph(iw0, 1e18, false) >= 0);
        assert(bv1.build_graph(iw1, 1e18, false) >= 0);
        for (size_t idx = 0; idx < bv0.edge_gain.size(); ++idx) {
            if (bv0.edge_gain[idx] > -0.01) {
                assert(fabs(bv0.edge_gain[idx] - bv1.edge_gain[idx]) < 1e-12);
            }
        }
    }
}

int main(int argc, char** argv) {
    if (argc < 3) return 0;
    read_input();
    string mode = argv[2];
    if (mode == "solve") {
        assert(argc == 7);
        run_solve(atof(argv[3]), atoi(argv[4]), atoi(argv[5]), atoi(argv[6]));
        return 0;
    }
    given_lo = lo, given_hi = hi;
    tighten();
    reduce_edges();
    Q_SUM = accumulate(Q.begin(), Q.end(), 0LL);
    ifstream in(argv[1]);
    Order p(n);
    for (int& x : p) in >> x, --x;
    assert(in && placed_ok(p) && cost_of(p) <= B);
    if (mode == "test") {
        run_test(p);
    }
}
