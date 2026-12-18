# Where can 2% come from?

The target is a change of $\ln(1.02)=0.01980$ in the log of the points.
At 500 agents, 100 better joins need to save about 0.000198 each at equal cost.
That is 0.099 less risk per join at equal gain. A rise in cost of 1% of the
budget consumes half the target. These are scales, not predictions.

[37](experiment_logs/37_stuck_term.md) compared three different objectives on an
older solver. Its gains do not add up to a causal split. The cost of the best
order for one objective can be poor for another. [34](experiment_logs/34_wasted_moves.md)
found that constraints blocked 88–99% of list proposals that passed the score
test on constrained kinds. Version 63 still tests individual exchanges,
short chains of legal exchanges and at most eight free slots in its pair DP.
Each idea below can replace many joins before accepting the new order.

## 1. Assignment with path repair

At incumbent gain $G_0$, use $w_{ij}=S_{ij}/(Q+G_0)-0.002R_{ij}$.
Add a dummy at the ends. Forbid impossible neighbours and endpoints. Solve
for one successor and one predecessor per vertex. Every path is a matching.
Thus the maximum minus the incumbent weight bounds the possible log gain
from adjacency, by concavity. Cost can still change. Subtracting heuristic
prices invalidates that bound.

Use the dual prices to decide which edges to give up. At each step restrict
the current tail to legal next vertices and solve again. Only one row changed,
so one Hungarian augmentation suffices. Fix its match and delete the row and
column. A better residual matching would also improve the solution before
deletion. Thus $n$ such decisions cost $O(n^3)$ total. Each can change the
entire suffix. Compare [Escudero](https://www.sciencedirect.com/science/article/pii/0377221788903335)
and [Focacci, Lodi and Milano](https://www.dcs.gla.ac.uk/~pat/cpM/jchoco/knapsack/papers/focacci99.pdf).

**Main risk.** A cycle cover can look good because almost every good edge
needs a different ordering of the same few chains. Greedy prefix choices
can also spend the budget too soon.

**Cheap disproof.** Measure the unpriced cover gap, how many edges survive
repair, and the actual adjacency and cost changes. Give the method repeated
tries with position, token and conflict prices. Score the best feasible path
before and after the same refinement given to the incumbent. If only refinement
helps, drop this decoder. Low edge overlap alone is inconclusive.

## 2. Rebuild by insertion width

Remove 20–50% of the agents near poor joins. Keep the others in relative order.
Bound each removed agent's possible gaps by its fixed ancestors and descendants.
Trim wide ranges around the old gap and a target join. Limit the number of
overlapping ranges to $W$. This adapts [Pralet's ImaxLNS](https://www.sciencedirect.com/science/article/pii/S0305054822003082).

For each gap, store the subset already placed among the active agents and the
last agent. Expired agents must be in the prefix. Future agents cannot be in it.
This determines the absolute position and total output so far. Check deadlines
and precedence as each agent enters. With one label per state, the tangent score
including exact token charges takes $O(nW^2 2^W)$ work. Recheck the budget and
true points. One label can discard a cheaper feasible prefix. Unlike
[43](experiment_logs/43_corridor.md), movement distance can be large. Unlike
[55](experiment_logs/55_reinsert.md), the removed agents can change their
relative order independently.

**Main risk.** Wide ranges overlap everywhere. Trimming them can remove most
of the distant joins that justified reconstruction.

**Cheap disproof.** At widths 8, 12 and 16, count how often at least 20% can
move while keeping distant targets open. Run repeated repairs on those cases.
Reject the selection rule if it rarely reaches that coverage.

There is a second way to limit the state count. At each cut, allow the
old prefix or a prefix missing one old agent and containing one future
agent instead. For $w$ disjoint chains the missing agent must be last
among its chain in the old prefix. The added agent must be first among
the rest of its chain. This gives at most $1+w^2$ sets per cut before
checking intervals and recording the last agent. A first pass would bound
the gain from a single exchange across each cut at arbitrary distance.

## 3. Optimize gaps between pins

The constraint and wildcard studies independently suggested the same split.
With disjoint chains and only fixed or full intervals, split each chain at
its own pins. Assign counts from each run to the gaps between pins. Rows
sum to run lengths, columns to gap lengths. Each run can use only gaps
between its bounding pins. Reading each run in order then gives a legal
membership before the budget check. Search for [cyclic transfers](https://doi.org/10.1287/opre.41.5.935)
between gaps and optimize each changed gap by subset DP, including both
joins to pins. Version 63 has no joint choice of membership and order for
three or more distant gaps.

Treat pins as singleton blocks. Write $O_g,P_g$ for the total outputs and
input prices of block $g$. Cross-block cost is $\sum_{g<h}O_g P_h$.
It is fixed at given membership. When summing separate block changes,
add $\sum_{g<h}\Delta O_g\Delta P_h$ once to get the exact cost change.
Check the full score and budget after the tangent DP.

**Main risk.** The useful short gaps can be too far apart for legal
transfers. The family is narrow and its match to the judge is uncertain.

**Cheap disproof.** Try every legal three-way transfer of one agent per
gap on the saved pinned chains. Limit gaps to eight agents. Count valid
cycles and compare the best scores with two-gap exchanges. A small gain
at high coverage rules out this particular transfer size.

## Crossover outside the top three

This ranks below the three because even two good parents can supply
almost no compatible joins. The saved orders make that test inexpensive.

Start with two independently found orders. In their union, each nontrivial
cycle of the relative successor permutation has two consistent choices.
Enumerating $2^k$ switches for $k$ such cycles tests every pure directed-edge
child, before connectivity, position and budget checks.
See [Merlevede and Troein](https://arxiv.org/abs/2005.01113).

Allow new bridges as well. At each step take the first unused vertex of
either parent. Every visited set is a union of two prefixes, hence closed
under precedence. There are at most $(n+1)^2$ such sets. A dynamic program
can compare different ways to reach the same set and last vertex, using the
same token and position checks as above. It can keep complete runs from
different parents even if they start in different positions.

**Main risk.** Few switches make one legal path. New bridges can cost more
than the inherited runs save.

**Cheap disproof.** First use existing pairs of timed orders. Count feasible
nonparent children and measure improvement over the better parent. If pure
inheritance fails, try the two-prefix program before discarding recombination.
For a population, compare against the best parent from the whole pool.

## Decision rule

Use the organizers' points on paired cases. Compare to fresh v63 runs at
4.3 and 30 seconds. Below 0.3% over 4.3 seconds, stop unless a family shows
a clear exception. From 0.3% to 1% is secondary, 1% to 2% is serious, and
above 2% is first priority. A result below the longer run still needs a
speed argument. A result on one family still needs a transfer test.
