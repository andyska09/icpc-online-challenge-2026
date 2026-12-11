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

double TIME_LIMIT = 4.3;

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

vector<int> build_order() {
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
            if (best < 0 || smith_less(v, best) || (!smith_less(best, v) && hi[v] < hi[best])) best = v;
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

vector<int> repair(vector<int> order) {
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
            if (now >= TIME_LIMIT || best_cost <= B) break;
            temp = t_hi * pow(t_lo / t_hi, (now - start) / (TIME_LIMIT - start));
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

void reduce_edges() {
    const int words = (n + 63) / 64;
    vector<int> waiting(n), topo;
    for (int v = 0; v < n; ++v) {
        waiting[v] = int(pred[v].size());
        if (!waiting[v]) topo.push_back(v);
    }
    for (size_t k = 0; k < topo.size(); ++k)
        for (int v : succ[topo[k]])
            if (!--waiting[v]) topo.push_back(v);
    vector<uint64_t> reach(size_t(n) * words), far(size_t(n) * words);
    auto has = [&](const vector<uint64_t>& set, int u, int v) { return set[size_t(u) * words + (v >> 6)] >> (v & 63) & 1; };
    for (auto it = topo.rbegin(); it != topo.rend(); ++it) {
        const int u = *it;
        uint64_t* mine = &reach[size_t(u) * words];
        uint64_t* beyond = &far[size_t(u) * words];
        for (int v : succ[u])
            for (int w = 0; w < words; ++w) beyond[w] |= reach[size_t(v) * words + w];
        vector<int> direct;
        for (int v : succ[u])
            if (!has(far, u, v)) direct.push_back(v);
        for (int w = 0; w < words; ++w) mine[w] = beyond[w];
        for (int v : succ[u]) mine[v >> 6] |= 1ULL << (v & 63);
        succ[u] = direct;
    }
    for (int v = 0; v < n; ++v) pred[v].clear();
    for (int u = 0; u < n; ++u)
        for (int v : succ[u]) pred[v].push_back(u);
    arc_ok.assign(size_t(n) * n, 0);
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
            arc_ok[a * n + b] = a != b && !has(reach, b, a) && !has(far, a, b) && max(lo[a], lo[b] - 1) <= min(hi[a], hi[b] - 1);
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

void build_lists(ll G) {
    const double gain_weight = 1.0 / max(double(Q_SUM + G), 1e-9);
    next_of.assign(size_t(n) * LIST_SIZE, 0), prev_of.assign(size_t(n) * LIST_SIZE, 0);
    next_count.assign(n, 0), prev_count.assign(n, 0);
    vector<double> w(n);
    vector<int> idx;
    auto fill = [&](int a, bool follower, int* out, int& count) {
        idx.clear();
        for (int b = 0; b < n; ++b) {
            const int e = follower ? a * n + b : b * n + a;
            if (!arc_ok[e]) continue;
            w[b] = double(S[e]) * gain_weight - 2e-6 * double(R[e]) - penalty[e];
            idx.push_back(b);
        }
        count = min(LIST_SIZE, int(idx.size()));
        partial_sort(idx.begin(), idx.begin() + count, idx.end(), [&](int x, int y) { return w[x] > w[y]; });
        copy(idx.begin(), idx.begin() + count, out);
    };
    for (int a = 0; a < n; ++a) {
        fill(a, true, &next_of[size_t(a) * LIST_SIZE], next_count[a]);
        fill(a, false, &prev_of[size_t(a) * LIST_SIZE], prev_count[a]);
    }
}

vector<int> anneal(const vector<int>& start) {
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
    build_lists(st.G);
    double next_lists = 0.02;

    const double inv_b = 1.0 / double(B);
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
    const double t_hot = HOT * scale, t_cold = COLD * scale, begin = elapsed(), span = max(TIME_LIMIT - begin, 1e-3);
    double temp = t_hot, cur = value_of(st.G, st.E, st.C), best_value = cur;
    double list_share = LIST_SHARE;
    ll tried[2] = {0, 0}, done[2] = {0, 0};
    for (ll& it = MOVES = 0;; ++it) {
        if (!(it & 1023)) {
            const double frac = (elapsed() - begin) / span;
            if (frac >= 1) break;
            temp = t_hot * pow(t_cold / t_hot, frac);
            if (frac >= next_lists) {
                build_lists(st.G), next_lists += 0.02;
                if (ADAPT) {
                    const double by_list = double(done[1]) / double(max<ll>(tried[1], 1));
                    const double by_plain = double(done[0]) / double(max<ll>(tried[0], 1));
                    if (by_list + by_plain > 0)
                        list_share = 0.5 * list_share + 0.5 * min(90.0, max(5.0, 100 * by_list / (by_list + by_plain)));
                    tried[0] = tried[1] = done[0] = done[1] = 0;
                }
            }
        }
        const uint64_t r = rng.next();
        const double threshold = temp * log_u[r & 65535];
        const int kind = int((r >> 16) % 100);
        int i, j, k = -1;
        bool sure = false;
        Delta d;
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
        if (cur > best_value) best_value = cur, best = st.ord;
    }
    return best;
}

double points_of(const vector<int>& order) {
    const ll cost = cost_of(order);
    if (cost > B) return -HUGE_VAL;
    ll G = 0, E = 0;
    for (int k = 0; k + 1 < n; ++k) G += S[order[k] * n + order[k + 1]], E += R[order[k] * n + order[k + 1]];
    return value_of(G, E, cost);
}

ll gain_of(const vector<int>& order) {
    ll G = 0;
    for (int k = 0; k + 1 < n; ++k) G += S[order[k] * n + order[k + 1]];
    return G;
}

int BW;
vector<int> by_rank;
vector<ll> rO, rP, rOP;
vector<int> rlo, rhi;
vector<char> has_pred;
vector<uint64_t> all_bits, pred_bits, released, due_by;
vector<uint64_t> zobrist;
ll O_SUM, POUT_SUM;

constexpr double NO_ARC = -1e300;
vector<double> arc_w;
vector<double> in_best;
vector<double> out_best;

void prepare_beam() {
    by_rank.resize(n);
    for (int a = 0; a < n; ++a) by_rank[a] = a;
    stable_sort(by_rank.begin(), by_rank.end(), smith_less);
    vector<int> rank_of(n);
    for (int r = 0; r < n; ++r) rank_of[by_rank[r]] = r;
    BW = (n + 63) / 64;
    rO.resize(n), rP.resize(n), rOP.resize(n), rlo.resize(n), rhi.resize(n), has_pred.assign(n, 0);
    all_bits.assign(BW, 0), pred_bits.assign(size_t(n) * BW, 0), released.assign(size_t(n) * BW, 0), due_by.assign(size_t(n) * BW, 0);
    O_SUM = POUT_SUM = 0;
    for (int r = 0; r < n; ++r) {
        const int a = by_rank[r];
        rO[r] = O[a], rP[r] = pin[a], rOP[r] = O[a] * pin[a], rlo[r] = lo[a], rhi[r] = hi[a];
        O_SUM += O[a], POUT_SUM += pout[a] * O[a];
        all_bits[r >> 6] |= 1ULL << (r & 63);
        for (int p : pred[a]) pred_bits[size_t(r) * BW + (rank_of[p] >> 6)] |= 1ULL << (rank_of[p] & 63), has_pred[r] = 1;
        for (int k = max(lo[a], 0); k < n; ++k) released[size_t(k) * BW + (r >> 6)] |= 1ULL << (r & 63);
        for (int b = max(hi[a], 0); b < n; ++b) due_by[size_t(b) * BW + (r >> 6)] |= 1ULL << (r & 63);
    }
    mt19937_64 rng(20261222);
    zobrist.resize(n);
    for (auto& z : zobrist) z = rng();
}

void set_weights(double lambda) {
    arc_w.assign(size_t(n) * n, NO_ARC), in_best.assign(n, NO_ARC), out_best.assign(n, NO_ARC);
    for (int ra = 0; ra < n; ++ra)
        for (int rb = 0; rb < n; ++rb) {
            const size_t e = size_t(by_rank[ra]) * n + by_rank[rb];
            if (!arc_ok[e]) continue;
            const double w = lambda * S[e] - 2e-6 * R[e];
            arc_w[size_t(ra) * n + rb] = w, in_best[rb] = max(in_best[rb], w), out_best[ra] = max(out_best[ra], w);
        }
    for (double& w : in_best)
        if (w == NO_ARC) w = 0;
}

struct Round {
    bool finished = false;
    bool exact = true;
    vector<int> order, linear_order;
    double points = -HUGE_VAL;
    double linear = -HUGE_VAL;
};

vector<pair<int, double>> BEAM_ROUNDS;

Round beam_round(int W, bool merge, bool guess, double deadline) {
    Round result;
    const double inv_b = 1.0 / double(B);
    struct Cand {
        double value, past;
        ll c, fit;
        int parent, x;
    };
    const size_t keep = 2 * size_t(W) + 16, cap = 2 * keep;
    vector<Cand> cand;
    cand.reserve(cap);
    struct Slot {
        uint64_t key;
        int stamp, parent, x;
        ll min_c;
    };
    size_t slots = 4;
    while (slots < 2 * size_t(W)) slots *= 2;
    vector<Slot> table(slots, Slot{0, -1, 0, 0, 0});
    vector<uint64_t> set_cur(size_t(W) * BW, 0), set_next(size_t(W) * BW);
    vector<double> past_cur(W, 0), past_next(W), value_cur(W, 0), value_next(W);
    vector<ll> c_cur(W, 0), c_next(W);
    vector<uint64_t> hash_cur(W, 0), hash_next(W);
    vector<int> last_cur(W, -1), last_next(W);
    vector<int> link_parent(size_t(n) * W), link_rank(size_t(n) * W);
    vector<ll> o_before(n), p_before(n);
    vector<int> due(n + 1, 0);
    auto better = [](const Cand& a, const Cand& b) { return a.value > b.value; };

    int size = 1;
    for (int k = 0; k < n; ++k) {
        if (elapsed() > deadline) return result;
        cand.clear();
        double threshold = -HUGE_VAL;
        for (int i = 0; i < size; ++i) {
            if (last_cur[i] >= 0 && value_cur[i] + (guess ? 0 : out_best[last_cur[i]]) < threshold) continue;
            const uint64_t* set = &set_cur[size_t(i) * BW];
            ll o_rest = 0, p_rest = 0, op_rest = 0, d_min = 0;
            double g_rest = 0;
            int early = 0;
            for (int w = 0; w < BW; ++w)
                for (uint64_t bits = ~set[w] & all_bits[w]; bits; bits &= bits - 1) {
                    const int r = w * 64 + countr_zero(bits);
                    o_before[r] = o_rest, p_before[r] = p_rest;
                    d_min += rP[r] * o_rest;
                    o_rest += rO[r], p_rest += rP[r], op_rest += rOP[r];
                    if (rhi[r] < n - 1) ++due[rhi[r]], ++early;
                    g_rest += in_best[r];
                }
            int last = n - 1;
            for (int b = k, run = 0; run < early; ++b) {
                run += due[b], due[b] = 0;
                if (last == n - 1 && run == b - k + 1) last = b;
            }
            const ll T = L0 + O_SUM - o_rest;
            const double* row = last_cur[i] >= 0 ? &arc_w[size_t(last_cur[i]) * n] : nullptr;
            const uint64_t* rel = &released[size_t(k) * BW];
            const uint64_t* dues = &due_by[size_t(last) * BW];
            for (int w = 0; w < BW; ++w)
                for (uint64_t bits = ~set[w] & rel[w] & dues[w]; bits; bits &= bits - 1) {
                    const int r = w * 64 + countr_zero(bits);
                    const double arc = row ? row[r] : 0;
                    if (arc == NO_ARC || value_cur[i] + arc - (guess ? in_best[r] : 0) < threshold) continue;
                    if (has_pred[r]) {
                        bool ready = true;
                        for (int v = 0; v < BW; ++v) ready &= !(pred_bits[size_t(r) * BW + v] & ~set[v]);
                        if (!ready) continue;
                    }
                    const ll c = c_cur[i] + rP[r] * T;
                    const ll p_left = p_rest - rP[r], t_left = T + rO[r];
                    const ll d_left = d_min - rP[r] * o_before[r] - rO[r] * (p_rest - p_before[r] - rP[r]);
                    const ll future = p_left * t_left + d_left;
                    if (c + future + POUT_SUM > B) continue;
                    const double past = past_cur[i] + arc - double(rP[r] * T) * inv_b;
                    const double value = past - double(future) * inv_b + (guess ? g_rest - in_best[r] : 0);
                    if (value < threshold) continue;
                    const ll d_max = (o_rest - rO[r]) * p_left - (op_rest - rOP[r]) - d_left;
                    cand.push_back({value, past, c, B - POUT_SUM - p_left * t_left - d_max, i, r});
                    if (cand.size() == cap) {
                        nth_element(cand.begin(), cand.begin() + keep - 1, cand.end(), better);
                        threshold = cand[keep - 1].value;
                        cand.resize(keep);
                        result.exact = false;
                    }
                }
        }
        int count = 0;
        size_t begin = 0;
        while (count < W && begin < cand.size()) {
            const size_t end = min(cand.size(), begin + size_t(W - count));
            if (end < cand.size()) nth_element(cand.begin() + begin, cand.begin() + end - 1, cand.end(), better);
            sort(cand.begin() + begin, cand.begin() + end, better);
            for (size_t j = begin; j < end; ++j) {
                const Cand& c = cand[j];
                const uint64_t hash = hash_cur[c.parent] ^ zobrist[c.x];
                if (merge) {
                    const uint64_t key = (hash ^ uint64_t(c.x)) * 0x9E3779B97F4A7C15ULL;
                    size_t s = key >> 20 & (slots - 1);
                    for (;; s = (s + 1) & (slots - 1)) {
                        Slot& e = table[s];
                        if (e.stamp != k) {
                            e = {key, k, c.parent, c.x, c.c};
                            break;
                        }
                        if (e.key == key && e.x == c.x &&
                            equal(&set_cur[size_t(e.parent) * BW], &set_cur[size_t(e.parent + 1) * BW], &set_cur[size_t(c.parent) * BW]))
                            break;
                    }
                    Slot& e = table[s];
                    if (e.parent != c.parent) {
                        if (e.min_c <= max(c.c, c.fit)) continue;
                        e.min_c = c.c;
                    }
                }
                for (int v = 0; v < BW; ++v) set_next[size_t(count) * BW + v] = set_cur[size_t(c.parent) * BW + v];
                set_next[size_t(count) * BW + (c.x >> 6)] |= 1ULL << (c.x & 63);
                past_next[count] = c.past, value_next[count] = c.value, c_next[count] = c.c, hash_next[count] = hash, last_next[count] = c.x;
                link_parent[size_t(k) * W + count] = c.parent, link_rank[size_t(k) * W + count] = c.x;
                ++count;
            }
            begin = end;
        }
        if (begin < cand.size()) result.exact = false;
        if (!count) {
            result.finished = true;
            return result;
        }
        size = count;
        set_cur.swap(set_next), past_cur.swap(past_next), value_cur.swap(value_next), c_cur.swap(c_next), hash_cur.swap(hash_next), last_cur.swap(last_next);
    }
    vector<int> order(n);
    for (int i = 0; i < size; ++i) {
        for (int k = n - 1, j = i; k >= 0; --k) order[k] = by_rank[link_rank[size_t(k) * W + j]], j = link_parent[size_t(k) * W + j];
        const double points = points_of(order);
        if (points > result.points) result.points = points, result.order = order;
        if (past_cur[i] > result.linear) result.linear = past_cur[i], result.linear_order = order;
    }
    result.finished = true;
    return result;
}

vector<int> beam_search(vector<int> best, double deadline, bool guess) {
    prepare_beam();
    BEAM_ROUNDS.clear();
    double best_points = points_of(best);
    const int max_w = 100'000'000 / (8 * n + 500);
    for (int W = 1;;) {
        set_weights(1.0 / max(double(Q_SUM + gain_of(best)), 1.0));
        const double start = elapsed();
        const Round round = beam_round(W, true, guess, deadline);
        if (!round.finished) break;
        const double took = elapsed() - start, left = deadline - elapsed();
        BEAM_ROUNDS.push_back({W, took});
        const bool improved = round.points > best_points;
        if (improved) best = round.order, best_points = round.points;
        if (round.exact) {
            if (!improved) break;
            continue;
        }
        int next = min(2 * W, max_w);
        if (took * (double(next) / W) * 1.1 > left) next = min(next, int(W * left / (took * 1.1)));
        if (next <= W) break;
        W = next;
    }
    return best;
}

double BEAM_SHARE = 0.1;
int GUESS = 0;

int main(int argc, char** argv) {
    if (argc > 1) TIME_LIMIT = atof(argv[1]);
    if (argc > 2) BEAM_SHARE = atof(argv[2]);
    if (argc > 3) GUESS = atoi(argv[3]);
    if (argc > 4) HOT = atof(argv[4]);
    read_input();
    tighten();
    vector<int> order = build_order();
    if (cost_of(order) > B) order = repair(order);
    reduce_edges();
    for (ll q : Q) Q_SUM += q;
    if (BEAM_SHARE > 0) order = beam_search(order, elapsed() + BEAM_SHARE * (TIME_LIMIT - elapsed()), GUESS);
    if (cost_of(order) <= B && BEAM_SHARE < 1) order = anneal(order);
    string out;
    for (int k = 0; k < n; ++k) out += to_string(order[k] + 1) + (k + 1 < n ? ' ' : '\n');
    fwrite(out.data(), 1, out.size(), stdout);
    return 0;
}
