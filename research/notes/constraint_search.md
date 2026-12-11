# Search under constraints

This note answers one question. Which published methods keep a search for the best order
effective when constraints block its small moves, and which of them fit our solver? It covers
two families: large neighbourhood search, and search through invalid orders with a penalty
whose weight adapts.
[methods.md](methods.md) is the earlier survey. This note does not repeat it.
[sources.md](../sources.md) lists each source and says how much of it I read. A claim from a
source that I did not read says "through" the source that I read. "My derivation" marks a
claim that no source makes.

Words in this note:

- **LNS**: large neighbourhood search. One step removes part of the order ("ruin", "destroy")
  and puts the removed items back ("recreate", "repair"). Ruin and recreate (R&R) is the same
  idea under another name.
- **ALNS**: adaptive LNS. It has several ruin and recreate methods and picks them by weights
  that follow their recent success.
- **SISR**: slack induction by string removals. An LNS that removes a few short runs
  ("strings") of neighbouring items and puts them back one by one at the best place.
- **Penalty search**: the search also visits invalid orders. Each violation costs a penalty in
  the objective. The weight of the penalty adapts during the run.
- **Time warp**: a penalty for time windows in vehicle routing. A late vehicle "travels back
  in time" to the end of the window and pays for it, so the delay does not spread to the
  later stops.
- **Wall**: my word. An item that stops a run move: a pinned item, or an item whose interval
  leaves fewer free places than the run length (the bits `stuck_lo` and `stuck_hi` in
  `solver/main.cpp`).
- **Displacement** of an item: how far its position lies outside its interval,
  max(0, l − pos, pos − r).
- **Valid** order: all constraints hold, the budget too.

## 1. Summary

Verdict: **build** = in the first plan, **maybe** = test after the plan, **skip** = no. Times
are as the papers report them, on their computers.

| method | family | reported quality (size, time) | what to build for us | how our constraints fit | licence of code | verdict |
|:--|:--|:--|:--|:--|:--|:--|
| LNS (Shaw 1998, through [Pisinger & Ropke 2010](../papers/pisinger2010_lns_chapter.md) and [Ropke 2006](../papers/ropke2006_phd_thesis_alns.md)) | LNS | VRPTW, "competitive" at the time. No numbers read | related removal, exact repair by truncated branch and bound, accept only improvements | exact repair of a few items. We have it for windows (experiments 12, 16) | none | **skip**: the exact window repairs gave no gain |
| Ruin and recreate (Schrimpf et al. 2000, through their US patent 6,418,398) | LNS | 56 Solomon VRPTW instances of 100 customers: 36 better, 12 equal, 8 worse than the best known at the time, 40,000 steps in about 30 min (233 MHz) | radial, random or string ruin, best insertion in random order, threshold accepting | every state stays valid, so no penalty is needed | patent expired (Google Patents: "Expired - Fee Related") | **skip** as such: SISR is its modern form |
| ALNS ([Ropke & Pisinger 2006](../papers/ropke2006_phd_thesis_alns.md), ch. 4. Pisinger & Ropke 2007, ch. 6) | LNS | PDPTW, 100-1000 locations: 0.19-2.36% above the best known, 49-2916 s (1.5 GHz). Solomon VRPTW: 0.36% above the optimum, 47 s (3 GHz) | 3-7 ruin methods, greedy and regret-k insertion with noise, adaptive weights, SA acceptance. Removes 4 to min(100, 0.4n) items | positions are not times: a reinsertion shifts all later items. Needs count bounds (§2.3) | Santini's C++ library is GPL-3.0. Python `alns` is MIT | **skip**: 2-117 ms per step. Few steps fit in 4 s |
| SISR ([Christiaens & Vanden Berghe 2016](../papers/christiaens2016_asb_rr_report.md), report version) | LNS | CVRP X set, 100-1000 customers: 0.17% above the best known on average, 60 min on average. Best of 3 methods on 500-1000 customers | 1-3 strings, 10 items on average, greedy insertion with blinks (β = 0.01), SA from T = 100 to 1 | a string next to a wall plus count bounds lets items cross the wall with good arcs | original code not public. A Java copy exists (Guillen et al. 2020, through Vidal 2022), licence not checked | **maybe**: as a rare move inside our SA (rank 3, §8) |
| Penalty with adaptive weight (Vidal et al. 2012, 2013, [HGS-CVRP 2022](../papers/vidal2022_hgs_cvrp.md)) | penalty | without the time-window relaxation, HGSADC loses 0.4-1.2 percentage points on 6 VRPTW sets ([Vidal 2013](../papers/vidal2013_hgsadc_vrptw_cirrelt.md), Table 9). HGS-CVRP: 0.11% above the best known at 2.4n s | penalty = weight × violation. Every 100 steps: weight × 1.2 if less than 15% of the results are valid, × 0.85 if more than 25% | displacement of each item, a separable sum. O(1) for our moves with prefix sums (§3.3) | HGS-CVRP and PyVRP are MIT | **build** (rank 1) |
| Time warp (Nagata, Bräysy & Dullaert 2010, through Vidal 2013 and [Schneider 2012](../papers/schneider2012_phd_thesis_time_travel.md)) | penalty | best known on 184 of 356 VRPTW instances (abstract, through a search). Gehring-Homberger 1000 customers: total distance 2,040,661 in 186 min (through Vidal 2013, Table 6) | a late stop pays and resets its clock to the window end | not needed: our positions do not carry a delay (§3.3) | none | **skip** the warp. Keep its lesson: check the O(1) penalty against a full count |
| Compressed annealing (Ohlmann & Thomas 2007, through [López-Ibáñez 2010](../papers/lopezibanez2010_beamaco_tsptw.md) and [Doole 2007](../papers/doole2007_compressed_annealing_primer.md)) | penalty | TSPTW, 150-200 customers: 0.98-1.50% above the best known, 36-50 s. A valid tour in only 84-98% of the runs on some classes | SA whose penalty weight grows with the run: λ = λ̂(1 − e^(−γk)) | same as the row above, with a fixed schedule in place of the adaptive rule | none | **build** as one arm of rank 1 |
| SA with R&R as its move (SISR, ALNS) | hybrid | see the SISR and ALNS rows | our SA plus one LNS move at a small share | as SISR | as SISR | **maybe** (rank 3) |

## 2. Large neighbourhood search

### 2.1 What it does

**Shaw (1998), the first LNS** (through Pisinger & Ropke 2010, §2, and Ropke 2006, ch. 4).
Remove related customers: close in space, close in time, or on the same route. Reinsert them
with a truncated branch and bound inside a constraint solver. Accept only an improvement.
Start with one removed customer and remove more over time. From memory, not read: the
truncation was a limited discrepancy search.

**Ruin and recreate** (Schrimpf, Schneider, Stamm-Wilbrandt & Dueck 2000). I read only their
patent, through a tool that summarizes a page, and only its first 100,000 characters. Ruins:
radial (a random node and its A − 1 nearest neighbours), random (A random nodes) and sequential
(A succeeding nodes of one route), with A ≤ F·N (F = 0.3 radial, F = 0.5 random). Recreate:
best insertion of the removed nodes in random order. The VRPTW runs used threshold accepting.
The patent says that every state stays admissible, so no penalty terms are needed, and that
the recreate step takes about 90% of the time.

**ALNS** (Ropke & Pisinger 2006, read in the technical report version in Ropke's thesis).

- Ruin: Shaw removal by relatedness, random removal, worst removal (the items with the largest
  cost share). Shaw and worst removal pick from a sorted list with the bias y^p (p = 6 and 3).
- Recreate: basic greedy and regret-k insertion. Regret-k inserts first the item with the
  largest sum of differences between its best and its k − 1 next best places. Each insertion
  cost can get noise of ±0.025 · max distance.
- Selection: a roulette wheel by weights. Each segment of 100 steps adds a score of 33 for a
  new global best, 9 for a better new solution, 13 for an accepted worse new solution. The new
  weight is 0.9 · old + 0.1 · score per use.
- Acceptance: SA. The start temperature accepts a 5% worse solution with probability 0.5.
  Cooling factor 0.99975 per step. 25,000 steps.
- Size of the ruin: a random number in [4, min(100, ξn)]. ξ = 0.4 was best: from 1.75% (ξ =
  0.05) down to 0.49% above the best (Table 2).

Pisinger & Ropke 2007 (ch. 6 of the same thesis, read in part) adds four ruins, among them a
time-oriented one that removes items served at about the same time. It lowers the ruin to
[min(0.1n, 30), min(0.4n, 60)]. It observes that large moves are proposed during the whole
run, but late in the run only small ones are accepted. So the authors suggest a smaller ruin
near the end.

**SISR** (Christiaens & Vanden Berghe, report of 2016, read §4-8. The journal version of 2020
is not read).

- Ruin: pick a random seed customer. Walk its list of nearest customers. From each new route
  met, remove one string that holds that customer. The string length is random in [1, 10]. On
  average 10 customers go, in 1 to 3 strings for long routes. With probability 0.5 a "split
  string" keeps a few inner customers in place.
- Recreate: sort the removed customers (random, by demand, far first, close first, with weights
  4, 4, 2, 1). Insert each at its best place. While it scans the places, it skips each one with
  probability β = 0.01 ("blinks"). So the k-th best place wins with probability
  (1 − β)·β^(k−1).
- Acceptance: SA, exponential cooling from T = 100 to T = 1. The number of steps grows linearly
  from 30·10⁶ (100 customers) to 300·10⁶ (1000 customers).
- The authors argue that adjacent strings create "slack" where the removed customers can be
  rearranged. Removing 1 to 5 scattered customers does not.

**The authors' own view.** Ropke (2006, ch. 4, §2) states the choice that this note is about:
small moves "can have difficulties in moving from one promising area of the solution space to
another, when faced with tightly constrained problems". One answer is to visit invalid
solutions with relaxed constraints. "We take another approach": moves that rearrange up to
30-40% of the requests. Pisinger & Ropke (2010, §4) add that LNS suits problems with a
partition (routes, bins) better than TSP variants, and that they know only a few LNS
applications to the TSP.

### 2.2 Reported quality

| method | problem | size | result | time per run |
|:--|:--|:--|:--|:--|
| ALNS (Ropke & Pisinger 2006, Table 4) | PDPTW, Li & Lim | 100-1000 locations, 354 instances | 0.19, 0.72, 2.36, 0.93, 1.73, 2.26% above the best known (100 to 1000). Single LNS: 0.50-4.29% | 49-2916 s, 1.5 GHz Pentium 4 |
| ALNS (Pisinger & Ropke 2007, Table 2) | VRPTW, Solomon, distance only | 25 / 50 / 100 customers | 0.02 / 0.19 / 0.36% above the optimum | 5 / 15 / 47 s, 3 GHz Pentium 4 |
| regret insertion alone (Ropke & Pisinger 2006, Table 1) | PDPTW tuning set | 50-100 requests | 26.0-40.7% above the best | 0.02 s |
| SISR report (Table 7) | CVRP, X set | 100-1000 customers | 0.17% above the best known on average (UHGS 0.27%, ILS-SP 0.60%). Best on 500-1000 customers | 60 min on average, 2.6 GHz Xeon |
| SISR (Java copy) in Vidal 2022 | CVRP, X set | 100-1000 | 0.19% (HGS-CVRP 0.11%) | 2.4n s |

The last line of the ALNS table matters for us: a greedy insertion alone is poor (26-41%), but
inside the LNS loop it works. I found no LNS paper on the SOP or on the TSPTW alone. A web
search found a 2026 paper on LNS with precedence constraints for many agents. It removes the
successors of the removed tasks too. I did not read it.

### 2.3 How it maps to our constraints

This section is my derivation. No source treats exact positions.

**Positions make reinsertion hard.** In routing, a removed customer leaves its route shorter.
In our order, a removed item shifts every later item one place to the left. Each reinsertion
shifts them back to the right. A pinned item q must end with exactly q − 1 items before it. So
a ruin that removes a items before the pin must reinsert exactly a items before it.

**Two ways to ruin.**

1. *Holes*: the removed items leave empty places, and the recreate fills them. No other item
   moves. This is a k-cycle of swaps. Experiments 16 and 17 tested its exact form (two windows
   of 3-4 places, best placement by dynamic programming). It gave +0.05 to +0.07 points on
   mixed intervals and nothing on average.
2. *Closed gaps*: the other items close up, as in routing. Each kept item j at index i in the
   short order needs c_j items inserted before it, with l_j − i ≤ c_j ≤ r_j − i. Along the
   order, c never falls. A valid completion exists if, at every index, the largest lower bound
   so far is at most the smallest upper bound from there on. An insertion at gap t raises c by
   1 for all items after t. With a prefix maximum of the lower bounds and a suffix minimum of
   the upper bounds, the test for one gap is O(1). The arrays cost O(window) per insertion.

**Walls as routes.** The walls cut the order into parts. Each part must hold an exact number
of items. That is a VRP whose routes have an exact capacity. SISR answers capacity in the
CVRP with strings that make room. Here, a string on each side of a wall lets items cross the
wall in both directions while the counts stay right.

**Precedence.** Insert an item only after its placed predecessors and before its placed
successors. A dead end (no valid gap) rejects the step. A precedence-aware ruin removes an item
together with some of its direct successors or predecessors.

**The budget.** `greedy_order` already checks the budget while it builds: it adds the cost of
the rest in Smith order, which is a lower bound. The recreate can use the same test.

**The objective.** The arc change of one insertion is O(1). The cost change is
O_x · p(after) + p_x · O(before) with prefix sums over the short order. The final value of
the full order is exact in O(window) with the segment formulas of methods.md §2.1.

### 2.4 Time for one step at N = 500

- ALNS: 25,000 steps took 49 s at 100 locations and 2916 s at 1000 (Ropke & Pisinger 2006,
  Table 4). That is 2 to 117 ms per step on a 1.5 GHz Pentium 4. Even 10 times faster, 4 s
  hold a few hundred to 20,000 steps.
- SISR: my arithmetic from the report. About 52·10⁶ steps in 5.2 min for 100-250 customers
  (about 6 µs per step), and about 225·10⁶ steps in 152 min for 500-1000 (about 40 µs).
- Our case, my estimate. A ruin of 10 items in a window of ±30 places, and a recreate that
  scans the window: about 10 × 60 gap tests plus 10 array updates, about 1-3 µs. So 4 s hold
  10⁶ steps if LNS had all the time, and 10⁴-10⁵ at a 1-10% share. SISR used 30-300·10⁶
  steps. So LNS cannot be our whole search in 4 s. It can only be a rare move.

### 2.5 Size and licence

- An SISR-style move with count bounds, blinks and SA acceptance: about 300-400 lines of C++,
  my estimate.
- A full ALNS with 3-7 ruins, regret-k, noise and weights: about 600-900 lines, my estimate.
- Code: the C++ ALNS library of A. Santini is GPL-3.0. The Python package `alns` is MIT. The
  original SISR code is not public. The R&R patent has expired. We write from the papers.

## 3. Search through invalid orders

### 3.1 What it does

**Adaptive weights** (Vidal et al. 2012, CIRRELT-2010-34, §4.1, read).

- Penalized cost = cost + σ_C · max(0, t − D) + σ_Q · max(0, q − Q).
- Every 100 offspring, measure the share ξ of offspring that are valid after the local search.
  If ξ ≤ ξ_REF − 0.05, multiply the weight by 1.2. If ξ ≥ ξ_REF + 0.05, multiply it by 0.85.
  ξ_REF = 0.2. Each constraint has its own weight and its own share.
- The start weights are "not particularly critical" if they have the order of magnitude of the
  objective.

**HGSADC for time windows** (Vidal et al. 2013, CIRRELT-2011-61, read §3-5).

- The time windows, the load and the route duration are relaxed. The fleet size stays hard.
- Late arrival pays a time warp (next paragraph). Waiting is free.
- Two populations: valid and invalid solutions. An invalid offspring gets a "repair" with
  probability 0.5: the local search again with penalties × 10, then × 100.
- Move evaluation by concatenation: each subsequence keeps duration, time warp, earliest and
  latest start, distance and load. Two subsequences combine in O(1) (Proposition 1). They keep
  this data only for prefixes, suffixes and subsequences of fewer than 20 stops.
- Parameters: µ = 25, λ = 40, nbElit = 8, nclose = 3, |Γ| = 40, ξ_REF = 0.2, P_rep = 0.5.

**HGS-CVRP** (Vidal 2022, read §2, §4, §5 in part). The same rule for the load. Six
parameters: µ = 25, λ = 40, nElite = 4, nClosest = 5, Γ = 20, ξ_ref = 0.2. Repair with 10×
penalties, probability 0.5. MIT code.

**Time warp** (Nagata, Bräysy & Dullaert 2010, through Vidal 2013, §4.1, and Schneider 2012,
§2.2.2). If a vehicle arrives after the window ends, it pays the lateness and its clock goes
back to the end of the window. So later stops are not late because of this one. The penalty
then counts only where a violation starts. Forward and backward "slacks" make the penalty of
the classic moves O(1). Schneider, Sand & Stenger (2013, through Schneider's thesis) found that
Nagata's O(1) formula for an insertion is wrong in two of three cases. In their tabu search,
the wrong formula touched more than 50% of the move evaluations. A variant that used it found
no valid solution on any instance in 10 runs. Their tabu search scales the two weights by 1.2
inside [1, 6400].

**Compressed annealing** (Ohlmann & Thomas 2007, not read). SA with a penalty weight, called
"pressure", that grows during the run (abstract, through a search). Ohlmann, Bean & Henderson
(2004, not read) proved convergence for joint cooling and pressure schedules (abstract, through
a search). Doole (2007) implements it "based on" Ohlmann & Thomas: λ_k = λ̂ · (1 − e^(−γk)) at
temperature step k, with γ = 0.04. λ̂ comes from a random walk over 5000 states: the largest
value of cost · κ / (violations · (1 − κ)), with κ = 0.95. Cooling factor 0.925 per step. These
values are Doole's, for his model.

**Lecture 2 of the course** adds a third weight rule from local search for constraint
satisfaction: increase the weight of each constraint that stays violated (GSAT clause weights,
GENET, breakout).

### 3.2 Reported quality

| method | problem | size | result | time per run |
|:--|:--|:--|:--|:--|
| HGSADC (Vidal 2013, Table 6) | VRPTW, Gehring-Homberger | 200 / 400 / 600 / 800 / 1000 customers | total distance (average of 5) 168,407 / 388,697 / 789,353 / 1,339,235 / 2,040,193, same fleet as the best | 8.4 / 34 / 99 / 215 / 349 min, 2.93 GHz Xeon |
| Penalty EAX (Nagata et al. 2010, through Vidal 2013, Table 6) | same | 200 / 1000 | 168,143 / 2,040,661 | 4.7 / 186 min, 3 GHz Pentium 4 |
| HGS-CVRP (Vidal 2022) | CVRP, X set | 100-1000 | 0.11% above the best known | 2.4n s |
| Compressed annealing (through López-Ibáñez 2010, Table 6) | TSPTW, Ohlmann-Thomas set | 150-200 | 0.98-1.50% above the best known. Beam-ACO: 0.80-1.64% in 60 s, 0.47-0.85% in 300 s | 36-50 s |
| PyVRP (Wouda, Lan & Kool 2024, abstract) | VRPTW | DIMACS 2021 challenge | first place | not read |

### 3.3 How it maps to our constraints

This section is my derivation.

**No warp is needed.** Time warp exists because a late arrival delays all later stops, and the
penalty then counts one fault many times. Our positions carry no delay: the position of an item
is its index. Vidal et al. (2015, §6.2, read) note that with no waiting on the whole sequence,
the timing problem is a sum of one-variable functions. Our timing has no choice at all. So the
natural penalty is the sum of the displacements, D(π) = Σ_i max(0, l_i − pos_i, pos_i − r_i).
It is zero if and only if all intervals hold. It is the "soft time window" of Vidal et al.
(2015, Table 1), with a cost for early and for late. Vidal (2013, §3) warns that a penalty for
early service makes the move evaluation O(n) or O(log n) in routing. That cost comes from the
choice of start times, which we do not have.

**O(1) evaluation of the displacement.** A move changes the positions of the moved run and
shifts a middle segment by ±m, where m is the run length (1 to 3 in our moves). Keep six prefix
arrays, one for each shift d in {−3, −2, −1, +1, +2, +3}:
S_d[k] = Σ_{i<k} (dev(ord[i], i + d) − dev(ord[i], i)). The middle segment then costs O(1). The
moved run costs O(m) directly. A swap costs O(1): only two items move. The exchange of two
neighbouring runs of lengths a and b shifts them by +b and −a: O(1) for a, b ≤ 3, else a loop of
O(a + b), as `block_valid` loops now. `State::refresh` updates the six arrays where it now
updates `pre_o` and `pre_p`.

**A position warp is possible, but I do not recommend it.** Let a clock run with the order.
At each item, if the clock lies outside the interval, pay the distance and set the clock to the
nearest end. The penalty is again zero if and only if the order is valid. But it counts a
different thing: after a pin, the clock is reset, so a shift that crosses two pins can pay at
the first pin and at a pin far behind the second one. It also needs a clock state per segment,
like Vidal's concatenation data. I have no evidence that it guides better, and it is harder to
check.

**Precedence.** I recommend the number of violated edges of the transitive reduction, as LKH-3
counts violated pairs for the SOP (methods.md §2.2). A move changes the relative order of the
moved items and the items they pass, and nothing else. So only edges at a moved item can change
state: O(degree) per moved item, about 20 on our layered instances. A violated reduced edge
exists if and only if the order breaks precedence, so the penalty is zero exactly on valid
orders. A measure by distance (pos(u) − pos(v) + 1) gives a slope toward repair, but a shift
changes the length of every violated edge at the shifted items, which costs O(segment).

**The budget.** Penalty max(0, C − B)/B with its own weight. C is already O(1) per move.
Experiment 13 put a price on C in the objective and found no gain. A soft limit is a different
test: it lets the search cross orders with C > B.

**Two rules that the result must keep.** The points count only for a valid order. So keep the
best valid order seen, and check validity only when the displacement, the precedence count and
the budget excess are all zero. And end the run in the valid space: compressed annealing makes
the weight large by the end, and HGS repairs with 10× and 100× weights.

### 3.4 Time for one step at N = 500

My estimate. Each move adds 2-6 additions to its evaluation. `refresh` updates six more arrays
on accepted moves. I expect 10-30% fewer moves per second: about 15-45·10⁶ moves per second,
60-180·10⁶ in 4 s. The precedence count adds about 20 checks per moved item, so I recommend to
relax precedence only in a second step. On instances without walls the penalty is always zero, so the
mode can stay off there at no cost.

### 3.5 Size and licence

- Relaxed intervals in our SA, with the six arrays, the weight rule, the best valid order and
  the final hard phase: about 150-250 lines, my estimate.
- Relaxed precedence: about 60 more lines. Relaxed budget: about 20.
- Code: HGS-CVRP (MIT), PyVRP (MIT). Nothing needs to be copied.

## 4. Comparisons and hybrids

No source compares the two families on the SOP or on exact positions. These come closest:

| source | what it compares | result |
|:--|:--|:--|
| Vidal 2013, Table 9 | HGSADC with and without time-window-invalid solutions, 6 VRPTW sets | without them: +0.59 / +0.80 / +0.67 / +0.97 / +1.83 / +1.56% above the best known, against +0.17 / +0.10 / +0.12 / +0.42 / +0.60 / +0.71% with them, at similar run times |
| Vidal 2013, Table 6 | penalty methods (HGSADC, Nagata et al.) against an LNS whose repair is a branch and price (Prescott-Gagnon et al., "PDR") on Gehring-Homberger | total distance at 1000 customers: 2,040,193 (HGSADC, average) and 2,040,661 (Nagata) against 2,096,823 (PDR, best of 5), so the LNS is 2.7% longer. At 200 customers 0.1-0.2% longer. Different computers |
| Vidal 2022 | HGS-CVRP (penalty) against SISR (LNS) on the CVRP, same machine | 0.11% against 0.19% at 2.4n s. SISR "converges towards high-quality solutions only later in the run" because of its SA |
| López-Ibáñez 2010 | Beam-ACO (always valid) against compressed annealing (penalty), TSPTW | Beam-ACO a little better in quality and always valid. Compressed annealing faster for n > 150, valid in only 84-98% of the runs on some classes |
| Schrimpf et al., patent | R&R against penalties, as an argument | R&R keeps every state admissible, so penalty terms are not needed |

**Hybrids with simulated annealing.** SISR is SA whose only move is a small ruin and recreate.
ALNS is SA over large ruins (Ropke & Pisinger 2006). Bent & Van Hentenryck (2004, through
Pisinger & Ropke 2010) use SA with small moves first, then LNS. Pisinger & Ropke (2010, §4) cite
Gutin & Karapetyan: some mixes of small and large neighbourhoods give the best results.
Santini, Ropke & Hvattum (2018, abstract) rank acceptance rules for ALNS: SA, threshold
accepting and record-to-record travel form the best group. Turkeš et al. (2021, abstract)
pooled 25 ALNS studies: the adaptive weights add 0.14% on average.

**What this means for us.** In the studies that test it, the penalty space helps time-window
problems, and the penalty methods are at least as good as the LNS methods. The LNS methods need
10⁷-10⁸ steps or minutes to hours. Our run is 4 s and our moves cost O(1). So the penalty
family fits our time much better.

## 5. Our mix of terms in the literature

The question: is there published work on one order of n items whose value is a sum over
neighbour pairs (setup costs that do not change the finish times) plus a total weighted
completion time with item lengths O and weights p? The second term is a linear ordering term:
each ordered pair a before b pays O_a · p_b.

**The nearest problem is the target visitation problem (TVP).** It asks for one order of the
targets. Its value is the sum of preferences p_ij over all pairs i before j, minus the distances
of the arcs of the route (Hildenbrandt, Reinelt & Heismann, about 2013, read in full, 4 pages).
So it is "a combination of two well-known combinatorial optimization problems: the traveling
salesman and the linear ordering problem". It contains the ATSP (p = 0) and the linear ordering
problem (d = 0).

- **How near:** our objective without the constraints and without the log and exp transforms is
  a TVP whose preference matrix has rank one: p_ab = −O_a · p_b. The general TVP allows any
  matrix. The rank-one form is what makes our cost change O(1) per move with prefix sums
  (methods.md §2.1). A general matrix needs a sum over the passed segment for each moved item.
- **Methods and quality:** integer programming models for branch and cut. Their table compares
  root bounds on random instances of 13-23 targets with entries 0-10 (HP13: optimum 410, best
  root bound 416.8). A genetic algorithm solved instances with up to 16 targets (Arulselvan,
  Commander & Pardalos 2007, through Hildenbrandt et al.). A search summary says that the
  benchmark page holds random instances of 26-50 nodes. I found no heuristic for hundreds of
  targets.
- **Origin:** Grundel & Jeffcoat 2004, route planning for unmanned aircraft (not read).

**Scheduling with setups.** The searches found 1|s_ij|ΣwC (setup times with weighted completion
time) and setup times with tardiness, as methods.md §2.3 already lists. In all of them the setup
is a time, so the arcs feed the finish times. I found no single-machine paper with
sequence-dependent setup costs and a separate ΣwC term.

**Queries** (5 web searches and 2 page fetches, about 15 minutes):

1. `single machine scheduling sequence-dependent setup costs total weighted completion time`
2. `"setup costs" "weighted completion time" single machine bicriteria sequence dependent`
3. `traveling salesman problem plus linear ordering problem combined objective permutation`
4. `target visitation problem heuristic metaheuristic large instances linear ordering traveling salesman`
5. `traveling salesman problem with node processing times and weighted completion time objective, travel costs separate`

**Answer:** the structure exists in the literature as the TVP, but only with a general preference
matrix, only for 13-50 targets, and only with exact or genetic methods. No source that I found
treats the rank-one (Smith) form, the position intervals or a budget. So our mix is still not
covered (the first open question of methods.md §4 stands).

## 6. Recommendation

Ranked by the points that I expect per hour of work.

**1. Soft walls: relaxed intervals in our SA, with a weight that adapts.** Build first.

Why: it targets the cause that we found (walls stop run moves). It keeps all our O(1) moves and
our move rate. The studies that test it show a gain on time-window problems (Vidal 2013,
Table 9). Its code is the smallest.

Design:

1. Turn the mode on only if the instance has walls: at least 1% of the items are pinned or have
   r − l < 6. Elsewhere nothing changes.
2. Value of a state: `value_of(G, E, C)` − w · D, where D is the total displacement (§3.3).
   Precedence and budget stay hard in the first version.
3. Moves: the same moves. In `run_range`, a wall no longer ends the range. The range ends at
   the second wall in each direction. Precedence still ends it. `swap_valid` and `block_valid`
   drop the interval tests and add the displacement change.
4. Evaluation: six prefix arrays of displacement change for shifts ±1, ±2, ±3, updated in
   `State::refresh`. The moved run and the swapped items are counted directly.
5. Weight rule (Vidal 2012): every 2¹⁶ moves, measure the share of sampled states with D = 0.
   Below ξ − 0.05: w × 1.2. Above ξ + 0.05: w × 0.85. Start at w = T₀/3 (my choice. Vidal: the
   start value matters little inside an order of magnitude).
6. Best valid order: when D = 0, compare with the best valid order and copy it if better.
7. End: at 75% of the time, turn the mode off. If D > 0, continue from the best valid order. The
   last quarter runs exactly as the solver runs now.
8. Before any run, a brute-force test: on random instances with N ≤ 12 and random moves, the
   O(1) displacement change must equal a full recount. Schneider found that a wrong O(1)
   penalty formula ruined a whole search.

Experiment. Same set-up as experiments 12-17: the 108 dev instances with N ≥ 200 at 2 s, the
organizers' scorer, the points by interval kind (pinned, mixed, narrow, wide, full) and by
precedence kind.

- Arms: off. Adaptive weight with ξ = 0.2. Adaptive weight with ξ = 0.5. Compressed schedule:
  w = w_max · (1 − e^(−γt)), w_max = 10·T₀ (my choice). Adaptive weight with a soft budget.
  Adaptive weight per item (the GENET idea of lecture 2 of the course).
- A quick look first: count how many proposed run moves a wall cuts, on pinned and mixed against
  full instances. If walls cut few moves, the cause is elsewhere, and the experiment stops.
- Success: at least a third of the 2 s → 30 s gap on pinned (+0.11 of +0.34) and on mixed (+0.06
  of +0.19), and no loss beyond one standard error elsewhere. Then a confirm pass on the holdout
  set at the full time.

**2. A start order by discrepancy search (from the course).** A cheap test, in parallel with 1.

Design: DDS with one discrepancy over `greedy_order`. At each depth, the discrepancy takes the
second-best item. The probes share the prefix up to the discrepancy and go to the end. Early
depths go first. The probes stop at 5% of the time. Each probe is ranked by `points_of`. The
best probe replaces the greedy start if it is better. A probe that hits the budget dead end of
the greedy gets one more discrepancy at its last choices. Size: about 100 lines.

Experiment: on the dev instances with pins and layers at N ≥ 200, compare the points of the start
and the final points with the current start. Success: a gain on the pinned and layered kinds that
is larger than its standard error, and no loss elsewhere. Experiment 07 (width 1 = wide beam) is
the risk.

**3. An SISR-style LNS move inside the SA.** Only if 1 leaves most of the 2 s → 30 s gap open on
pinned and mixed instances.

Design: pick a wall. Remove two strings of 1 to 5 items, one on each side of it, inside ±30
places. Close the gaps. Reinsert the items one by one (order: random, narrowest interval first,
Smith ratio, weights 4, 4, 2) at the best valid gap, with count bounds (§2.3) and blinks
(β = 0.01). Accept by the SA test at the current temperature. Its share of the time adapts like
the share of the chains (experiment 17). Size: about 300-400 lines.

Experiment: as for 1, with the arms off, on, and on with rank 1.

**Not recommended.** A full ALNS (too few steps in 4 s, and the adaptive layer adds 0.14% on
average). A population as in HGS (minutes per run in the papers). LNS as the whole solver. The
position warp of §3.3.

## 7. What I did not get

- **Not read, paywall or no open copy:** Shaw 1998, Schrimpf et al. 2000 (only the patent,
  through a summarizing tool, and only its first 100,000 characters), the journal version of
  SISR (2020), Nagata, Bräysy & Dullaert 2010, Schneider, Sand & Stenger 2013, Ohlmann & Thomas
  2007, Ohlmann, Bean & Henderson 2004, Santini, Ropke & Hvattum 2018 and Turkeš et al. 2021
  (abstracts only), Bent & Van Hentenryck 2004, Laborie & Godard 2007, Gutin & Karapetyan 2009,
  Ibaraki et al. 2008, the 2026 paper on LNS with precedence for many agents, the iterated
  greedy of Ruiz & Stützle 2007, Grundel & Jeffcoat 2004, Arulselvan et al. 2007 and
  Hildenbrandt's thesis on the TVP. The IRIDIA, ULB, Deep Blue and Heidelberg library sites did
  not answer or refused scripts.
- **Read in part:** Ropke's thesis (ch. 4 in full, ch. 6 §5-6.3), the SISR report (§4-8), Vidal
  2012 (§4.1), Vidal 2013 (§3-5), Vidal 2015 (§6.2, §7.2-7.5), Vidal 2022 (§2, §4-5), Schneider's
  thesis (§2.2.2 and appendix A), Doole 2007 (§5), lectures 6, 10 and 11 of the course.
- **Through a second source:** the claims on Shaw (Pisinger & Ropke 2010, Ropke 2006), on time
  warp and Nagata's results (Vidal 2013, Schneider 2012), on compressed annealing (López-Ibáñez
  2010, Doole 2007, and a search summary of the abstracts), on SISR in the journal version and on
  its Java copy (Vidal 2022), on Bent & Van Hentenryck and Gutin & Karapetyan (Pisinger & Ropke
  2010), on PyVRP (its abstract).
- **From memory, not read:** that Shaw's repair was an LDS, and that edge finding for unit tasks
  adds little beyond Hall's condition.
