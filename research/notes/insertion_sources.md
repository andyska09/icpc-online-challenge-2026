# Insertion width

## What Pralet shows

[Pralet's ImaxLNS paper](https://www.sciencedirect.com/science/article/pii/S0305054822003082)
studies routes with time windows. The search tries to remove as many visits
as possible under a width limit. It uses dynamic programming to compare
ways to put them back. It also shifts visits at random and restarts.

In [Pralet's ROADEF paper, §2 and Fig. 1](https://roadef2023.sciencesconf.org/434765/document),
the width depends on the precedence graph and the order kept after removal.
For a fixed width limit, repair takes time linear in the number of visits.
Pralet first minimizes total lateness. He breaks ties by finish time, then
by total travel time.

I read the journal abstract, introduction and section previews, plus the
two-page ROADEF paper. They omit the exact width formula and repair states.

## Our adaptation

In [the shortlist, §2](search_shortlist.md#2-rebuild-by-insertion-width),
we keep $m$ agents in order. Each removed agent gets one range of gaps
that includes its old gap. At most $W$ ranges cover any gap. The $m+1$
gaps include both ends, so the sum of range lengths is at most $W(m+1)$.

For example, keep 250 of 500 agents and set $W=8$. A target $d$ gaps away
needs a range of at least $d+1$ gaps. Across all 250 removed agents, the
mean distance to one target each is at most $8(251)/250-1=7.032$ gaps.
This counts kept agents crossed. Measure distance in the original order
separately. A target inside a range can still fail a position or precedence
check.

At each gap, record which agents with open ranges have entered and who
came last. All agents whose ranges ended must have entered. This fixes
the next position and the input length. Two such prefixes can still have
different costs. Keeping only the best approximate score can lose the
cheaper feasible prefix. Save the original order and check the full result
with the [organizers' scorer](../../local_scorer.cpp).
