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

struct LapPassResult {
    bool improved = false;
    bool full_win = false;
    int m = 0;
    double avg_holes = 0;
    double lap_ms = 0;
    int cycles = 0;
    int max_cyc = 0;
    double full_gain = 0;
    double cyc_gain = 0;
    int budget_hits = 0;
    int budget_retries = 0;
    Order best_ord;
    double best_val = -1e300;
};

struct LapSolver {
    vector<uint64_t> anc_set;
    vector<int> topo_depth;
    vector<double> u, v, minv;
    vector<int> p, way, used;

    void prepare() {
        anc_set.assign(size_t(n) * words, 0);
        for (int a = 0; a < n; ++a)
            for (int b = 0; b < n; ++b)
                if (has(reach_set, a, b)) anc_set[size_t(b) * words + (a >> 6)] |= 1ULL << (a & 63);
        topo_depth.assign(n, 0);
        vector<int> deg(n), q;
        for (int a = 0; a < n; ++a) {
            deg[a] = int(pred[a].size());
            if (!deg[a]) q.push_back(a);
        }
        for (size_t k = 0; k < q.size(); ++k) {
            int x = q[k];
            for (int y : succ[x]) {
                topo_depth[y] = max(topo_depth[y], topo_depth[x] + 1);
                if (!--deg[y]) q.push_back(y);
            }
        }
    }

    void solve_lap(int m, const vector<double>& score, const vector<int>& Lh, const vector<int>& Rh,
                   vector<int>& match_out) {
        double max_abs = 1.0;
        for (int i = 0; i < m; ++i) {
            double diag = score[size_t(i) * m + i];
            for (int r = Lh[i]; r <= Rh[i]; ++r)
                max_abs = max(max_abs, fabs(score[size_t(i) * m + r] - diag));
        }
        const double forbid = max(1000.0, 100.0 * max_abs);
        u.assign(m + 1, 0.0);
        v.assign(m + 1, 0.0);
        p.assign(m + 1, 0);
        way.assign(m + 1, 0);
        for (int i = 1; i <= m; ++i) {
            p[0] = i;
            int j0 = 0;
            minv.assign(m + 1, 1e300);
            used.assign(m + 1, 0);
            const int ri = i - 1;
            const double* row_i = &score[size_t(ri) * m];
            const double diag_i = row_i[ri];
            do {
                used[j0] = 1;
                int i0 = p[j0] - 1;
                double delta = 1e300;
                int j1 = 0;
                const double* row0 = &score[size_t(i0) * m];
                const double diag0 = row0[i0];
                const int lo0 = Lh[i0], hi0 = Rh[i0];
                const double u0 = u[i0 + 1];
                for (int j = 1; j <= m; ++j) {
                    if (used[j]) continue;
                    int rj = j - 1;
                    double c = (rj < lo0 || rj > hi0) ? forbid : -(row0[rj] - diag0);
                    double cur = c - u0 - v[j];
                    if (cur < minv[j]) minv[j] = cur, way[j] = j0;
                    if (minv[j] < delta) delta = minv[j], j1 = j;
                }
                for (int j = 0; j <= m; ++j) {
                    if (used[j]) u[p[j]] += delta, v[j] -= delta;
                    else minv[j] -= delta;
                }
                j0 = j1;
            } while (p[j0] != 0);
            do {
                int j1 = way[j0];
                p[j0] = p[j1];
                j0 = j1;
            } while (j0);
            (void)diag_i;
        }
        match_out.assign(m, -1);
        for (int j = 1; j <= m; ++j) match_out[p[j] - 1] = j - 1;
        for (int i = 0; i < m; ++i) assert(Lh[i] <= match_out[i] && match_out[i] <= Rh[i]);
    }

    int select_blocks(const Order& ord, int mode, int parity, Rng& rng, int& blk_len, vector<int>& starts) const {
        blk_len = mode == 2 ? 2 : mode == 3 ? 3 : 1;
        starts.clear();
        vector<char> chosen(n, 0);
        auto can_take = [&](int s) {
            if (s < 0 || s + blk_len > n) return false;
            for (int d = 0; d < blk_len; ++d)
                if (lo[ord[s + d]] == hi[ord[s + d]]) return false;
            int a = max(0, s - 1), b = min(n - 1, s + blk_len);
            for (int k = a; k <= b; ++k)
                if (chosen[k]) return false;
            return true;
        };
        auto take = [&](int s) {
            for (int d = 0; d < blk_len; ++d) chosen[s + d] = 1;
            starts.push_back(s);
        };
        vector<int> cand;
        cand.reserve(n);
        if (mode == 0) {
            for (int s = 0; s < n; ++s)
                if (lo[ord[s]] < hi[ord[s]] && (topo_depth[ord[s]] & 1) == parity) cand.push_back(s);
            for (int i = int(cand.size()) - 1; i > 0; --i) swap(cand[i], cand[rng.below(i + 1)]);
            for (int s : cand)
                if (can_take(s)) take(s);
            if (int(starts.size()) < 20) {
                cand.clear();
                for (int s = 0; s < n; ++s)
                    if (lo[ord[s]] < hi[ord[s]]) cand.push_back(s);
                for (int i = int(cand.size()) - 1; i > 0; --i) swap(cand[i], cand[rng.below(i + 1)]);
                for (int s : cand)
                    if (can_take(s)) take(s);
            }
        } else {
            for (int s = 0; s + blk_len <= n; ++s) cand.push_back(s);
            for (int i = int(cand.size()) - 1; i > 0; --i) swap(cand[i], cand[rng.below(i + 1)]);
            for (int s : cand)
                if (can_take(s)) take(s);
        }
        sort(starts.begin(), starts.end());
        return int(starts.size());
    }

    void build_intervals(const State& st, int blk_len, const vector<int>& starts, Rng& rng,
                         vector<int>& Lh, vector<int>& Rh) const {
        const int m = int(starts.size());
        vector<char> is_mov_slot(n, 0);
        for (int s : starts)
            for (int d = 0; d < blk_len; ++d) is_mov_slot[s + d] = 1;
        vector<uint64_t> fixed_bits(words, 0);
        for (int p = 0; p < n; ++p)
            if (!is_mov_slot[p]) fixed_bits[st.ord[p] >> 6] |= 1ULL << (st.ord[p] & 63);
        Lh.resize(m);
        Rh.resize(m);
        for (int i = 0; i < m; ++i) {
            int s = starts[i];
            int slo = 0, shi = n - blk_len;
            for (int d = 0; d < blk_len; ++d) {
                int a = st.ord[s + d];
                slo = max(slo, lo[a] - d);
                shi = min(shi, hi[a] - d);
                const uint64_t* ap = &anc_set[size_t(a) * words];
                const uint64_t* dp = &reach_set[size_t(a) * words];
                for (int w = 0; w < words; ++w) {
                    uint64_t mb = ap[w] & fixed_bits[w];
                    for (; mb; mb &= mb - 1) {
                        int u = w * 64 + countr_zero(mb);
                        slo = max(slo, st.pos[u] + 1);
                    }
                    uint64_t mf = dp[w] & fixed_bits[w];
                    for (; mf; mf &= mf - 1) {
                        int u = w * 64 + countr_zero(mf);
                        shi = min(shi, st.pos[u] - blk_len);
                    }
                }
            }
            int lidx = int(lower_bound(starts.begin(), starts.end(), slo) - starts.begin());
            int ridx = int(upper_bound(starts.begin(), starts.end(), shi) - starts.begin()) - 1;
            Lh[i] = lidx;
            Rh[i] = ridx;
            assert(Lh[i] <= i && i <= Rh[i]);
        }
        for (int i = 0; i < m; ++i) {
            int si = starts[i];
            for (int j = i + 1; j < m; ++j) {
                int sj = starts[j];
                bool prec = false;
                for (int da = 0; da < blk_len && !prec; ++da)
                    for (int db = 0; db < blk_len && !prec; ++db)
                        if (has(reach_set, st.ord[si + da], st.ord[sj + db])) prec = true;
                if (!prec) continue;
                if (Rh[i] >= Lh[j]) {
                    int c_lo = max(i, Lh[j] - 1);
                    int c_hi = min(j - 1, Rh[i]);
                    assert(c_lo <= c_hi);
                    int c = c_lo + rng.below(c_hi - c_lo + 1);
                    Rh[i] = min(Rh[i], c);
                    Lh[j] = max(Lh[j], c + 1);
                }
            }
        }
    }

    Order apply_match(const Order& base_ord, int blk_len, const vector<int>& starts, const vector<int>& match) const {
        Order q = base_ord;
        const int m = int(starts.size());
        for (int i = 0; i < m; ++i) {
            int src = starts[i], dst = starts[match[i]];
            if (src == dst) continue;
            for (int d = 0; d < blk_len; ++d) q[dst + d] = base_ord[src + d];
        }
        return q;
    }

    Order apply_cycle(const Order& base_ord, int blk_len, const vector<int>& starts, const vector<int>& cyc) const {
        Order q = base_ord;
        const int len = int(cyc.size());
        for (int t = 0; t < len; ++t) {
            int i = cyc[t], r = cyc[(t + 1) % len];
            int src = starts[i], dst = starts[r];
            for (int d = 0; d < blk_len; ++d) q[dst + d] = base_ord[src + d];
        }
        return q;
    }

    LapPassResult run_pass(const State& st, int mode, int parity, int fw_steps, Rng& rng,
                           double cost_weight, double deadline, bool check_time) {
        LapPassResult res;
        res.best_ord = st.ord;
        const double cur = value_of(st.G, st.E, st.C);
        res.best_val = cur;
        int blk_len = 1;
        vector<int> starts, Lh, Rh;
        const int m = select_blocks(st.ord, mode, parity, rng, blk_len, starts);
        res.m = m;
        if (m < 2) return res;
        build_intervals(st, blk_len, starts, rng, Lh, Rh);
        double hsum = 0;
        for (int i = 0; i < m; ++i) hsum += double(Rh[i] - Lh[i] + 1);
        res.avg_holes = hsum / m;

        const double lambda = 1.0 / max(1LL, Q_SUM + st.G);
        const double inv_b = cost_weight / double(B);
        auto arc_w = [&](int a, int b) {
            return a < 0 || b < 0 ? 0.0 : lambda * double(S[a * n + b]) - 2e-6 * double(R[a * n + b]);
        };

        vector<ll> blk_O(m, 0), blk_P(m, 0);
        vector<int> head(m), tail(m), left_nb(m), right_nb(m);
        vector<ll> O_fix_before(m, 0), P_fix_after(m, 0);
        vector<char> is_mov(n, 0);
        for (int i = 0; i < m; ++i) {
            int s = starts[i];
            head[i] = st.ord[s];
            tail[i] = st.ord[s + blk_len - 1];
            left_nb[i] = s > 0 ? st.ord[s - 1] : -1;
            right_nb[i] = s + blk_len < n ? st.ord[s + blk_len] : -1;
            for (int d = 0; d < blk_len; ++d) {
                is_mov[s + d] = 1;
                blk_O[i] += O[st.ord[s + d]];
                blk_P[i] += pin[st.ord[s + d]];
            }
        }
        ll run_o = 0;
        int cur_r = 0;
        for (int p = 0; p < n; ++p) {
            if (cur_r < m && p == starts[cur_r]) O_fix_before[cur_r++] = run_o;
            if (!is_mov[p]) run_o += O[st.ord[p]];
        }
        ll run_p = 0;
        cur_r = m - 1;
        for (int p = n - 1; p >= 0; --p) {
            if (cur_r >= 0 && p == starts[cur_r] + blk_len - 1) P_fix_after[cur_r--] = run_p;
            if (!is_mov[p]) run_p += pin[st.ord[p]];
        }

        vector<double> A(size_t(m) * m, 0.0), F(size_t(m) * m, 0.0), M(size_t(m) * m, 0.0);
        for (int i = 0; i < m; ++i) {
            for (int r = Lh[i]; r <= Rh[i]; ++r) {
                A[size_t(i) * m + r] = arc_w(left_nb[r], head[i]) + arc_w(tail[i], right_nb[r]);
                F[size_t(i) * m + r] = -(double(blk_P[i]) * double(O_fix_before[r]) + double(blk_O[i]) * double(P_fix_after[r])) * inv_b;
            }
        }

        vector<double> xo(m), xp(m), yo(m), yp(m), T_mov(m), P_mov(m), do_vec(m), dp_vec(m);
        double lin_X = 0.0;
        for (int i = 0; i < m; ++i) {
            xo[i] = double(blk_O[i]);
            xp[i] = double(blk_P[i]);
            lin_X += A[size_t(i) * m + i] + F[size_t(i) * m + i];
        }

        vector<int> match(m), prev_match(m, -1);
        auto build_M = [&](double mu) {
            double acc = 0.0;
            for (int r = 0; r < m; ++r) T_mov[r] = acc, acc += xo[r];
            acc = 0.0;
            for (int r = m - 1; r >= 0; --r) P_mov[r] = acc, acc += xp[r];
            for (int i = 0; i < m; ++i) {
                const double pi = double(blk_P[i]) * inv_b;
                const double oi = double(blk_O[i]) * inv_b;
                for (int r = Lh[i]; r <= Rh[i]; ++r) {
                    const size_t idx = size_t(i) * m + r;
                    M[idx] = A[idx] + mu * (F[idx] - (pi * T_mov[r] + oi * P_mov[r]));
                }
            }
        };

        auto eval_matching = [&](const vector<int>& mt, bool is_first_step) {
            bool ident = true;
            for (int i = 0; i < m; ++i)
                if (mt[i] != i) { ident = false; break; }
            if (ident) return false;
            Order q = apply_match(st.ord, blk_len, starts, mt);
            State chk;
            chk.build(q);
            assert(placed_ok(q));
            bool over_budget = chk.C > B;
            double v_full = value_of(chk.G, chk.E, chk.C);
            if (!over_budget && v_full > res.best_val + 1e-13) {
                res.best_val = v_full;
                res.best_ord = std::move(q);
                res.improved = true;
                res.full_win = true;
            }
            if (is_first_step) {
                if (over_budget) res.budget_hits = 1;
                if (!over_budget && v_full > cur) res.full_gain = v_full - cur;
            }
            vector<char> seen(m, 0);
            vector<vector<int>> cycs;
            for (int i = 0; i < m; ++i) {
                if (seen[i] || mt[i] == i) continue;
                vector<int> cyc;
                int x = i;
                while (!seen[x]) {
                    seen[x] = 1;
                    cyc.push_back(x);
                    x = mt[x];
                }
                if (cyc.size() >= 2) cycs.push_back(std::move(cyc));
            }
            if (is_first_step) {
                res.cycles = int(cycs.size());
                for (const auto& c : cycs) res.max_cyc = max(res.max_cyc, int(c.size()));
            }
            if (cycs.size() >= 2 || over_budget || (!over_budget && v_full <= cur)) {
                vector<pair<double, int>> good;
                for (int ci = 0; ci < int(cycs.size()); ++ci) {
                    Order cq = apply_cycle(st.ord, blk_len, starts, cycs[ci]);
                    State cs;
                    cs.build(cq);
                    if (cs.C <= B) {
                        double cv = value_of(cs.G, cs.E, cs.C);
                        if (cv > cur + 1e-13) good.emplace_back(-(cv - cur), ci);
                    }
                }
                if (!good.empty()) {
                    sort(good.begin(), good.end());
                    Order acc_ord = st.ord;
                    double acc_val = cur;
                    bool any_applied = false;
                    for (auto [neg, ci] : good) {
                        Order try_ord = acc_ord;
                        const auto& cyc = cycs[ci];
                        const int clen = int(cyc.size());
                        for (int t = 0; t < clen; ++t) {
                            int src = starts[cyc[t]], dst = starts[cyc[(t + 1) % clen]];
                            for (int d = 0; d < blk_len; ++d) try_ord[dst + d] = acc_ord[src + d];
                        }
                        State ts;
                        ts.build(try_ord);
                        if (ts.C <= B) {
                            double tv = value_of(ts.G, ts.E, ts.C);
                            if (tv > acc_val + 1e-13) {
                                acc_ord = std::move(try_ord);
                                acc_val = tv;
                                any_applied = true;
                            }
                        }
                        (void)neg;
                    }
                    if (any_applied) {
                        if (is_first_step) res.cyc_gain = acc_val - cur;
                        if (acc_val > res.best_val + 1e-13) {
                            res.best_val = acc_val;
                            res.best_ord = std::move(acc_ord);
                            res.improved = true;
                            res.full_win = false;
                        }
                    }
                }
            }
            return over_budget && v_full > cur + 1e-13;
        };

        double lap_begin = elapsed();
        for (int step = 0; step < fw_steps; ++step) {
            if (check_time && elapsed() >= deadline) break;
            build_M(1.0);
            solve_lap(m, M, Lh, Rh, match);
            bool ident = true;
            for (int i = 0; i < m; ++i)
                if (match[i] != i) { ident = false; break; }
            if (ident || match == prev_match) break;
            prev_match = match;
            bool need_retry = eval_matching(match, step == 0);
            if (need_retry) {
                for (double mu : {2.0, 4.0}) {
                    if (check_time && elapsed() >= deadline) break;
                    ++res.budget_retries;
                    build_M(mu);
                    vector<int> mt2;
                    solve_lap(m, M, Lh, Rh, mt2);
                    if (!eval_matching(mt2, false)) break;
                }
                build_M(1.0);
            }
            if (step + 1 >= fw_steps) break;
            fill(yo.begin(), yo.end(), 0.0);
            fill(yp.begin(), yp.end(), 0.0);
            double lin_Y = 0.0;
            for (int i = 0; i < m; ++i) {
                int r = match[i];
                yo[r] = double(blk_O[i]);
                yp[r] = double(blk_P[i]);
                lin_Y += A[size_t(i) * m + r] + F[size_t(i) * m + r];
            }
            double grad_term = 0.0, pre_do = 0.0, qsum = 0.0;
            for (int r = 0; r < m; ++r) {
                do_vec[r] = yo[r] - xo[r];
                dp_vec[r] = yp[r] - xp[r];
                grad_term += do_vec[r] * P_mov[r] + dp_vec[r] * T_mov[r];
                qsum += pre_do * dp_vec[r];
                pre_do += do_vec[r];
            }
            double c1 = (lin_Y - lin_X) - grad_term * inv_b;
            double c2 = qsum * inv_b;
            auto obj_d = [&](double a) { return c1 * a - c2 * a * a; };
            double alpha = 0.0, best_d = 0.0;
            if (obj_d(1.0) > best_d) best_d = obj_d(1.0), alpha = 1.0;
            if (c2 > 1e-15) {
                double a_star = clamp(c1 / (2.0 * c2), 0.0, 1.0);
                if (obj_d(a_star) > best_d) best_d = obj_d(a_star), alpha = a_star;
            }
            if (alpha <= 1e-6) break;
            for (int r = 0; r < m; ++r) xo[r] += alpha * do_vec[r], xp[r] += alpha * dp_vec[r];
            lin_X += alpha * (lin_Y - lin_X);
        }
        res.lap_ms = 1000.0 * (elapsed() - lap_begin);
        return res;
    }
};

void run_test(const Order& start) {
    State st;
    st.build(start);
    LapSolver ls;
    ls.prepare();
    Rng rng;
    if (n <= 8) {
        for (int mode = 0; mode < 4; ++mode) {
            int blk_len = 1;
            vector<int> starts, Lh, Rh;
            int m = ls.select_blocks(st.ord, mode, mode & 1, rng, blk_len, starts);
            if (m < 2) continue;
            ls.build_intervals(st, blk_len, starts, rng, Lh, Rh);
            for (int i = 0; i < m; ++i) {
                assert(Lh[i] <= i && i <= Rh[i]);
                for (int j = i + 1; j < m; ++j)
                    for (int da = 0; da < blk_len; ++da)
                        for (int db = 0; db < blk_len; ++db)
                            if (has(reach_set, st.ord[starts[i] + da], st.ord[starts[j] + db]))
                                assert(Rh[i] < Lh[j]);
            }
            const double lambda = 1.0 / max(1LL, Q_SUM + st.G);
            const double inv_b = 1.0 / double(B);
            auto arc_w = [&](int a, int b) {
                return a < 0 || b < 0 ? 0.0 : lambda * double(S[a * n + b]) - 2e-6 * double(R[a * n + b]);
            };
            vector<ll> blk_O(m, 0), blk_P(m, 0), O_fix_before(m, 0), P_fix_after(m, 0);
            vector<int> head(m), tail(m), left_nb(m), right_nb(m);
            vector<char> is_mov(n, 0);
            for (int i = 0; i < m; ++i) {
                int s = starts[i];
                head[i] = st.ord[s];
                tail[i] = st.ord[s + blk_len - 1];
                left_nb[i] = s > 0 ? st.ord[s - 1] : -1;
                right_nb[i] = s + blk_len < n ? st.ord[s + blk_len] : -1;
                for (int d = 0; d < blk_len; ++d) {
                    is_mov[s + d] = 1;
                    blk_O[i] += O[st.ord[s + d]];
                    blk_P[i] += pin[st.ord[s + d]];
                }
            }
            ll ro = 0; int cr = 0;
            for (int p = 0; p < n; ++p) {
                if (cr < m && p == starts[cr]) O_fix_before[cr++] = ro;
                if (!is_mov[p]) ro += O[st.ord[p]];
            }
            ll rp = 0; cr = m - 1;
            for (int p = n - 1; p >= 0; --p) {
                if (cr >= 0 && p == starts[cr] + blk_len - 1) P_fix_after[cr--] = rp;
                if (!is_mov[p]) rp += pin[st.ord[p]];
            }
            vector<double> AF(size_t(m) * m, 0.0);
            double af_id = 0.0;
            for (int i = 0; i < m; ++i) {
                for (int r = Lh[i]; r <= Rh[i]; ++r) {
                    AF[size_t(i) * m + r] = arc_w(left_nb[r], head[i]) + arc_w(tail[i], right_nb[r])
                        - (double(blk_P[i]) * double(O_fix_before[r]) + double(blk_O[i]) * double(P_fix_after[r])) * inv_b;
                }
                af_id += AF[size_t(i) * m + i];
            }
            vector<int> mt;
            ls.solve_lap(m, AF, Lh, Rh, mt);
            double lap_val = 0.0;
            for (int i = 0; i < m; ++i) lap_val += AF[size_t(i) * m + mt[i]];
            if (m <= 7) {
                vector<int> perm(m);
                iota(perm.begin(), perm.end(), 0);
                double opt = -1e300;
                do {
                    bool ok = true;
                    double v = 0.0;
                    for (int i = 0; i < m; ++i) {
                        if (perm[i] < Lh[i] || perm[i] > Rh[i]) { ok = false; break; }
                        v += AF[size_t(i) * m + perm[i]];
                    }
                    if (ok) opt = max(opt, v);
                } while (next_permutation(perm.begin(), perm.end()));
                assert(fabs(lap_val - opt) < 1e-9);
            }
            Order q = ls.apply_match(st.ord, blk_len, starts, mt);
            assert(placed_ok(q));
            State chk;
            chk.build(q);
            ll dmm_id = 0, dmm_q = 0;
            for (int a = 0; a < m; ++a)
                for (int b = a + 1; b < m; ++b) dmm_id += blk_O[a] * blk_P[b];
            vector<ll> yo(m), yp(m);
            for (int i = 0; i < m; ++i) yo[mt[i]] = blk_O[i], yp[mt[i]] = blk_P[i];
            for (int a = 0; a < m; ++a)
                for (int b = a + 1; b < m; ++b) dmm_q += yo[a] * yp[b];
            double pred = lap_val - af_id - double(dmm_q - dmm_id) * inv_b;
            double actual = lambda * double(chk.G - st.G) - 2e-6 * double(chk.E - st.E) - double(chk.C - st.C) * inv_b;
            assert(fabs(pred - actual) < 1e-9);

            vector<double> xo(m), xp(m), do_v(m), dp_v(m), tm(m), pm(m);
            for (int i = 0; i < m; ++i) xo[i] = double(blk_O[i]), xp[i] = double(blk_P[i]);
            double acc = 0.0;
            for (int r = 0; r < m; ++r) tm[r] = acc, acc += xo[r];
            acc = 0.0;
            for (int r = m - 1; r >= 0; --r) pm[r] = acc, acc += xp[r];
            double grad = 0.0, pre_do = 0.0, qsum = 0.0;
            for (int r = 0; r < m; ++r) {
                do_v[r] = double(yo[r]) - xo[r];
                dp_v[r] = double(yp[r]) - xp[r];
                grad += do_v[r] * pm[r] + dp_v[r] * tm[r];
                qsum += pre_do * dp_v[r];
                pre_do += do_v[r];
            }
            for (double alpha : {0.0, 0.3, 0.7, 1.0}) {
                double direct = 0.0;
                for (int a = 0; a < m; ++a)
                    for (int b = a + 1; b < m; ++b)
                        direct += (xo[a] + alpha * do_v[a]) * (xp[b] + alpha * dp_v[b]);
                double formula = double(dmm_id) + alpha * grad + alpha * alpha * qsum;
                assert(fabs(direct - formula) < 1e-6 * max(1.0, fabs(direct)));
            }

            LapPassResult res = ls.run_pass(st, mode, mode & 1, 5, rng, 1.0, 1e18, false);
            assert(placed_ok(res.best_ord) && cost_of(res.best_ord) <= B);
        }
    } else {
        for (int t = 0; t < 10; ++t) {
            int mode = t % 4;
            LapPassResult res = ls.run_pass(st, mode, t & 1, 5, rng, 1.0, 1e18, false);
            assert(placed_ok(res.best_ord) && cost_of(res.best_ord) <= B);
            if (res.improved) st.build(res.best_ord);
        }
    }
}

void run_diag(const Order& start) {
    State st;
    st.build(start);
    LapSolver ls;
    ls.prepare();
    Rng rng;
    int modes[5] = {0, 0, 1, 2, 3};
    int pars[5] = {0, 1, 0, 0, 0};
    for (int k = 0; k < 5; ++k) {
        LapPassResult r = ls.run_pass(st, modes[k], pars[k], 5, rng, 1.0, 1e18, false);
        cout << k << ' ' << n << ' ' << r.m << ' ' << setprecision(6) << r.avg_holes << ' '
             << r.lap_ms << ' ' << r.cycles << ' ' << r.max_cyc << ' '
             << setprecision(10) << r.full_gain << ' ' << r.cyc_gain << ' ' << r.budget_hits << '\n';
    }
}

void run_post(const Order& start, double seconds, ostream& stats) {
    double begin = elapsed();
    double deadline = begin + seconds;
    State st;
    st.build(start);
    const Order original_pos = st.pos;
    const double base_val = value_of(st.G, st.E, st.C);
    double best_val = base_val;
    LapSolver ls;
    ls.prepare();
    Rng rng;
    int modes[5] = {0, 0, 1, 2, 3};
    int pars[5] = {0, 1, 0, 0, 0};
    int passes = 0, wins = 0, full_wins = 0, cyc_wins = 0, retries = 0, dry = 0;
    double sum_m = 0;
    while (elapsed() < deadline && dry < 80) {
        int idx = passes % 5;
        LapPassResult r = ls.run_pass(st, modes[idx], pars[idx], 5, rng, 1.0, deadline, true);
        ++passes;
        sum_m += r.m;
        retries += r.budget_retries;
        if (r.improved && r.best_val > best_val + 1e-13) {
            best_val = r.best_val;
            st.build(r.best_ord);
            assert(placed_ok(st.ord) && st.C <= B);
            ++wins;
            if (r.full_win) ++full_wins;
            else ++cyc_wins;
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
    stats << setprecision(16) << best_val - base_val << ' ' << elapsed() - begin << ' '
          << passes << ' ' << wins << ' ' << full_wins << ' ' << cyc_wins << ' '
          << retries << ' ' << (passes ? sum_m / passes : 0.0) << ' '
          << changed << ' ' << distant << ' ' << far << ' ' << displaced << ' ' << st.C << '\n';
    for (int i = 0; i < n; ++i) cout << st.ord[i] + 1 << (i + 1 < n ? ' ' : '\n');
}

vector<int> hybrid_anneal(const vector<int>& start, LapSolver& ls, double until, double hot) {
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
    double next_lap = 0.20, lap_used = 0.0, lap_budget = 0.15 * span;
    int lap_modes[4] = {0, 0, 1, 2};
    int lap_pars[4] = {0, 1, 0, 0};
    auto lap_burst = [&](double cap_s) {
        if (n < 20 || lap_used >= lap_budget) return;
        double b0 = elapsed();
        double dl = min(until, b0 + min(cap_s, lap_budget - lap_used));
        for (int k = 0; k < 4 && elapsed() < dl; ++k) {
            LapPassResult r = ls.run_pass(st, lap_modes[k], lap_pars[k], 5, rng, weight, dl, true);
            if (r.improved && r.best_val > cur + 1e-13) {
                st.build(r.best_ord);
                cur = value_of(st.G, st.E, st.C);
                inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
                save(0);
            }
        }
        lap_used += elapsed() - b0;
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
            if (n >= 20 && frac >= next_lap && lap_used < lap_budget) {
                lap_burst(0.06 * span);
                next_lap += 0.08;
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
        for (int k = 0; k < 4 && elapsed() < until; ++k) {
            LapPassResult r = ls.run_pass(st, lap_modes[k], lap_pars[k], 5, rng, 1.0, until, true);
            if (r.improved && r.best_val > best_value + 1e-13) {
                best_value = r.best_val;
                best = r.best_ord;
                st.build(best);
            }
        }
    }
    return best;
}

vector<int> hybrid_two_stages(const vector<int>& start, LapSolver& ls) {
    if (!only_pins()) return hybrid_anneal(start, ls, TIME_LIMIT, HOT);
    const vector<int> true_lo = lo, true_hi = hi;
    lo.assign(n, 0), hi.assign(n, n - 1);
    build_arc_ok();
    const vector<int> first = hybrid_anneal(start, ls, elapsed() + STAGE_SHARE / 100.0 * (TIME_LIMIT - elapsed()), HOT);
    lo = true_lo, hi = true_hi;
    build_arc_ok();
    vector<int> rank(n);
    for (int k = 0; k < n; ++k) rank[first[k]] = k;
    vector<int> back = build_order(rank);
    if (placed_ok(back) && cost_of(back) > B) back = cheapen(back, elapsed() + CHEAPEN_FIRST * TIME_LIMIT, 1);
    return placed_ok(back) && cost_of(back) <= B ? hybrid_anneal(back, ls, TIME_LIMIT, HOT2) : hybrid_anneal(start, ls, TIME_LIMIT, HOT);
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
        LapSolver ls;
        ls.prepare();
        const double end = TIME_LIMIT;
        if (slow) TIME_LIMIT -= 0.07 * max(0.0, end - elapsed());
        order = STAGE_SHARE ? hybrid_two_stages(order, ls) : hybrid_anneal(order, ls, TIME_LIMIT, HOT);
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
