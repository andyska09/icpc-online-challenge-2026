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

struct GapEntry {
    ll dG, dE, dC;
    int dO, dP, pos;
};

struct EdgeRef {
    int ix, x, iy;
};

struct BestMove {
    int kind = 0;
    int gs[3] = {-1, -1, -1};
    int ix[3] = {-1, -1, -1};
    int in_id[3] = {-1, -1, -1};
    int pos[3] = {-1, -1, -1};
    ll dG = 0, dE = 0, dC = 0;
    double gain = 0;
};

struct GapSolver {
    State st;
    double lambda = 0, cur = 0;
    int cap = 8, dp_cap = 8;
    int G = 0, E = 0;
    vector<int> L, R_end, len, left_pin, right_pin, gap_of, min_g, max_g;
    vector<ll> O_before, P_after, base_G, base_E, base_Din;
    vector<Order> mem;
    vector<int> elig, elig_of;
    vector<int> in_count;
    vector<Order> in_list;
    vector<vector<GapEntry>> table;
    vector<vector<vector<EdgeRef>>> edges;

    vector<double> dp_val;
    vector<ll> dp_o;
    vector<int> dp_seen;
    vector<uint8_t> dp_prev;

    double arc_w(int a, int b) const {
        return a < 0 || b < 0 ? 0.0 : lambda * double(S[a * n + b]) - 2e-6 * double(R[a * n + b]);
    }

    bool only_pins_and_full() const {
        for (int a = 0; a < n; ++a)
            if (given_lo[a] != given_hi[a] && (given_lo[a] != 0 || given_hi[a] != n - 1)) return false;
        return true;
    }

    void init(const Order& ord, int cap_, int dp_cap_) {
        cap = cap_;
        dp_cap = dp_cap_;
        st.build(ord);
        lambda = 1.0 / max(1LL, Q_SUM + st.G);
        cur = value_of(st.G, st.E, st.C);

        vector<int> pins;
        for (int a = 0; a < n; ++a)
            if (given_lo[a] == given_hi[a]) pins.push_back(given_lo[a]);
        sort(pins.begin(), pins.end());
        pins.erase(unique(pins.begin(), pins.end()), pins.end());

        L.clear(), R_end.clear(), len.clear(), left_pin.clear(), right_pin.clear();
        O_before.clear(), P_after.clear(), base_G.clear(), base_E.clear(), base_Din.clear();
        mem.clear();

        int prev = -1;
        for (int t = 0; t <= int(pins.size()); ++t) {
            int nxt = t < int(pins.size()) ? pins[t] : n;
            if (nxt - prev - 1 > 0) {
                int l = prev + 1, r = nxt - 1;
                L.push_back(l);
                R_end.push_back(r);
                len.push_back(r - l + 1);
                left_pin.push_back(l > 0 ? st.ord[l - 1] : -1);
                right_pin.push_back(r + 1 < n ? st.ord[r + 1] : -1);
                O_before.push_back(st.pre_o[l]);
                P_after.push_back(st.pre_p[n] - st.pre_p[r + 1]);
                Order m;
                m.reserve(r - l + 1);
                for (int p = l; p <= r; ++p) m.push_back(st.ord[p]);
                mem.push_back(m);
            }
            prev = nxt;
        }
        G = int(L.size());
        gap_of.assign(n, -1);
        for (int g = 0; g < G; ++g) {
            for (int a : mem[g]) gap_of[a] = g;
            ll bg = 0, be = 0, bd = 0, os = 0;
            int prev_a = left_pin[g];
            for (int a : mem[g]) {
                if (prev_a >= 0) bg += S[prev_a * n + a], be += R[prev_a * n + a];
                bd += os * pin[a];
                os += O[a];
                prev_a = a;
            }
            if (right_pin[g] >= 0 && prev_a >= 0) bg += S[prev_a * n + right_pin[g]], be += R[prev_a * n + right_pin[g]];
            base_G.push_back(bg);
            base_E.push_back(be);
            base_Din.push_back(bd);
        }

        vector<int> first_after(n, G), last_before(n, -1);
        for (int pos = 0; pos < n; ++pos) {
            for (int g = 0; g < G; ++g) {
                if (L[g] > pos) { first_after[pos] = g; break; }
            }
            for (int g = G - 1; g >= 0; --g) {
                if (R_end[g] < pos) { last_before[pos] = g; break; }
            }
        }
        min_g.assign(n, 0);
        max_g.assign(n, G - 1);
        for (int g = 0; g < G; ++g) {
            for (int x : mem[g]) {
                int lo_g = 0, hi_g = G - 1;
                for (int u : pred[x]) {
                    if (gap_of[u] < 0) lo_g = max(lo_g, first_after[st.pos[u]]);
                    else lo_g = max(lo_g, gap_of[u]);
                }
                for (int v : succ[x]) {
                    if (gap_of[v] < 0) hi_g = min(hi_g, last_before[st.pos[v]]);
                    else hi_g = min(hi_g, gap_of[v]);
                }
                assert(lo_g <= g && g <= hi_g);
                min_g[x] = lo_g;
                max_g[x] = hi_g;
            }
        }

        elig.clear();
        elig_of.assign(G, -1);
        for (int g = 0; g < G; ++g) {
            if (len[g] <= cap) {
                elig_of[g] = int(elig.size());
                elig.push_back(g);
            }
        }
        E = int(elig.size());
    }

    bool solve_gap_dp(int g, const Order& agents, Order* out_order, ll& out_G, ll& out_E, ll& out_Din) {
        const int k = int(agents.size());
        assert(k >= 1 && k <= 12);
        const int full = (1 << k) - 1;
        const int lp = left_pin[g], rp = right_pin[g];
        if (k == 1) {
            int a = agents[0];
            out_G = (lp >= 0 ? S[lp * n + a] : 0) + (rp >= 0 ? S[a * n + rp] : 0);
            out_E = (lp >= 0 ? R[lp * n + a] : 0) + (rp >= 0 ? R[a * n + rp] : 0);
            out_Din = 0;
            if (out_order) *out_order = agents;
            return true;
        }
        int need[12] = {};
        double aw[12][12], lw[12], rw[12], pay[12];
        for (int i = 0; i < k; ++i) {
            int ai = agents[i];
            lw[i] = arc_w(lp, ai);
            rw[i] = arc_w(ai, rp);
            pay[i] = double(pin[ai]) / double(B);
            for (int j = 0; j < k; ++j) {
                if (i != j && has(reach_set, agents[j], ai)) need[i] |= 1 << j;
                aw[j][i] = arc_w(agents[j], ai);
            }
        }
        int free_mask = 0;
        for (int i = 0; i < k; ++i)
            if (!need[i]) free_mask |= 1 << i;

        dp_val.resize(size_t(full + 1) * k);
        dp_o.resize(full + 1);
        dp_seen.assign(full + 1, 0);
        if (out_order) dp_prev.resize(size_t(full + 1) * k);

        dp_o[0] = 0;
        for (int mask = 1; mask <= full; ++mask)
            dp_o[mask] = dp_o[mask & (mask - 1)] + O[agents[countr_zero(unsigned(mask))]];

        for (int i = 0; i < k; ++i) {
            if (!need[i]) {
                int m = 1 << i;
                dp_val[size_t(m) * k + i] = lw[i];
                dp_seen[m] = m;
                if (out_order) dp_prev[size_t(m) * k + i] = uint8_t(k);
            }
        }

        for (int mask = 1; mask < full; ++mask) {
            int lasts0 = dp_seen[mask];
            if (!lasts0) continue;
            int cand = ~mask & full;
            int open = cand & free_mask;
            for (int rest = cand & ~free_mask; rest; rest &= rest - 1) {
                int j = countr_zero(unsigned(rest));
                if (!(need[j] & ~mask)) open |= 1 << j;
            }
            if (!open) continue;
            const double* here = &dp_val[size_t(mask) * k];
            const double om = double(dp_o[mask]);
            for (; open; open &= open - 1) {
                int j = countr_zero(unsigned(open));
                int lasts = lasts0;
                int arg = countr_zero(unsigned(lasts));
                double top = here[arg] + aw[arg][j];
                for (lasts &= lasts - 1; lasts; lasts &= lasts - 1) {
                    int h = countr_zero(unsigned(lasts));
                    double v = here[h] + aw[h][j];
                    if (v > top) top = v, arg = h;
                }
                int dest = mask | (1 << j);
                dp_val[size_t(dest) * k + j] = top - pay[j] * om;
                dp_seen[dest] |= 1 << j;
                if (out_order) dp_prev[size_t(dest) * k + j] = uint8_t(arg);
            }
        }

        int lasts = dp_seen[full];
        if (!lasts) return false;
        int best_last = countr_zero(unsigned(lasts));
        double best_v = dp_val[size_t(full) * k + best_last] + rw[best_last];
        for (lasts &= lasts - 1; lasts; lasts &= lasts - 1) {
            int h = countr_zero(unsigned(lasts));
            double v = dp_val[size_t(full) * k + h] + rw[h];
            if (v > best_v) best_v = v, best_last = h;
        }

        int seq[12];
        int mask = full, cur_j = best_last;
        for (int t = k - 1; t >= 0; --t) {
            seq[t] = agents[cur_j];
            int prev_j = 0;
            if (out_order) {
                prev_j = dp_prev[size_t(mask) * k + cur_j];
            } else if (t > 0) {
                int pmask = mask ^ (1 << cur_j);
                double target = dp_val[size_t(mask) * k + cur_j] + pay[cur_j] * double(dp_o[pmask]);
                int plasts = dp_seen[pmask];
                double best_err = 1e300;
                for (; plasts; plasts &= plasts - 1) {
                    int h = countr_zero(unsigned(plasts));
                    double err = fabs(dp_val[size_t(pmask) * k + h] + aw[h][cur_j] - target);
                    if (err < best_err) best_err = err, prev_j = h;
                }
            }
            mask ^= 1 << cur_j;
            cur_j = prev_j;
        }

        ll og = 0, oe = 0, od = 0, os = 0;
        int prev_a = lp;
        for (int t = 0; t < k; ++t) {
            int a = seq[t];
            if (prev_a >= 0) og += S[prev_a * n + a], oe += R[prev_a * n + a];
            od += os * pin[a];
            os += O[a];
            prev_a = a;
        }
        if (rp >= 0) og += S[prev_a * n + rp], oe += R[prev_a * n + rp];
        out_G = og;
        out_E = oe;
        out_Din = od;
        if (out_order) out_order->assign(seq, seq + k);
        return true;
    }

    bool best_reinsert(int g, const Order& rem, ll rem_G, ll rem_E, ll rem_Din,
                       const vector<ll>& pre_o_rem, const vector<ll>& suf_p_rem,
                       int y, int& best_pos, ll& out_G, ll& out_E, ll& out_Din) const {
        const int m = int(rem.size());
        int ins_lo = 0, ins_hi = m;
        for (int i = 0; i < m; ++i) {
            if (has(reach_set, rem[i], y)) ins_lo = max(ins_lo, i + 1);
            if (has(reach_set, y, rem[i])) ins_hi = min(ins_hi, i);
        }
        if (ins_lo > ins_hi) return false;
        const int lp = left_pin[g], rp = right_pin[g];
        const double inv_b = 1.0 / double(B);
        double best_v = -1e300;
        best_pos = ins_lo;
        out_G = out_E = out_Din = 0;
        for (int t = ins_lo; t <= ins_hi; ++t) {
            int u = t > 0 ? rem[t - 1] : lp;
            int v = t < m ? rem[t] : rp;
            ll gv = rem_G;
            ll ev = rem_E;
            if (u >= 0) gv += S[u * n + y], ev += R[u * n + y];
            if (v >= 0) gv += S[y * n + v], ev += R[y * n + v];
            if (u >= 0 && v >= 0) gv -= S[u * n + v], ev -= R[u * n + v];
            ll dv = rem_Din + pre_o_rem[t] * pin[y] + O[y] * suf_p_rem[t];
            double val = lambda * double(gv) - 2e-6 * double(ev) - double(dv) * inv_b;
            if (val > best_v) {
                best_v = val;
                best_pos = t;
                out_G = gv;
                out_E = ev;
                out_Din = dv;
            }
        }
        return true;
    }

    bool build_table(double deadline, bool check_time) {
        in_list.assign(E, {});
        in_count.assign(E, 0);
        edges.assign(E, vector<vector<EdgeRef>>(E));
        for (int gs = 0; gs < E; ++gs) {
            int g_src = elig[gs];
            for (int ix = 0; ix < len[g_src]; ++ix) {
                int x = mem[g_src][ix];
                int lo_g = min_g[x], hi_g = max_g[x];
                for (int gd = 0; gd < E; ++gd) {
                    if (gd == gs) continue;
                    int g_dst = elig[gd];
                    if (lo_g <= g_dst && g_dst <= hi_g) {
                        int iy = int(in_list[gd].size());
                        in_list[gd].push_back(x);
                        edges[gs][gd].push_back({ix, x, iy});
                    }
                }
            }
        }
        for (int gd = 0; gd < E; ++gd) in_count[gd] = int(in_list[gd].size());

        table.assign(E, {});
        Order buf, rem;
        vector<ll> pre_o_rem, suf_p_rem;
        for (int ge = 0; ge < E; ++ge) {
            if (check_time && elapsed() >= deadline) return false;
            int g = elig[ge];
            int k = len[g];
            int num_in = in_count[ge];
            table[ge].assign(size_t(k) * num_in, {0, 0, 0, 0, 0, -2});
            if (!num_in) continue;
            if (k <= dp_cap) {
                buf.resize(k);
                for (int ix = 0; ix < k; ++ix) {
                    if (check_time && elapsed() >= deadline) return false;
                    int x = mem[g][ix];
                    for (int t = 0; t < k; ++t) buf[t] = mem[g][t];
                    for (int iy = 0; iy < num_in; ++iy) {
                        int y = in_list[ge][iy];
                        buf[ix] = y;
                        ll og, oe, od;
                        bool ok = solve_gap_dp(g, buf, nullptr, og, oe, od);
                        assert(ok);
                        ll dO = O[y] - O[x], dP = pin[y] - pin[x];
                        ll dC = (od - base_Din[g]) + O_before[g] * dP + dO * P_after[g];
                        table[ge][size_t(ix) * num_in + iy] = {og - base_G[g], oe - base_E[g], dC, int(dO), int(dP), -1};
                    }
                }
            } else {
                rem.resize(k - 1);
                pre_o_rem.assign(k, 0);
                suf_p_rem.assign(k, 0);
                for (int ix = 0; ix < k; ++ix) {
                    if (check_time && elapsed() >= deadline) return false;
                    int x = mem[g][ix];
                    int m = 0;
                    for (int t = 0; t < k; ++t)
                        if (t != ix) rem[m++] = mem[g][t];
                    ll rem_G = 0, rem_E = 0, rem_Din = 0, os = 0;
                    int prev_a = left_pin[g];
                    for (int t = 0; t < m; ++t) {
                        int a = rem[t];
                        if (prev_a >= 0) rem_G += S[prev_a * n + a], rem_E += R[prev_a * n + a];
                        rem_Din += os * pin[a];
                        os += O[a];
                        pre_o_rem[t + 1] = os;
                        prev_a = a;
                    }
                    if (right_pin[g] >= 0 && prev_a >= 0) rem_G += S[prev_a * n + right_pin[g]], rem_E += R[prev_a * n + right_pin[g]];
                    suf_p_rem[m] = 0;
                    for (int t = m - 1; t >= 0; --t) suf_p_rem[t] = suf_p_rem[t + 1] + pin[rem[t]];
                    for (int iy = 0; iy < num_in; ++iy) {
                        int y = in_list[ge][iy];
                        int pos = 0;
                        ll og, oe, od;
                        bool ok = best_reinsert(g, rem, rem_G, rem_E, rem_Din, pre_o_rem, suf_p_rem, y, pos, og, oe, od);
                        if (!ok) continue;
                        ll dO = O[y] - O[x], dP = pin[y] - pin[x];
                        ll dC = (od - base_Din[g]) + O_before[g] * dP + dO * P_after[g];
                        table[ge][size_t(ix) * num_in + iy] = {og - base_G[g], oe - base_E[g], dC, int(dO), int(dP), pos};
                    }
                }
            }
        }
        return true;
    }

    int eval_internal(vector<Order>& new_orders, ll& total_dG, ll& total_dE, ll& total_dC) {
        new_orders.assign(E, {});
        total_dG = total_dE = total_dC = 0;
        int wins = 0;
        for (int ge = 0; ge < E; ++ge) {
            int g = elig[ge];
            if (len[g] > dp_cap) continue;
            Order cand;
            ll og, oe, od;
            bool ok = solve_gap_dp(g, mem[g], &cand, og, oe, od);
            assert(ok);
            ll dG = og - base_G[g], dE = oe - base_E[g], dC = od - base_Din[g];
            if (cand != mem[g] && st.C + total_dC + dC <= B) {
                double before = value_of(st.G + total_dG, st.E + total_dE, st.C + total_dC);
                double after = value_of(st.G + total_dG + dG, st.E + total_dE + dE, st.C + total_dC + dC);
                if (after > before + 1e-13) {
                    new_orders[ge] = std::move(cand);
                    total_dG += dG;
                    total_dE += dE;
                    total_dC += dC;
                    ++wins;
                }
            }
        }
        return wins;
    }

    void eval_2gap(ll& valid_cnt, ll& imp_cnt, ll& budget_cnt, BestMove& best) const {
        const double inv_b = 1.0 / double(B);
        valid_cnt = imp_cnt = budget_cnt = 0;
        for (int g0 = 0; g0 < E; ++g0) {
            int n0 = in_count[g0];
            if (!n0) continue;
            const auto& t0 = table[g0];
            for (int g1 = g0 + 1; g1 < E; ++g1) {
                const auto& e01 = edges[g0][g1];
                const auto& e10 = edges[g1][g0];
                if (e01.empty() || e10.empty()) continue;
                int n1 = in_count[g1];
                const auto& t1 = table[g1];
                for (const EdgeRef& a : e01) {
                    const int x0 = a.x;
                    for (const EdgeRef& b : e10) {
                        if (has(reach_set, x0, b.x)) continue;
                        const GapEntry& ea = t0[size_t(a.ix) * n0 + b.iy];
                        const GapEntry& eb = t1[size_t(b.ix) * n1 + a.iy];
                        if (ea.pos == -2 || eb.pos == -2) continue;
                        ++valid_cnt;
                        const ll dG = ea.dG + eb.dG;
                        const ll dE = ea.dE + eb.dE;
                        const ll dC = ea.dC + eb.dC + ll(ea.dO) * ll(eb.dP);
                        const double tang = lambda * double(dG) - 2e-6 * double(dE) - double(dC) * inv_b;
                        if (st.C + dC > B) {
                            if (tang > 1e-13 && value_of(st.G + dG, st.E + dE, st.C + dC) - cur > 1e-13) ++budget_cnt;
                            continue;
                        }
                        if (tang <= 1e-13) continue;
                        const double diff = value_of(st.G + dG, st.E + dE, st.C + dC) - cur;
                        if (diff <= 1e-13) continue;
                        ++imp_cnt;
                        if (diff > best.gain) {
                            best.kind = 2;
                            best.gs[0] = g0;
                            best.gs[1] = g1;
                            best.ix[0] = a.ix;
                            best.ix[1] = b.ix;
                            best.in_id[0] = b.x;
                            best.in_id[1] = a.x;
                            best.pos[0] = ea.pos;
                            best.pos[1] = eb.pos;
                            best.dG = dG;
                            best.dE = dE;
                            best.dC = dC;
                            best.gain = diff;
                        }
                    }
                }
            }
        }
    }

    void eval_3gap(ll& valid_cnt, ll& imp_cnt, ll& budget_cnt, BestMove& best, double deadline, bool check_time) const {
        const double inv_b = 1.0 / double(B);
        valid_cnt = imp_cnt = budget_cnt = 0;
        for (int g0 = 0; g0 < E; ++g0) {
            if (check_time && elapsed() >= deadline) return;
            const int n0 = in_count[g0];
            if (!n0) continue;
            const auto& t0 = table[g0];
            for (int g1 = g0 + 1; g1 < E; ++g1) {
                const int n1 = in_count[g1];
                if (!n1) continue;
                const auto& t1 = table[g1];
                const auto& e01 = edges[g0][g1];
                const auto& e10 = edges[g1][g0];
                for (int g2 = g1 + 1; g2 < E; ++g2) {
                    const int n2 = in_count[g2];
                    if (!n2) continue;
                    const auto& t2 = table[g2];
                    const auto& e12 = edges[g1][g2];
                    const auto& e20 = edges[g2][g0];
                    if (!e01.empty() && !e12.empty() && !e20.empty()) {
                        for (const EdgeRef& a : e01) {
                            const int x0 = a.x;
                            for (const EdgeRef& b : e12) {
                                const int x1 = b.x;
                                if (has(reach_set, x1, x0)) continue;
                                const GapEntry& e1 = t1[size_t(b.ix) * n1 + a.iy];
                                if (e1.pos == -2) continue;
                                for (const EdgeRef& c : e20) {
                                    const int x2 = c.x;
                                    if (has(reach_set, x0, x2) || has(reach_set, x1, x2)) continue;
                                    const GapEntry& e0 = t0[size_t(a.ix) * n0 + c.iy];
                                    const GapEntry& e2 = t2[size_t(c.ix) * n2 + b.iy];
                                    if (e0.pos == -2 || e2.pos == -2) continue;
                                    ++valid_cnt;
                                    const ll dG = e0.dG + e1.dG + e2.dG;
                                    const ll dE = e0.dE + e1.dE + e2.dE;
                                    const ll dC = e0.dC + e1.dC + e2.dC
                                                + ll(e0.dO) * ll(e1.dP)
                                                + ll(e0.dO) * ll(e2.dP)
                                                + ll(e1.dO) * ll(e2.dP);
                                    const double tang = lambda * double(dG) - 2e-6 * double(dE) - double(dC) * inv_b;
                                    if (tang <= 1e-13) continue;
                                    if (st.C + dC > B) {
                                        if (value_of(st.G + dG, st.E + dE, st.C + dC) - cur > 1e-13) ++budget_cnt;
                                        continue;
                                    }
                                    const double diff = value_of(st.G + dG, st.E + dE, st.C + dC) - cur;
                                    if (diff <= 1e-13) continue;
                                    ++imp_cnt;
                                    if (diff > best.gain) {
                                        best.kind = 3;
                                        best.gs[0] = g0;
                                        best.gs[1] = g1;
                                        best.gs[2] = g2;
                                        best.ix[0] = a.ix;
                                        best.ix[1] = b.ix;
                                        best.ix[2] = c.ix;
                                        best.in_id[0] = x2;
                                        best.in_id[1] = x0;
                                        best.in_id[2] = x1;
                                        best.pos[0] = e0.pos;
                                        best.pos[1] = e1.pos;
                                        best.pos[2] = e2.pos;
                                        best.dG = dG;
                                        best.dE = dE;
                                        best.dC = dC;
                                        best.gain = diff;
                                    }
                                }
                            }
                        }
                    }
                    const auto& e02 = edges[g0][g2];
                    const auto& e21 = edges[g2][g1];
                    if (!e02.empty() && !e21.empty() && !e10.empty()) {
                        for (const EdgeRef& a : e02) {
                            const int x0 = a.x;
                            for (const EdgeRef& c : e21) {
                                const int x2 = c.x;
                                if (has(reach_set, x0, x2)) continue;
                                const GapEntry& e2 = t2[size_t(c.ix) * n2 + a.iy];
                                if (e2.pos == -2) continue;
                                for (const EdgeRef& b : e10) {
                                    const int x1 = b.x;
                                    if (has(reach_set, x0, x1) || has(reach_set, x2, x1)) continue;
                                    const GapEntry& e0 = t0[size_t(a.ix) * n0 + b.iy];
                                    const GapEntry& e1 = t1[size_t(b.ix) * n1 + c.iy];
                                    if (e0.pos == -2 || e1.pos == -2) continue;
                                    ++valid_cnt;
                                    const ll dG = e0.dG + e1.dG + e2.dG;
                                    const ll dE = e0.dE + e1.dE + e2.dE;
                                    const ll dC = e0.dC + e1.dC + e2.dC
                                                + ll(e0.dO) * ll(e1.dP)
                                                + ll(e0.dO) * ll(e2.dP)
                                                + ll(e1.dO) * ll(e2.dP);
                                    const double tang = lambda * double(dG) - 2e-6 * double(dE) - double(dC) * inv_b;
                                    if (tang <= 1e-13) continue;
                                    if (st.C + dC > B) {
                                        if (value_of(st.G + dG, st.E + dE, st.C + dC) - cur > 1e-13) ++budget_cnt;
                                        continue;
                                    }
                                    const double diff = value_of(st.G + dG, st.E + dE, st.C + dC) - cur;
                                    if (diff <= 1e-13) continue;
                                    ++imp_cnt;
                                    if (diff > best.gain) {
                                        best.kind = 3;
                                        best.gs[0] = g0;
                                        best.gs[1] = g1;
                                        best.gs[2] = g2;
                                        best.ix[0] = a.ix;
                                        best.ix[1] = b.ix;
                                        best.ix[2] = c.ix;
                                        best.in_id[0] = x1;
                                        best.in_id[1] = x2;
                                        best.in_id[2] = x0;
                                        best.pos[0] = e0.pos;
                                        best.pos[1] = e1.pos;
                                        best.pos[2] = e2.pos;
                                        best.dG = dG;
                                        best.dE = dE;
                                        best.dC = dC;
                                        best.gain = diff;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Order materialize_move(const BestMove& mv) {
        Order q = st.ord;
        for (int t = 0; t < mv.kind; ++t) {
            int g = elig[mv.gs[t]];
            int ix = mv.ix[t];
            int y = mv.in_id[t];
            Order ord;
            if (mv.pos[t] == -1) {
                Order buf = mem[g];
                buf[ix] = y;
                ll og, oe, od;
                bool ok = solve_gap_dp(g, buf, &ord, og, oe, od);
                assert(ok);
            } else {
                ord.reserve(len[g]);
                int p = mv.pos[t], m = 0;
                for (int i = 0; i < len[g]; ++i) {
                    if (i == ix) continue;
                    if (m == p) ord.push_back(y);
                    ord.push_back(mem[g][i]);
                    ++m;
                }
                if (m == p) ord.push_back(y);
            }
            for (int i = 0; i < len[g]; ++i) q[L[g] + i] = ord[i];
        }
        return q;
    }

    int covered_unpinned() const {
        vector<char> cov(n, 0);
        for (int gs = 0; gs < E; ++gs)
            for (int gd = 0; gd < E; ++gd)
                for (const EdgeRef& e : edges[gs][gd]) cov[e.x] = 1;
        return int(count(cov.begin(), cov.end(), 1));
    }
};

void run_test(const Order& start) {
    GapSolver gs;
    gs.init(start, 999, 10);
    assert(gs.only_pins_and_full());

    if (n <= 9) {
        for (auto [cap, dp_cap] : vector<pair<int, int>>{{8, 8}, {999, 2}, {999, 3}}) {
            gs.init(start, cap, dp_cap);
            bool ok = gs.build_table(1e18, false);
            assert(ok);
            const ll denom = max(1LL, Q_SUM + gs.st.G);
            auto exact_gap_obj = [&](ll og, ll oe, ll od) {
                return __int128(500000) * og * B - __int128(denom) * oe * B - __int128(500000) * denom * od;
            };
            auto tang_of = [&](ll dG, ll dE, ll dC) {
                return gs.lambda * double(dG) - 2e-6 * double(dE) - double(dC) / double(B);
            };

            for (int ge = 0; ge < gs.E; ++ge) {
                int g = gs.elig[ge];
                int k = gs.len[g];
                if (k <= dp_cap) {
                    Order dp_ord;
                    ll dp_G, dp_E, dp_Din;
                    assert(gs.solve_gap_dp(g, gs.mem[g], &dp_ord, dp_G, dp_E, dp_Din));
                    Order perm = gs.mem[g];
                    sort(perm.begin(), perm.end());
                    __int128 opt = -(__int128(1) << 120);
                    do {
                        bool valid = true;
                        for (int i = 0; i < k && valid; ++i)
                            for (int j = i + 1; j < k; ++j)
                                if (has(reach_set, perm[j], perm[i])) { valid = false; break; }
                        if (!valid) continue;
                        ll og = 0, oe = 0, od = 0, os = 0;
                        int prev_a = gs.left_pin[g];
                        for (int a : perm) {
                            if (prev_a >= 0) og += S[prev_a * n + a], oe += R[prev_a * n + a];
                            od += os * pin[a];
                            os += O[a];
                            prev_a = a;
                        }
                        if (gs.right_pin[g] >= 0) og += S[prev_a * n + gs.right_pin[g]], oe += R[prev_a * n + gs.right_pin[g]];
                        opt = max(opt, exact_gap_obj(og, oe, od));
                    } while (next_permutation(perm.begin(), perm.end()));
                    assert(exact_gap_obj(dp_G, dp_E, dp_Din) == opt);
                }
                int num_in = gs.in_count[ge];
                for (int ix = 0; ix < k; ++ix) {
                    for (int iy = 0; iy < num_in; ++iy) {
                        const GapEntry& e = gs.table[ge][size_t(ix) * num_in + iy];
                        if (e.pos == -2) continue;
                        int x = gs.mem[g][ix];
                        int y = gs.in_list[ge][iy];
                        ll dC0 = L0 * ll(e.dP) + pout[y] * O[y] - pout[x] * O[x];
                        Order buf = gs.mem[g];
                        buf[ix] = y;
                        Order q = start;
                        if (e.pos == -1) {
                            Order dp_ord;
                            ll dp_G, dp_E, dp_Din;
                            assert(gs.solve_gap_dp(g, buf, &dp_ord, dp_G, dp_E, dp_Din));
                            for (int i = 0; i < k; ++i) q[gs.L[g] + i] = dp_ord[i];
                            State chk;
                            chk.build(q);
                            assert(chk.G - gs.st.G == e.dG);
                            assert(chk.E - gs.st.E == e.dE);
                            assert(chk.C - gs.st.C == e.dC + dC0);
                            Order perm = buf;
                            sort(perm.begin(), perm.end());
                            __int128 opt = -(__int128(1) << 120);
                            do {
                                bool valid = true;
                                for (int i = 0; i < k && valid; ++i)
                                    for (int j = i + 1; j < k; ++j)
                                        if (has(reach_set, perm[j], perm[i])) { valid = false; break; }
                                if (!valid) continue;
                                ll og = 0, oe = 0, od = 0, os = 0;
                                int prev_a = gs.left_pin[g];
                                for (int a : perm) {
                                    if (prev_a >= 0) og += S[prev_a * n + a], oe += R[prev_a * n + a];
                                    od += os * pin[a];
                                    os += O[a];
                                    prev_a = a;
                                }
                                if (gs.right_pin[g] >= 0) og += S[prev_a * n + gs.right_pin[g]], oe += R[prev_a * n + gs.right_pin[g]];
                                opt = max(opt, exact_gap_obj(og, oe, od));
                            } while (next_permutation(perm.begin(), perm.end()));
                            assert(exact_gap_obj(dp_G, dp_E, dp_Din) == opt);
                        } else {
                            Order rem;
                            for (int i = 0; i < k; ++i)
                                if (i != ix) rem.push_back(gs.mem[g][i]);
                            Order placed = rem;
                            placed.insert(placed.begin() + e.pos, y);
                            for (int i = 0; i < k; ++i) q[gs.L[g] + i] = placed[i];
                            State chk;
                            chk.build(q);
                            assert(chk.G - gs.st.G == e.dG);
                            assert(chk.E - gs.st.E == e.dE);
                            assert(chk.C - gs.st.C == e.dC + dC0);
                            __int128 best_ins = -(__int128(1) << 120);
                            for (int t = 0; t <= int(rem.size()); ++t) {
                                Order cand = rem;
                                cand.insert(cand.begin() + t, y);
                                bool valid = true;
                                for (int i = 0; i < k && valid; ++i)
                                    for (int j = i + 1; j < k; ++j)
                                        if (has(reach_set, cand[j], cand[i])) { valid = false; break; }
                                if (!valid) continue;
                                ll og = 0, oe = 0, od = 0, os = 0;
                                int prev_a = gs.left_pin[g];
                                for (int a : cand) {
                                    if (prev_a >= 0) og += S[prev_a * n + a], oe += R[prev_a * n + a];
                                    od += os * pin[a];
                                    os += O[a];
                                    prev_a = a;
                                }
                                if (gs.right_pin[g] >= 0) og += S[prev_a * n + gs.right_pin[g]], oe += R[prev_a * n + gs.right_pin[g]];
                                best_ins = max(best_ins, exact_gap_obj(og, oe, od));
                            }
                            ll og = e.dG + gs.base_G[g], oe = e.dE + gs.base_E[g];
                            ll od = e.dC - gs.O_before[g] * ll(e.dP) - ll(e.dO) * gs.P_after[g] + gs.base_Din[g];
                            assert(exact_gap_obj(og, oe, od) == best_ins);
                        }
                    }
                }
            }

            auto legal_cycle = [&](const vector<pair<int, int>>& moves) {
                for (auto [x, ng] : moves) {
                    int gx = gs.gap_of[x];
                    for (int u = 0; u < n; ++u) {
                        if (u == x) continue;
                        bool is_moved = false;
                        for (auto [m, mng] : moves)
                            if (m == u) { is_moved = true; break; }
                        if (is_moved) continue;
                        int gu = gs.gap_of[u];
                        if (gu < 0) {
                            if (has(reach_set, u, x) && gs.L[ng] <= gs.st.pos[u]) return false;
                            if (has(reach_set, x, u) && gs.R_end[ng] >= gs.st.pos[u]) return false;
                        } else {
                            if (has(reach_set, u, x) && gu > ng) return false;
                            if (has(reach_set, x, u) && gu < ng) return false;
                        }
                    }
                    (void)gx;
                }
                for (size_t i = 0; i < moves.size(); ++i)
                    for (size_t j = 0; j < moves.size(); ++j)
                        if (i != j && has(reach_set, moves[i].first, moves[j].first) && moves[i].second > moves[j].second)
                            return false;
                return true;
            };

            ll enum_v2 = 0, enum_v3 = 0;
            double enum_best2 = -1e300, enum_best3 = -1e300;
            for (int g0 = 0; g0 < gs.E; ++g0) {
                for (int g1 = g0 + 1; g1 < gs.E; ++g1) {
                    int ga = gs.elig[g0], gb = gs.elig[g1];
                    for (int ix0 = 0; ix0 < gs.len[ga]; ++ix0)
                        for (int ix1 = 0; ix1 < gs.len[gb]; ++ix1) {
                            int x0 = gs.mem[ga][ix0], x1 = gs.mem[gb][ix1];
                            if (!legal_cycle({{x0, gb}, {x1, ga}})) continue;
                            const int n0 = gs.in_count[g0], n1 = gs.in_count[g1];
                            auto find_in = [&](int ge, int y) {
                                return int(find(gs.in_list[ge].begin(), gs.in_list[ge].end(), y) - gs.in_list[ge].begin());
                            };
                            int iy1 = find_in(g0, x1), iy0 = find_in(g1, x0);
                            assert(iy1 < n0 && iy0 < n1);
                            const GapEntry& e0 = gs.table[g0][size_t(ix0) * n0 + iy1];
                            const GapEntry& e1 = gs.table[g1][size_t(ix1) * n1 + iy0];
                            assert(e0.pos != -2 && e1.pos != -2);
                            BestMove mv;
                            mv.kind = 2;
                            mv.gs[0] = g0; mv.gs[1] = g1;
                            mv.ix[0] = ix0; mv.ix[1] = ix1;
                            mv.in_id[0] = x1; mv.in_id[1] = x0;
                            mv.pos[0] = e0.pos; mv.pos[1] = e1.pos;
                            Order mq = gs.materialize_move(mv);
                            assert(placed_ok(mq));
                            State chk;
                            chk.build(mq);
                            ll dG = e0.dG + e1.dG;
                            ll dE = e0.dE + e1.dE;
                            ll dC = e0.dC + e1.dC + ll(e0.dO) * ll(e1.dP);
                            assert(chk.G - gs.st.G == dG);
                            assert(chk.E - gs.st.E == dE);
                            assert(chk.C - gs.st.C == dC);
                            ++enum_v2;
                            enum_best2 = max(enum_best2, tang_of(dG, dE, dC));
                        }
                }
            }
            ll got_v2 = 0, got_i2 = 0, got_b2 = 0;
            BestMove bm2;
            gs.eval_2gap(got_v2, got_i2, got_b2, bm2);
            assert(got_v2 == enum_v2);

            for (int g0 = 0; g0 < gs.E; ++g0)
                for (int g1 = g0 + 1; g1 < gs.E; ++g1)
                    for (int g2 = g1 + 1; g2 < gs.E; ++g2) {
                        int ga = gs.elig[g0], gb = gs.elig[g1], gc = gs.elig[g2];
                        for (int ix0 = 0; ix0 < gs.len[ga]; ++ix0)
                            for (int ix1 = 0; ix1 < gs.len[gb]; ++ix1)
                                for (int ix2 = 0; ix2 < gs.len[gc]; ++ix2) {
                                    int x0 = gs.mem[ga][ix0], x1 = gs.mem[gb][ix1], x2 = gs.mem[gc][ix2];
                                    for (int ori = 0; ori < 2; ++ori) {
                                        int in0 = ori == 0 ? x2 : x1;
                                        int in1 = ori == 0 ? x0 : x2;
                                        int in2 = ori == 0 ? x1 : x0;
                                        int ng0 = ori == 0 ? gb : gc;
                                        int ng1 = ori == 0 ? gc : ga;
                                        int ng2 = ori == 0 ? ga : gb;
                                        if (!legal_cycle({{x0, ng0}, {x1, ng1}, {x2, ng2}})) continue;
                                        const int n0 = gs.in_count[g0], n1 = gs.in_count[g1], n2 = gs.in_count[g2];
                                        auto find_in = [&](int ge, int y) {
                                            return int(find(gs.in_list[ge].begin(), gs.in_list[ge].end(), y) - gs.in_list[ge].begin());
                                        };
                                        int iy0 = find_in(g0, in0), iy1 = find_in(g1, in1), iy2 = find_in(g2, in2);
                                        assert(iy0 < n0 && iy1 < n1 && iy2 < n2);
                                        const GapEntry& e0 = gs.table[g0][size_t(ix0) * n0 + iy0];
                                        const GapEntry& e1 = gs.table[g1][size_t(ix1) * n1 + iy1];
                                        const GapEntry& e2 = gs.table[g2][size_t(ix2) * n2 + iy2];
                                        assert(e0.pos != -2 && e1.pos != -2 && e2.pos != -2);
                                        BestMove mv;
                                        mv.kind = 3;
                                        mv.gs[0] = g0; mv.gs[1] = g1; mv.gs[2] = g2;
                                        mv.ix[0] = ix0; mv.ix[1] = ix1; mv.ix[2] = ix2;
                                        mv.in_id[0] = in0; mv.in_id[1] = in1; mv.in_id[2] = in2;
                                        mv.pos[0] = e0.pos; mv.pos[1] = e1.pos; mv.pos[2] = e2.pos;
                                        Order mq = gs.materialize_move(mv);
                                        assert(placed_ok(mq));
                                        State chk;
                                        chk.build(mq);
                                        ll dG = e0.dG + e1.dG + e2.dG;
                                        ll dE = e0.dE + e1.dE + e2.dE;
                                        ll dC = e0.dC + e1.dC + e2.dC
                                              + ll(e0.dO) * ll(e1.dP)
                                              + ll(e0.dO) * ll(e2.dP)
                                              + ll(e1.dO) * ll(e2.dP);
                                        assert(chk.G - gs.st.G == dG);
                                        assert(chk.E - gs.st.E == dE);
                                        assert(chk.C - gs.st.C == dC);
                                        ++enum_v3;
                                        enum_best3 = max(enum_best3, tang_of(dG, dE, dC));
                                    }
                                }
                    }
            ll got_v3 = 0, got_i3 = 0, got_b3 = 0;
            BestMove bm3;
            gs.eval_3gap(got_v3, got_i3, got_b3, bm3, 1e18, false);
            assert(got_v3 == enum_v3);
            if (bm2.kind) {
                Order mq = gs.materialize_move(bm2);
                State chk; chk.build(mq);
                assert(placed_ok(mq) && chk.C <= B);
                assert(chk.G - gs.st.G == bm2.dG && chk.E - gs.st.E == bm2.dE && chk.C - gs.st.C == bm2.dC);
            }
            if (bm3.kind) {
                Order mq = gs.materialize_move(bm3);
                State chk; chk.build(mq);
                assert(placed_ok(mq) && chk.C <= B);
                assert(chk.G - gs.st.G == bm3.dG && chk.E - gs.st.E == bm3.dE && chk.C - gs.st.C == bm3.dC);
            }
            (void)enum_best2;
            (void)enum_best3;
        }
    } else {
        for (auto [cap, dp_cap] : vector<pair<int, int>>{{8, 8}, {999, 10}}) {
            gs.init(start, cap, dp_cap);
            bool ok = gs.build_table(elapsed() + 2.0, true);
            if (!ok) continue;
            vector<Order> new_orders;
            ll idg, ide, idc;
            int iw = gs.eval_internal(new_orders, idg, ide, idc);
            if (iw) {
                Order q = gs.st.ord;
                for (int ge = 0; ge < gs.E; ++ge)
                    if (!new_orders[ge].empty())
                        for (int i = 0; i < gs.len[gs.elig[ge]]; ++i) q[gs.L[gs.elig[ge]] + i] = new_orders[ge][i];
                State chk; chk.build(q);
                assert(placed_ok(q) && chk.C <= B);
                assert(chk.G - gs.st.G == idg && chk.E - gs.st.E == ide && chk.C - gs.st.C == idc);
            }
            ll v2, i2, b2, v3, i3, b3;
            BestMove bm2, bm3;
            gs.eval_2gap(v2, i2, b2, bm2);
            if (bm2.kind) {
                Order q = gs.materialize_move(bm2);
                State chk; chk.build(q);
                assert(placed_ok(q) && chk.C <= B);
                assert(chk.G - gs.st.G == bm2.dG && chk.E - gs.st.E == bm2.dE && chk.C - gs.st.C == bm2.dC);
            }
            gs.eval_3gap(v3, i3, b3, bm3, elapsed() + 2.0, true);
            if (bm3.kind) {
                Order q = gs.materialize_move(bm3);
                State chk; chk.build(q);
                assert(placed_ok(q) && chk.C <= B);
                assert(chk.G - gs.st.G == bm3.dG && chk.E - gs.st.E == bm3.dE && chk.C - gs.st.C == bm3.dC);
            }
        }
    }
}

void run_diag(const Order& start, int cap, int dp_cap) {
    double begin = elapsed();
    GapSolver gs;
    gs.init(start, cap, dp_cap);
    assert(gs.only_pins_and_full());
    int unpinned = 0;
    for (int g = 0; g < gs.G; ++g) unpinned += gs.len[g];
    bool ok = gs.build_table(1e18, false);
    assert(ok);
    vector<Order> new_orders;
    ll idg, ide, idc;
    int int_wins = gs.eval_internal(new_orders, idg, ide, idc);
    double int_gain = int_wins ? value_of(gs.st.G + idg, gs.st.E + ide, gs.st.C + idc) - gs.cur : 0.0;
    ll v2 = 0, i2 = 0, b2 = 0, v3 = 0, i3 = 0, b3 = 0;
    BestMove bm2, bm3;
    gs.eval_2gap(v2, i2, b2, bm2);
    gs.eval_3gap(v3, i3, b3, bm3, 1e18, false);
    cout << n << ' ' << gs.G << ' ' << gs.E << ' ' << unpinned << ' ' << gs.covered_unpinned() << ' '
         << int_wins << ' ' << setprecision(12) << int_gain << ' '
         << v2 << ' ' << i2 << ' ' << b2 << ' ' << bm2.gain << ' '
         << v3 << ' ' << i3 << ' ' << b3 << ' ' << bm3.gain << ' '
         << elapsed() - begin << '\n';
}

void run_search(const Order& start, int cap, int dp_cap, int max_k, double seconds, ostream& stats) {
    double begin = elapsed();
    double deadline = begin + seconds;
    Order cur_ord = start;
    State orig;
    orig.build(start);
    const Order original_pos = orig.pos;
    const double base_val = value_of(orig.G, orig.E, orig.C);
    double best_val = base_val;

    int passes = 0, int_moves = 0, moves_2 = 0, moves_3 = 0;
    ll budget_blocked = 0;
    GapSolver gs;
    while (elapsed() < deadline) {
        gs.init(cur_ord, cap, dp_cap);
        assert(gs.only_pins_and_full());
        if (passes == 0 || max_k == 0) {
            vector<Order> new_orders;
            ll idg, ide, idc;
            int iw = gs.eval_internal(new_orders, idg, ide, idc);
            if (iw) {
                Order q = cur_ord;
                for (int ge = 0; ge < gs.E; ++ge)
                    if (!new_orders[ge].empty())
                        for (int i = 0; i < gs.len[gs.elig[ge]]; ++i) q[gs.L[gs.elig[ge]] + i] = new_orders[ge][i];
                double nv = points_of(q);
                if (nv > best_val + 1e-13) {
                    assert(placed_ok(q));
                    cur_ord = std::move(q);
                    best_val = nv;
                    int_moves += iw;
                    ++passes;
                    if (max_k == 0) break;
                    continue;
                }
            }
            if (max_k == 0) { ++passes; break; }
        }
        if (elapsed() >= deadline) break;
        if (!gs.build_table(deadline, true)) break;
        ++passes;
        ll v2 = 0, i2 = 0, b2 = 0, v3 = 0, i3 = 0, b3 = 0;
        BestMove best;
        if (max_k >= 2) gs.eval_2gap(v2, i2, b2, best);
        if (max_k >= 3) gs.eval_3gap(v3, i3, b3, best, deadline, true);
        budget_blocked += b2 + b3;
        if (!best.kind) break;
        Order q = gs.materialize_move(best);
        assert(placed_ok(q));
        State chk;
        chk.build(q);
        assert(chk.C <= B && chk.G - gs.st.G == best.dG && chk.E - gs.st.E == best.dE && chk.C - gs.st.C == best.dC);
        double nv = value_of(chk.G, chk.E, chk.C);
        if (nv <= best_val + 1e-13) break;
        cur_ord = std::move(q);
        best_val = nv;
        if (best.kind == 2) ++moves_2;
        else ++moves_3;
    }

    State fin;
    fin.build(cur_ord);
    assert(placed_ok(cur_ord) && fin.C <= B);
    int changed = 0, distant = 0, far = 0, displaced = 0;
    for (int i = 0; i < n; ++i) {
        displaced += abs(original_pos[cur_ord[i]] - i) > 7;
        if (!i) continue;
        int d = original_pos[cur_ord[i]] - original_pos[cur_ord[i - 1]];
        changed += d != 1;
        distant += abs(d) > 7;
        far += abs(d) > 15;
    }
    stats << setprecision(16) << best_val - base_val << ' ' << elapsed() - begin << ' '
          << passes << ' ' << int_moves << ' ' << moves_2 << ' ' << moves_3 << ' '
          << budget_blocked << ' ' << changed << ' ' << distant << ' ' << far << ' '
          << displaced << ' ' << fin.C << '\n';
    for (int i = 0; i < n; ++i) cout << cur_ord[i] + 1 << (i + 1 < n ? ' ' : '\n');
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
    string mode = argv[2];
    if (mode == "test") {
        run_test(p);
    } else if (mode == "diag") {
        assert(argc == 5);
        run_diag(p, atoi(argv[3]), atoi(argv[4]));
    } else if (mode == "search") {
        assert(argc == 8);
        ofstream stats(argv[7]);
        run_search(p, atoi(argv[3]), atoi(argv[4]), atoi(argv[5]), atof(argv[6]), stats);
        assert(stats);
    }
}
