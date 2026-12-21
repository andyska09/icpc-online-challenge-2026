#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main solver_main
#include SOLVER
#undef main
#pragma GCC diagnostic pop

#include <cstring>

#ifdef PACKED_SOLVER
int& LIST_SIZE = LS;
vi &next_of = nof, &prev_of = pof, &next_count = ncnt, &prev_count = pcnt;
bool swap_valid(const State& st, int i, int j) { return sw_ok(st, i, j); }
bool block_valid(const State& st, int i, int j, int k) { return bk_ok(st, i, j, k); }
Delta swap_change(const State& st, int i, int j) { return sw_d(st, i, j); }
Delta block_change(const State& st, int i, int j, int k) { return bk_d(st, i, j, k); }
void build_lists(const State& st) { build_lists_pos(st, false); }
double value_of(ll g, ll e, ll c) { return val_of(g, e, c); }
bool best_move_at(const State& st, int t, double ib, const vector<pair<int, int>>& keep, Move& m) {
    return best_mv(st, t, ib, keep, m);
}
bool chain_move(State& st, int t, double target, double ib) { return chain_mv(st, t, target, ib); }
void apply_block(State& st, int i, int j, int k, Delta d, int sign) {
    rotb(st.ord, i, j, k);
    st.refresh(i, k);
    st.G += sign * d.g, st.E += sign * d.e, st.C += sign * d.c;
}
#endif

vector<int> orig_lo, orig_hi;
vector<pair<int, int>> edges;

vector<int> load(const char* path) {
    if (!freopen(path, "r", stdin)) fprintf(stderr, "cannot open %s\n", path), exit(2);
    read_input();
    orig_lo = lo, orig_hi = hi;
#ifdef PACKED_SOLVER
    glo = lo, ghi = hi;
    dseg.resize(n), din.resize(n);
    all_full = true, drag_on = false;
    for (int a = 0; a < n; ++a) all_full &= is_full(a), drag_on |= !succ[a].empty();
#endif
    edges.clear();
    for (int u = 0; u < n; ++u)
        for (int v : succ[u]) edges.push_back({u, v});
    tighten();
    vector<int> order = build_order();
#ifdef PACKED_SOLVER
    if (cost_of(order) > B) order = repair(order, elapsed() + 0.05);
#else
    if (cost_of(order) > B) order = repair(order);
#endif
    reduce_edges();
    Q_SUM = 0;
    for (ll q : Q) Q_SUM += q;
    LIST_SIZE = 8;
    return order;
}

bool valid(const vector<int>& order) {
    vector<int> at(n, -1);
    for (int k = 0; k < n; ++k) {
        const int a = order[k];
        if (at[a] >= 0 || k < orig_lo[a] || k > orig_hi[a]) return false;
        at[a] = k;
    }
    for (auto [u, v] : edges)
        if (at[u] >= at[v]) return false;
    return true;
}

Delta full(const vector<int>& order) {
    Delta f{0, 0, 0};
    ll tokens = L0;
    for (int k = 0; k < n; ++k) {
        const int a = order[k];
        f.c += pin[a] * tokens + pout[a] * O[a];
        tokens += O[a];
#ifdef PACKED_SOLVER
        if (k + 1 < n) {
            uint32_t arc = SR[a * n + order[k + 1]];
            f.g += arc % 131072, f.e += arc / 131072;
        }
#else
        if (k + 1 < n) f.g += S[a * n + order[k + 1]], f.e += R[a * n + order[k + 1]];
#endif
    }
    return f;
}

bool same(const State& a, const State& b) {
#ifdef PACKED_SOLVER
    bool ok = a.ord == b.ord && a.pos == b.pos && a.po == b.po && a.pp == b.pp && a.G == b.G && a.E == b.E && a.C == b.C;
    for (int s = 0; s < MAX_RUN; ++s)
        ok = ok && a.slo[s] == b.slo[s] && a.shi[s] == b.shi[s] && a.alo[s] == b.alo[s] && a.ahi[s] == b.ahi[s];
#else
    bool ok = a.ord == b.ord && a.pos == b.pos && a.pre_o == b.pre_o && a.pre_p == b.pre_p && a.G == b.G && a.E == b.E && a.C == b.C;
    for (int s = 0; s < MAX_RUN; ++s) ok = ok && a.stuck_lo[s] == b.stuck_lo[s] && a.stuck_hi[s] == b.stuck_hi[s];
#endif
    return ok;
}

struct Counts {
    ll moves[5] = {}, applied = 0, wrong_delta = 0, wrong_state = 0, wrong_accept[5] = {}, wrong_reject[5] = {};
    ll ranges = 0, starts = 0, outside = 0, wrong_in = 0, wrong_out = 0, not_around = 0, width = 0, room = 0;
    ll bad_start = 0, bad_anneal = 0;
    int shown = 0;
    void show(const char* what, const char* path, int i, int j, int k) {
        if (shown++ < 20) fprintf(stderr, "%s: %s n=%d at %d %d %d\n", what, path, n, i, j, k);
    }
};

const char* KIND_NAME[] = {"run in range", "swap path", "any swap", "list move", "any block"};

void check_range(const State& st, int i, int len, Counts& c, const char* path) {
    int first, last;
    run_range(st, i, len, first, last);
    ++c.ranges, c.width += last - first, c.room += n - len;
    if (first > i || last < i) ++c.not_around, c.show("range does not hold its start", path, i, first, last);
    auto moved = [&](int t) {
        vector<int> o = st.ord;
        if (t < i) rotate(o.begin() + t, o.begin() + i, o.begin() + i + len);
        else rotate(o.begin() + i, o.begin() + i + len, o.begin() + t + len);
        return o;
    };
    for (int t = max(first, 0); t <= min(last, n - len); ++t, ++c.starts)
        if (!valid(moved(t))) ++c.wrong_in, c.show("invalid start inside the range", path, i, len, t);
    for (int t : {first - 1, last + 1}) {
        ++c.outside;
        if (t >= 0 && t <= n - len && valid(moved(t))) ++c.wrong_out, c.show("valid start outside the range", path, i, len, t);
    }
}

bool draw(const State& st, mt19937_64& g, int kind, int& i, int& j, int& k, bool& claimed) {
    auto below = [&](int m) { return int(g() % uint64_t(m)); };
    const uint64_t r = g();
    k = -1;
    if (kind == 0) {
        const int len = 1 + below(3);
        if (len >= n) return false;
        const int from = below(n - len + 1);
        int first, last;
        run_range(st, from, len, first, last);
        if ((r >> 32) & 1) first = max(first, from - 16), last = min(last, from + 16);
        if (first >= last) return false;
        int to = first + below(last - first);
        if (to >= from) ++to;
        if (to > from) i = from, j = from + len - 1, k = to + len - 1;
        else i = to, j = from - 1, k = from + len - 1;
        claimed = true;
        return true;
    }
    if (kind == 1 || kind == 2) {
        i = below(n);
        const int x = st.ord[i];
        int first = lo[x], last = hi[x];
        for (int p : pred[x]) first = max(first, st.pos[p] + 1);
        for (int s : succ[x]) last = min(last, st.pos[s] - 1);
        if (kind == 1) {
            if ((r >> 32) & 1) first = max(first, i - 16), last = min(last, i + 16);
            if (first >= last) return false;
            j = first + below(last - first);
            if (j >= i) ++j;
        } else {
            j = below(n);
            if (j == i) return false;
        }
        claimed = j >= first && j <= last && lo[st.ord[j]] <= i && hi[st.ord[j]] >= i;
        if (i > j) swap(i, j);
        claimed = claimed && swap_valid(st, i, j);
        return true;
    }
    if (kind == 3) {
        const int a = below(n);
        if (!next_count[a]) return false;
        const int b = next_of[size_t(a) * LIST_SIZE + int(((r >> 24) & 255) * next_count[a] >> 8)];
        const int pa = st.pos[a], pb = st.pos[b];
        if (pb == pa + 1) return false;
        const int len = 1 + int((r >> 32) % 3);
        const bool second = (r >> 34) & 1, side = (r >> 35) & 1, which = (r >> 36) & 1;
        const int pick = int((r >> 40) & 255);
        auto leader = [&](int x) { return prev_count[x] ? st.pos[prev_of[size_t(x) * LIST_SIZE + (pick * prev_count[x] >> 8)]] : -9; };
        auto follower = [&](int x) { return next_count[x] ? st.pos[next_of[size_t(x) * LIST_SIZE + (pick * next_count[x] >> 8)]] : -9; };
        if (pb > pa) {
            if (side) {
                i = pa + 1, j = pb - 1;
                k = !second ? pb + len - 1 : which ? leader(st.ord[i]) : follower(st.ord[j]) - 1;
                if (k < pb || k >= n) return false;
            } else {
                j = pa, k = pb - 1;
                i = !second ? pa - len + 1 : which ? leader(st.ord[j + 1]) + 1 : follower(st.ord[k]);
                if (i < 0 || i > pa) return false;
            }
        } else {
            i = pb, k = pa;
            if (!second) j = side ? pb + len - 1 : pa - len;
            else if (which) j = i > 0 ? follower(st.ord[i - 1]) - 1 : -1;
            else j = k + 1 < n ? leader(st.ord[k + 1]) : -1;
            if (j < pb || j >= pa) return false;
        }
        claimed = block_valid(st, i, j, k);
        return true;
    }
    auto spot = [&] { return below(4) == 0 ? (below(2) ? 0 : n - 1) : below(n); };
    i = spot(), k = spot();
    if (i > k) swap(i, k);
    if (i == k) return false;
    j = i + below(k - i);
    claimed = block_valid(st, i, j, k);
    return true;
}

void walk(State& st, ll steps, mt19937_64& g, ll range_every, Counts& c, const char* path) {
    for (ll t = 0; t < steps; ++t) {
        if (t % range_every == 0) {
            const int len = 1 + int(t / range_every % 3);
            if (len < n) check_range(st, int(g() % uint64_t(n - len + 1)), len, c, path);
        }
        const int kind = int(g() % 10);
        const int type = kind < 3 ? 0 : kind < 5 ? 1 : kind < 6 ? 2 : kind < 9 ? 3 : 4;
        int i, j, k;
        bool claimed;
        if (!draw(st, g, type, i, j, k, claimed)) continue;
        ++c.moves[type];
        vector<int> next = st.ord;
        Delta d;
        if (k < 0) swap(next[i], next[j]), d = swap_change(st, i, j);
        else rotate(next.begin() + i, next.begin() + j + 1, next.begin() + k + 1), d = block_change(st, i, j, k);
        const Delta now = full(st.ord), after = full(next);
        if (d.g != after.g - now.g || d.e != after.e - now.e || d.c != after.c - now.c) ++c.wrong_delta, c.show("change", path, i, j, k);
        const bool truth = valid(next);
        if (claimed && !truth) ++c.wrong_accept[type], c.show(KIND_NAME[type], path, i, j, k);
        if (!claimed && truth) ++c.wrong_reject[type];
        if (!truth) continue;
        if (k < 0) swap(st.ord[i], st.ord[j]), st.refresh(i, j);
        else rotate(st.ord.begin() + i, st.ord.begin() + j + 1, st.ord.begin() + k + 1), st.refresh(i, k);
        st.G += d.g, st.E += d.e, st.C += d.c;
        ++c.applied;
        State fresh;
        fresh.build(next);
        if (!same(st, fresh)) ++c.wrong_state, c.show("state", path, i, j, k);
    }
}

int check_walk(ll steps, unsigned seed, int files, char** paths) {
    Counts c;
    for (int f = 0; f < files; ++f) {
        vector<int> order = load(paths[f]);
        if (n < 2) continue;
        if (!valid(order)) {
            ++c.bad_start, fprintf(stderr, "first order not valid: %s\n", paths[f]);
            continue;
        }
        mt19937_64 g(seed + f);
        const ll m = ll(edges.size());
        const ll ranges = clamp<ll>(40000000 / (ll(n) * (n + m)), 6, 300);
        LIST_SIZE = min(LIST_SIZE, n - 1);
        build_penalty();
        State st;
        st.build(order);
        build_lists(st);
        walk(st, steps, g, max<ll>(1, steps / ranges), c, paths[f]);
        TIME_LIMIT = elapsed() + 0.05;
        const bool fits = cost_of(order) <= B;
#ifdef PACKED_SOLVER
        order = anneal(order, TIME_LIMIT, HOT, false, drag_on || !all_full);
#else
        order = anneal(order);
#endif
        if (!valid(order) || (fits && cost_of(order) > B)) ++c.bad_anneal, fprintf(stderr, "anneal order not valid: %s\n", paths[f]);
        st.build(order);
        walk(st, steps / 3, g, max<ll>(1, steps / 3 / ranges), c, paths[f]);
    }
    ll wrong_accept = 0, wrong_reject = 0;
    printf("moves:");
    for (int t = 0; t < 5; ++t) {
        printf(" %s %lld (invalid taken %lld, valid refused %lld)%s", KIND_NAME[t], c.moves[t], c.wrong_accept[t], c.wrong_reject[t], t < 4 ? "," : "\n");
        wrong_accept += c.wrong_accept[t], wrong_reject += c.wrong_reject[t];
    }
    printf("applied %lld, wrong change %lld, wrong state %lld, invalid first order %lld, invalid anneal order %lld\n", c.applied,
           c.wrong_delta, c.wrong_state, c.bad_start, c.bad_anneal);
    printf("run_range: %lld ranges, %lld starts inside (invalid %lld), %lld starts just outside (valid %lld), range without its start %lld, mean width %.3f of the room\n",
           c.ranges, c.starts, c.wrong_in, c.outside, c.wrong_out, c.not_around, c.room ? double(c.width) / double(c.room) : 0);
    const bool pass = c.applied >= 10000 && c.starts >= 10000 && !c.wrong_delta && !c.wrong_state && !wrong_accept && !wrong_reject &&
                      !c.wrong_in && !c.wrong_out && !c.not_around && !c.bad_start && !c.bad_anneal;
    printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}

vector<vector<char>> closure(const vector<vector<int>>& next) {
    vector<vector<char>> after(n, vector<char>(n, 0));
    for (int u = 0; u < n; ++u) {
        vector<int> todo = next[u];
        while (!todo.empty()) {
            const int v = todo.back();
            todo.pop_back();
            if (after[u][v]) continue;
            after[u][v] = 1;
            for (int w : next[v]) todo.push_back(w);
        }
    }
    return after;
}

int check_arcs(int files, char** paths) {
    ll graphs = 0, kept = 0, given = 0, wrong_reach = 0, not_given = 0, not_direct = 0, wrong_pred = 0;
    ll small = 0, orders = 0, arcs_free = 0, arcs_budget = 0, miss_free = 0, miss_budget = 0, ok_arcs = 0, ok_unused = 0;
    for (int f = 0; f < files; ++f) {
        load(paths[f]);
        ++graphs, given += ll(edges.size());
        vector<vector<int>> given_succ(n);
        vector<vector<char>> is_given(n, vector<char>(n, 0));
        for (auto [u, v] : edges) given_succ[u].push_back(v), is_given[u][v] = 1;
        const auto want = closure(given_succ), have = closure(succ);
        if (want != have) ++wrong_reach, fprintf(stderr, "reach differs: %s\n", paths[f]);
        for (int u = 0; u < n; ++u)
            for (int v : succ[u]) {
                ++kept;
                if (!is_given[u][v]) ++not_given;
                for (int w : succ[u])
                    if (w != v && have[w][v]) ++not_direct, fprintf(stderr, "%s: %d -> %d is implied by %d\n", paths[f], u, v, w);
                if (find(pred[v].begin(), pred[v].end(), u) == pred[v].end()) ++wrong_pred;
            }
        for (int v = 0; v < n; ++v) wrong_pred += ll(pred[v].size());
        for (int u = 0; u < n; ++u) wrong_pred -= ll(succ[u].size());
        if (n > 8) continue;
        ++small;
        vector<int> order(n);
        for (int a = 0; a < n; ++a) order[a] = a;
        vector<char> seen_free(size_t(n) * n, 0), seen_budget(size_t(n) * n, 0);
        do {
            if (!valid(order)) continue;
            ++orders;
            const bool fits = cost_of(order) <= B;
            for (int k = 0; k + 1 < n; ++k) {
                seen_free[order[k] * n + order[k + 1]] = 1;
                if (fits) seen_budget[order[k] * n + order[k + 1]] = 1;
            }
        } while (next_permutation(order.begin(), order.end()));
        for (int e = 0; e < n * n; ++e) {
            arcs_free += seen_free[e], arcs_budget += seen_budget[e], ok_arcs += arc_ok[e];
            if (seen_free[e] && !arc_ok[e]) ++miss_free, fprintf(stderr, "%s: arc %d -> %d is in a valid order\n", paths[f], e / n, e % n);
            if (seen_budget[e] && !arc_ok[e]) ++miss_budget;
            if (arc_ok[e] && !seen_free[e]) ++ok_unused;
        }
    }
    printf("reduce_edges: %lld graphs, %lld given edges, %lld kept; reach differs %lld, kept edge not given %lld, kept edge implied %lld, pred lists wrong %lld\n",
           graphs, given, kept, wrong_reach, not_given, not_direct, wrong_pred);
    printf("arc_ok: %lld instances with N <= 8, %lld valid orders; arcs in a valid order %lld (with the budget %lld); of them arc_ok false %lld (%lld); arc_ok true %lld, in no valid order %lld\n",
           small, orders, arcs_free, arcs_budget, miss_free, miss_budget, ok_arcs, ok_unused);
    const bool pass = graphs >= 50 && small >= 50 && !wrong_reach && !not_given && !not_direct && !wrong_pred && !miss_free && !miss_budget;
    printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}

int at_of(const vector<int>& order, int a) { return int(find(order.begin(), order.end(), a) - order.begin()); }

bool next_to(const vector<int>& order, int a, int b) {
    const int p = at_of(order, a);
    return p + 1 < n && order[p + 1] == b;
}

State fresh(const vector<int>& order) {
    State st;
    st.build(order);
    return st;
}

int check_chains(int steps, int files, char** paths) {
    ll found = 0, kept = 0, undone = 0, skipped = 0;
    for (int f = 0; f < files; ++f) {
        const vector<int> start = load(paths[f]);
        if (n < 3 || cost_of(start) > B) {
            ++skipped;
            continue;
        }
        State st;
        st.build(start);
        LIST_SIZE = min(LIST_SIZE, n - 1);
        build_penalty();
        build_lists(st);
        const double inv_b = 1.0 / double(B);
        int step = 0, t = 0;
        auto check = [&](bool ok, const char* what) {
            if (ok) return;
            printf("chains: `%s` fails in %s at step %d, position %d\nFAIL\n", what, paths[f], step, t);
            exit(1);
        };
        auto in_budget = [&](const vector<int>& order) { return valid(order) && cost_of(order) <= B; };
        check(in_budget(start), "the first order is valid");
        mt19937 rng(20261222);
        ll found_here = 0;
        for (; step < steps; ++step) {
            if (step && step % 300 == 0) build_lists(st);
            t = int(rng() % (n - 1));
            if (rng() % 2) {
                const int u = st.ord[t], v = st.ord[t + 1];
                vector<pair<int, int>> keep;
                Move m;
                bool got = false;
                for (int pass = 0; pass < 2; ++pass) {
                    if (pass == 1) {
                        if (got)
                            for (int at : {m.i - 1, m.j, m.k})
                                if (at >= 0 && at + 1 < n) keep.push_back({st.ord[at], st.ord[at + 1]});
                        for (int r = 0; r < 2; ++r) {
                            const int at = clamp(t - 8 + int(rng() % 17), 0, n - 2);
                            keep.push_back({st.ord[at], st.ord[at + 1]});
                        }
                    }
                    if (!(got = best_move_at(st, t, inv_b, keep, m))) continue;
                    ++found_here;
                    check(0 <= m.i && m.i <= m.j && m.j < m.k && m.k < n, "the runs of a move are in range");
                    vector<int> next = st.ord;
                    rotate(next.begin() + m.i, next.begin() + m.j + 1, next.begin() + m.k + 1);
                    check(in_budget(next), "the order after a move is valid");
                    const Delta was = full(st.ord), now = full(next);
                    check(now.g - was.g == m.d.g && now.e - was.e == m.d.e && now.c - was.c == m.d.c, "the change of a move is exact");
                    check(!next_to(next, u, v), "a move removes its arc");
                    for (auto [a, b] : keep) check((a == u && b == v) || next_to(next, a, b), "a move keeps the arcs that it must keep");
                    const int pu = at_of(next, u), pv = at_of(next, v);
                    bool listed = false;
                    for (int h = 0; h < next_count[u]; ++h) listed |= pu + 1 < n && next[pu + 1] == next_of[size_t(u) * LIST_SIZE + h];
                    for (int h = 0; h < prev_count[v]; ++h) listed |= pv > 0 && next[pv - 1] == prev_of[size_t(v) * LIST_SIZE + h];
                    check(listed, "a move makes an arc from a list");
                    const State before = st;
                    apply_block(st, m.i, m.j, m.k, m.d, 1);
                    check(same(st, fresh(st.ord)), "the state after a move is exact");
                    if (pass == 0 || rng() % 2) {
                        apply_block(st, m.i, m.i + (m.k - m.j) - 1, m.k, m.d, -1);
                        check(same(st, before), "the undo of a move restores the state");
                    }
                }
            } else {
                const double cur = value_of(st.G, st.E, st.C);
                const int kind = int(rng() % 3);
                const double target = kind == 0 ? cur - 1e-4 : kind == 1 ? cur + 1e-6 : cur + 1;
                const State before = st;
                if (chain_move(st, t, target, inv_b)) {
                    ++kept;
                    check(value_of(st.G, st.E, st.C) >= target, "a kept chain reaches its target");
                    check(in_budget(st.ord), "the order after a chain is valid");
                    check(same(st, fresh(st.ord)), "the state after a chain is exact");
                } else {
                    ++undone;
                    check(same(st, before), "an undone chain restores the state");
                }
            }
        }
        bool free_instance = edges.empty();
        for (int a = 0; a < n; ++a) free_instance = free_instance && orig_lo[a] == 0 && orig_hi[a] == n - 1;
        check(found_here || !free_instance, "an instance without constraints has a move");
        found += found_here;
    }
    printf("chains: %d files (%lld skipped), moves %lld, chains kept %lld, chains undone %lld\nPASS\n", files, skipped, found, kept, undone);
    return 0;
}

#ifdef CROSS_MOVE
int check_cross(ll moves, unsigned seed, int count, char** paths) {
    ll tried = 0, applied = 0, wrong = 0;
    for (int f = 0; f < count; ++f) {
        State st;
        st.build(load(paths[f]));
        if (n < 8) continue;
        mt19937_64 g(seed + unsigned(f));
        auto below = [&](int m) { return int(g() % uint64_t(m)); };
        for (ll m = 0; m < moves; ++m) {
            int i = below(n), j = below(n), p = i + below(9) - 4, q = j + below(9) - 4;
            if (i > j) swap(i, j), swap(p, q);
            if (p < 0 || q >= n || min(j, q) - max(i, p) < 2) continue;
            ++tried;
            const int x = st.ord[i], y = st.ord[j];
            vector<int> after = st.ord;
            after.erase(after.begin() + j), after.erase(after.begin() + i);
            after.insert(after.begin() + p, y), after.insert(after.begin() + q, x);
            const bool claimed = cross_valid(st, i, j, p, q);
            const Delta d = cross_change(st, i, j, p, q), a = full(st.ord), b = full(after);
            if (claimed != valid(after) || d.g != b.g - a.g || d.e != b.e - a.e || d.c != b.c - a.c) {
                if (++wrong <= 10) fprintf(stderr, "cross: %s n=%d at %d %d %d %d claimed %d\n", paths[f], n, i, j, p, q, int(claimed));
                continue;
            }
            if (!claimed) continue;
            cross_shift(st, i, j, p, q);
            st.G += d.g, st.E += d.e, st.C += d.c;
            State fresh;
            fresh.build(after);
            if (!same(st, fresh)) ++wrong, st = fresh;
            ++applied;
        }
    }
    printf("cross: %lld tried, %lld applied, %lld wrong: %s\n", tried, applied, wrong, wrong ? "FAIL" : "PASS");
    return wrong != 0;
}
#endif

#ifdef CHECK_EXCHANGE
int check_exchange(int count, char** paths) {
    mt19937 rng(20261221);
    int applied = 0;
    for (int f = 0; f < count; ++f) {
        State st;
        st.build(load(paths[f]));
        if (n < 8 || st.C > B) continue;
        for (int t = 0; t < 3000; ++t) {
            int len = 1 + t % 3;
            int i = rng() % (n - len + 1), j = rng() % (n - len + 1);
            if (i > j) swap(i, j);
            double iq = 1.0 / max(1.0, double(Q_SUM + st.G));
            if (!exchange_blocks(st, i, j, len, iq, 1.0 / B, NINF)) continue;
            ++applied;
            if (!valid(st.ord) || st.C > B || !same(st, fresh(st.ord))) {
                fprintf(stderr, "%s: wrong exchange at %d %d length %d\n", paths[f], i, j, len);
                return 1;
            }
        }
    }
    printf("exchanges checked: %d\n%s\n", applied, applied ? "PASS" : "FAIL");
    return applied == 0;
}
#endif

int main(int argc, char** argv) {
    const string mode = argc > 1 ? argv[1] : "";
#ifdef CHECK_EXCHANGE
    if (mode == "exchange" && argc > 2) return check_exchange(argc - 2, argv + 2);
#endif
#ifdef CROSS_MOVE
    if (mode == "cross" && argc > 4) return check_cross(atoll(argv[2]), unsigned(atoi(argv[3])), argc - 4, argv + 4);
#endif
    if (mode == "walk" && argc > 4) return check_walk(atoll(argv[2]), unsigned(atoi(argv[3])), argc - 4, argv + 4);
    if (mode == "arcs" && argc > 2) return check_arcs(argc - 2, argv + 2);
    if (mode == "chains" && argc > 3) return check_chains(atoi(argv[2]), argc - 3, argv + 3);
    fprintf(stderr, "usage: check_moves walk STEPS SEED FILE... | arcs FILE... | chains STEPS FILE...\n");
    return 2;
}
