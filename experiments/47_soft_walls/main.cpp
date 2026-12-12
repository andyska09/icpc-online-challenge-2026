#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

double TIME_LIMIT = 4.30, CHEAPEN_ROUND = 0.05, CHEAPEN_FIRST = 0.05, REPAIR_END = 0.7, CHEAPEN_HEAT = 0.1;

const auto START = chrono::steady_clock::now();
double elapsed() { return chrono::duration<double>(chrono::steady_clock::now() - START).count(); }

struct Reader {
    vector<char> buf;
    size_t p = 0;
    Reader() {
        char chunk[1 << 16];
        size_t got;
        while ((got = fread(chunk, 1, sizeof chunk, stdin)) > 0) buf.insert(buf.end(), chunk, chunk + got);
    }
    bool digit() const { return p < buf.size() && buf[p] >= '0' && buf[p] <= '9'; }
    ll integer() {
        while (p < buf.size() && !digit()) ++p;
        ll v = 0;
        while (digit()) v = v * 10 + (buf[p++] - '0');
        return v;
    }
    ll milli() {
        ll v = integer() * 1000;
        if (p < buf.size() && buf[p] == '.') {
            ++p;
            for (ll scale = 100; digit(); scale /= 10) v += (buf[p++] - '0') * scale;
        }
        return v;
    }
};

int n;
ll L0, B;
vector<ll> Q, O, pin, pout;
vector<int> S, R;
vector<vector<int>> succ, pred;
vector<char> edge;
vector<int> lo, hi;

void read_input() {
    Reader in;
    n = int(in.integer());
    L0 = in.integer();
    B = in.integer();
    Q.resize(n), O.resize(n), pin.resize(n), pout.resize(n);
    for (int i = 0; i < n; ++i) Q[i] = in.milli(), O[i] = in.integer(), pin[i] = in.integer(), pout[i] = in.integer();
    S.resize(size_t(n) * n), R.resize(size_t(n) * n);
    for (int& s : S) s = int(in.milli());
    for (int& r : R) r = int(in.milli());
    int m = int(in.integer());
    succ.assign(n, {}), pred.assign(n, {}), edge.assign(size_t(n) * n, 0);
    for (int e = 0; e < m; ++e) {
        int u = int(in.integer()) - 1, v = int(in.integer()) - 1;
        succ[u].push_back(v), pred[v].push_back(u), edge[u * n + v] = 1;
    }
    lo.resize(n), hi.resize(n);
    for (int i = 0; i < n; ++i) lo[i] = int(in.integer()) - 1, hi[i] = int(in.integer()) - 1;
}

void tighten() {
    vector<int> waiting(n), topo;
    for (int v = 0; v < n; ++v) {
        waiting[v] = int(pred[v].size());
        if (!waiting[v]) topo.push_back(v);
    }
    for (size_t k = 0; k < topo.size(); ++k)
        for (int v : succ[topo[k]])
            if (!--waiting[v]) topo.push_back(v);
    for (int u : topo)
        for (int v : succ[u]) lo[v] = max(lo[v], lo[u] + 1);
    for (auto u = topo.rbegin(); u != topo.rend(); ++u)
        for (int v : succ[*u]) hi[*u] = min(hi[*u], hi[v] - 1);
}

bool smith_less(int a, int b) { return O[a] * pin[b] < O[b] * pin[a]; }

ll cost_of(const vector<int>& order) {
    ll tokens = L0, cost = 0;
    for (int a : order) cost += pin[a] * tokens + pout[a] * O[a], tokens += O[a];
    return cost;
}

vector<int> build_order(const vector<int>& rank = {}) {
    vector<int> order, waiting(n), due(n);
    vector<char> placed(n, 0);
    for (int v = 0; v < n; ++v) waiting[v] = int(pred[v].size());
    for (int k = 0; k < n; ++k) {
        fill(due.begin(), due.end(), 0);
        for (int v = 0; v < n; ++v)
            if (!placed[v]) ++due[hi[v]];
        int last = n - 1;
        for (int b = k, run = 0; b < n; ++b)
            if ((run += due[b]) == b - k + 1) { last = b; break; }
        int best = -1;
        for (int v = 0; v < n; ++v) {
            if (placed[v] || waiting[v] || lo[v] > k || hi[v] > last) continue;
            if (best < 0 || (rank.empty() ? smith_less(v, best) || (!smith_less(best, v) && hi[v] < hi[best]) : rank[v] < rank[best])) best = v;
        }
        if (best < 0) best = int(find(placed.begin(), placed.end(), 0) - placed.begin());
        placed[best] = 1;
        order.push_back(best);
        for (int w : succ[best]) --waiting[w];
    }
    return order;
}

constexpr ll INVALID = 1LL << 62;

ll insert_delta(const vector<int>& order, int i, int j) {
    const int x = order[i];
    if (j < lo[x] || j > hi[x]) return INVALID;
    ll d = 0;
    for (int t = i + 1; t <= j; ++t) {
        const int y = order[t];
        if (edge[x * n + y] || lo[y] > t - 1) return INVALID;
        d += O[y] * pin[x] - O[x] * pin[y];
    }
    for (int t = i - 1; t >= j; --t) {
        const int y = order[t];
        if (edge[y * n + x] || hi[y] < t + 1) return INVALID;
        d += O[x] * pin[y] - O[y] * pin[x];
    }
    return d;
}

void insert_move(vector<int>& order, int i, int j) {
    if (i < j) rotate(order.begin() + i, order.begin() + i + 1, order.begin() + j + 1);
    else rotate(order.begin() + j, order.begin() + i, order.begin() + i + 1);
}

ll swap_delta(const vector<int>& order, int i, int j) {
    if (i > j) swap(i, j);
    const int x = order[i], y = order[j];
    if (lo[x] > j || hi[x] < j || lo[y] > i || hi[y] < i || edge[x * n + y]) return INVALID;
    ll sum_o = 0, sum_p = 0;
    for (int t = i + 1; t < j; ++t) {
        const int z = order[t];
        if (edge[x * n + z] || edge[z * n + y]) return INVALID;
        sum_o += O[z], sum_p += pin[z];
    }
    return pin[x] * sum_o - O[x] * sum_p + O[y] * sum_p - pin[y] * sum_o + O[y] * pin[x] - O[x] * pin[y];
}

vector<int> repair(vector<int> order, double until = TIME_LIMIT) {
    if (n < 2) return order;
    mt19937 rng(20261222);
    uniform_real_distribution<double> unit(0, 1);
    auto draw = [&](int& i, int& j) {
        i = int(rng() % n);
        const int reach = rng() % 8 ? min(n - 1, 30) : n - 1;
        j = i + (rng() % 2 ? 1 : -1) * (1 + int(rng() % reach));
        return j >= 0 && j < n;
    };
    double sum = 0;
    int rises = 0;
    for (int k = 0; k < 2000; ++k) {
        int i, j;
        if (!draw(i, j)) continue;
        const ll d = k % 2 ? insert_delta(order, i, j) : swap_delta(order, i, j);
        if (d != INVALID && d > 0) sum += double(d), ++rises;
    }
    const double t_hi = rises ? sum / rises : 1, t_lo = t_hi * 1e-6, start = elapsed();
    double temp = t_hi;
    ll cost = cost_of(order), best_cost = cost;
    vector<int> best = order;
    for (ll it = 0;; ++it) {
        if (!(it & 255)) {
            const double now = elapsed();
            if (now >= until || best_cost <= B) break;
            temp = t_hi * pow(t_lo / t_hi, (now - start) / max(until - start, 1e-3));
        }
        int i, j;
        if (!draw(i, j)) continue;
        const bool insert = rng() % 2;
        const ll d = insert ? insert_delta(order, i, j) : swap_delta(order, i, j);
        if (d == INVALID || (d > 0 && unit(rng) >= exp(-double(d) / temp))) continue;
        if (insert) insert_move(order, i, j);
        else swap(order[i], order[j]);
        if ((cost += d) < best_cost) best_cost = cost, best = order;
    }
    return best;
}

vector<char> arc_ok;
int words;
vector<uint64_t> reach_set, far_set;

bool has(const vector<uint64_t>& set, int u, int v) { return set[size_t(u) * words + (v >> 6)] >> (v & 63) & 1; }

void build_arc_ok() {
    arc_ok.assign(size_t(n) * n, 0);
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
            arc_ok[a * n + b] = a != b && !has(reach_set, b, a) && !has(far_set, a, b) && max(lo[a], lo[b] - 1) <= min(hi[a], hi[b] - 1);
}

void reduce_edges() {
    words = (n + 63) / 64;
    vector<int> waiting(n), topo;
    for (int v = 0; v < n; ++v) {
        waiting[v] = int(pred[v].size());
        if (!waiting[v]) topo.push_back(v);
    }
    for (size_t k = 0; k < topo.size(); ++k)
        for (int v : succ[topo[k]])
            if (!--waiting[v]) topo.push_back(v);
    reach_set.assign(size_t(n) * words, 0), far_set.assign(size_t(n) * words, 0);
    for (auto it = topo.rbegin(); it != topo.rend(); ++it) {
        const int u = *it;
        uint64_t* mine = &reach_set[size_t(u) * words];
        uint64_t* beyond = &far_set[size_t(u) * words];
        for (int v : succ[u])
            for (int w = 0; w < words; ++w) beyond[w] |= reach_set[size_t(v) * words + w];
        vector<int> direct;
        for (int v : succ[u])
            if (!has(far_set, u, v)) direct.push_back(v);
        for (int w = 0; w < words; ++w) mine[w] = beyond[w];
        for (int v : succ[u]) mine[v >> 6] |= 1ULL << (v & 63);
        succ[u] = direct;
    }
    for (int v = 0; v < n; ++v) pred[v].clear();
    for (int u = 0; u < n; ++u)
        for (int v : succ[u]) pred[v].push_back(u);
    build_arc_ok();
}

constexpr int MAX_RUN = 3;

struct State {
    vector<int> ord, pos;
    vector<ll> pre_o, pre_p;
    vector<uint64_t> stuck_lo[MAX_RUN], stuck_hi[MAX_RUN];
    ll G = 0, E = 0, C = 0;

    void build(const vector<int>& order) {
        ord = order;
        pos.assign(n, 0), pre_o.assign(n + 1, 0), pre_p.assign(n + 1, 0);
        for (int s = 0; s < MAX_RUN; ++s) stuck_lo[s].assign(n / 64 + 1, 0), stuck_hi[s].assign(n / 64 + 1, 0);
        G = E = 0, C = cost_of(order);
        for (int k = 0; k + 1 < n; ++k) G += S[ord[k] * n + ord[k + 1]], E += R[ord[k] * n + ord[k + 1]];
        refresh(0, n - 1);
    }
    void refresh(int from, int to) {
        for (int k = from; k <= to; ++k) {
            const int a = ord[k];
            pos[a] = k;
            pre_o[k + 1] = pre_o[k] + O[a];
            pre_p[k + 1] = pre_p[k] + pin[a];
            const uint64_t bit = 1ULL << (k & 63);
            for (int s = 0; s < MAX_RUN; ++s) {
                uint64_t& l = stuck_lo[s][k >> 6];
                l = k - lo[a] <= s ? l | bit : l & ~bit;
                uint64_t& h = stuck_hi[s][k >> 6];
                h = hi[a] - k <= s ? h | bit : h & ~bit;
            }
        }
    }
    int next_set(const vector<uint64_t>& bits, int from) const {
        if (from >= n) return n;
        for (int w = from >> 6; w < int(bits.size()); ++w) {
            const uint64_t b = w == from >> 6 ? bits[w] >> (from & 63) << (from & 63) : bits[w];
            if (b) return w * 64 + countr_zero(b);
        }
        return n;
    }
    int prev_set(const vector<uint64_t>& bits, int from) const {
        if (from < 0) return -1;
        for (int w = from >> 6; w >= 0; --w) {
            const uint64_t b = w == from >> 6 ? bits[w] << (63 - (from & 63)) >> (63 - (from & 63)) : bits[w];
            if (b) return w * 64 + 63 - countl_zero(b);
        }
        return -1;
    }
};

ll Q_SUM;

double value_of(ll G, ll E, ll C) {
    return log(max(double(Q_SUM + G), 1e-9)) - 2e-6 * double(E) - double(C) / double(B);
}

struct Delta {
    ll g, e, c;
};

Delta swap_change(const State& st, int i, int j) {
    const int* ord = st.ord.data();
    const int a = ord[i], b = ord[j];
    ll g = 0, e = 0;
    auto arc = [&](int u, int v, int sign) { g += sign * S[u * n + v], e += sign * R[u * n + v]; };
    if (i > 0) arc(ord[i - 1], a, -1), arc(ord[i - 1], b, 1);
    if (j + 1 < n) arc(b, ord[j + 1], -1), arc(a, ord[j + 1], 1);
    if (j == i + 1) {
        arc(a, b, -1), arc(b, a, 1);
    } else {
        arc(a, ord[i + 1], -1), arc(b, ord[i + 1], 1);
        arc(ord[j - 1], b, -1), arc(ord[j - 1], a, 1);
    }
    const ll mid_o = st.pre_o[j] - st.pre_o[i + 1], mid_p = st.pre_p[j] - st.pre_p[i + 1];
    return {g, e, (pin[a] - pin[b]) * mid_o + (O[b] - O[a]) * mid_p + O[b] * pin[a] - O[a] * pin[b]};
}

bool swap_valid(const State& st, int i, int j) {
    const int a = st.ord[i], b = st.ord[j];
    if (j > hi[a] || i < lo[b]) return false;
    for (int s : succ[a])
        if (st.pos[s] <= j) return false;
    for (int p : pred[b])
        if (st.pos[p] >= i) return false;
    return true;
}

Delta block_change(const State& st, int i, int j, int k) {
    const int* ord = st.ord.data();
    const int x0 = ord[i], x1 = ord[j], y0 = ord[j + 1], y1 = ord[k];
    ll g = S[y1 * n + x0] - S[x1 * n + y0], e = R[y1 * n + x0] - R[x1 * n + y0];
    if (i > 0) {
        const int p = ord[i - 1];
        g += S[p * n + y0] - S[p * n + x0], e += R[p * n + y0] - R[p * n + x0];
    }
    if (k + 1 < n) {
        const int q = ord[k + 1];
        g += S[x1 * n + q] - S[y1 * n + q], e += R[x1 * n + q] - R[y1 * n + q];
    }
    const ll x_o = st.pre_o[j + 1] - st.pre_o[i], x_p = st.pre_p[j + 1] - st.pre_p[i];
    const ll y_o = st.pre_o[k + 1] - st.pre_o[j + 1], y_p = st.pre_p[k + 1] - st.pre_p[j + 1];
    return {g, e, x_p * y_o - x_o * y_p};
}

bool block_valid(const State& st, int i, int j, int k) {
    const int len_x = j - i + 1, len_y = k - j;
    for (int t = i; t <= j; ++t)
        if (t + len_y > hi[st.ord[t]]) return false;
    for (int t = j + 1; t <= k; ++t)
        if (t - len_x < lo[st.ord[t]]) return false;
    if (len_x <= len_y) {
        for (int t = i; t <= j; ++t)
            for (int s : succ[st.ord[t]])
                if (st.pos[s] > j && st.pos[s] <= k) return false;
    } else {
        for (int t = j + 1; t <= k; ++t)
            for (int p : pred[st.ord[t]])
                if (st.pos[p] >= i && st.pos[p] <= j) return false;
    }
    return true;
}

void run_range(const State& st, int i, int len, int& first, int& last) {
    const int end = i + len - 1;
    first = st.prev_set(st.stuck_hi[len - 1], i - 1) + 1;
    last = st.next_set(st.stuck_lo[len - 1], end + 1) - len;
    for (int t = i; t <= end; ++t) {
        const int x = st.ord[t];
        first = max(first, lo[x] - (t - i));
        last = min(last, hi[x] - (t - i));
        for (int p : pred[x])
            if (st.pos[p] < i) first = max(first, st.pos[p] + 1);
        for (int s : succ[x])
            if (st.pos[s] > end) last = min(last, st.pos[s] - len);
    }
}

struct Rng {
    uint64_t s = 0x9E3779B97F4A7C15ULL;
    uint64_t next() {
        s ^= s << 7;
        s ^= s >> 9;
        return s;
    }
    int below(int m) { return int((next() >> 32) * uint64_t(m) >> 32); }
};

ll MOVES = 0;

double HOT = 0.3, COLD = 0.001;
int LIST_SIZE = 8;
int LIST_SHARE = 50;
double COST_WEIGHT = 1.0;
int ADAPT = 1;
int CHAIN_EVERY = 300;
int CHAIN_DEPTH = 12;
int CHAIN_ADAPT = 1;

vector<double> penalty;

void build_penalty() {
    penalty.assign(size_t(n) * n, 0);
    vector<int> by_ratio(n);
    for (int a = 0; a < n; ++a) by_ratio[a] = a;
    stable_sort(by_ratio.begin(), by_ratio.end(), smith_less);
    const double unit = COST_WEIGHT / double(B);
    for (int x = 0; x < n; ++x) {
        const int a = by_ratio[x];
        double between = 0;
        for (int y = x + 1; y < n; ++y) {
            const int b = by_ratio[y];
            if (y > x + 1) {
                between = 0;
                for (int z = x + 1; z < y; ++z) {
                    const int m = by_ratio[z];
                    between += double(min(pin[a] * O[m] - O[a] * pin[m], pin[m] * O[b] - O[m] * pin[b]));
                }
            }
            penalty[a * n + b] = unit * between;
            penalty[b * n + a] = unit * (between + double(pin[a] * O[b] - O[a] * pin[b]));
        }
    }
}

vector<int> next_of, prev_of, next_count, prev_count;
vector<double> out_best, in_best;
double list_gain_weight;

double arc_score(int a, int b) {
    return double(S[a * n + b]) * list_gain_weight - 2e-6 * double(R[a * n + b]) - penalty[a * n + b];
}

bool reach_lists = false;
vector<int> span_lo, span_hi;

bool reachable(const State& st, int a, int b) {
    const int pa = st.pos[a], pb = st.pos[b];
    return ((pb > pa) & ((span_lo[b] <= pa + 1) | (span_hi[a] >= pb - 1))) | ((pb < pa) & ((span_hi[b] >= pa) | (span_lo[a] <= pb)));
}

void build_lists(const State& st) {
    const double gain_weight = list_gain_weight = 1.0 / max(double(Q_SUM + st.G), 1e-9);
    out_best.assign(n, 0), in_best.assign(n, 0);
    next_of.assign(size_t(n) * LIST_SIZE, 0), prev_of.assign(size_t(n) * LIST_SIZE, 0);
    next_count.assign(n, 0), prev_count.assign(n, 0);
    vector<double> w(n);
    vector<int> idx;
    span_lo.resize(n), span_hi.resize(n);
    for (int x = 0; reach_lists && x < n; ++x) run_range(st, st.pos[x], 1, span_lo[x], span_hi[x]);
    auto by_score = [&](int x, int y) { return w[x] > w[y]; };
    auto fill = [&](int a, bool follower, int* out, int& count, double& head) {
        idx.clear();
        for (int b = 0; b < n; ++b) {
            const int e = follower ? a * n + b : b * n + a;
            if (!arc_ok[e]) continue;
            w[b] = double(S[e]) * gain_weight - 2e-6 * double(R[e]) - penalty[e];
            idx.push_back(b);
        }
        if (idx.empty()) return;
        const int top = *min_element(idx.begin(), idx.end(), by_score);
        head = follower ? arc_score(a, top) : arc_score(top, a);
        if (reach_lists) idx.erase(remove_if(idx.begin(), idx.end(), [&](int b) { return follower ? !reachable(st, a, b) : !reachable(st, b, a); }), idx.end());
        count = min(LIST_SIZE, int(idx.size()));
        partial_sort(idx.begin(), idx.begin() + count, idx.end(), by_score);
        copy(idx.begin(), idx.begin() + count, out);
    };
    for (int a = 0; a < n; ++a) {
        fill(a, true, &next_of[size_t(a) * LIST_SIZE], next_count[a], out_best[a]);
        fill(a, false, &prev_of[size_t(a) * LIST_SIZE], prev_count[a], in_best[a]);
    }
}

struct Move {
    int i, j, k;
    double rank;
    Delta d;
};

double regret(int a, int b) { return max(out_best[a], in_best[b]) - arc_score(a, b); }

bool best_move_at(const State& st, int t, double inv_b, const vector<pair<int, int>>& keep, Move& best) {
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
    auto consider = [&](int i, int j, int k) {
        if (i < 0 || j < i || k <= j || k >= n) return;
        const Delta d = block_change(st, i, j, k);
        if (st.C + d.c > B) return;
        double worst = regret(ord[k], ord[i]);
        if (i > 0) worst = max(worst, regret(ord[i - 1], ord[j + 1]));
        if (k + 1 < n) worst = max(worst, regret(ord[j], ord[k + 1]));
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

void apply_block(State& st, int i, int j, int k, const Delta& d, int sign) {
    rotate(st.ord.begin() + i, st.ord.begin() + j + 1, st.ord.begin() + k + 1);
    st.refresh(i, k);
    st.G += sign * d.g, st.E += sign * d.e, st.C += sign * d.c;
}

bool chain_move(State& st, int t, double target, double inv_b) {
    static vector<Move> done;
    static vector<pair<int, int>> keep;
    done.clear(), keep.clear();
    for (int depth = 0; depth < CHAIN_DEPTH; ++depth) {
        Move m;
        if (!best_move_at(st, t, inv_b, keep, m)) break;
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
    for (size_t h = done.size(); h-- > 0;) {
        const Move& m = done[h];
        apply_block(st, m.i, m.i + (m.k - m.j) - 1, m.k, m.d, -1);
    }
    return false;
}

constexpr int MAX_PLACES = 8;
int PAIR_EVERY = 1000, PAIR_SIZE = 4;

bool places_best(State& st, const int* place, int k, double inv_b, double target) {
    static double f[(1 << MAX_PLACES) * MAX_PLACES], arc[MAX_PLACES][MAX_PLACES], left[MAX_PLACES][MAX_PLACES], right[MAX_PLACES][MAX_PLACES];
    static double pay[MAX_PLACES], base[MAX_PLACES], gap[MAX_PLACES];
    static signed char from[(1 << MAX_PLACES) * MAX_PLACES];
    static ll o_of[1 << MAX_PLACES], old_o[MAX_PLACES + 1];
    static int win[MAX_PLACES], need[MAX_PLACES], best[MAX_PLACES], first[MAX_PLACES], final[MAX_PLACES];
    static bool joined[MAX_PLACES + 1];
    const int full = (1 << k) - 1;
    const int* ord = st.ord.data();
    const double gain_weight = 1.0 / max(double(Q_SUM + st.G), 1e-9);
    auto score = [&](int a, int b) { return gain_weight * double(S[a * n + b]) - 2e-6 * double(R[a * n + b]); };
    auto chosen = [&](int a) { return binary_search(place, place + k, st.pos[a]); };
    old_o[0] = 0, joined[k] = false;
    for (int j = 0; j < k; ++j) {
        win[j] = ord[place[j]];
        old_o[j + 1] = old_o[j] + O[win[j]];
        joined[j] = j > 0 && place[j] == place[j - 1] + 1;
        base[j] = double(L0 + st.pre_o[place[j]] - old_o[j]);
        gap[j] = j > 0 ? double(st.pre_p[place[j]] - st.pre_p[place[j - 1] + 1]) * inv_b : 0;
    }
    for (int x = 0; x < k; ++x) {
        const int a = win[x];
        need[x] = 0, first[x] = lo[a], final[x] = hi[a];
        for (int u : pred[a])
            if (!chosen(u)) first[x] = max(first[x], st.pos[u] + 1);
        for (int v : succ[a])
            if (!chosen(v)) final[x] = min(final[x], st.pos[v] - 1);
        pay[x] = double(pin[a]) * inv_b;
        for (int y = 0; y < k; ++y) {
            if (edge[win[y] * n + a]) need[x] |= 1 << y;
            arc[y][x] = score(win[y], a);
        }
        for (int j = 0; j < k; ++j) {
            left[j][x] = !joined[j] && place[j] > 0 ? score(ord[place[j] - 1], a) : 0;
            right[j][x] = !joined[j + 1] && place[j] + 1 < n ? score(a, ord[place[j] + 1]) : 0;
        }
    }
    o_of[0] = 0;
    for (int mask = 1; mask <= full; ++mask) o_of[mask] = o_of[mask & (mask - 1)] + O[win[countr_zero(unsigned(mask))]];
    fill(f, f + (full + 1) * k, -HUGE_VAL);
    for (int x = 0; x < k; ++x)
        if (!need[x] && first[x] <= place[0] && place[0] <= final[x]) f[(1 << x) * k + x] = left[0][x] - pay[x] * base[0], from[(1 << x) * k + x] = -1;
    for (int mask = 1; mask < full; ++mask) {
        const int j = popcount(unsigned(mask)), p = place[j];
        const double o = double(o_of[mask]), shift = gap[j] * (o - double(old_o[j]));
        for (int last = 0; last < k; ++last) {
            const double here = f[mask * k + last];
            if (here == -HUGE_VAL) continue;
            for (int x = 0; x < k; ++x) {
                if ((mask >> x & 1) || (need[x] & ~mask) || p < first[x] || p > final[x]) continue;
                const int to = (mask | 1 << x) * k + x;
                const double value = here + (joined[j] ? arc[last][x] : right[j - 1][last] + left[j][x]) - pay[x] * (base[j] + o) - shift;
                if (value > f[to]) f[to] = value, from[to] = static_cast<signed char>(last);
            }
        }
    }
    int last = -1;
    for (int x = 0; x < k; ++x)
        if (f[full * k + x] > -HUGE_VAL && (last < 0 || f[full * k + x] + right[k - 1][x] > f[full * k + last] + right[k - 1][last])) last = x;
    if (last < 0) return false;
    for (int mask = full, j = k - 1; j >= 0; --j) {
        const int prev = from[mask * k + last];
        best[j] = win[last], mask ^= 1 << last, last = prev;
    }
    if (equal(best, best + k, win)) return false;
    ll g = 0, e = 0, c = 0, new_o = 0;
    auto change = [&](int a, int b, int sign) { g += sign * S[a * n + b], e += sign * R[a * n + b]; };
    for (int j = 0; j < k; ++j) {
        const int p = place[j];
        if (joined[j]) change(win[j - 1], win[j], -1), change(best[j - 1], best[j], 1);
        else if (p > 0) change(ord[p - 1], win[j], -1), change(ord[p - 1], best[j], 1);
        if (!joined[j + 1] && p + 1 < n) change(win[j], ord[p + 1], -1), change(best[j], ord[p + 1], 1);
        if (j > 0) c += (st.pre_p[p] - st.pre_p[place[j - 1] + 1]) * (new_o - old_o[j]);
        const ll fixed_before = L0 + st.pre_o[p] - old_o[j];
        c += pin[best[j]] * (fixed_before + new_o) - pin[win[j]] * (fixed_before + old_o[j]);
        new_o += O[best[j]];
    }
    if (st.C + c > B || value_of(st.G + g, st.E + e, st.C + c) < target) return false;
    for (int j = 0; j < k; ++j) st.ord[place[j]] = best[j];
    st.refresh(place[0], place[k - 1]);
    st.G += g, st.E += e, st.C += c;
    return true;
}

bool pair_move(State& st, uint64_t r, double inv_b, double target) {
    const int x = int((r >> 32) * uint64_t(n) >> 32);
    const bool follower = r & 1;
    const int count = follower ? next_count[x] : prev_count[x];
    if (!count) return false;
    const int c = (follower ? next_of : prev_of)[size_t(x) * LIST_SIZE + int((r >> 1 & 255) * count >> 8)];
    const int px = st.pos[x], pc = st.pos[c];
    if (pc == (follower ? px + 1 : px - 1)) return false;
    int place[2 * MAX_PLACES], k = 0;
    for (int d = 0; d < PAIR_SIZE; ++d) {
        place[k++] = px - 1 + d;
        place[k++] = follower ? pc - d : pc + d;
    }
    sort(place, place + k);
    k = int(unique(place, place + k) - place);
    int from = 0;
    while (from < k && place[from] < 0) ++from;
    while (k > from && place[k - 1] >= n) --k;
    if (k - from < 2) return false;
    return places_best(st, place + from, k - from, inv_b, target);
}

double move_scale(const State& st, Rng& rng, double inv_qg, double inv_b) {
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
    return max(scale / max(samples, 1), 1e-12);
}

bool list_draw(const State& st, uint64_t r, int a, int& i, int& j, int& k) {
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
            return k >= pb && k < n;
        }
        j = pa, k = pb - 1;
        i = !second ? pa - len + 1 : which ? leader(st.ord[j + 1]) + 1 : follower(st.ord[k]);
        return i >= 0 && i <= pa;
    }
    i = pb, k = pa;
    if (!second) j = side ? pb + len - 1 : pa - len;
    else if (which) j = i > 0 ? follower(st.ord[i - 1]) - 1 : -1;
    else j = k + 1 < n ? leader(st.ord[k + 1]) : -1;
    return j >= pb && j < pa;
}

double next_list_share(double share, ll tried[2], ll done[2]) {
    const double by_list = double(done[1]) / double(max<ll>(tried[1], 1));
    const double by_plain = double(done[0]) / double(max<ll>(tried[0], 1));
    tried[0] = tried[1] = done[0] = done[1] = 0;
    return by_list + by_plain > 0 ? 0.5 * share + 0.5 * min(90.0, max(5.0, 100 * by_list / (by_list + by_plain))) : share;
}

vector<int> anneal(const vector<int>& start, double until = TIME_LIMIT, double hot = HOT) {
    State st;
    st.build(start);
    vector<int> best = st.ord;
    if (n < 3) {
        if (n == 2 && swap_valid(st, 0, 1)) {
            const Delta d = swap_change(st, 0, 1);
            if (st.C + d.c <= B && value_of(st.G + d.g, st.E + d.e, st.C + d.c) > value_of(st.G, st.E, st.C)) swap(best[0], best[1]);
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

    const double inv_b = 1.0 / double(B);
    double inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
    const double scale = move_scale(st, rng, inv_qg, inv_b);
    const double t_hot = hot * scale, t_cold = COLD * scale, begin = elapsed(), span = max(until - begin, 1e-3);
    double temp = t_hot, cur = value_of(st.G, st.E, st.C), best_value = cur;
    double list_share = LIST_SHARE;
    ll tried[2] = {0, 0}, done[2] = {0, 0};
    int chain_every = CHAIN_EVERY;
    double chain_share = 0.3, found[2] = {0, 0}, chain_seconds = 0, slice_start = begin;
    ll count[2] = {0, 0};
    for (ll& it = MOVES = 0;; ++it) {
        if (!(it & 1023)) {
            const double frac = (elapsed() - begin) / span;
            if (frac >= 1) break;
            temp = t_hot * pow(t_cold / t_hot, frac);
            if (frac >= next_lists) {
                build_lists(st), next_lists += 0.02;
                if (ADAPT) list_share = next_list_share(list_share, tried, done);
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
        const double threshold = temp * log_u[r & 65535];
        const int kind = int((r >> 16) % 100);
        int i, j, k = -1;
        bool sure = false;
        Delta d;
        if (PAIR_EVERY && int((r >> 30) % PAIR_EVERY) == 0) {
            if (pair_move(st, rng.next(), inv_b, cur + threshold)) {
                cur = value_of(st.G, st.E, st.C);
                inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
                if (cur > best_value) found[0] += cur - best_value, best_value = cur, best = st.ord;
            }
            continue;
        }
        if (chain_every && int((r >> 48) % chain_every) == 0) {
            const double before = CHAIN_ADAPT ? elapsed() : 0;
            if (chain_move(st, rng.below(n - 1), cur + threshold, inv_b)) {
                cur = value_of(st.G, st.E, st.C);
                inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
                if (cur > best_value) found[1] += cur - best_value, best_value = cur, best = st.ord;
            }
            if (CHAIN_ADAPT) chain_seconds += elapsed() - before;
            ++count[1];
            continue;
        }
        ++count[0];
        const bool from_list = kind < list_share;
        ++tried[from_list];
        if (from_list) {
            if (!list_draw(st, r, rng.below(n), i, j, k)) continue;
            d = block_change(st, i, j, k);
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
            d = swap_change(st, i, j);
        } else {
            const int len = (r >> 24) % 10 < 7 ? 1 : 2 + int((r >> 28) & 1);
            if (len >= n) continue;
            const int from = rng.below(n - len + 1);
            int first, last;
            run_range(st, from, len, first, last);
            if ((r >> 32) & 1) first = max(first, from - 16), last = min(last, from + 16);
            if (first == last) continue;
            int to = first + rng.below(last - first);
            if (to >= from) ++to;
            if (to > from) i = from, j = from + len - 1, k = to + len - 1;
            else i = to, j = from - 1, k = from + len - 1;
            d = block_change(st, i, j, k);
            sure = true;
        }
        if (st.C + d.c > B) continue;
        if (double(d.g) * inv_qg - 2e-6 * double(d.e) - double(d.c) * inv_b < threshold) continue;
        const double next = value_of(st.G + d.g, st.E + d.e, st.C + d.c);
        if (next - cur < threshold) continue;
        if (k < 0) {
            if (!swap_valid(st, i, j)) continue;
            swap(st.ord[i], st.ord[j]);
            st.refresh(i, j);
        } else {
            if (!sure && !block_valid(st, i, j, k)) continue;
            rotate(st.ord.begin() + i, st.ord.begin() + j + 1, st.ord.begin() + k + 1);
            st.refresh(i, k);
        }
        st.G += d.g, st.E += d.e, st.C += d.c;
        ++done[from_list];
        cur = next;
        inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
        if (cur > best_value) found[0] += cur - best_value, best_value = cur, best = st.ord;
    }
    return best;
}

void shift_blocks(State& st, int i, int j, int k, ll c) {
    rotate(st.ord.begin() + i, st.ord.begin() + j + 1, st.ord.begin() + k + 1);
    st.refresh(i, k);
    st.C += c;
}

void descend(State& st) {
    for (bool improved = true; improved && st.C > B;) {
        improved = false;
        for (int from = 0; from < n; ++from) {
            int first, last, to = from;
            run_range(st, from, 1, first, last);
            ll least = 0;
            for (int t = first; t <= last; ++t) {
                if (t == from) continue;
                const ll c = (t > from ? block_change(st, from, from, t) : block_change(st, t, from - 1, from)).c;
                if (c < least) least = c, to = t;
            }
            if (to == from) continue;
            if (to > from) shift_blocks(st, from, from, to, least);
            else shift_blocks(st, to, from - 1, from, least);
            improved = true;
        }
        for (int i = 0; i + 1 < n; ++i)
            for (int j = i + 1; j < n && j <= hi[st.ord[i]]; ++j) {
                if (!swap_valid(st, i, j)) continue;
                const ll c = swap_change(st, i, j).c;
                if (c >= 0) continue;
                swap(st.ord[i], st.ord[j]);
                st.refresh(i, j);
                st.C += c;
                improved = true;
            }
    }
}

vector<int> cheapen(const vector<int>& start, double until, double heat) {
    State st;
    st.build(start);
    if (n < 3 || elapsed() >= until) return st.ord;
    if (heat < 1) descend(st);
    if (st.C <= B) return st.ord;
    vector<int> best = st.ord;
    ll best_cost = st.C;
    Rng rng;
    double scale = 0;
    int samples = 0;
    for (int t = 0; t < 20000 && samples < 2000; ++t) {
        const int from = rng.below(n);
        int first, last;
        run_range(st, from, 1, first, last);
        if (first == last) continue;
        int to = first + rng.below(last - first);
        if (to >= from) ++to;
        scale += fabs(double((to > from ? block_change(st, from, from, to) : block_change(st, to, from - 1, from)).c));
        ++samples;
    }
    scale = max(scale / max(samples, 1), 1.0);
    int pinned = 0;
    for (int a = 0; a < n; ++a) pinned += lo[a] == hi[a];
    const int swap_share = 3 + 6 * pinned / n;
    double round_start = elapsed(), round = CHEAPEN_ROUND, temp = heat * scale;
    for (ll it = 0;; ++it) {
        if (!(it & 1023)) {
            const double now = elapsed(), frac = (now - round_start) / round;
            if (frac >= 1 || now >= until) {
                descend(st);
                if (st.C < best_cost) best_cost = st.C, best = st.ord;
                if (best_cost <= B || now >= until) break;
                round_start = now, round *= 2, heat = CHEAPEN_HEAT;
                continue;
            }
            temp = heat * scale * pow(1e-8, frac);
        }
        const uint64_t r = rng.next();
        const int kind = int(r % 10);
        int i, j, k = -1;
        bool sure = false;
        if (kind < swap_share) {
            i = rng.below(n);
            const int x = st.ord[i];
            int first = lo[x], last = hi[x];
            for (int p : pred[x]) first = max(first, st.pos[p] + 1);
            for (int s : succ[x]) last = min(last, st.pos[s] - 1);
            if ((r >> 20) & 7) first = max(first, i - 30), last = min(last, i + 30);
            if (first >= last) continue;
            j = first + rng.below(last - first);
            if (j >= i) ++j;
            if (i > j) swap(i, j);
            if (!swap_valid(st, i, j)) continue;
        } else if (kind < swap_share + 2) {
            const int len_x = 1 + rng.below(1 << int((r >> 8) % 6)), len_y = 1 + rng.below(1 << int((r >> 12) % 6));
            if (len_x + len_y > n) continue;
            i = rng.below(n - len_x - len_y + 1), j = i + len_x - 1, k = j + len_y;
        } else {
            const int len = 1 + int((r >> 8) % 3);
            if (len >= n) continue;
            const int from = rng.below(n - len + 1);
            int first, last;
            run_range(st, from, len, first, last);
            if (first == last) continue;
            int to = first + rng.below(last - first);
            if (to >= from) ++to;
            if (to > from) i = from, j = from + len - 1, k = to + len - 1;
            else i = to, j = from - 1, k = from + len - 1;
            sure = true;
        }
        const ll c = k < 0 ? swap_change(st, i, j).c : block_change(st, i, j, k).c;
        if (c > 0 && double(c) > -temp * log((double(r >> 40) + 0.5) / 16777216.0)) continue;
        if (k < 0) {
            swap(st.ord[i], st.ord[j]);
            st.refresh(i, j);
            st.C += c;
        } else {
            if (!sure && !block_valid(st, i, j, k)) continue;
            shift_blocks(st, i, j, k, c);
        }
        if (st.C <= B) return st.ord;
    }
    return best;
}

int GREEDY = 1;

double points_of(const vector<int>& order) {
    State st;
    st.build(order);
    return st.C > B ? -HUGE_VAL : value_of(st.G, st.E, st.C);
}

vector<int> greedy_order(double gain_weight) {
    vector<int> by_ratio(n), order, waiting(n), due(n);
    for (int a = 0; a < n; ++a) by_ratio[a] = a, waiting[a] = int(pred[a].size());
    stable_sort(by_ratio.begin(), by_ratio.end(), smith_less);
    vector<char> placed(n, 0);
    vector<ll> o_before(n), p_before(n);
    ll o_all = 0, cost = 0;
    for (int a = 0; a < n; ++a) o_all += O[a], cost += pout[a] * O[a];
    const double inv_b = 1.0 / double(B);
    for (int k = 0; k < n; ++k) {
        ll o_rest = 0, p_rest = 0, inner = 0;
        fill(due.begin(), due.end(), 0);
        for (int a : by_ratio) {
            if (placed[a]) continue;
            o_before[a] = o_rest, p_before[a] = p_rest;
            inner += pin[a] * o_rest;
            o_rest += O[a], p_rest += pin[a];
            ++due[hi[a]];
        }
        int last = n - 1;
        for (int b = k, run = 0; b < n; ++b)
            if ((run += due[b]) == b - k + 1) { last = b; break; }
        const ll tokens = L0 + o_all - o_rest;
        const int before = k ? order[k - 1] : -1;
        int best = -1;
        double best_value = 0;
        for (int a = 0; a < n; ++a) {
            if (placed[a] || waiting[a] || lo[a] > k || hi[a] > last || (k && !arc_ok[before * n + a])) continue;
            const ll p_left = p_rest - pin[a];
            const ll rest = p_left * (tokens + O[a]) + inner - pin[a] * o_before[a] - O[a] * (p_left - p_before[a]);
            if (cost + pin[a] * tokens + rest > B) continue;
            double value = -double(pin[a] * tokens + rest) * inv_b;
            if (k) value += gain_weight * double(S[before * n + a]) - 2e-6 * double(R[before * n + a]);
            if (best < 0 || value > best_value) best = a, best_value = value;
        }
        if (best < 0) return {};
        placed[best] = 1, cost += pin[best] * tokens;
        order.push_back(best);
        for (int w : succ[best]) --waiting[w];
    }
    return order;
}

int STAGE_SHARE = 50, REACH = 1;
double HOT2 = 0.03;
vector<int> given_lo, given_hi;

bool full(int a) { return given_hi[a] - given_lo[a] == n - 1; }

bool placed_ok(const vector<int>& order) {
    if (int(order.size()) != n) return false;
    vector<int> at(n, -1);
    for (int k = 0; k < n; ++k) {
        const int a = order[k];
        if (a < 0 || a >= n || at[a] >= 0 || k < given_lo[a] || k > given_hi[a]) return false;
        at[a] = k;
    }
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
            if (edge[a * n + b] && at[a] >= at[b]) return false;
    return true;
}

bool only_pins() {
    int pinned = 0;
    for (int a = 0; a < n; ++a) {
        if (!succ[a].empty() || (!full(a) && hi[a] > lo[a])) return false;
        pinned += !full(a);
    }
    return pinned && 4 * pinned <= n;
}

bool only_precedence() {
    bool any = false;
    for (int a = 0; a < n; ++a) {
        if (!full(a)) return false;
        any |= !succ[a].empty();
    }
    return any;
}

vector<int> two_stages(const vector<int>& start) {
    if (!only_pins()) return anneal(start);
    const vector<int> true_lo = lo, true_hi = hi;
    const vector<char> true_ok = arc_ok;
    lo.assign(n, 0), hi.assign(n, n - 1);
    build_arc_ok();
    const vector<int> first = anneal(start, elapsed() + STAGE_SHARE / 100.0 * (TIME_LIMIT - elapsed()));
    lo = true_lo, hi = true_hi, arc_ok = true_ok;
    vector<int> rank(n);
    for (int k = 0; k < n; ++k) rank[first[k]] = k;
    vector<int> back = build_order(rank);
    if (placed_ok(back) && cost_of(back) > B) back = cheapen(back, elapsed() + CHEAPEN_FIRST * TIME_LIMIT, 1);
    return placed_ok(back) && cost_of(back) <= B ? anneal(back, TIME_LIMIT, HOT2) : anneal(start);
}

int SOFT = 1, PRICE = 1, SOFT_SHARE = 50, SOFT_PINS = 0, OWN = 0;
double W_START = 1, W_END = 30, VALID_SHARE = 0.2;

int dev(int a, int t) { return max({0, given_lo[a] - t, t - given_hi[a]}); }

struct Walls {
    vector<uint64_t> near_hi[3], past_hi[3], near_lo[3], past_lo[3];
    vector<int> net;
    vector<ll> pre_net;
    ll DI = 0, DP = 0;

    void build(const State& st) {
        for (int e = 0; e < 3; ++e) near_hi[e].assign(n / 64 + 1, 0), past_hi[e] = near_lo[e] = past_lo[e] = near_hi[e];
        DI = DP = 0;
        net.assign(n, 0), pre_net.assign(n + 1, 0);
        for (int t = 0; t < n; ++t) DI += dev(st.ord[t], t);
        for (int u = 0; u < n; ++u)
            for (int v : succ[u])
                if (st.pos[u] > st.pos[v]) DP += st.pos[u] - st.pos[v], ++net[u], --net[v];
        refresh(st, 0, n - 1);
    }
    void refresh(const State& st, int from, int to) {
        for (int t = from; t <= to; ++t) {
            const int a = st.ord[t], l = given_lo[a], r = given_hi[a];
            const uint64_t bit = 1ULL << (t & 63);
            auto put = [&](vector<uint64_t>& bits, bool on) {
                uint64_t& w = bits[t >> 6];
                w = on ? w | bit : w & ~bit;
            };
            for (int e = 0; e < 3; ++e) put(near_hi[e], r - t <= e), put(past_hi[e], t - r > e), put(near_lo[e], t - l <= e), put(past_lo[e], l - t > e);
            if (SOFT == 2) pre_net[t + 1] = pre_net[t] + net[a];
        }
    }
};

int ones(const vector<uint64_t>& bits, int a, int b) {
    const int wa = a >> 6, wb = b >> 6;
    const uint64_t head = ~0ULL << (a & 63), tail = ~0ULL >> (63 - (b & 63));
    if (wa == wb) return popcount(bits[wa] & head & tail);
    int c = popcount(bits[wa] & head) + popcount(bits[wb] & tail);
    for (int w = wa + 1; w < wb; ++w) c += popcount(bits[w]);
    return c;
}

ll shift_dev(const State& st, const Walls& wl, int a, int b, int d) {
    ll s = 0;
    if (d > 0 && d <= 3)
        for (int e = 0; e < d; ++e) s += ones(wl.near_hi[e], a, b) - ones(wl.past_lo[e], a, b);
    else if (d < 0 && d >= -3)
        for (int e = 0; e < -d; ++e) s += ones(wl.near_lo[e], a, b) - ones(wl.past_hi[e], a, b);
    else
        for (int t = a; t <= b; ++t) s += dev(st.ord[t], t + d) - dev(st.ord[t], t);
    return s;
}

template <class F>
bool block_edges(const State& st, int i, int j, int k, F&& f) {
    const int* pos = st.pos.data();
    if (j - i <= k - j - 1) {
        for (int t = i; t <= j; ++t) {
            const int x = st.ord[t];
            for (int s : succ[x])
                if (pos[s] > j && pos[s] <= k && !f(x, s)) return false;
            if (SOFT == 2)
                for (int p : pred[x])
                    if (pos[p] > j && pos[p] <= k && !f(p, x)) return false;
        }
    } else {
        for (int t = j + 1; t <= k; ++t) {
            const int y = st.ord[t];
            for (int p : pred[y])
                if (pos[p] >= i && pos[p] <= j && !f(p, y)) return false;
            if (SOFT == 2)
                for (int s : succ[y])
                    if (pos[s] >= i && pos[s] <= j && !f(y, s)) return false;
        }
    }
    return true;
}

bool soft_block(const State& st, const Walls& wl, int i, int j, int k, ll& d_i, ll& d_p) {
    const ll lx = j - i + 1, ly = k - j;
    d_p = SOFT == 2 ? ly * (wl.pre_net[j + 1] - wl.pre_net[i]) - lx * (wl.pre_net[k + 1] - wl.pre_net[j + 1]) : 0;
    const bool ok = block_edges(st, i, j, k, [&](int u, int v) {
        const int gap = st.pos[u] - st.pos[v];
        d_p += gap < 0 ? gap + lx + ly : lx + ly - gap;
        return gap > 0 || SOFT == 2;
    });
    if (ok) d_i = shift_dev(st, wl, i, j, int(ly)) + shift_dev(st, wl, j + 1, k, int(-lx));
    return ok;
}

template <class F>
void swap_edges(const State& st, int i, int j, F&& f) {
    const int a = st.ord[i], b = st.ord[j];
    auto at = [&](int x) { return x == a ? j : x == b ? i : st.pos[x]; };
    for (int s : succ[a]) f(a, s, i - st.pos[s], j - at(s));
    for (int p : pred[a]) f(p, a, st.pos[p] - i, at(p) - j);
    for (int s : succ[b])
        if (s != a) f(b, s, j - st.pos[s], i - at(s));
    for (int p : pred[b])
        if (p != a) f(p, b, st.pos[p] - j, at(p) - i);
}

bool soft_swap(const State& st, int i, int j, ll& d_i, ll& d_p) {
    const int a = st.ord[i], b = st.ord[j];
    bool ok = true;
    d_p = 0;
    swap_edges(st, i, j, [&](int, int, int before, int after) {
        d_p += max(after, 0) - max(before, 0);
        ok = ok && (after < 0 || SOFT == 2);
    });
    d_i = dev(a, j) - dev(a, i) + dev(b, i) - dev(b, j);
    return ok;
}

void soft_apply(State& st, Walls& wl, int i, int j, int k) {
    auto flip = [&](int u, int v, int sign) { wl.net[u] += sign, wl.net[v] -= sign; };
    if (k < 0) {
        if (SOFT == 2)
            swap_edges(st, i, j, [&](int u, int v, int before, int after) {
                if ((before > 0) != (after > 0)) flip(u, v, after > 0 ? 1 : -1);
            });
        swap(st.ord[i], st.ord[j]);
        st.refresh(i, j), wl.refresh(st, i, j);
        return;
    }
    if (SOFT == 2)
        block_edges(st, i, j, k, [&](int u, int v) {
            flip(u, v, st.pos[u] < st.pos[v] ? 1 : -1);
            return true;
        });
    rotate(st.ord.begin() + i, st.ord.begin() + j + 1, st.ord.begin() + k + 1);
    st.refresh(i, k), wl.refresh(st, i, k);
}

void soft_range(const State& st, int i, int len, int& first, int& last) {
    first = 0, last = n - len;
    const int end = i + len - 1;
    for (int t = i; t <= end; ++t) {
        const int x = st.ord[t];
        if (OWN >= 0) first = max(first, given_lo[x] - OWN - (t - i)), last = min(last, given_hi[x] + OWN - (t - i));
        if (SOFT == 2) continue;
        for (int p : pred[x])
            if (st.pos[p] < i) first = max(first, st.pos[p] + 1);
        for (int s : succ[x])
            if (st.pos[s] > end) last = min(last, st.pos[s] - len);
    }
    first = min(first, i), last = max(last, i);
}

vector<int> soft_anneal(const vector<int>& start, double until, double hot, double cold) {
    State st;
    st.build(start);
    Walls wl;
    wl.build(st);
    vector<int> best = st.ord;
    Rng rng;
    vector<double> log_u(1 << 16);
    for (int k = 0; k < (1 << 16); ++k) log_u[k] = log((k + 0.5) / 65536.0);
    LIST_SIZE = min(LIST_SIZE, n - 1);
    build_penalty();
    const bool reach = reach_lists;
    reach_lists = false;
    build_lists(st);
    double next_lists = 0.02;
    const double inv_b = 1.0 / double(B);
    double inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
    const double scale = move_scale(st, rng, inv_qg, inv_b);
    const double t_hot = hot * scale, t_cold = cold * scale, begin = elapsed(), span = max(until - begin, 1e-3);
    double temp = t_hot, lam_i = W_START, lam_p = W_START, w_i = 0, w_p = 0;
    double raw = value_of(st.G, st.E, st.C), best_value = raw;
    double list_share = LIST_SHARE;
    ll tried[2] = {0, 0}, done[2] = {0, 0}, seen = 0, clean_i = 0, clean_p = 0;
    for (ll it = 0;; ++it) {
        if (!(it & 1023)) {
            const double frac = (elapsed() - begin) / span;
            if (frac >= 1) break;
            temp = t_hot * pow(t_cold / t_hot, frac);
            if (PRICE == 0) {
                lam_i = lam_p = W_START * pow(W_END / W_START, frac);
            } else if (!(it & 32767) && seen) {
                auto adapt = [&](double& lam, ll clean) {
                    const double share = double(clean) / double(seen);
                    if (share < VALID_SHARE - 0.05) lam = min(lam * 1.2, W_END);
                    else if (share > VALID_SHARE + 0.05) lam = max(lam * 0.85, 0.01);
                };
                adapt(lam_i, clean_i), adapt(lam_p, clean_p);
                seen = clean_i = clean_p = 0;
            }
            w_i = lam_i * temp, w_p = lam_p * temp;
            if (frac >= next_lists) {
                build_lists(st), next_lists += 0.02;
                if (ADAPT) list_share = next_list_share(list_share, tried, done);
            }
        }
        ++seen, clean_i += !wl.DI, clean_p += !wl.DP;
        const uint64_t r = rng.next();
        const double threshold = temp * log_u[r & 65535];
        const int kind = int((r >> 16) % 100);
        int i, j, k = -1;
        Delta d;
        const bool from_list = kind < list_share;
        ++tried[from_list];
        if (from_list) {
            if (!list_draw(st, r, rng.below(n), i, j, k)) continue;
            d = block_change(st, i, j, k);
        } else if ((r >> 44) % 10 < 3) {
            i = rng.below(n);
            int first, last;
            soft_range(st, i, 1, first, last);
            if ((r >> 32) & 1) first = max(first, i - 16), last = min(last, i + 16);
            if (first == last) continue;
            j = first + rng.below(last - first);
            if (j >= i) ++j;
            if (i > j) swap(i, j);
            d = swap_change(st, i, j);
        } else {
            const int len = (r >> 24) % 10 < 7 ? 1 : 2 + int((r >> 28) & 1);
            if (len >= n) continue;
            const int from = rng.below(n - len + 1);
            int first, last;
            soft_range(st, from, len, first, last);
            if ((r >> 32) & 1) first = max(first, from - 16), last = min(last, from + 16);
            if (first == last) continue;
            int to = first + rng.below(last - first);
            if (to >= from) ++to;
            if (to > from) i = from, j = from + len - 1, k = to + len - 1;
            else i = to, j = from - 1, k = from + len - 1;
            d = block_change(st, i, j, k);
        }
        if (st.C + d.c > B) continue;
        ll d_i, d_p;
        if (!(k < 0 ? soft_swap(st, i, j, d_i, d_p) : soft_block(st, wl, i, j, k, d_i, d_p))) continue;
        const double fine = w_i * double(d_i) + w_p * double(d_p);
        if (double(d.g) * inv_qg - 2e-6 * double(d.e) - double(d.c) * inv_b - fine < threshold) continue;
        const double next = value_of(st.G + d.g, st.E + d.e, st.C + d.c);
        if (next - raw - fine < threshold) continue;
        soft_apply(st, wl, i, j, k);
        st.G += d.g, st.E += d.e, st.C += d.c;
        wl.DI += d_i, wl.DP += d_p;
        ++done[from_list];
        raw = next;
        inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
        if (!wl.DI && !wl.DP && raw > best_value) best_value = raw, best = st.ord;
    }
    reach_lists = reach;
    vector<int> rank(n);
    for (int a = 0; a < n; ++a) rank[a] = st.pos[a];
    const vector<int> fixed = build_order(rank);
    return placed_ok(fixed) && points_of(fixed) > best_value ? fixed : best;
}

bool soft_acts() {
    if (!SOFT || n < 3 || (only_pins() && !SOFT_PINS)) return false;
    for (int a = 0; a < n; ++a)
        if (!full(a) || (SOFT == 2 && !succ[a].empty())) return true;
    return false;
}

vector<int> soft_walls(const vector<int>& start) {
    const double mid = HOT * pow(COLD / HOT, SOFT_SHARE / 100.0);
    vector<int> first = soft_anneal(start, elapsed() + SOFT_SHARE / 100.0 * (TIME_LIMIT - elapsed()), HOT, mid);
    if (!placed_ok(first) || cost_of(first) > B) first = start;
    return anneal(first, TIME_LIMIT, mid);
}

int main(int argc, char** argv) {
    if (argc > 1) TIME_LIMIT = atof(argv[1]);
    if (argc > 2) CHAIN_EVERY = atoi(argv[2]);
    if (argc > 3) CHAIN_DEPTH = atoi(argv[3]);
    if (argc > 4) CHAIN_ADAPT = atoi(argv[4]);
    if (argc > 5) GREEDY = atoi(argv[5]);
    if (argc > 6) PAIR_EVERY = atoi(argv[6]);
    if (argc > 7) PAIR_SIZE = min(atoi(argv[7]), MAX_PLACES / 2);
    if (argc > 8) STAGE_SHARE = atoi(argv[8]);
    if (argc > 9) REACH = atoi(argv[9]);
    if (argc > 10) SOFT = atoi(argv[10]);
    if (argc > 11) PRICE = atoi(argv[11]);
    if (argc > 12) SOFT_SHARE = atoi(argv[12]);
    if (argc > 13) W_START = atof(argv[13]);
    if (argc > 14) W_END = atof(argv[14]);
    if (argc > 15) VALID_SHARE = atof(argv[15]);
    if (argc > 16) SOFT_PINS = atoi(argv[16]);
    read_input();
    given_lo = lo, given_hi = hi;
    tighten();
    vector<int> order = build_order();
    reduce_edges();
    if (cost_of(order) > B) order = cheapen(order, CHEAPEN_FIRST * TIME_LIMIT, 1);
    if (cost_of(order) > B) order = repair(order, REPAIR_END * TIME_LIMIT);
    if (cost_of(order) > B) order = cheapen(order, TIME_LIMIT, CHEAPEN_HEAT);
    for (ll q : Q) Q_SUM += q;
    if (cost_of(order) <= B) {
        if (GREEDY) {
            State st;
            st.build(order);
            const vector<int> greedy = greedy_order(1.0 / max(double(Q_SUM + st.G), 1.0));
            if (!greedy.empty() && points_of(greedy) > points_of(order)) order = greedy;
        }
        reach_lists = REACH && only_precedence();
        order = soft_acts() ? soft_walls(order) : STAGE_SHARE ? two_stages(order) : anneal(order);
    }
    string out;
    for (int k = 0; k < n; ++k) out += to_string(order[k] + 1) + (k + 1 < n ? ' ' : '\n');
    fwrite(out.data(), 1, out.size(), stdout);
}
