# Methods

This note answers one question. Which published methods can win points on our problem, and
which of them fit in one C++ file (standard library, 64 KB, 256 MB, one thread, about 4 s,
N = 500)? It covers the three parts of the problem: the neighbour part (G and E), the
constraints, and the cost part. [sources.md](../sources.md) lists each source and says how
much of it we read. A claim from a source that we did not read says "through" the source
that we read.

Words in this note:

- **ATSP**: the asymmetric travelling salesman problem. Visit all nodes once, and the arc
  i→j can cost more or less than j→i. Our neighbour part is an ATSP path. A dummy node 0
  turns the path into a cycle ([points_bound.md](points_bound.md)).
- **Arc cost** of a tour: the ATSP part alone. **Gap**: how far the arc cost of a tour is
  above the best tour or above a bound, in %.
- **HK bound**: the Held-Karp bound, the linear-programming (LP) lower bound of the ATSP. On
  random matrices the best tour is at most 0.29% above it.
- **AP**: the assignment problem. It gives each node one arc out and one arc in, at the least
  arc cost. The result is a set of cycles, not one tour. The Hungarian method solves it.
- **SOP**: the sequential ordering problem, an ATSP path with precedence constraints.
- **TSPTW**: the TSP with time windows. Each node must be visited inside a time interval.
  Our position intervals are time windows where each step takes 1 time unit and waiting is
  not allowed.
- **1|prec|ΣwC**: one machine, precedence constraints, least weighted sum of finish times.
  Our cost part is this problem, with job length O_i and weight p_in_i.
- **Normalized seconds** (Johnson et al. 2002): run times converted to a 500 MHz Alpha
  computer from about 2000. A 2026 core is many times faster. We did not measure the factor.

## 1. Summary

Verdict: **build** = in the first plan, **maybe** = test after the plan, **skip** = no.
Size is our own estimate of new C++ lines, unless the row says otherwise.

| method | part | reported quality (size, time) | what to build | our extra terms and constraints | licence | verdict |
|:--|:--|:--|:--|:--|:--|:--|
| Assignment + Karp-Steele patching ("Patch") | neighbour | random matrices: 6.50% above HK at 316 nodes, 2.66% at 1000, in 0.22 / 1.9 normalized s ([Johnson 2002](../papers/johnson2002_atsp_heuristics.md), Table 1.12). 4.56% above AP at 500 ([Zhang 1999](../papers/zhang1999_truncated_dfbnb_atsp.md), Table 1). Structured classes: 10-23% at 316 | Hungarian + patch loop, about 100 lines. We have it | sees arcs only. Blind to cost and constraints | own code | **keep** as a seed and a bound |
| Contract-or-patch (COP, Glover et al. 2001, through Johnson 2002) | neighbour | random: 3.15% (316), 2.66% (1000). Structured: 9-23% at 316 | repeated AP after merging 2-cycles, about 150 lines | arcs only | own code | **skip**: Zhang is better for a little more time |
| Zhang's truncated depth-first branch and bound | neighbour | random: 0.16% (316, 0.47 s), 0.04% (1000, 7.6 s). Classes with a small AP gap: at most 0.27% at 316. Structured classes with a large AP gap: 4.3-14% (Johnson 2002, Table 1.7). Below 0.21% above AP at 1000 on three random classes, and faster than the KP local search (Zhang 1999) | AP that re-solves with one augmenting path per child, a search over included and excluded arcs, about 250 lines | arcs only. Arcs that the constraints forbid fit in as excluded arcs | own code | **maybe**: the best fast arc seed for loose, gain-heavy tests. Blind to cost |
| Exact AP-based branch and bound (Carpaneto-Toth, Miller-Pekny 1991) | neighbour | random matrices solved exactly up to 500,000 nodes (Miller-Pekny, through [Helsgaun 2000](../papers/helsgaun2000_lkh_report.md)). Exact by Concorde for random 316 nodes: 109 normalized s | Zhang's search run to the end | arcs only | own code | **skip** in the solver. CP-SAT and `elkai` already check us |
| Fixed-depth segment moves: 3-opt without reversal, Or-opt (move a run of 1-3 nodes), iterated 3-opt with double-bridge kicks | all | random: 3-opt 58.6% (316). Iterated 3-opt 13.3% (316), 27.1% (1000). Structured: iterated 3-opt 2.3-4.2% (316) (Johnson 2002, Tables 1.6, 1.9) | we have it: SA, 4·10⁷ moves/s | every term in O(1) per move (§2.1). Constraints in O(1) with the structures of §2.2 | own code | **keep** as the base move set. Not enough alone on random arcs |
| Kanellakis-Papadimitriou (KP) and iterated KP (IKP) (through Johnson 2002, [Zhang 1999](../papers/zhang1999_truncated_dfbnb_atsp.md)) | neighbour | random: KP 6.95% (316), 8.99% (1000). IKP 0.74% (316, 3.2 s), 1.29% (1000, 29.6 s). Structured: IKP 1.8-4.1% (316) | variable-depth search without reversal: add an arc, which closes a cycle, then break the cycle with a second arc, and repeat. Plus the best double-bridge move by dynamic programming in O(N²), and kicks. About 500 lines | each closed move is a reorder of a few segments, so the full objective costs O(k²). Check the constraints when the move closes | own code | **build**: the biggest known step up from our class on random arcs, and it works on paths without reversal |
| LKH (Helsgaun) and LKH-3 | all | random: 0.08% (316, 7.9 s), 0.03% (1000, 75.6 s). Structured: 0.99-2.33% (316), best of all methods in Johnson 2002. LKH-3: SOP, 163 instances: 9 better, 150 equal, 4 worse than the best known. TSPTW, 900 instances: 47 better, 853 equal ([Helsgaun 2017](../papers/helsgaun2017_lkh3_report.md), §4). The report gives no run times. The SOP runs took 100,000 s per instance ([Libralesso 2020](../papers/libralesso2020_sop_tree_search.md)) | 2n-node transformation, subgradient 1-trees, α-nearness candidates, 5-opt engine, kicks, penalties. The LKH-3 source is 1.07 MB of C in 180 files | the penalty P comes before the arc cost C, in a fixed order. A non-arc objective must go into P, as LKH-3 does for the minimum latency problem (`Penalty_TRP.c`) | academic and non-commercial use only. No redistribution of modified versions without written permission (`LICENSE`, read) | **skip** the code. Use its published ideas (§2.1) |
| EAX genetic algorithm for the ATSP ([Nagata & Soler 2012](../papers/nagata2012_ga_atsp.md)) | neighbour | 27 TSPLIB ATSP instances up to 443 nodes: mean 0.011% above the optimum, 0.26 s mean per run (100 tours, Xeon 2.93 GHz). With 300 tours: the optimum in all 100 runs on 26 of 27. 126 instances of up to 315 nodes: the optimum found on 121, mean 0.1-10.8 s. No results on random matrices | 100 local optima (3-opt), AB-cycles, EAX-1AB crossover, subtour merging, SEL2 replacement. The ATSP code is not public. The MIT code for the symmetric TSP is 91 KB, 3,100 lines | a child is a parent plus one AB-cycle plus merges, so it is a bounded k-opt move and the full objective is cheap. Precedence and intervals break many children: they need repair or a penalty | MIT for `GA-EAX` (keep the notice) | **maybe**: the strongest ATSP GA on TSPLIB, untested on random arcs and on constraints |
| SOP-3-exchange (Gambardella & Dorigo 2000, through [Skinderowicz 2017](../papers/skinderowicz2017_improved_acs_sop.md)) and its SA version (Skinderowicz 2017) | constraints | with an ant colony, 120 s, SOPLIB 200-700 nodes: new best on 10 instances. But on instances with 1% precedence it stays 16-21% above the best known (500 nodes: mean 1557 vs 1316) | lexicographic scan with labels and a stack of start nodes, about 200 lines | this is our "exchange of two neighbouring runs". It adds an enumeration of only the valid moves. Intervals fit in with a running minimum (§2.2) | own code | **build** |
| Ant colony (ACS, EACS) for the SOP | constraints | as the row above | pheromone matrix, construction, local search, about 300 lines | construction can price cost exactly | own code | **skip**: few iterations in 4 s. Skinderowicz's gain came from SA inside the local search |
| Beam search with prefix equivalence ([Libralesso et al. 2020](../papers/libralesso2020_sop_tree_search.md)) | constraints, cost | SOPLIB 200-700 nodes, 600 s: proves the optimum of every instance with 30% and 60% precedence (500 nodes, 30%: at most 6.2 s). New best on 6 of 7 open instances. 15%: its best values came after 16-220 s. 1%: about 3 times the best known (4079 vs 1316 at 500 nodes) | beam of partial orders, children = agents that can come next, a hash table on (set, last agent), about 250 lines | prefix cost of D is exact. Depth = position, so intervals cost O(1). The equivalence stays exact with D (§2.2) | the code is GPL-3.0 (not read). Write from the paper | **build** for constrained tests |
| Beam-ACO ([López-Ibáñez & Blum 2010](../papers/lopezibanez2010_beamaco_tsptw.md)) | constraints | TSPTW up to 200 customers: mean 0.00-0.16% above the best known, one class 2.09%, 60 s (300 s at 200). Asymmetric `rbg` instances of 150-235 nodes: 0.06-0.61% in 25-43 s. A valid tour in every run | probabilistic beam (width 5), pheromone, random completions to rank partial tours, insertion local search with a lexicographic (violations, cost) comparison | as beam search | own code | **maybe**: take its parts (lexicographic comparison, early break on a hopeless move) into the rows above |
| Compressed annealing (Ohlmann & Thomas 2007, abstract and results through López-Ibáñez 2010) | constraints | SA with a window penalty whose weight grows during the run. 200 customers: 0.13-0.25% above the best known, 50 s. Wide windows, 150-200 customers: 0.98-1.50%. Some classes valid in only 84-98% of runs | a penalty weight schedule in our SA | intervals and the budget as penalties | own code | **maybe**: lets SA cross invalid orders on tight tests. Test against SOP-3-exchange |
| General VNS for TSPTW (da Silva & Urrutia 2010, Mladenović et al. 2013, through [Amghar et al. 2019](../papers/amghar2019_tsptw_cirrelt.md)) | constraints | not read | phase 1: VNS on the sum of violations with Or-opt-1. Phase 2: descent over Or-opt-1/2, insertion, 2-opt. Removes incompatible arcs first | same moves as our SA | own code | **skip**: no new moves, and we already find valid orders |
| Balas-Simonetti dynamic program (DP) (Balas & Simonetti 2001, through [Pacheco et al. 2022](../papers/bs_neighbourhood_pdtsp2021.md) and López-Ibáñez 2010) | all | exact for TSPTW `rbg` instances of 150-235 nodes (best known, 0.00%) in 37-2765 s, but no valid tour on 2 instances (López-Ibáñez 2010, Table 7). As a neighbourhood inside a genetic search for pickup and delivery: without it the mean gap rises from 0.395% to 0.416% (Pacheco 2022, Table 7) | shortest path in a layered graph, O(k²·2^(k−2)·n) time (Pacheco 2022, §3.6), about 250 lines | the DP state fixes the set of earlier agents, so D is exact. Intervals per layer, precedence by bitmask | own code | **build**: the only method here that is exact on the full objective inside its neighbourhood |
| Sidney decomposition ([Correa & Schulz 2005](../papers/correa2005_single_machine_prec.md)) | cost | an optimal order follows it. Any order that follows it costs at most 2 times the optimum (Chekuri-Motwani 1999, Margot et al. 2003, through Correa & Schulz) | max flow plus a search on the ratio, about 150 lines | cost and precedence only, not the intervals | own code | **build** (cheap): a start order and a bound |
| LP bounds for 1\|prec\|ΣwC (Potts 1980, [Chudak & Hochbaum 1999](../papers/chudak1999_prec_wct.md)) | cost | the Chudak-Hochbaum LP has half-integral corners and one minimum cut solves it. Every known 2-approximation follows Sidney (Correa & Schulz 2005) | a minimum cut on about n²/2 pair nodes | cost and precedence only | own code | **maybe**, in `tools/` only |
| Lawler 1978, series-parallel precedence (through Correa & Schulz 2005) | cost | exact in polynomial time, but only for series-parallel precedence graphs | | | | **skip**: our graphs are general |
| Move evaluation by concatenation of segments ([Silva et al. 2012](../papers/silva2012_mlp_gils_rvnd.md)) | all | minimum latency problem up to 1000 nodes: O(1) amortized cost per move for any move made of a bounded number of segments | prefix sums, §2.1 | our D has the same property | own code | **build** (inside every move) |
| Arc elimination and interval tightening (LKH-3 `TSPTW_Reduce.c`, read. "Strong infeasibility" of Carlton & Barnes, through López-Ibáñez 2010) | constraints | no separate numbers | transitive closure of "i must come before j", once, with bitsets | forbids arcs and shortens move scans. Also tightens the AP bound | own code | **build** |

## 2. Answers

### 2.1 Neighbour part

**What the big study found.** Johnson et al. (2002) ran 12 heuristics on 12 classes of
ATSP instances with 100 to 3,162 nodes. On random matrices (class `amat`: each arc an
independent random integer) the AP bound lies only 0.04-0.65% below HK, and the best tour
only 0.01-0.29% above HK (Table 1.12). There, methods built on the AP win, and fixed-depth
local search loses badly. On structured classes where the AP bound is 5-20% below HK
(`crane`, `coin`, `stilt`, `rtilt`, Table 1.2), the AP methods lose and LKH wins (Tables 1.7,
1.10).

Random matrices, % above HK (normalized seconds), from Johnson et al. 2002, Tables 1.6-1.12:

| method | 316 nodes | 1000 nodes |
|:--|--:|--:|
| 3-opt without reversal | 58.57 (1.75) | 83.77 (5.8) |
| iterated 3-opt, 10N kicks | 13.27 (2.59) | 27.12 (14.3) |
| KP | 6.95 (0.36) | 8.99 (2.3) |
| Patch | 6.50 (0.22) | 2.66 (1.9) |
| COP | 3.15 (0.15) | 2.66 (0.6) |
| IKP | 0.74 (3.19) | 1.29 (29.6) |
| Zhang | 0.16 (0.47) | 0.04 (7.6) |
| LKH (version 1.1, 2N trials) | 0.08 (7.89) | 0.03 (75.6) |
| optimum | 0.08 | 0.02 |

The transcript of this paper comes from character recognition, which drops some decimal
points. I checked each number above against the summary in Table 1.5.

**Our numbers agree with the study.** Our SA is 22% above LKH-3 at 500 nodes. That is the
class of iterated 3-opt (13% at 316, 27% at 1000). Our patched AP tour is 6% above LKH-3.
Patch is 6.5% and 2.7% above HK, and 4.56% above AP at 500 nodes in Zhang (1999). LKH-3 sits
on the AP bound because the AP gap of random matrices is tiny. So more SA time will not close
the gap: iterated 3-opt with 10N kicks still sits at 13-27%.

**Methods at most about 1% above the best at N ≈ 500 in seconds.** On random arcs: Zhang
(0.16% at 316 in 0.47 s), LKH (0.08% in 7.9 s) and IKP (0.74% in 3.2 s), all normalized.
On structured classes with a large AP gap only LKH stays near 1-2.6% at 316. IKP gives 1.8-4.1% there and Zhang
4.3-14% (Johnson 2002, Tables 1.7, 1.9, 1.10). EAX finds the optimum of TSPLIB ATSP instances
up to 443 nodes in about 1-2 s (Nagata & Soler 2012, Tables 1-2). No source tests EAX on
random matrices.

**AP-based methods.** Patch (Karp-Steele): solve the AP, then join the two largest cycles at
the cheapest pair of broken arcs, and repeat (Johnson 2002, §3.2). Zhang: a depth-first branch
and bound on the AP. It breaks one cycle of the AP solution in all k ways, solves each child
with one augmenting path, and patches each child. Zhang (1999) stops at the first complete
tour. The version in Johnson (2002, §3.2) goes on while a child is cheaper than the best tour.
Carpaneto-Toth and Miller-Pekny run the same search to the end. All of them
price arcs only.

**Kanellakis-Papadimitriou.** It is Lin-Kernighan for directed tours without segment
reversal. It searches odd k-opt moves in a sequence: remove an arc, add an arc that closes a
cycle, add a second arc that breaks the cycle, and repeat while the partial gain stays
positive. A second phase looks for the best double-bridge move, which reorders 4 segments
(a, b, c, d) to (b, a, d, c), by dynamic programming in O(N²). The iterated version kicks with
random double-bridge moves (Johnson 2002, §3.3-3.4, Zhang 1999, §2).

**How LKH treats asymmetric instances** (Helsgaun 2000, 2017, Johnson 2002, §3.4):

1. Transformation: each node i becomes a pair (i, i′) with the edge i–i′ forced into the tour.
   The arc i→j becomes the edge i′–j. So 500 nodes become a symmetric instance with 1000.
2. Candidates: α(i, j) is how much the least 1-tree grows if the edge (i, j) must be in it. A
   1-tree is a spanning tree plus one extra edge. Node penalties π from subgradient
   optimization move the 1-tree closer to a tour. All α values cost O(n²). Each node keeps its
   5 α-nearest edges (Helsgaun 2000, §4).
3. Moves: a sequential 5-opt basic move. LKH-3 uses a special 5-opt that mostly does not
   reverse segments, plus a restricted set of 4-, 5- and 6-opt moves, double-bridge kicks and
   a population of 10 tours (Helsgaun 2017, §2.3, §3.2).
4. Constraints: each tour has a pair (P, C). P is the penalty and C the arc cost. A tour is
   better if its P is smaller, or if P is equal and C is smaller. LKH-3 computes P in O(N)
   after each tentative move (§2.2). For the minimum latency problem, P is the latency itself
   (`Penalty_TRP.c`).

A reduced version from scratch needs all four parts plus a tour structure. I estimate it at
several thousand lines, which does not fit 64 KB next to the rest. IKP gets most of the gain
on random arcs with a much smaller engine. So I recommend an IKP-style engine first, with
three ideas from LKH: candidate lists, double-bridge kicks, and the (P, C) comparison. A cheap
candidate list for us is the k arcs of least AP reduced cost per node (cost minus the two
Hungarian dual values). This is my proposal. No source that I read compares it with
α-nearness.

**Which methods survive our cost term.** The cost D is a sum over ordered pairs of agents,
not over arcs. An AP solution is a set of cycles with no order, so the AP methods (Patch,
COP, Zhang, exact AP search) cannot price D. Our test agrees: the patched AP tour lost to SA
once the cost counted.

Move-based methods survive, and the cost is not a full-evaluation term for them. Let O(S) and
P(S) be the sums of O and p_in over a segment S. For any order made of segments S₁ … S_k:

D(S₁ S₂ … S_k) = Σᵢ D(Sᵢ) + Σ_{i<j} O(Sᵢ) · P(Sⱼ).

D of a segment [x..y] of the current order comes from prefix sums in O(1):
D([1..y]) = D([1..x−1]) + D([x..y]) + O([1..x−1]) · P([x..y]). A reversed segment has
D(rev S) = O(S)·P(S) − Σ_{a∈S} O_a·p_a − D(S). So every k-opt move costs O(k²) for D. This is
the same principle as the move evaluation of Silva et al. (2012) for the minimum latency
problem. A brute-force check on 2,000 random orders of up to 9 agents confirms the three
formulas (`scratch/00_methods/check_formulas.py`).

So:

- Or-opt, 3-opt, KP and double-bridge moves: exact full objective in O(1) per move.
- LKH-3: arcs steer the moves, and the full objective decides at the close, as for TRP.
- EAX: a child differs from its parent by one AB-cycle and a few merges, so it is a bounded
  k-opt move. Select children by the full objective.
- Beam search and the Balas-Simonetti DP build orders from the left, so D is exact (§2.2).
- Only methods that build a new order from nothing need an O(n) full evaluation. That costs
  about 500 multiply-adds, which is also cheap.

### 2.2 Constraints

**Mapping.** Precedence makes our problem an SOP. The intervals make it a TSPTW where each
step takes 1 time unit. One difference: in a TSPTW an early node waits, but our position is
exact, so an early agent is also a violation. Validity alone is easy: it is a one-machine
schedule of unit jobs with release times, deadlines and precedence, which scheduling theory
solves in polynomial time (from memory, not read). Our solver already builds
valid orders with the earliest deadline and Hall's condition. The budget is what makes
validity hard ([02_valid_order](experiment_logs/02_valid_order.md)).

**The literature splits by how tight the constraints are.** On SOPLIB, tree search proves the
optimum of every instance with 30% or 60% precedence, and is competitive at 15%. At 1% it is
3 times worse than the best known (Libralesso 2020). Ant colony with SOP-3-exchange is strong
at 15-60% but 16-21% above the best known at 1% (Skinderowicz 2017, Tables 5-6). LKH-3 holds
the best known values of the 1% instances after 100,000 s runs (Libralesso 2020, §4). So near
the ATSP, arc engines win. With many constraints, tree search and DP win. Our instances can
fall on both sides. Our M ≤ 5000 edges cover at most 4% of the 124,750 pairs at N = 500, but
their transitive closure and the intervals can fix many more pairs.

**SOP-3-exchange** (Gambardella & Dorigo 2000, as Skinderowicz 2017 describes it in §4.1). The
move swaps two neighbouring blocks: left = positions h+1..i, right = i+1..j. It removes 3 arcs
and adds 3, and keeps the inner order of each block. The forward scan fixes h, grows the left
block one agent at a time, and for each left block grows the right block one agent at a
time. Labels make the precedence test O(1): when the left block gains agent u, every
successor v of u gets label[v] = count. When the right block meets an agent with that label,
no longer right block can be valid either, so the scan stops. A full scan is O(n³). The
backward scan is the mirror. The "OR-exchange" variant keeps the left block at 1-3 agents. A
stack of start nodes (the "don't push stack") keeps the search on changed parts. Skinderowicz
(2017) puts a Metropolis test inside the scan (SOP-3-exchange-SA).

Our intervals fit into the same scan. This is my derivation. A brute-force check on 3,000
random instances of up to 9 agents confirms the two tests and the two stop rules
(`check_formulas.py`). After the swap, each right agent moves |left| places earlier, and each
left agent moves |right| places later. Keep m = min over the left block of (r − pos). It does
not change while the right block grows. Stop when |right| > m. Also stop when the new right agent x has
pos_x − |left| < l_x, because x stays in every longer right block. Both tests are O(1). The
cost change is O(right)·P(left) − O(left)·P(right), and the arc change is 3 arcs out, 3 in.

**LKH-3 for SOP and TSPTW** (source code, read). The SOP penalty is the number of violated
precedence pairs (`Penalty_SOP.c`). The TSPTW penalty is the sum of lateness
(`Penalty_TSPTW.c`). Both cost O(N) per move and stop early when they pass the current best.
The SOP start tour is a random topological order that prefers candidate arcs
(`SOP_InitialTour.c`). A repair rebuilds a topological order and prefers the current rank
(`SOP_RepairTour.c`). `TSPTW_Reduce.c` computes which nodes must come before which from the
windows, takes the transitive closure, removes the impossible arcs, and adds the pairs as
precedence. Our version: the arc i→j is impossible if j must come before i, or if some w must
lie between them, or if no position k has k ∈ [l_i, r_i] and k+1 ∈ [l_j, r_j].

**Beam search with prefix equivalence** (Libralesso 2020). A node of the tree is a prefix of
the order. Its children add one agent whose predecessors are all placed. Each level keeps the
W best prefixes by prefix cost alone (W is the beam width). Two prefixes with the same set of
agents and the same last agent are equivalent, and the worse one is dropped (a hash table). The beam width
doubles each round until time runs out. A stronger bound (spanning tree) made it worse,
because it was slower.

It fits our problem well. When agent v joins a prefix with output sum O(prefix), D grows by
p_v·(L0 + O(prefix)) exactly. Two equivalent prefixes have the same O(prefix) and the same
remaining agents, so the cheaper one is never worse, also with D. The depth is the position,
so the interval test is O(1). Hall's condition, which our solver already uses, removes
prefixes that cannot finish. At N = 500 a round of width W evaluates about N²·W/2 children.
So W reaches about 10³ in 4 s.

**Beam-ACO** (López-Ibáñez & Blum 2010). A probabilistic beam search guided by pheromone.
It keeps 5 partial tours and looks at up to 7 extensions per step. One random completion
ranks each partial tour. An insertion local search compares tours by (violations, cost). It
breaks a scan early when a node can no longer be placed after another ("strong time-window
infeasibility"). Results are in the table.

**Compressed annealing** (Ohlmann & Thomas 2007, abstract and results through López-Ibáñez
2010). SA that accepts tours that break windows, with a penalty weight that grows during the
run. At the end only valid tours are cheap.

**General VNS** (da Silva & Urrutia 2010, through Amghar et al. 2019). Phase 1 minimizes the
sum of violations with Or-opt-1 moves and random kicks of up to 8 moves. Phase 2 runs a
descent over Or-opt-1 and Or-opt-2 in both directions, insertion and 2-opt. A preprocessing
step removes incompatible arcs. Their 400-customer benchmark was later solved exactly in
minutes by tree search ([Soulignac 2025](../papers/tsptw_beware2025.md), §1).

**Balas-Simonetti DP** (through Pacheco et al. 2022, §3.6). Fix a reference order σ and an
integer k. Allow every order π in which j comes after i whenever σ(j) ≥ σ(i) + k. The best
such order is a shortest path in a layered graph. A node of layer i holds the agent at
position i and the sets of agents placed early or late relative to σ. Time O(k²·2^(k−2)·n),
memory O(k·2^(k−2)·n). The state fixes the set of earlier agents, so D, the intervals and the
precedence are all exact.

For narrow intervals it is an exact solver. This is my derivation. A check of every valid order
of 340 random instances with up to 9 agents confirms it (`check_formulas.py`,
`check_bs_wide.py`).
Let w be the largest r_i − l_i, and sort σ by l_i. The agents with l in [l_i, l_i + w] all sit
in positions [l_i, l_i + 2w], so there are at most 2w + 1 of them. So σ(j) ≥ σ(i) + 2w + 2
gives l_j > l_i + w ≥ r_i, and every valid order puts j after i. So k = 2w + 2 covers all
valid orders. With w = 5, k = 12: about 144 · 1024 · 500 ≈ 7·10⁷ steps. For wide intervals the
DP is a large neighbourhood around the incumbent, with k ≈ 8-12.

### 2.3 Cost part

**The problem.** 1|prec|ΣwC is strongly NP-hard (Lawler 1978, Lenstra & Rinnooy Kan 1978,
through Correa & Schulz 2005). For us a job is an agent with length O_i and weight p_in_i.

**Sidney decomposition** (Correa & Schulz 2005, §2). An initial set is a set of agents that
holds all predecessors of its members. Its ratio is ρ(I) = p_in(I) / O(I). Take an initial set
of largest ratio, put it first, and repeat on the rest. Sidney (1975) proved that some
cost-optimal order follows this decomposition. The coarsest decomposition is unique and
polynomial to compute (Lawler, Picard & Queyranne, Margot et al.). Any order that follows it
costs at most 2 times the optimum (Chekuri & Motwani 1999, Margot et al. 2003). Correa & Schulz
show that every known 2-approximation follows it (§1). For series-parallel precedence,
Lawler's algorithm is exact.

How to compute it (my reading, not yet built): for a fixed λ, the initial set that
maximizes p_in(I) − λ·O(I) is a maximum-weight closure, and one minimum cut finds it (Picard
1976, from memory, not read). Start with λ = ρ of all agents left. Find the best set I. If
its value is above 0, set λ = ρ(I) and repeat. Then remove I and continue. At N = 500 and
M = 5000 each cut is on 502 nodes. An initial set whose agents all have O = 0 has an
infinite ratio, so it comes first.

**(a) A better start.** Sort by Sidney blocks, and inside a block by ratio with a topological
order. Then repair the intervals with the earliest-deadline rule that our solver uses. The
guarantee is only a factor 2. No source that I read reports typical gaps on random
instances.

**(b) A tighter bound under precedence.** Three bounds, from cheap to strong:

1. Pairwise bound: each pair pays min(O_a·p_b, O_b·p_a), but a pair with a fixed order pays
   its fixed term. Precedence (with transitive closure) fixes pairs, and so do intervals with
   r_a < l_b. Cost O(n²). This is Potts' LP with only the pair and precedence constraints
   (Correa & Schulz 2005, constraints 1b and 1d).
2. Sidney split: pairs in different blocks pay their fixed term, and pairs inside a block use
   bound 1 with the precedence pairs only. It is valid because some order that is cost-optimal
   under precedence follows the blocks, and the intervals only remove orders. The interval
   pairs must stay out of the blocks, because Sidney's theorem ignores the intervals. Use the
   larger of bounds 1 and 2. A brute-force check on 300 random instances of up to 7 agents
   confirms that the best order that follows the blocks is cost-optimal, and that bound 2
   holds (`check_formulas.py`).
3. The Chudak-Hochbaum LP: Potts' LP with only the transitivity constraints that touch a
   precedence pair. One minimum cut solves it (Chudak & Hochbaum 1999). At N = 500 the cut
   graph has about 125,000 pair nodes. This belongs in `tools/bound.cpp`, not in the solver.

Bound 2 attacks the "cost: constraints" loss, which was 13% on average on the tight family
([01_points_bound](experiment_logs/01_points_bound.md)).

**Problems that mix an arc cost with a completion-time cost.**

- Minimum latency (TRP/MLP): the latency sums the arrival times, and the arcs set the times.
  GILS-RVND uses moves with O(1) evaluation by concatenation, up to 1000 nodes. It needs about
  1500 s at 500 nodes on 2012 hardware (Silva et al. 2012, Table 6). LKH-3 puts the latency
  into P: 21 better and 109 equal of 130 instances (Helsgaun 2017, §4).
- TSPTW with makespan: Beam-ACO and GVNS carry over with small changes (López-Ibáñez et al.
  2013, through Soulignac 2025. Amghar et al. 2019).
- One machine with sequence-dependent setup times and weighted tardiness (1|s_ij|ΣwT):
  iterated local search with a fast filter. A move is fully evaluated only if its O(1) setup
  change looks promising ([Subramanian & Farias
  2017](../papers/subramanian2017_smwtt_setup_ils.md), abstract and §1).

None of them matches our mix. In all of them the arcs feed the finish times. Ours is
separable: an arc sum plus a node-only weighted finish time. So the cost change of a move
depends only on which blocks pass each other, not on the arcs. That makes our cost easier to
evaluate than theirs, but no source tells how to trade the two parts against each other.

## 3. Plan

Ranked by the points I expect. The constrained tests come first, because our SA still gains
0.5-0.9 points per instance between 2 s and 20 s there. The top 10 are less than 0.2%
apart, which is about 0.05 points on a test that gives 25 points.

1. **A valid-move engine.** Preprocess (interval tightening, transitive closure, arc
   elimination). Enumerate only valid moves with the SOP-3-exchange scan, labels for
   precedence and the running minimum for intervals. Price every move exactly in O(1) with the
   segment formulas of §2.1. Accept with the Metropolis test inside the scan.
   *Experiment:* first, a brute-force check that the O(1) delta and the validity test agree
   with a full evaluation on random moves of N ≤ 9 instances. Then, on the constrained dev
   instances, compare the points at 4 s with the current SA at 4 s and at 20 s. Success: it
   closes at least half of the 4 s → 20 s gap.
2. **Beam search with prefix equivalence** on the full objective (λ-linearized gain, exact D,
   intervals, Hall's condition), widening until a time share runs out. Its best order seeds
   engine 1. *Experiment:* on N ≤ 9, a beam that exhausts the tree must return the
   brute-force optimum. On the dev set, compare the points by family and constraint density
   with engine 1 alone. Expect a win on tight families and a loss on loose ones.
3. **The Balas-Simonetti DP** as a large neighbourhood around the incumbent (k ≈ 10), and as an
   exact solver when 2w + 2 ≤ 12. *Experiment:* with k ≥ N on N ≤ 9 it must match brute force.
   On narrow-interval instances, compare with CP-SAT on the linearized objective. On the dev
   set, measure the points that the DP adds after engine 1.
4. **An arc engine for loose tests:** candidate lists of least AP reduced cost, Or-opt plus a
   KP-style variable-depth search without reversal, double-bridge kicks, a seed from Patch
   or Zhang. The full objective decides each closed move. *Experiment:* on unconstrained N = 500
   instances with random and structured S, compare the arc gap with LKH-3 (`elkai`) at 4 s.
   The target is at most 1%, near IKP's 0.74% at 316. Then compare the points on the `gain`
   family.
5. **Sidney decomposition and the bounds of §2.3.** *Experiment:* on N ≤ 9 without intervals,
   the brute-force cost-optimal order must follow the computed blocks, and each bound must lie
   at or below the best valid cost. On the 1000 instances of experiment 01, measure how much
   the "cost: constraints" factor shrinks. Then test the Sidney order as a start on the `cost`
   family.

Next in line: EAX for the ATSP if engine 4 stays above 1%, and a compressed-annealing penalty
if engine 1 stalls on tight tests.

## 4. Open questions

- **No source covers our mix:** an ATSP path, a weighted finish-time term, precedence,
  position intervals, a hard budget and a logarithmic gain term, all at once.
- **Intervals without waiting.** The TSPTW literature lets a vehicle wait. No source that I
  read studies windows on exact positions.
- **The budget.** No source treats a hard limit on ΣwC next to an arc objective. Experiment 02
  shows that a budget at a local optimum of Cost is the hard case.
- **The gain term.** ln(Q+G) is concave. We linearize it with λ = 1/(Q+G) and recompute λ.
  No source checks this for routing.
- **Random arcs and EAX.** EAX has no published results on random matrices. The Johnson et al.
  times are from 2002 hardware, so the time ranking can differ today.
- **Gap to points.** A 1% arc gap moves the points by ΔG/(Q+G), and that depends on the
  spread of S. With S uniform on [0, 100], G is near its maximum and the arc gap costs few
  points. We must measure this per family on our instances.
- **Licences.** The LKH code is for academic and non-commercial use, and modified versions
  must not be redistributed without written permission. A prize contest can count as
  commercial, and a submission gives the code to the judge. So do not copy LKH code. Rewrite
  from the papers. Copyright covers the code, not the published method, but we are not
  lawyers, and the safe way is to ask the author before any reuse of code. `GA-EAX` is MIT: a
  copy is allowed if the notice stays in the file. The beam search code is GPL-3.0: a copy
  makes our solver GPL-3.0, so rewrite it.
- **What I did not get.** The full text of Gambardella & Dorigo 2000, Ohlmann & Thomas 2007,
  da Silva & Urrutia 2010, Balas & Simonetti 2001, Kanellakis & Papadimitriou 1980, Sidney
  1975, Lawler 1978, Chekuri & Motwani 1999, Margot et al. 2003 and Hall et al. 1997 (paywalls,
  or a mirror that blocks scripts). The IRIDIA and Roskilde sites did not answer. I used the
  descriptions in the papers that cite them.
