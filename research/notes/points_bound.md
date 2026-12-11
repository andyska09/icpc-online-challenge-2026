# Points bound

This note splits the points of one order into terms. Then it gives an upper bound on the
points that one instance can give. `tools/bound.cpp` computes the bound, and experiment
[01_points_bound](experiment_logs/01_points_bound.md) checks it against all orders of
1000 small instances.

## The three terms

Take the logarithm of the points. If $U > 0$:

$$\ln \mathrm{Points} = \ln\frac{100}{U} + \ln(Q+G) - 0.002\,E - \frac{\mathrm{Cost}}{B}.$$

- $\ln(100/U)$ is constant, because $Q$ and $U = Q + 100(N-1)$ do not depend on the order.
- The quality term $\ln(Q+G)$ grows with the gain of the neighbour pairs.
- The risk term $-0.002E$ shrinks with the risk of the neighbour pairs. $E \le N-1$, so the
  risk factor is at least $e^{-0.002(N-1)}$.
- The cost term $-\mathrm{Cost}/B$ is in $[-1, 0)$ for a valid order, because $\mathrm{Cost} \le B$.

So three terms depend on the order: $\ln(Q+G)$, $-0.002E$ and $-\mathrm{Cost}/B$.
Rare cases:

- $N = 1$: $G = E = 0$, so $\mathrm{Points} = 100\,e^{-\mathrm{Cost}/B}$. This holds also
  when $U = 0$ ($Q_1 = 0$), because the statement sets the quality factor to 1.
- $N \ge 2$ and $Q + G = 0$: the order gets 0 points. If $Q = 0$ and all $S$ are 0, every
  order gets 0 points.

## Constant and order parts of Cost

Each agent reads the request and the outputs of all agents before it. So the cost splits
into a constant part $C_0$ and an order part $D$:

$$\mathrm{Cost} = C_0 + D(\pi),\qquad C_0 = L_0\sum_i p^{in}_i + \sum_i p^{out}_i O_i,\qquad D(\pi) = \sum_{a \text{ before } b} O_a\, p^{in}_b.$$

Proof: put $T_k = L_0 + \sum_{h<k} O_{\pi_h}$ into $\sum_k p^{in}_{\pi_k} T_k$. The $L_0$
parts give $L_0 \sum_i p^{in}_i$. Each output $O_{\pi_h}$ is paid once by each later agent
$\pi_k$, at its price $p^{in}_{\pi_k}$.

Example, sample 1 with the order 2 1 3 4: $C_0 = 10 \cdot 7 + 17 = 87$ and
$D = 2 \cdot (1+2+1) + 4 \cdot (2+1) + 6 \cdot 1 = 26$. So Cost $= 113$, as in the statement.

## Smith's rule

**Claim.** An order has the least cost if it sorts the agents by $O_i / p^{in}_i$,
smallest first. This is Smith's rule (1956) for one machine and the weighted sum of
finish times. An agent is a job: its length is $O_i$ and its weight is $p^{in}_i$.

**Proof by exchange.** Let $a$ stand just before $b$. Swap them. Only the pair $(a, b)$
changes its order, so $D$ changes by $O_b\, p^{in}_a - O_a\, p^{in}_b$. There are finitely
many orders, so an order with the least cost exists. In that order, no neighbour pair has
$O_a\, p^{in}_b > O_b\, p^{in}_a$, because a swap of that pair lowers the cost. So the
order is sorted by the ratio. Any two sorted orders differ only inside groups of equal ratio. A
swap inside such a group changes $D$ by 0. So all sorted orders have the same cost, and
it is the least.

A second view gives the same result. Each pair $\{a, b\}$ adds either $O_a p^{in}_b$ or
$O_b p^{in}_a$ to $D$. So $D \ge \sum_{\text{pairs}} \min(O_a p^{in}_b,\, O_b p^{in}_a)$. The
sorted order takes the smaller value for every pair at the same time.

- **Ties.** If $O_a\, p^{in}_b = O_b\, p^{in}_a$, the order of $a$ and $b$ does not change
  the cost. If all agents have one ratio, every order has the same cost.
- **$O = 0$.** The ratio is 0, so these agents go first, in any order. Nobody pays for
  their output.
- **No division.** $p^{in} \ge 1$, so the ratio always exists. The code compares
  $O_a\, p^{in}_b < O_b\, p^{in}_a$ in integers (at most $5 \cdot 10^8$), so it is exact.
- **Valid without constraints.** If $M = 0$ and all intervals are $[1, N]$, Smith's order
  is valid. The statement promises that some order fits the budget, and Smith's order
  costs no more than that order.

## Neighbour terms: a sequential ordering problem

$G$ and $E$ depend only on the $N-1$ neighbour pairs of the order. Think of the agents as
towns and of the order as a route that visits each town once. The arc $i \to j$ has the
gain $S_{ij}$ and the risk $R_{ij}$, and the two directions differ. A route through all
towns with such arc weights is a path of the asymmetric travelling salesman problem
(ATSP). A precedence $u \to v$ says "visit $u$ before $v$". An ATSP path with precedence
is the sequential ordering problem (SOP).

So the expectation holds for the neighbour terms alone. The full problem has three more
parts:

1. $\ln(Q+G)$ is not a sum of arc weights. It is concave in $G$. A tangent turns it into
   the arc weights $\lambda S_{ij} - 0.002 R_{ij}$, see below.
2. The position intervals fix where an agent can stand. An SOP has no such rule.
3. The cost is not an arc term. It counts every pair $a$ before $b$, not only neighbours,
   and the budget limits it.

## The bound

**Claim.** For every $\lambda > 0$, every valid order has

$$\ln \mathrm{Points} \le \ln\frac{100}{U} + F(\lambda) - \frac{C_S}{B},\qquad F(\lambda) = -\ln\lambda - 1 + \lambda Q + A(\lambda).$$

- $C_S$ is the cost of Smith's order.
- $A(\lambda)$ is the best value of an assignment on the nodes $0, 1, \dots, N$. Node 0 is
  a dummy. The arc $i \to j$ between agents has the weight $w_{ij} = \lambda S_{ij} - 0.002 R_{ij}$.
  Arcs to and from node 0 have the weight 0. An arc $i \to i$ is not allowed.
- An assignment gives each node one arc out and one arc in. The Hungarian method finds
  the best one exactly in $O(N^3)$ time.

**Proof.**

1. Split $\ln \mathrm{Points}$ as above. Bound each part by its best value over all
   orders. This drops the constraints, the budget, and the rule that one order must serve
   both parts.
2. The cost part: $\mathrm{Cost} \ge C_S$ by Smith's rule.
3. The tangent: $\ln$ is concave, so $\ln x \le \ln t + x/t - 1$ for every $x \ge 0$ and
   $t > 0$ (with $\ln 0 = -\infty$). Put $x = Q + G$ and $t = 1/\lambda = Q + G_0$. Then
   $\ln(Q+G) - 0.002E \le -\ln\lambda - 1 + \lambda Q + (\lambda G - 0.002E)$. This is the
   tangent line of the expectation, $\ln(Q+G) \le \ln(Q+G_0) + (G-G_0)/(Q+G_0)$.
4. Path to assignment: $\lambda G - 0.002E = \sum_k w_{\pi_k \pi_{k+1}}$. Add the arcs
   $0 \to \pi_1$ and $\pi_N \to 0$. Now each node has one arc out and one arc in, and no
   arc goes from a node to itself. So the route is an assignment with the same value, and
   $\lambda G - 0.002E \le A(\lambda)$.

The bound on the points is $\mathrm{Points} \le \frac{100}{U}\, e^{F^*}\, e^{-C_S/B}$
with $F^* = \min_{\lambda>0} F(\lambda)$. For $N = 1$ the code gives the exact points.
If $N \ge 2$, $Q = 0$ and all $S$ are 0, it gives 0.

## How G0 is picked

Every $\lambda > 0$ gives a true bound. So a bad $\lambda$ makes the bound weaker, but
never wrong. The code looks for the $\lambda$ with the least $F$, and reports
$G_0 = 1/\lambda - Q$.

**$F$ is convex in $\lambda$.** $-\ln\lambda$ is convex, and $\lambda Q$ is linear.
$A(\lambda)$ is the largest of many linear functions of $\lambda$, one for each
assignment, so it is convex. $G_0 = 1/\lambda - Q$ falls when $\lambda$ grows. So $F$ has
one valley in $G_0$ too: it is quasi-convex in $G_0$, as expected.

**The best $G_0$ lies in $[0, 100(N-1)]$.** The slope of $F$ is
$-1/\lambda + Q + G$, where $G$ comes from a best assignment at $\lambda$. If
$\lambda < 1/U$, the slope is negative, because $G \le 100(N-1)$. If $\lambda > 1/Q$, the
slope is positive. If $Q = 0$ and some $S_{ij} > 0$, the slope is positive for
$\lambda > 1000$. The reason: each $G$ is a multiple of 0.001, because the input reals
have at most 3 decimals. If $\lambda \cdot 0.001 > 0.002(N-1)$, more gain beats any
risk, so every best assignment has the largest $G$, which is at least 0.001.
$N \le 500$ makes $2(N-1) < 1000$.

**The search: cutting planes (Kelley's method).** A Hungarian run at $\lambda_k$ gives
an assignment with gain $G_k$ and risk $E_k$. The curve
$f_k(\lambda) = -\ln\lambda - 1 + \lambda(Q + G_k) - 0.002E_k$ lies under $F$ and touches
it at $\lambda_k$. The largest of the curves found so far is a model that lies under $F$.

1. Start at $\lambda = 1/U$.
2. Run the Hungarian method at $\lambda$ and add the curve.
3. Move $\lambda$ to the lowest point of the model. That point is an end of the bracket,
   the point $1/(Q+G_k)$ of one curve, or a point where two curves cross. The code checks
   all of them.
4. Stop when the best $F$ found is less than $10^{-12}$ above the lowest point of the
   model. Else go to step 2.

The stop rule proves that the $F$ found is the least $F$ to $10^{-12}$. On the 1000
instances the largest gap at the stop was $9 \cdot 10^{-16}$. With $N = 500$ the bound
takes 0.25 s on this Mac.

**The best tangent costs nothing more than a fractional assignment.** A fractional
assignment gives each arc a share in $[0, 1]$, and each node gets shares that sum to 1 out
and 1 in. The best fractional assignment is as good as the best whole one, because the
corners of the set of fractional assignments are whole assignments. So $F(\lambda)$ is
the largest value over fractional assignments $X$ of
$-\ln\lambda - 1 + \lambda(Q + G(X)) - 0.002E(X)$. This function is convex in $\lambda$
and linear in $X$, and the set of $X$ is closed and bounded. So Sion's minimax theorem
swaps the min and the max, and the least value over $\lambda$ is at $\lambda = 1/(Q+G(X))$:

$$F^* = \max_X \big[\ln(Q + G(X)) - 0.002\,E(X)\big].$$

So the only loss of the neighbour part is the step from a route to a fractional
assignment. The tangent itself loses nothing at the best $G_0$.

## Where the bound loses

Let $\pi^*$ be the best valid order. The ratio bound/best splits into five factors, each
at least 1:

| factor | formula | what it measures |
|:--|:--|:--|
| cost: constraints | $e^{(C_V - C_S)/B}$ | $C_V$ is the least cost of a valid order |
| cost: coupling | $e^{(\mathrm{Cost}(\pi^*) - C_V)/B}$ | the best order does not take the least valid cost |
| neighbour: assignment | $e^{F^* - \ln U - n_A}$ | the step from a route to an assignment |
| neighbour: constraints | $e^{n_A - n_V}$ | the constraints in the neighbour part |
| neighbour: coupling | $e^{n_V - n(\pi^*)}$ | the best order does not take the best valid neighbour part |

Here $n(\pi) = \ln\frac{Q+G}{U} - 0.002E$, $n_A$ is its best value over all orders, and
$n_V$ is its best value over valid orders. On the 1000 small instances the assignment
loses less than 1% on average. The constraints lose the most: 13% in the cost part and 21%
in the neighbour part, on average over the constrained instances. The bound ignores the
constraints, so a bound that uses them can be much tighter.
