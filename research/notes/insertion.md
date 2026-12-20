# Rebuild around distant joins

[Experiment 68](experiment_logs/68_insertion.md) tests the second idea on the
[shortlist](search_shortlist.md). Use only the 4.3-second order in search.
The 30-second order serves only for comparison. Give each width 25.7 extra
seconds per case, finish the last pass, and use no other refinement.

## Coverage test

Try to remove 20%, 35% and 50% at widths 8, 12 and 16. Width counts
how many removed agents can use the same gap in the remaining order.
For each width and share, sample eight sets before search.

Use legal single insertions and swaps to find targets. The moved agent
travels more than seven places. A new join to that agent must span more
than seven old places. Its tangent weight must beat the mean of the old
outgoing and incoming weights at its ends. Rank the moves by the full
tangent change, including cost. Such a join can help even if the move
alone loses. Use the same pool for all widths.

Count a target as retained only if its whole move still fits. Count the
agents with at least one such move separately from all removed agents.
This gives a lower bound on what can move. Also count distinct retained
joins and those spanning more than 15 places. Two agents that each move
at most seven places cannot make that last join.

Proceed if at least half the cases have at least one setting where 20%
of all agents have a retained move on average. Apply the shortlist
thresholds to the change in total points on all 48 cases. Check families
separately. Count actual changes from the short order and compare each
result with both baselines.

## Pick the ranges

Use the [width limit](insertion_sources.md) on gaps in the order left after
removal. Give each move random noise and a penalty for distance. Take
disjoint moves in rank order. Never remove more than the width in a row.
Start each removed agent at its old gap. Try to open the full range to
each chosen target, then to the other targets in rank order. A swap
needs room for both agents at once. Spend spare width on up to two
more gaps on either side, stopping at fixed ancestors and descendants.
Each interval still contains the original gap.

Each retained move gives a complete legal order. All other removed
agents can stay in their old gaps. The count excludes agents that
only help a swap at the other end. It misses targets that need
several moves together. We use the tests of positions, precedence
and exact cost from v63.

## What fit

Each row averages eight samples per case across 48 cases. The pool had
1,202 distinct targets per case on average. The last column counts cases
where at least 20% of all agents had a proven distant move on average.

| Width | Goal | Removed | With a move | Joins over 7 | Joins over 15 | Cases |
|--:|--:|--:|--:|--:|--:|--:|
| 8 | 20% | 20.0% | 17.2% | 178 | 101 | 0 |
| 8 | 35% | 33.9% | 22.9% | 179 | 86 | 39 |
| 8 | 50% | 44.2% | 23.0% | 161 | 68 | 39 |
| 12 | 20% | 20.0% | 18.3% | 232 | 151 | 0 |
| 12 | 35% | 33.9% | 28.4% | 259 | 151 | 48 |
| 12 | 50% | 44.2% | 31.4% | 242 | 129 | 48 |
| 16 | 20% | 20.0% | 18.6% | 264 | 182 | 0 |
| 16 | 35% | 33.9% | 30.3% | 322 | 210 | 48 |
| 16 | 50% | 44.2% | 36.1% | 310 | 188 | 48 |

## Repair

Cycle through the three removal shares. At each gap, keep the best
[tangent score](points_bound.md) for each subset already placed and each
last agent. The subset plus the fixed prefix and expired ranges gives
the next position and token count. Check positions and predecessors
before each step. Finish all expiring agents before the next fixed one.
Add the gain times $1/(Q+G_0)$ and subtract risk times 0.002 and exact
cost divided by the budget. Here $G_0$ is the current order's gain.

One score per state ignores the hard budget until the end. A cheaper
prefix can lose. Recheck each changed order and keep it only if valid
and better on the full score. No pass rejected its winner for cost.
The sanitizer build matched the best tangent value from enumeration
on 12 sets of ranges for each of 117 cases with 2 to 8 agents.
It also checked the moves and repairs on two large cases.

## What changed

Means per case. Target hits count joins made in accepted passes.
The last four columns compare the final order with short v63.
A new join uses the old distance between its two ends.

| Width | Passes | Accepted | Target hits | New joins | Over 7 | Over 15 | Agents displaced over 7 |
|--:|--:|--:|--:|--:|--:|--:|--:|
| 8 | 7634 | 7.5 | 16.8 | 31.6 | 21.1 | 14.1 | 14.0 |
| 12 | 571 | 7.9 | 21.7 | 40.7 | 28.1 | 19.2 | 17.8 |
| 16 | 71 | 4.2 | 16.3 | 35.0 | 23.7 | 16.5 | 15.0 |

## Paired scores

Each cell gives the change in total points against 4.3 s and 30 s,
respectively. The last row has 12 cases. Each other row has three.
The organizers' scorer checked all outputs.

| Family | Width 8 | Width 12 | Width 16 |
|:--|--:|--:|--:|
| block-chains-pinned-mid | +0.069% / −0.891% | +0.083% / −0.877% | +0.087% / −0.873% |
| corr-pairs-wide-tight | +0.042% / −0.577% | +0.072% / −0.547% | +0.051% / −0.569% |
| safe-pairs-wide-edge | +0.161% / −1.417% | +0.201% / −1.377% | +0.169% / −1.409% |
| sparse-none-full-edge | 0% / −0.901% | 0% / −0.901% | 0% / −0.901% |
| uniform-chains-full-edge | +0.038% / −1.763% | +0.038% / −1.763% | +0.038% / −1.763% |
| uniform-layers-full-edge | +0.222% / −1.335% | +0.152% / −1.403% | +0.148% / −1.408% |
| uniform-layers-pinned-edge | +0.224% / −1.062% | +0.362% / −0.926% | +0.330% / −0.958% |
| uniform-local-pinned-tight | +0.496% / −0.861% | +0.864% / −0.498% | +0.696% / −0.663% |
| uniform-many-full-edge | +0.021% / −1.065% | +0.035% / −1.052% | +0.051% / −1.036% |
| uniform-many-mixed-tight | +0.135% / −0.935% | +0.205% / −0.865% | +0.219% / −0.852% |
| uniform-none-mixed-edge | +0.910% / −0.805% | +1.389% / −0.335% | +0.969% / −0.747% |
| uniform-none-wide-edge | +0.309% / −0.815% | +0.256% / −0.868% | +0.204% / −0.919% |
| uniform-chains-pin10-edge | +0.048% / −1.176% | +0.085% / −1.139% | +0.081% / −1.144% |

Stop this version as a general search. Width 12 beat short v63 on 45
cases, but its total gain fell below 0.3%. It beat long v63 only once.
Opening more distant joins at width 16 left time for fewer passes.
On pinned chains with 10% fixed, width 12 moved only six agents more
than seven places on average. On mixed intervals without precedence,
it moved 71. That family merits a fresh test if repair gets faster.
The 48 cases overrepresent hard families. They cannot predict judge points.
