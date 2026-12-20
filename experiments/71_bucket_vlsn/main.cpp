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
            double L_val[1 << MAX_S], U_val[1 << MAX_S];
            for (int ain : in_cands[g]) {
                int ain_anc = 0, ain_desc = 0;
                for (int j = 0; j < s; ++j) {
                    if (has(reach_set, b[j], ain)) ain_anc |= 1 << j;
                    if (has(reach_set, ain, b[j])) ain_desc |= 1 << j;
                }
                double ain_o = double(O[ain]), ain_p = double(pin[ain]);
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

void run_test(const Order& start) {
    State st;
    st.build(start);
    BucketVlsn bv;
    Rng rng;
    if (n <= 8) {
        for (int smax : {2, 3, 7}) {
            bv.lambda = 1.0 / max(1LL, Q_SUM + st.G);
            bv.inv_b = 1.0 / double(B);
            bv.build_partition(st, smax, rng, false);
            vector<pair<double, pair<int, Order>>> iw;
            int pos = bv.build_graph(iw, 1e18, false);
            assert(pos >= 0);

            for (int g = 0; g < bv.G; ++g) {
                const int s = bv.len[g];
                for (int ain : bv.in_cands[g]) {
                    for (int ix = 0; ix < s; ++ix) {
                        int aout = bv.mem[g][ix];
                        double g_tilde = bv.edge_gain[size_t(ain) * n + aout];
                        Order buf = bv.mem[g];
                        buf[ix] = ain;
                        sort(buf.begin(), buf.end());
                        double opt_int = NEG_INF;
                        do {
                            bool ok = true;
                            for (int i = 0; i < s && ok; ++i) {
                                int a = buf[i], p = bv.L[g] + i;
                                if (p < lo[a] || p > hi[a]) { ok = false; break; }
                                for (int j = i + 1; j < s; ++j)
                                    if (has(reach_set, buf[j], a)) { ok = false; break; }
                            }
                            if (!ok) continue;
                            double tv = 0;
                            ll os = 0;
                            int prev_a = bv.left_wall[g];
                            for (int a : buf) {
                                tv += bv.arc_w(prev_a, a) - bv.inv_b * double(pin[a]) * double(os);
                                os += O[a];
                                prev_a = a;
                            }
                            tv += bv.arc_w(prev_a, bv.right_wall[g]);
                            opt_int = max(opt_int, tv);
                        } while (next_permutation(buf.begin(), buf.end()));
                        if (opt_int <= -1e200) {
                            assert(g_tilde <= -1e200);
                            continue;
                        }
                        assert(g_tilde > -1e200);
                        double dO = double(O[ain] - O[aout]);
                        double dP = double(pin[ain] - pin[aout]);
                        double g_arc_exp = (opt_int - bv.base_tang[g])
                                         - bv.inv_b * (dO * double(bv.P_after[g]) + dP * double(bv.O_before[g]) - 0.5 * dO * dP);
                        double g_tilde_exp = g_arc_exp + bv.psi(ain) - bv.psi(aout);
                        assert(fabs(g_tilde - g_tilde_exp) < 1e-9);
                    }
                }
            }

            for (int u = 0; u < n; ++u) {
                if (bv.bucket_of[u] < 0) continue;
                for (int v = 0; v < n; ++v) {
                    if (bv.bucket_of[v] < 0 || bv.bucket_of[v] == bv.bucket_of[u]) continue;
                    double e0 = bv.edge_gain[size_t(u) * n + v];
                    double e1 = bv.edge_gain[size_t(v) * n + u];
                    if (e0 <= -1e200 || e1 <= -1e200) continue;
                    int nodes[2] = {u, v};
                    if (!bv.verify_cycle_prec(nodes, 2)) continue;
                    Order q = st.ord;
                    double sum_opt = 0;
                    for (int r = 0; r < 2; ++r) {
                        int ain = nodes[r], aout = nodes[1 - r], g = bv.bucket_of[aout];
                        Order buf = bv.mem[g];
                        for (int& a : buf) if (a == aout) a = ain;
                        Order nord; double dt;
                        assert(bv.solve_bucket_dp(g, buf, &nord, dt));
                        sum_opt += dt - bv.base_tang[g];
                        for (int i = 0; i < bv.len[g]; ++i) q[bv.L[g] + i] = nord[i];
                    }
                    assert(placed_ok(q));
                    State chk; chk.build(q);
                    double actual = bv.lambda * double(chk.G - st.G) - 2e-6 * double(chk.E - st.E) - bv.inv_b * double(chk.C - st.C);
                    double dsk = bv.cycle_dskew(nodes, 2);
                    assert(fabs(dsk) < 1e-9);
                    assert(fabs((e0 + e1) - actual) < 1e-9);
                }
            }

            for (int u = 0; u < n; ++u) {
                if (bv.bucket_of[u] < 0) continue;
                for (int v = 0; v < n; ++v) {
                    if (bv.bucket_of[v] < 0 || bv.bucket_of[v] == bv.bucket_of[u]) continue;
                    double e0 = bv.edge_gain[size_t(u) * n + v];
                    if (e0 <= -1e200) continue;
                    for (int w = 0; w < n; ++w) {
                        if (bv.bucket_of[w] < 0 || bv.bucket_of[w] == bv.bucket_of[u] || bv.bucket_of[w] == bv.bucket_of[v]) continue;
                        double e1 = bv.edge_gain[size_t(v) * n + w];
                        double e2 = bv.edge_gain[size_t(w) * n + u];
                        if (e1 <= -1e200 || e2 <= -1e200) continue;
                        int nodes[3] = {u, v, w};
                        if (!bv.verify_cycle_prec(nodes, 3)) continue;
                        Order q = st.ord;
                        for (int r = 0; r < 3; ++r) {
                            int ain = nodes[r], aout = nodes[(r + 1) % 3], g = bv.bucket_of[aout];
                            Order buf = bv.mem[g];
                            for (int& a : buf) if (a == aout) a = ain;
                            Order nord; double dt;
                            assert(bv.solve_bucket_dp(g, buf, &nord, dt));
                            for (int i = 0; i < bv.len[g]; ++i) q[bv.L[g] + i] = nord[i];
                        }
                        assert(placed_ok(q));
                        State chk; chk.build(q);
                        double actual = bv.lambda * double(chk.G - st.G) - 2e-6 * double(chk.E - st.E) - bv.inv_b * double(chk.C - st.C);
                        double pred = (e0 + e1 + e2) - bv.inv_b * bv.cycle_dskew(nodes, 3);
                        assert(fabs(pred - actual) < 1e-8);
                    }
                }
            }

            RoundStats rs = bv.run_round(st, smax, 1.0, 1.0, rng, 1e18, false, true);
            assert(placed_ok(rs.best_ord) && cost_of(rs.best_ord) <= B);
        }
    } else {
        for (int t = 0; t < 5; ++t) {
            RoundStats rs = bv.run_round(st, 7, 1.0, 1.0, rng, 1e18, false, true);
            assert(placed_ok(rs.best_ord) && cost_of(rs.best_ord) <= B);
            if (rs.improved) st.build(rs.best_ord);
        }
    }
}

void run_diag(const Order& start) {
    State st;
    st.build(start);
    BucketVlsn bv;
    Rng rng;
    RoundStats rs = bv.run_round(st, 7, 1.0, 1.0, rng, 1e18, false, true);
    cout << n << ' ' << rs.G << ' ' << rs.pos_arcs << ' ' << setprecision(6) << rs.round_ms << ' '
         << rs.best_k << ' ' << setprecision(10) << rs.best_gain << ' '
         << rs.cycles_applied << ' ' << rs.total_gain << ' ' << rs.budget_blocked << '\n';
}

void run_post(const Order& start, double seconds, ostream& stats) {
    double begin = elapsed();
    double deadline = begin + seconds;
    State st;
    st.build(start);
    const Order original_pos = st.pos;
    const double base_val = value_of(st.G, st.E, st.C);
    double best_val = base_val;
    BucketVlsn bv;
    Rng rng;
    int rounds = 0, win_rounds = 0, cycles_applied = 0, max_k = 0, sum_k = 0, retries = 0, dry = 0, cyc_k2 = 0;
    while (elapsed() < deadline && dry < 60) {
        int smax = dry >= 25 ? 8 : 7;
        RoundStats rs = bv.run_round(st, smax, 1.0, 1.0, rng, deadline, true, true);
        ++rounds;
        if (!rs.improved && rs.budget_blocked && elapsed() < deadline) {
            ++retries;
            rs = bv.run_round(st, smax, 1.0, 1.6, rng, deadline, true, true);
        }
        if (rs.improved && rs.best_val > best_val + 1e-13) {
            best_val = rs.best_val;
            st.build(rs.best_ord);
            assert(placed_ok(st.ord) && st.C <= B);
            ++win_rounds;
            cycles_applied += rs.cycles_applied;
            max_k = max(max_k, rs.max_k);
            sum_k += rs.sum_k;
            if (rs.sum_k > 0) cyc_k2 += rs.cycles_applied;
            dry = 0;
        } else {
            ++dry;
        }
    }
    int changed = 0, distant = 0, far = 0, displaced = 0;
    for (int i = 0; i < n; ++i) {
        displaced += abs(original_pos[st.ord[i]] - i) > 7;
        if (!i) continue;
        int d = original_pos[st.ord[i]] - original_pos[st.ord[i - 1]];
        changed += d != 1;
        distant += abs(d) > 7;
        far += abs(d) > 15;
    }
    double mean_k = cyc_k2 ? double(sum_k) / cyc_k2 : 0.0;
    stats << setprecision(16) << best_val - base_val << ' ' << elapsed() - begin << ' '
          << rounds << ' ' << win_rounds << ' ' << cycles_applied << ' '
          << mean_k << ' ' << max_k << ' ' << retries << ' '
          << changed << ' ' << distant << ' ' << far << ' ' << displaced << ' ' << st.C << '\n';
    for (int i = 0; i < n; ++i) cout << st.ord[i] + 1 << (i + 1 < n ? ' ' : '\n');
}

vector<int> hybrid_anneal(const vector<int>& start, BucketVlsn& bv, double until, double hot) {
    State st;
    st.build(start);
    vector<int> best = st.ord;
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
    build_penalty();
    build_lists(st);
    double next_lists = 0.02;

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
    const double t_hot = hot * scale, t_cold = COLD * scale, begin = elapsed(), span = max(until - begin, 1e-3);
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

    const double cp_constr[8] = {0.25, 0.35, 0.45, 0.55, 0.65, 0.75, 0.85, 0.92};
    const double cp_full[2] = {0.60, 0.90};
    const double* checkpoints = all_full ? cp_full : cp_constr;
    const int n_cp = all_full ? 2 : 8;
    const int burst_rounds = all_full ? 1 : 3;
    int next_cp = 0;
    double vlsn_used = 0.0, vlsn_budget = (all_full ? 0.04 : 0.25) * span;
    auto vlsn_burst = [&](int max_rounds, double cap_s) {
        if (n < 20 || vlsn_used >= vlsn_budget) return;
        double b0 = elapsed();
        double dl = min(until, b0 + min(cap_s, vlsn_budget - vlsn_used));
        for (int r = 0; r < max_rounds && elapsed() < dl; ++r) {
            RoundStats rs = bv.run_round(st, 7, weight, 1.0, rng, dl, true, true);
            if (!rs.improved && rs.budget_blocked && elapsed() < dl)
                rs = bv.run_round(st, 7, weight, 1.6, rng, dl, true, true);
            if (rs.improved && rs.best_val > cur + 1e-13) {
                st.build(rs.best_ord);
                cur = value_of(st.G, st.E, st.C);
                inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
                save(0);
            } else break;
        }
        vlsn_used += elapsed() - b0;
    };

    for (ll& it = MOVES = 0;; ++it) {
        if (!(it & 1023)) {
            const double frac = (elapsed() - begin) / span;
            if (frac >= 1) break;
            late = frac >= 0.5;
            if (cost_first && (frac < 0.65 || weight != 1)) {
                weight = 1 + clamp((0.65 - frac) / 0.45, 0.0, 1.0);
                inv_b = weight / B;
                cur = value_of(st.G, st.E, st.C);
            }
            temp = t_hot * pow(t_cold / t_hot, slow ? 0.40 * frac + 0.60 * pow(frac, 12) : frac);
            if (n >= 20 && next_cp < n_cp && frac >= checkpoints[next_cp]) {
                ++next_cp;
                vlsn_burst(burst_rounds, 0.05 * span);
            }
            if (frac >= next_lists) {
                build_lists(st), next_lists += 0.02;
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
        bool sure = false;
        if (PAIR_EVERY && int((r >> 30) % PAIR_EVERY) == 0) {
            if (pair_move(st, rng.next(), inv_b, cur + temp * log_u[r & 65535])) {
                cur = value_of(st.G, st.E, st.C);
                inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
                save(0);
            }
            continue;
        }
        if (chain_every && int((r >> 48) % chain_every) == 0) {
            const double before = CHAIN_ADAPT ? elapsed() : 0;
            if (chain_move(st, rng.below(n - 1), cur + temp * log_u[r & 65535], inv_b)) {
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
            if (!sure && !block_valid(st, i, j, k)) continue;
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
    st.build(best);
    cur = value_of(st.G, st.E, st.C);
    if (n >= 20 && elapsed() < until) {
        double dl = min(until, elapsed() + max(0.0, vlsn_budget - vlsn_used));
        int max_fin = all_full ? 2 : 15;
        for (int r = 0; r < max_fin && elapsed() < dl; ++r) {
            RoundStats rs = bv.run_round(st, 7, 1.0, 1.0, rng, dl, true, true);
            if (rs.improved && rs.best_val > best_value + 1e-13) {
                best_value = rs.best_val;
                best = rs.best_ord;
                st.build(best);
                cur = best_value;
            }
        }
    }
    return best;
}

vector<int> hybrid_two_stages(const vector<int>& start, BucketVlsn& bv) {
    if (!only_pins()) return hybrid_anneal(start, bv, TIME_LIMIT, HOT);
    const vector<int> true_lo = lo, true_hi = hi;
    lo.assign(n, 0), hi.assign(n, n - 1);
    build_arc_ok();
    const vector<int> first = hybrid_anneal(start, bv, elapsed() + STAGE_SHARE / 100.0 * (TIME_LIMIT - elapsed()), HOT);
    lo = true_lo, hi = true_hi;
    build_arc_ok();
    vector<int> rank(n);
    for (int k = 0; k < n; ++k) rank[first[k]] = k;
    vector<int> back = build_order(rank);
    if (placed_ok(back) && cost_of(back) > B) back = cheapen(back, elapsed() + CHEAPEN_FIRST * TIME_LIMIT, 1);
    return placed_ok(back) && cost_of(back) <= B ? hybrid_anneal(back, bv, TIME_LIMIT, HOT2) : hybrid_anneal(start, bv, TIME_LIMIT, HOT);
}

void run_hybrid(double seconds) {
    TIME_LIMIT = seconds;
    given_lo = lo, given_hi = hi;
    all_full = true;
    for (int a = 0; a < n; ++a) drag_on |= !succ[a].empty(), all_full &= full(a);
    drag_on &= DRAG_SHARE > 0;
    drag_seg.resize(n), drag_in.resize(n);
    tighten();
    vector<int> order = build_order();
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
            const vector<int> greedy = greedy_order(1.0 / max(double(Q_SUM + st.G), 1.0));
            if (!greedy.empty() && points_of(greedy) > points_of(order)) order = greedy;
        }
        reach_lists = REACH && only_precedence();
        slow = drag_on || !all_full;
        cost_first = slow && pinned_chains();
        BucketVlsn bv;
        const double end = TIME_LIMIT;
        if (slow) TIME_LIMIT -= 0.07 * max(0.0, end - elapsed());
        order = STAGE_SHARE ? hybrid_two_stages(order, bv) : hybrid_anneal(order, bv, TIME_LIMIT, HOT);
        if (slow) order = improve(std::move(order), end);
    }
    string out;
    for (int k = 0; k < n; ++k) out += to_string(order[k] + 1) + (k + 1 < n ? ' ' : '\n');
    fwrite(out.data(), 1, out.size(), stdout);
}

int main(int argc, char** argv) {
    if (argc < 3) return 0;
    read_input();
    string mode = argv[2];
    if (mode == "hybrid") {
        run_hybrid(atof(argv[3]));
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
    } else if (mode == "diag") {
        run_diag(p);
    } else if (mode == "post") {
        assert(argc == 5);
        ofstream stats(argv[4]);
        run_post(p, atof(argv[3]), stats);
        assert(stats);
    }
}
