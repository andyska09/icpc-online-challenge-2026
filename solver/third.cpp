#include <algorithm>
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

double TIME_LIMIT = 4.3;  // seconds from the start; the judge allows 5 s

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
    // A real in thousandths. The format allows at most 3 digits after the point, so this is exact.
    ll milli() {
        ll v = integer() * 1000;
        if (p < buf.size() && buf[p] == '.') {
            ++p;
            for (ll scale = 100; digit(); scale /= 10) v += (buf[p++] - '0') * scale;
        }
        return v;
    }
};

// Agents and positions are 0-based.
int n;
ll L0, B;
vector<ll> Q, O, pin, pout;  // Q in thousandths
vector<int> S, R;            // n*n, in thousandths
vector<vector<int>> succ, pred;
vector<char> edge;           // edge[u*n+v]: u must run before v
vector<int> lo, hi;          // allowed positions, tightened by the precedence constraints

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

// u -> v forces pos(v) >= lo[u] + 1 and pos(u) <= hi[v] - 1, so every valid order keeps the tightened intervals.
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

// Smith's rule: putting a before b gives the lower Cost iff O_a * pin_b < O_b * pin_a.
bool smith_less(int a, int b) { return O[a] * pin[b] < O[b] * pin[a]; }

ll cost_of(const vector<int>& order) {
    ll tokens = L0, cost = 0;
    for (int a : order) cost += pin[a] * tokens + pout[a] * O[a], tokens += O[a];
    return cost;
}

// Fills positions 0..n-1 in turn with the Smith-best agent that keeps the rest feasible.
// The rest fits in positions k+1.. iff the chosen agent has hi <= last, where [k, last] is the first window
// that the agents due in it fill exactly (Hall's condition). The earliest-deadline agent always qualifies.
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
        if (best < 0) best = int(find(placed.begin(), placed.end(), 0) - placed.begin());  // only on an illegal input
        placed[best] = 1;
        order.push_back(best);
        for (int w : succ[best]) --waiting[w];
    }
    return order;
}

// A move keeps the order valid: it checks the precedence constraints and the interval of every agent that moves.
constexpr ll INVALID = 1LL << 62;

// The Cost change when the agent at position i moves to position j and the agents between shift by one.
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

// The Cost change when the agents at positions i and j trade places.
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

// Simulated annealing on Cost alone, until Cost <= B or the time runs out.
// The end temperature is tiny: agents with small O and p decide the last units of Cost, and B can be that tight.
vector<int> repair(vector<int> order) {
    if (n < 2) return order;
    mt19937 rng(20261222);
    uniform_real_distribution<double> unit(0, 1);
    auto draw = [&](int& i, int& j) {  // mostly short moves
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

// The search state: the order with what the O(1) updates need.
struct State {
    vector<int> ord, pos;
    vector<ll> pre_o, pre_p;  // sums of O and pin over the positions before k
    ll G = 0, E = 0, C = 0;   // gain and risk in thousandths, exact Cost

    void build(const vector<int>& order) {
        ord = order;
        pos.assign(n, 0), pre_o.assign(n + 1, 0), pre_p.assign(n + 1, 0);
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
        }
    }
};

ll Q_SUM;

// ln(points) without its constant part.
double value_of(ll G, ll E, ll C) {
    return log(max(double(Q_SUM + G), 1e-9)) - 2e-6 * double(E) - double(C) / double(B);
}

struct Delta {
    ll g, e, c;
};

// The agents at positions i < j trade places.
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

// The run X = [i..j] and the run Y = [j+1..k] trade places. One of them is short: a moved agent or a moved run.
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

struct Rng {
    uint64_t s = 0x9E3779B97F4A7C15ULL;
    uint64_t next() {
        s ^= s << 7;
        s ^= s >> 9;
        return s;
    }
    int below(int m) { return int((next() >> 32) * uint64_t(m) >> 32); }
};

ll MOVES = 0;  // tried moves of the last search, for the speed report of a test

constexpr double HOT = 0.3, COLD = 0.001;  // start and end temperature, as a share of the mean change of a swap

// Simulated annealing on the points from a valid order. Three moves: swap two agents, move one agent,
// move a run of 2 or 3 agents. The budget and the constraints hold after every move.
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

    const double inv_b = 1.0 / double(B);
    double inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
    double scale = 0;
    for (int k = 0; k < 2000; ++k) {
        const int i = rng.below(n - 1), j = i + 1 + rng.below(n - 1 - i);
        const Delta d = swap_change(st, i, j);
        scale += fabs(double(d.g) * inv_qg - 2e-6 * double(d.e) - double(d.c) * inv_b);
    }
    scale = max(scale / 2000, 1e-12);
    const double t_hot = HOT * scale, t_cold = COLD * scale, begin = elapsed(), span = max(TIME_LIMIT - begin, 1e-3);
    double temp = t_hot, cur = value_of(st.G, st.E, st.C), best_value = cur;
    for (ll& it = MOVES = 0;; ++it) {
        if (!(it & 1023)) {
            const double frac = (elapsed() - begin) / span;
            if (frac >= 1) break;
            temp = t_hot * pow(t_cold / t_hot, frac);
        }
        const uint64_t r = rng.next();
        const double threshold = temp * log_u[r & 65535];
        const int kind = int((r >> 16) % 10);
        int i, j, k = -1;
        Delta d;
        if (kind < 3) {
            i = rng.below(n), j = rng.below(n);
            if (i == j) continue;
            if (i > j) swap(i, j);
            d = swap_change(st, i, j);
        } else {
            const int len = kind < 7 ? 1 : 2 + int((r >> 24) & 1);
            if (len >= n) continue;
            const int from = rng.below(n - len + 1);
            const int to = (r >> 32) & 1 ? rng.below(n - len + 1) : from + rng.below(33) - 16;
            if (to < 0 || to > n - len || to == from) continue;
            if (to > from) i = from, j = from + len - 1, k = to + len - 1;
            else i = to, j = from - 1, k = from + len - 1;
            d = block_change(st, i, j, k);
        }
        if (st.C + d.c > B) continue;
        // ln(1 + x) <= x, so a move that fails this cheap test fails the exact test too.
        if (double(d.g) * inv_qg - 2e-6 * double(d.e) - double(d.c) * inv_b < threshold) continue;
        const double next = value_of(st.G + d.g, st.E + d.e, st.C + d.c);
        if (next - cur < threshold) continue;
        if (k < 0) {
            if (!swap_valid(st, i, j)) continue;
            swap(st.ord[i], st.ord[j]);
            st.refresh(i, j);
        } else {
            if (!block_valid(st, i, j, k)) continue;
            rotate(st.ord.begin() + i, st.ord.begin() + j + 1, st.ord.begin() + k + 1);
            st.refresh(i, k);
        }
        st.G += d.g, st.E += d.e, st.C += d.c;
        cur = next;
        inv_qg = 1.0 / max(double(Q_SUM + st.G), 1e-9);
        if (cur > best_value) best_value = cur, best = st.ord;
    }
    return best;
}

int main(int argc, char** argv) {
    if (argc > 1) TIME_LIMIT = atof(argv[1]);
    read_input();
    tighten();
    vector<int> order = build_order();
    if (cost_of(order) > B) order = repair(order);
    for (ll q : Q) Q_SUM += q;
    if (cost_of(order) <= B) order = anneal(order);
    string out;
    for (int k = 0; k < n; ++k) out += to_string(order[k] + 1) + (k + 1 < n ? ' ' : '\n');
    fwrite(out.data(), 1, out.size(), stdout);
}
