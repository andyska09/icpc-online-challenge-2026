# What survives assignment?

[Experiment 66](experiment_logs/66_assignment.md) uses the
[assignment bound](points_bound.md) at the gain of the 4.3-second v63 order.
The [shortlist](search_shortlist.md) explains the choice. The test set contains
all 33 constrained cases of size 500 in `judge_like`, its three
`sparse-none-full-edge` cases of size 500, and all 12 chains with 10% fixed
agents of size 400 in `mirror2`. This puts extra weight on hard cases.
It does not estimate a judge total.

## What we optimize

The first matching maximizes $w_{xy}=S_{xy}/(Q+G_0)-0.002R_{xy}$.
It omits self loops, reversed precedence, pairs with another agent forced
between them, and pairs without consecutive slots. Only possible first and
last agents can touch the dummy. Each selected edge competes with every
other claim on its destination. The initial advantage in total weight bounds
the increase in log points from adjacency alone. A cover with several cycles
earns no points by itself.

To turn a cover into a path, keep the current tail and every unused agent as
rows. Keep the unused agents and the dummy end as columns. At position $k$,
allow only ready agents with release at most $k$. Find the earliest $d$
such that $d-k+1$ remaining agents have deadline at most $d$. Choose within
that set, as in v63. Exclude the end until all agents have a position.
Reoptimize the changed row by one Hungarian augmentation. Fix its match and
delete that row and column. The remaining dual prices and matching stay
optimal for that smaller matrix. The resulting path respects precedence and
intervals. Its cost still needs a check.

## A token price

Split the graph into chains by extending an available chain ending at a
direct predecessor in the reference order. Drop all constraints between
chains for this price. The fixed costs and within-chain costs are constant.
For each pair of chains, a grid path spells out how to merge them.
Appending $x$ costs $p_x$ times the sum of outputs already emitted on
the other chain. Here $p_x$ is the input price. The fixed part plus the
sum of the best grid costs gives a lower bound $L$ on total cost.

For a step from $u$ to $v$ costing $c$, let $f$ be the shortest cost from
the start and $g$ the shortest cost to the end. Charge

$$d = (c+f(u)-f(v)+c+g(v)-g(u))/2.$$

Both reduced costs are nonnegative by shortest path optimality. Each
telescopes to the excess over the best grid cost. Write $d(x,C,k)$ for
the charge when $x$ sees exactly $k$ agents already emitted from chain $C$.

For adjacent agents $x,y$ on chains $A,B$, every third chain $C$ must have
the same prefix before both. Add
$\min_k[d(x,C,k)+d(y,C,k)]$ for each such chain. If $A\ne B$, also add
the two consecutive steps for $x,y$ in the $A,B$ grid. Their coordinates
are fixed by their ranks. Divide the sum by two to get the edge price
$h_{xy}$. Each step of each actual grid path can be charged by at most
two adjacent edges. Thus every legal path satisfies

$$L+\sum_{x\to y}h_{xy}\leq \mathrm{Cost}.$$

The implementation stores $4h$ as integers. It checks this inequality,
the unpriced tangent bound and the updated matching's dual conditions
on small cases. Only the price inequality is needed here. Adding the
position and conflict penalties below makes the search heuristic.

## Repeated repair

Use four limits on distance from the reference position, $n$, 96, 32 and
12. For each limit, solve six times. The token weights are 1, 1, 1, 0.5,
2 and 4. The matrix subtracts the weighted $h_{xy}/B$ and a quadratic
penalty on how far apart the pair sits in the reference. For each cycle
outside the dummy, add a penalty spread over its edges. From each start,
also charge the shortest covered segment with incompatible positions or a
reversed precedence. Carry 75% of earlier penalties to the next round at
that distance. An edge in a conflicting segment can still be useful in a
different combination.

When choosing the next agent $x$, also price its distance from the current
position and the exact cost change for moving it to the front of the
remaining reference order. If $J$ is the set it passes, the change is

$$O_x\sum_{j\in J}p_j-p_x\sum_{j\in J}O_j.$$

These changes telescope to the true cost difference. Their sum with the
static prices can count the same cost twice. The code checks the full score
and budget for each candidate. It uses the best feasible reconstruction
even if this scores below v63, so that a fallback cannot hide a loss.
If all 24 fail, it records a miss and returns the reference.

Both refinement arms use v63's existing second-stage heat and search for
25.7 seconds, with its final 7% window search on constrained cases. One
starts from the 4.3-second order, the other from the reconstructed order.
The latter also gets the time spent on assignment. Neither arm reads the
30-second solution.

## Where it failed

The unpriced matching offered 0.1612 more log adjacency on average.
By the time the path obeyed precedence and intervals, the change was
−0.0571. Token cost then increased by 0.2939 of the budget on average.
These averages include the 27 orders that exceeded the budget. The
organizers' scorer gave those orders zero. Extra cycles alone do not
explain the loss. There were 5.9 cycles outside the dummy on average,
but 312 of 475 next choices were blocked during repair.

The priced attempts took about 1.3 seconds together with the unpriced
pass, on top of the original 4.3 seconds. All 1,152 priced attempts
passed the internal position, precedence and budget checks. The scorer
checked each winner. The first attempt at distance 12 won 39 times.
Across the 48 winners, average cost increased by just 0.0056 of the
budget. Log adjacency fell by 0.0729. This removed most of the cost
loss while leaving a large adjacency loss.

| Cases | Unpriced edges kept | Winning priced edges kept | Priced repair vs short v63 | After refinement vs short v63 | After refinement vs control |
|:--|--:|--:|--:|--:|--:|
| 33 constrained, size 500 | 17.8% | 62.6% | −6.939% | +0.580% | −0.233% |
| 12 chains with 10% fixed | 5.1% | 26.3% | −11.063% | −1.510% | −1.710% |
| 3 sparse without constraints | 99.2% | 99.7% | 0.000% | +0.257% | +0.074% |
| All 48 | 19.7% | 55.8% | −7.545% | +0.090% | −0.552% |

Edge retention uses each path's own initial matching and excludes dummy
edges. Score changes use totals. The control refines the short order
directly. The three sparse winners reproduced the starting order, so
their refinement differences measure run noise. The refined assignment
won 5 of 48 against 30-second v63 and 11 of 48 against the control.
Its mean paired change against the control was −0.587% with a standard
error of 0.122%. Reject this prefix repair. We did not isolate the effect
of individual prices or rule out other ways to use the matching.

The sanitizer build checked the matching, token price and tangent bound
on 117 small cases. We enumerated every legal order before the budget
check. When we saved all candidates for recombination, replaying the
assignment stage reproduced all 48 unpriced orders and all 48 winners
byte for byte.
