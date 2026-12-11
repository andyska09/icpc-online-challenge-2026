# Task description

The one problem of the contest, "Multi-Agent Collaboration Routing": our words, the
contest rules and the organizers' statement. The organizers' scorer is
[local_scorer.cpp](../../local_scorer.cpp).

## Words

| word | meaning |
|:--|:--|
| agent | one of the $N$ items of an instance. Each agent runs exactly once |
| order | a permutation $\pi$ of the agents: $\pi_k$ is the agent at position $k$. The statement calls it the execution order |
| position | the place $k$ of an agent in the order, from 1 to $N$ |
| neighbours | two agents at positions $k$ and $k+1$ |
| precedence constraint | a pair $u \to v$: agent $u$ runs before agent $v$ |
| position interval | the positions $[l_i, r_i]$ that agent $i$ can take |
| input tokens | $T_k$: the tokens that the agent at position $k$ reads |
| cost | $\mathrm{Cost}$: the token cost of the whole order |
| budget | $B$: the largest cost of a valid order |
| gain | $G$: the sum of $S$ over all neighbours |
| risk | $E$: the sum of $R$ over all neighbours |
| valid order | an order that keeps each precedence constraint, each position interval and the budget |
| points | the number that one order gets on one instance, from 0 to 100 |
| instance | one input |
| test | one instance on Codeforces |
| family | the generator setting behind a test. The organizers do not publish the generator |
| solver | one C++ file of ours. It reads an instance and prints an order |
| submission | one solver that the user uploaded to Codeforces |
| score | the sum of the points of one submission over the tests |

## Contest

The contest is the ICPC 2026 Online Challenge 2 powered by Huawei, Codeforces contest 2291.
A research agent read these rules on 2026-12-11 through a tool that summarizes each page,
so the wording is not the organizers' wording.

| rule | value | source |
|:--|:--|:--|
| start | Tue 8. 12. 2026 at 12:00 Prague time (11:00 UTC) | [contest list](https://codeforces.com/api/contest.list?gym=false) |
| end | Tue 22. 12. 2026 at 12:00 Prague time (11:00 UTC) | the countdown of the problem page on 2026-12-09. The [announcement](https://codeforces.com/blog/entry/159049) says 10:59 UTC |
| who takes part | one person with one account. Work with another person is forbidden | [rules](https://docs.google.com/document/d/1y_U1fJpahNUthKYFg1o3E2n99lO1tm7cyjf7_NrGJSo/) |
| prize | needs an ICPC Global account and a [registration](https://icpc.global/regionals/finder/Online-Challenge) for the event | announcement |
| AI tools | allowed, also for a whole submission | rules, and the organizers' comments on the announcement |
| outside code | open-source code is allowed if we respect its licence. The organizers can ask for the list | rules |
| problem materials | confidential | rules |
| random numbers | allowed. Each run must print a valid order. The organizers recommend a fixed seed | organizers' comments |
| test generator | not published | organizers' comments |
| submission rate | the system can limit it. The rules give no number | rules |
| C++ compilers | `GNU G++17 7.3.0`, `GNU G++20 13.2 (64 bit, winlibs)`, `GNU G++23 14.2 (64 bit, msys2)` | the submit form of the problem page on 2026-12-09 |

The agent found no rule for the size limit of a source file and for a tie of two scores.
The contest before this one, Codeforces contest 2251 in August 2026, had a size limit of
64 KB, and it forbade submissions by a program.

## Statement

The organizers wrote this part: problem A of
[Codeforces contest 2291](https://codeforces.com/contest/2291/problem/A), as the page
showed it on 2026-12-09. Keep it word for word.

**A. Multi-Agent Collaboration Routing**

| | |
|:--|:--|
| time limit per test | 5 seconds |
| memory limit per test | 256 megabytes |
| input | standard input |
| output | standard output |

This is an optimization problem. Any valid execution order is accepted; approximate
solutions are expected, and no proof of optimality is required.

**Background.**

openJiuwen is a large language model (LLM) agent platform that can combine several
specialized agents, such as planners, retrievers, coders, reasoners, reviewers, and judges.
For one user request, the platform must execute every available agent exactly once.
Different execution orders change the information flow, token cost, collaboration gain, and
risk. Your task is to choose an execution order that maximizes the score while satisfying
all constraints.

**Problem description.**

There are $N$ agents, indexed from $1$ to $N$. For each agent $i$, the input gives its
capability score $Q_i$, output length $O_i$, input-token price $p_i^{\mathrm{in}}$, and
output-token price $p_i^{\mathrm{out}}$.

An execution order is a permutation $\pi=(\pi_1,\pi_2,\ldots,\pi_N)$, where $\pi_k$ is the
agent executed at position $k$. Let $\mathrm{pos}(i)$ denote the unique position of agent
$i$ in this permutation.

For each ordered pair of distinct agents $(i,j)$, $S_{i,j}$ is the collaboration gain and
$R_{i,j}$ is the error-propagation risk when agent $j$ is executed immediately after agent
$i$. Only consecutive agents in $\pi$ contribute these values.

The execution order is evaluated as follows.

- Token propagation. The original request contains $L_0$ tokens. The agent at position $k$
  receives the original request and the outputs of all earlier agents, so
  $T_k=L_0+\sum_{h=1}^{k-1}O_{\pi_h}.$
- Token cost. Executing agent $\pi_k$ costs
  $\mathrm{Cost}_k=p_{\pi_k}^{\mathrm{in}}T_k+p_{\pi_k}^{\mathrm{out}}O_{\pi_k}.$
  The total token cost is $\mathrm{Cost}=\sum_{k=1}^{N}\mathrm{Cost}_k$.
- Precedence constraints. Each given constraint $u\to v$ requires
  $\mathrm{pos}(u) < \mathrm{pos}(v)$.
- Position intervals. Every agent $i$ has an allowed interval $[l_i,r_i]$ and must satisfy
  $l_i\le\mathrm{pos}(i)\le r_i$.
- Token-cost budget. A valid execution order must satisfy $\mathrm{Cost}\le B$.

Every agent must appear exactly once. An output that violates the permutation, precedence,
position-interval, or budget requirement is invalid.

### Input

The input contains one problem instance.

The first line contains three integers $N$, $L_0$, and $B$ ($1 \le N \le 500$,
$1 \le L_0 \le 200000$, $1 \le B \le 10^{15}$): the number of agents, the original request
length, and the token-cost budget.

The next $N$ lines describe agents $1,2,\ldots,N$. The $i$-th line contains $Q_i$, $O_i$,
$p_i^{\mathrm{in}}$, and $p_i^{\mathrm{out}}$:

- $Q_i$ is a real number ($0 \le Q_i \le 100$), the capability score;
- $O_i$ is an integer ($0 \le O_i \le 50000$), the output length;
- $p_i^{\mathrm{in}}$ is an integer ($1 \le p_i^{\mathrm{in}} \le 10000$), the cost per
  input token;
- $p_i^{\mathrm{out}}$ is an integer ($1 \le p_i^{\mathrm{out}} \le 10000$), the cost per
  output token.

The next $N$ lines contain the collaboration matrix $S$. The $i$-th line contains
$S_{i,1},S_{i,2},\ldots,S_{i,N}$ ($0\le S_{i,j}\le100$). It is guaranteed that $S_{i,i}=0$.

The next $N$ lines contain the risk matrix $R$. The $i$-th line contains
$R_{i,1},R_{i,2},\ldots,R_{i,N}$ ($0\le R_{i,j}\le1$). It is guaranteed that $R_{i,i}=0$.
Both matrices are directed and need not be symmetric.

Every real number in the input, including every $Q_i$, $S_{i,j}$, and $R_{i,j}$, follows
this exact format:

- one to three digits before an optional decimal point;
- if the decimal point is present, one to three digits after it.

There is no leading sign or exponent. Thus `0`, `12.5`, and `100.000` are valid tokens,
while `.5`, `5.`, `+5`, `1e-3`, `NaN`, and `inf` are not. The numerical value must also lie
in its stated range.

The next line contains an integer $M$ ($0\le M\le5000$), the number of precedence
constraints. Each of the next $M$ lines contains two integers $u$ and $v$ ($1\le u,v\le N$,
$u\ne v$), representing the constraint $u\to v$: agent $u$ must execute before agent $v$.
The precedence graph is acyclic, and all directed edges are distinct.

The final $N$ lines contain the position intervals. The $i$-th line contains two integers
$l_i$ and $r_i$ ($1\le l_i\le r_i\le N$), meaning that agent $i$ must execute at a position
in $[l_i,r_i]$.

Input tokens are separated by ASCII whitespace (spaces, tabs, or line breaks); parsers must
not rely on the displayed line breaks. At the maximum size the two matrices contain
$500000$ real-valued entries, so buffered input is recommended. It is guaranteed that at
least one execution order satisfies all precedence constraints, all position intervals, and
the token-cost budget.

### Output

Print exactly $N$ conventional decimal integers $\pi_1,\pi_2,\ldots,\pi_N$, separated by
spaces or line breaks, where $\pi_k$ is the agent executed at position $k$. Every integer
from $1$ to $N$ must appear exactly once, and the resulting execution order must satisfy
every constraint from the statement.

Leading zeros are permitted, but each identifier token must contain at most 10 digits and
no sign. Output tokens may be separated by ASCII whitespace (spaces, tabs, or line breaks).
Do not print the score or any other information.

Your goal is to output a valid execution order with as large a score as possible. The
problem materials include the source file `files/local_scorer.cpp`. For example, on a
Unix-like system, compile it with `g++ -O2 -std=c++17 files/local_scorer.cpp -o local_scorer`,
then run it as `./local_scorer INSTANCE OUTPUT`. Your output does not have to match the
sample output or a jury solution.

### Scoring

For a valid execution order $\pi$, define

- $Q=\sum_{i=1}^{N}Q_i$;
- $G=\sum_{k=1}^{N-1}S_{\pi_k,\pi_{k+1}}$;
- $E=\sum_{k=1}^{N-1}R_{\pi_k,\pi_{k+1}}$;
- $\mathrm{Cost}=\sum_{k=1}^{N}\left(p_{\pi_k}^{\mathrm{in}}T_k+p_{\pi_k}^{\mathrm{out}}O_{\pi_k}\right)$.

Only consecutive pairs contribute to $G$ and $E$. Because every agent appears exactly once,
$Q$ is constant; the order affects $G$, $E$, and $\mathrm{Cost}$.

Let $U=Q+100(N-1).$ Since every collaboration gain is at most $100$, $U$ is an upper bound
on $Q+G$. If $U > 0$, the test contributes

$$
\mathrm{Points}=100\cdot\frac{Q+G}{U}e^{-\mathrm{Cost}/B}e^{-0.002E}.
$$

Thus every valid output receives a score in $[0,100]$, computed directly from the instance
and the submitted order, not normalized against a jury solution. If $U=0$ (equivalently,
$N=1$ and $Q_1=0$), the quality factor is defined to be $1$. An order with
$\mathrm{Cost}=B$ receives a cost factor of $e^{-1}$ rather than zero.

The cumulative risk $E$ grows with the route length; on the largest tests, the risk factor
can be as small as $e^{-0.002\cdot499}\approx e^{-1}$, so risk can be comparable to
collaboration gain and token cost. The final tests include controlled families in which
each of these three order-dependent terms matters. An invalid output, including an order
with $\mathrm{Cost} > B$, receives $0$ points for that test. Per-test points are recorded to
ten digits after the decimal point.

Each test is judged independently. An invalid output, time-limit exceeded, runtime error,
or memory-limit exceeded on one test contributes $0$ for that test; judging continues on
the remaining tests. The contestant's total score is the sum of the per-test points over
the tests used by the contest phase. The preliminary testset contains $25$ tests and the
final testset contains $100$ tests. Every preliminary test has exactly four final siblings
with the same agent count and generator family but fresh, disjoint seeds. The final testset
therefore preserves the preliminary scenario weights and size distribution. Only the last
submission with a positive score (> 0 points) is used for system testing; all other
submissions are ignored. Submission selection, tie-breaking, and rejudging otherwise follow
the contest announcement and host configuration.

### Examples

The two inputs and outputs are also files: `samples/01.in`, `samples/01.out`,
`samples/02.in` and `samples/02.out`.

#### Input

```
4 10 150
20.0 4 1 2
18.0 2 3 1
25.0 6 2 1
15.0 1 1 1
0 3 15 2
8 0 7 1
4 5 0 12
1 1 1 0
0 0.08 0.04 0.10
0.03 0 0.06 0.09
0.07 0.05 0 0.02
0.10 0.10 0.10 0
2
1 3
3 4
1 3
1 2
2 3
4 4
```

#### Output

```
2 1 3 4
```

#### Input

```
3 1 302
1 100 1 1
0 0 100 1
0 0 100 1
0 0 0
0 0 0
0 0 0
0 0 0
0 0 0
0 0 0
0
1 3
1 3
1 3
```

#### Output

```
2 3 1
```

### Note

In the first example, the agents execute in the order $2,1,3,4$. Their positions satisfy
every interval, and the precedence constraints $1\to3$ and $3\to4$ both hold.

The input-token counts are $10$, $12$, $16$, and $22$. The individual costs are

- agent $2$: $3\cdot10+1\cdot2=32$;
- agent $1$: $1\cdot12+2\cdot4=20$;
- agent $3$: $2\cdot16+1\cdot6=38$;
- agent $4$: $1\cdot22+1\cdot1=23$.

Thus $\mathrm{Cost}=113\le150$.

Also, $Q=78$, and only consecutive pairs contribute:
$G=S_{2,1}+S_{1,3}+S_{3,4}=35,\qquad E=R_{2,1}+R_{1,3}+R_{3,4}=0.09.$
Here $U=Q+100(N-1)=378$, so the points for this order are
$100\cdot\frac{78+35}{378}e^{-113/150}e^{-0.002\cdot0.09}\approx14.07149.$

In the second example, agents $2$ and $3$ must run before agent $1$ to satisfy the budget.
For the shown order $2,3,1$, the three invocation costs are $100$, $100$, and $101$, for a
total of $301\le B=302$. Unless agent $1$ is last, its $100$ output tokens make the total
cost exceed the budget: putting it in the middle costs $100+101+10100=10301 > 302$, and
putting it first is also over budget. The resulting score is approximately $0.18363$
points.
