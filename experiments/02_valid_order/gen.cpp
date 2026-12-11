#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using ll = long long;

mt19937_64 rng;
ll rnd(ll a, ll b) { return a + ll(rng() % (unsigned long long)(b - a + 1)); }
double unif() { return double(rng() >> 11) * 0x1.0p-53; }
bool coin(double p) { return unif() < p; }
ll log_uniform(ll a, ll b) { return clamp(ll(exp(log(double(a)) + unif() * (log(b + 1.0) - log(double(a))))), a, b); }

struct Inst {
    int n = 0;
    ll L0 = 1, B = 1;
    vector<ll> Q, O, pin, pout;
    vector<int> S, R;
    vector<pair<int, int>> edges;
    vector<int> l, r;
};

ll cost_of(const Inst& I, const vector<int>& ord) {
    ll t = I.L0, c = 0;
    for (int a : ord) c += I.pin[a] * t + I.pout[a] * I.O[a], t += I.O[a];
    return c;
}

bool valid(const Inst& I, const vector<int>& ord) {
    vector<int> pos(I.n, -1);
    if (int(ord.size()) != I.n) return false;
    for (int k = 0; k < I.n; ++k) {
        if (pos[ord[k]] >= 0 || k + 1 < I.l[ord[k]] || k + 1 > I.r[ord[k]]) return false;
        pos[ord[k]] = k;
    }
    for (auto [u, v] : I.edges)
        if (pos[u] >= pos[v]) return false;
    return true;
}

enum Kind { RANDOM, SMITH, LOCOPT };
enum Edges { NONE, SPARSE, NEAR, CHAINS, BIG, MAX };
enum Intervals { FULL, WIDE, NARROW, PINNED_ALL, PINNED_SOME, MIXED, ONE_SIDED };
enum Budget { LOOSE, FACTOR, PLUS1, EXACT };
const char* KIND[] = {"random", "smith", "locopt"};
const char* EDGES[] = {"none", "sparse", "near", "chains", "big", "max"};
const char* INTERVALS[] = {"full", "wide", "narrow", "pinned_all", "pinned_some", "mixed", "one_sided"};
const char* BUDGET[] = {"loose", "factor", "plus1", "exact"};

void make_values(Inst& I, bool degenerate, string& tag) {
    const int n = I.n;
    I.Q.resize(n), I.O.resize(n), I.pin.resize(n), I.pout.resize(n);
    I.L0 = coin(0.2) ? (coin(0.5) ? 1 : 200000) : log_uniform(1, 200000);
    const int omode = int(rnd(0, 2));
    for (int i = 0; i < n; ++i) {
        I.O[i] = omode == 0 ? rnd(0, 50000) : omode == 1 ? log_uniform(1, 50000) : rnd(0, 100);
        I.pin[i] = log_uniform(1, 10000), I.pout[i] = log_uniform(1, 10000), I.Q[i] = rnd(0, 100000);
    }
    I.S.assign(size_t(n) * n, 0), I.R.assign(size_t(n) * n, 0);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (i != j) I.S[i * n + j] = int(rnd(0, 100000)), I.R[i * n + j] = int(rnd(0, 1000));
    if (!degenerate) return;
    auto ratio_agent = [&](int i, ll a, ll b) {
        const ll t = rnd(1, min(10000 / b, 50000 / a));
        I.pin[i] = b * t, I.O[i] = a * t;
    };
    const ll a1 = rnd(1, 5), b1 = rnd(1, 5), a2 = rnd(1, 5), b2 = rnd(1, 5), a3 = rnd(1, 5), b3 = rnd(1, 5);
    for (int flags = 0; flags == 0;) {
        tag = " deg=";
        if (coin(0.3)) flags |= 1, tag += "o0,";
        if (coin(0.25)) flags |= 2, tag += "ratio1,";
        if (coin(0.25)) flags |= 4, tag += "ratio3,";
        if (coin(0.3)) flags |= 8, tag += "plim,";
        if (coin(0.25)) flags |= 16, tag += "olim,";
        if (coin(0.3)) flags |= 32, tag += "l0lim,";
        if (coin(0.15)) flags |= 64, tag += "maxcost,";
        if (coin(0.25)) flags |= 128, tag += "zero_qsr,";
        if (coin(0.15)) flags |= 256, tag += "max_qsr,";
        for (int i = 0; i < n; ++i) {
            if (flags & 1) I.O[i] = 0;
            if (flags & 2) ratio_agent(i, a1, b1);
            if (flags & 4) {
                const int c = int(rnd(0, 2));
                ratio_agent(i, c == 0 ? a1 : c == 1 ? a2 : a3, c == 0 ? b1 : c == 1 ? b2 : b3);
            }
            if (flags & 8) I.pin[i] = coin(0.5) ? 1 : 10000, I.pout[i] = coin(0.5) ? 1 : 10000;
            if (flags & 16) I.O[i] = coin(0.5) ? 0 : 50000;
            if (flags & 64) I.O[i] = 50000, I.pin[i] = 10000, I.pout[i] = 10000;
            if (flags & 128) I.Q[i] = 0;
            if (flags & 256) I.Q[i] = 100000;
        }
        if (flags & 32) I.L0 = coin(0.5) ? 1 : 200000;
        if (flags & 64) I.L0 = 200000;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) {
                if (i == j) continue;
                if (flags & 128) I.S[i * n + j] = 0, I.R[i * n + j] = 0;
                if (flags & 256) I.S[i * n + j] = 100000, I.R[i * n + j] = 1000;
            }
    }
}

void make_edges(Inst& I, const vector<int>& ord, Edges mode) {
    const int n = I.n;
    const ll max_pairs = ll(n) * (n - 1) / 2, cap = min<ll>(5000, max_pairs);
    set<pair<int, int>> pairs;
    auto add = [&](int i, int j) {
        if (i > j) swap(i, j);
        if (i != j && ll(pairs.size()) < cap) pairs.insert({i, j});
    };
    auto add_random = [&](ll target, int max_gap) {
        for (ll tries = 0; ll(pairs.size()) < target && tries < 50 * target + 1000; ++tries) {
            const int i = int(rnd(0, n - 1)), j = i + int(rnd(1, max_gap));
            if (j < n) add(i, j);
        }
    };
    if (n >= 2) switch (mode) {
        case NONE: break;
        case SPARSE: add_random(rnd(0, min<ll>(cap, 3 * n)), n); break;
        case NEAR: add_random(rnd(0, cap), int(rnd(1, 3))); break;
        case CHAINS:
            for (int c = int(rnd(1, 5)); c > 0; --c) {
                vector<int> p(n);
                iota(p.begin(), p.end(), 0);
                shuffle(p.begin(), p.end(), rng);
                p.resize(rnd(2, n));
                sort(p.begin(), p.end());
                for (size_t k = 0; k + 1 < p.size(); ++k) add(p[k], p[k + 1]);
            }
            break;
        case BIG: add_random(rnd(0, cap), n); break;
        case MAX:
            if (max_pairs <= 5000) {
                for (int i = 0; i < n; ++i)
                    for (int j = i + 1; j < n; ++j) add(i, j);
            } else {
                if (coin(0.5))
                    for (int i = 0; i + 1 < n; ++i) add(i, i + 1);
                add_random(cap / 2, 5);
                add_random(cap, n);
            }
            break;
    }
    I.edges.clear();
    for (auto [i, j] : pairs) I.edges.push_back({ord[i], ord[j]});
    shuffle(I.edges.begin(), I.edges.end(), rng);
}

void make_intervals(Inst& I, const vector<int>& ord, Intervals mode) {
    const int n = I.n;
    I.l.assign(n, 1), I.r.assign(n, n);
    const int width = int(rnd(0, 5));
    const double pinned = 0.3 + 0.6 * unif();
    for (int k = 0; k < n; ++k) {
        const int a = ord[k], p = k + 1;
        Intervals m = mode;
        if (m == MIXED) m = Intervals(rnd(0, 3));
        if (m == PINNED_SOME) m = coin(pinned) ? PINNED_ALL : coin(0.5) ? FULL : WIDE;
        switch (m) {
            case WIDE: I.l[a] = max<ll>(1, p - rnd(0, n / 2)), I.r[a] = min<ll>(n, p + rnd(0, n / 2)); break;
            case NARROW: I.l[a] = max<ll>(1, p - rnd(0, width)), I.r[a] = min<ll>(n, p + rnd(0, width)); break;
            case PINNED_ALL: I.l[a] = I.r[a] = p; break;
            case ONE_SIDED:
                if (coin(0.5)) I.r[a] = int(min<ll>(n, p + rnd(0, 3)));
                else I.l[a] = int(max<ll>(1, p - rnd(0, 3)));
                break;
            default: break;
        }
    }
}

void local_opt(const Inst& I, vector<int>& ord) {
    const int n = I.n;
    vector<char> edge(size_t(n) * n, 0);
    vector<vector<int>> pred(n);
    for (auto [u, v] : I.edges) edge[u * n + v] = 1, pred[v].push_back(u);
    vector<int> pos(n), agents(n);
    iota(agents.begin(), agents.end(), 0);
    auto sync = [&] { for (int k = 0; k < n; ++k) pos[ord[k]] = k; };
    sync();
    for (bool improved = true; improved;) {
        improved = false;
        shuffle(agents.begin(), agents.end(), rng);
        for (int x : agents) {
            const int i = pos[x];
            ll d = 0;
            int to = i;
            for (int j = i + 1; j < n && to == i; ++j) {
                const int y = ord[j];
                if (edge[x * n + y] || I.l[y] > j || I.r[x] < j + 1) break;
                d += I.O[y] * I.pin[x] - I.O[x] * I.pin[y];
                if (d < 0) to = j;
            }
            d = 0;
            for (int j = i - 1; j >= 0 && to == i; --j) {
                const int y = ord[j];
                if (edge[y * n + x] || I.r[y] < j + 2 || I.l[x] > j + 1) break;
                d += I.O[x] * I.pin[y] - I.O[y] * I.pin[x];
                if (d < 0) to = j;
            }
            if (to == i) continue;
            if (i < to) rotate(ord.begin() + i, ord.begin() + i + 1, ord.begin() + to + 1);
            else rotate(ord.begin() + to, ord.begin() + i, ord.begin() + i + 1);
            sync(), improved = true;
        }
        for (int i = 0; i < n; ++i) {
            const int x = ord[i];
            ll so = 0, sp = 0;
            for (int j = i + 1; j < n; ++j) {
                const int y = ord[j];
                if (edge[x * n + y] || I.r[x] < j + 1) break;
                bool ok = I.l[y] <= i + 1;
                for (int u : pred[y]) ok = ok && pos[u] < i;
                const ll d = I.pin[x] * so - I.O[x] * sp + I.O[y] * sp - I.pin[y] * so + I.O[y] * I.pin[x] - I.O[x] * I.pin[y];
                if (ok && d < 0) {
                    swap(ord[i], ord[j]), sync(), improved = true;
                    break;
                }
                so += I.O[y], sp += I.pin[y];
            }
        }
    }
}

ll brute_min(const Inst& I) {
    const int n = I.n;
    vector<int> pred_mask(n, 0);
    for (auto [u, v] : I.edges) pred_mask[v] |= 1 << u;
    ll best = -1;
    auto dfs = [&](auto& self, int used, int k, ll tokens, ll cost) -> void {
        if (best >= 0 && cost >= best) return;
        if (k == n) { best = cost; return; }
        for (int a = 0; a < n; ++a)
            if (!(used >> a & 1) && (pred_mask[a] & ~used) == 0 && I.l[a] <= k + 1 && k + 1 <= I.r[a])
                self(self, used | 1 << a, k + 1, tokens + I.O[a], cost + I.pin[a] * tokens + I.pout[a] * I.O[a]);
    };
    dfs(dfs, 0, 0, I.L0, 0);
    return best;
}

struct Writer {
    string s;
    bool trap, need_sep = false;
    const char* in_line() {
        static const char* seps[] = {" ", "\t", "  ", " \t", "\n", "\r\n", "\t\n"};
        return trap ? seps[rnd(0, 6)] : " ";
    }
    const char* line_end() {
        static const char* seps[] = {"\n", "\r\n", "\n\n", "\r\n\r\n", " \n", "\t\r\n", " ", "\t"};
        return trap ? seps[rnd(0, 7)] : "\n";
    }
    void put(const string& t) {
        if (need_sep) s += in_line();
        s += t, need_sep = true;
    }
    void eol() { s += line_end(), need_sep = false; }
};

string real(ll v) {
    const ll fr = v % 1000;
    const int least = fr == 0 ? 0 : fr % 100 == 0 ? 1 : fr % 10 == 0 ? 2 : 3;
    string t = to_string(v / 1000);
    if (const int d = int(rnd(least, 3)); d > 0) {
        char b[8];
        snprintf(b, sizeof b, "%03lld", fr);
        t += '.', t += string(b, d);
    }
    return t;
}

void write(const Inst& I, bool trap) {
    Writer w{"", trap};
    const int n = I.n;
    if (trap && coin(0.3)) w.s += coin(0.5) ? "\n" : " ";
    w.put(to_string(n)), w.put(to_string(I.L0)), w.put(to_string(I.B)), w.eol();
    for (int i = 0; i < n; ++i)
        w.put(real(I.Q[i])), w.put(to_string(I.O[i])), w.put(to_string(I.pin[i])), w.put(to_string(I.pout[i])), w.eol();
    for (const vector<int>* mat : {&I.S, &I.R})
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) w.put(real((*mat)[i * n + j]));
            w.eol();
        }
    w.put(to_string(I.edges.size())), w.eol();
    for (auto [u, v] : I.edges) w.put(to_string(u + 1)), w.put(to_string(v + 1)), w.eol();
    for (int i = 0; i < n; ++i) w.put(to_string(I.l[i])), w.put(to_string(I.r[i])), w.eol();
    if (trap && coin(0.5))
        while (!w.s.empty() && (unsigned char)w.s.back() <= ' ') w.s.pop_back();
    fwrite(w.s.data(), 1, w.s.size(), stdout);
}

int draw_n() {
    const double u = unif();
    return u < 0.03 ? int(rnd(1, 2)) : u < 0.10 ? int(rnd(3, 5)) : u < 0.40 ? int(rnd(6, 20)) : u < 0.65 ? int(rnd(21, 99))
         : u < 0.95 ? int(rnd(100, 499)) : 500;
}

void small_brute(Inst& I, string& tag) {
    I.n = int(rnd(1, 8));
    const bool degenerate = coin(0.25);
    make_values(I, degenerate, tag);
    for (ll best = -1; best < 0;) {
        vector<int> p(I.n);
        iota(p.begin(), p.end(), 0);
        shuffle(p.begin(), p.end(), rng);
        const double density = 0.6 * unif();
        I.edges.clear();
        for (int i = 0; i < I.n; ++i)
            for (int j = i + 1; j < I.n; ++j)
                if (coin(density)) I.edges.push_back({p[i], p[j]});
        shuffle(I.edges.begin(), I.edges.end(), rng);
        I.l.resize(I.n), I.r.resize(I.n);
        const int width = int(rnd(0, I.n - 1));
        for (int a = 0; a < I.n; ++a) {
            const int c = int(rnd(1, I.n));
            I.l[a] = int(max<ll>(1, c - rnd(0, width))), I.r[a] = int(min<ll>(I.n, c + rnd(0, width)));
        }
        best = brute_min(I);
        I.B = best + (coin(0.5) ? 0 : 1);
    }
    tag += " edges=" + to_string(I.edges.size()) + " budget=optimum";
}

int main(int argc, char** argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: gen CLASS SEED\n");
        return 2;
    }
    const string cls = argv[1];
    unsigned long long h = 1469598103934665603ULL;
    for (char c : cls) h = (h ^ (unsigned char)c) * 1099511628211ULL;
    rng.seed(h ^ strtoull(argv[2], nullptr, 10) * 0x9E3779B97F4A7C15ULL);

    Inst I;
    string tag;
    bool trap = cls == "format";
    if (cls == "small_brute") {
        small_brute(I, tag);
    } else {
        I.n = cls == "n500" ? 500 : draw_n();
        Kind kind = Kind(rnd(0, 2));
        Edges edges = Edges(rnd(0, 5));
        Intervals iv = Intervals(rnd(0, 6));
        Budget budget = coin(0.5) ? PLUS1 : EXACT;
        bool degenerate = coin(0.15);
        if (cls == "loose") budget = coin(0.4) ? LOOSE : FACTOR;
        else if (cls == "random_tight") kind = RANDOM;
        else if (cls == "smith_tight") kind = SMITH;
        else if (cls == "locopt_tight") kind = LOCOPT;
        else if (cls == "pinned") iv = coin(0.5) ? PINNED_ALL : PINNED_SOME;
        else if (cls == "max_edges") edges = MAX;
        else if (cls == "degenerate") degenerate = true, budget = Budget(rnd(0, 3));
        else if (cls == "format") budget = Budget(rnd(0, 3));
        else if (cls != "n500") {
            fprintf(stderr, "unknown class %s\n", cls.c_str());
            return 2;
        }
        make_values(I, degenerate, tag);
        vector<int> ord(I.n);
        iota(ord.begin(), ord.end(), 0);
        shuffle(ord.begin(), ord.end(), rng);
        if (kind == SMITH)
            stable_sort(ord.begin(), ord.end(), [&](int a, int b) { return I.O[a] * I.pin[b] < I.O[b] * I.pin[a]; });
        make_edges(I, ord, edges);
        make_intervals(I, ord, iv);
        if (kind == LOCOPT) local_opt(I, ord);
        if (!valid(I, ord)) {
            fprintf(stderr, "generator bug: hidden order is invalid\n");
            return 3;
        }
        if (const char* path = getenv("GEN_HIDDEN"))
            if (FILE* f = fopen(path, "w")) {
                for (int a : ord) fprintf(f, "%d ", a + 1);
                fclose(f);
            }
        const ll cost = cost_of(I, ord);
        I.B = budget == LOOSE ? 1000000000000000LL
            : budget == FACTOR ? max(cost, min(1000000000000000LL, ll(double(cost) * (1 + 2 * unif()))))
            : cost + (budget == PLUS1);
        tag += string(" kind=") + KIND[kind] + " edges=" + EDGES[edges] + " iv=" + INTERVALS[iv] + " budget=" + BUDGET[budget];
    }
    fprintf(stderr, "n=%d m=%zu%s\n", I.n, I.edges.size(), tag.c_str());
    write(I, trap);
}
