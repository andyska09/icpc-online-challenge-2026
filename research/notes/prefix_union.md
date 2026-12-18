# Can pieces still help?

[Experiment 67](experiment_logs/67_prefix_union.md) tests both ends of
each pair separately. One parent is always the 4.3-second v63 order.
For the other use the [unpriced repair, any of 24 priced repairs](assignment_repair.md),
or the 30-second v63 order. Take the first unused agent from either order, as in
[precedence preservative crossover](https://gpbib.cs.ucl.ac.uk/gecco1999/GA-829.pdf).
Here we optimize over the choices.
Every visited set is a union of two prefixes. Every predecessor of a
chosen agent has therefore appeared. In reverse, the same argument
applies to successors. Both arguments hold even for an over-budget parent.

Represent a set by the two longest prefixes it contains. Each transition
increases at least one length. At each set, try both heads against every
incoming last agent and keep the best tangent score for each outgoing
choice. The visited set fixes the absolute slot and the sum of outputs
so far. Charge each input against this sum. In reverse, charge the added
output against the sum of later prices. The initial and output costs are
constant. There are at most $(n+1)^2$ sets and two transitions per set.

Use the tangent at the best feasible parent in the group. Drop the budget
inside the DP. The maximum tangent increase $D$ over the parent bounds
the log improvement of every feasible child in this search. Check true
points and budget at the end and keep the parent if necessary. Multiplying
each parent score by $e^D$ and summing bounds the total. The bound covers
one pass with the tested pairs. It says nothing about an unrestricted
population, other bridge choices or an optimal repair of the original cover.

The sanitizer build compared the DP against exhaustive choices in both
directions on 117 small cases. On the 48 large cases the organizers'
scorer checked all three winners per case. Gains in the log use ratios
of total points. The bound column rounds up. The largest possible gain
over short v63 from any of the 24 priced repairs was below 0.010% in
total. Even when the second parent was long v63, the bound on extra
points above that parent was below 0.001%. Drop this one-pass crossover.
