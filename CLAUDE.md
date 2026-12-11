# CLAUDE.md

## Rules — every AI agent follows these, in every reply and every change

These rules are not optional. They come before your own defaults and before any skill's
instructions. If a rule seems to clash with what I ask, ask me before you act.

### Talking to me

- Start every message with `TARS:`.
- Write every reply in the [simple-english](.claude/output-styles/simple-english.md)
  output style.
- **Answer the question I asked, and nothing more.** Be short and direct.
- A question is only a question: answer it, and keep your plan and conclusions until I
  say they change. If something I said changes an earlier conclusion, say so in one line
  at the end, then stop and wait.
- When I give you new information, take it in and answer. Redo the analysis only if I
  ask for it.
- I am new to this field. Explain every term in plain words. When I ask what a term
  means, explain the idea, not the literature.

### Doing the work

- **Do only what I ask.** Do not add features, knobs, tests or metrics that I did not ask
  for. Suggest them in the chat instead.
- A **decision** that changes the plan is mine: ask it as its own question, with the
  options and your pick, and act after I answer.
- Keep it simple. Simple means logic that is easy to follow, not few lines.
- Keep diffs small. I want to read a change and know what it does.
- We must win. So keep this mindset:
  1. Question your assumptions, or better, start with none. Think from first principles.
  2. Understand the problem at a deeper level than anyone else.
  3. Work like a team of leading experts in the field of the task: start from the
     statement, the scorer and the instances, use the methods and tools of that field, and
     prove each result with a check that is not us: the organizers' scorer, an exact
     search on a small instance, an upper bound.
  4. Aim at the best possible order, not at our last score. A gain over our last solver
     does not say how many points we still miss.
  5. Go the extra mile, with my permission.
- The design and the results of each experiment go to one file in
  `research/notes/experiment_logs/`, in the shape that its
  [README](research/notes/experiment_logs/README.md) gives.
- Everything stays under the repo root, `handoff.md` included. A solver goes in `solver/`
  from the start, and a tool that an experiment builds on goes in `tools/`. Throwaway
  probes, binaries, instances and outputs go in `scratch/` (gitignored), not in `/tmp` or a
  session scratchpad.
- **I stage, commit and push.** Use git only to read.
- **I submit.** Never upload a solver to Codeforces, also not through a browser tool. When
  I tell you the result of a submission, add its row to
  [submissions.md](research/notes/submissions.md).
- After a change, build the changed file and run only its own tests. Run the full suite
  or a benchmark when I ask, or as the run of an experiment.

### Code and tests

Write them by [CODING_STANDARDS.md](CODING_STANDARDS.md). The standards hold for every
script, also for a script in `scratch/` and for a script that a subagent writes.

### For Codex

Edit only the named file. Do not run tests. Stop after the edit, summarize it, and wait
for approval before you touch another file. The only exception: I tell you to run wild.

## What this repository is

Our entry for the [ICPC 2026 Online Challenge 2 powered by Huawei](https://codeforces.com/contest/2291),
Codeforces contest 2291. The goal is to win it.

The contest has one problem, "Multi-Agent Collaboration Routing". An instance gives $N$ LLM
agents, and a solver puts them in one order. The order must keep the precedence
constraints, the position intervals and the token-cost budget. Its points rise with the
collaboration gain of neighbours, and they fall with the token cost and with the risk. No
order is "the" answer: a better order gets more points.

Read these before you write, judge or submit a solver:

- [task_description.md](research/notes/task_description.md): our words, the contest rules and the
  organizers' statement.
- [local_scorer.cpp](local_scorer.cpp): the organizers' scorer. It gives the points of one
  output for one instance.

## Contest rules

[task_description.md](research/notes/task_description.md) holds all of them, with their sources. These
decide how we work:

- The contest ends on Tue 22. 12. 2026 at 12:00 Prague time (11:00 UTC).
- **Only the last submission with more than 0 points counts.** The final tests score that
  one and no other. So the last submission of the contest must be our best solver.
- The final tests are 100 new instances: four for each of the 25 preliminary tests, with
  the same $N$ and the same generator family, and with other seeds. So the points on the
  preliminary tests are an estimate, and a solver that fits those 25 tests gains nothing.
- An invalid order, a timeout, a crash or too much memory gives 0 points for that test.
  So a solver prints a valid order on every run.
- The contest is for one person. Share no code, idea or result with another person, and
  post nothing about the problem in a public place.
- The problem materials are confidential, so the repo stays private.
- The rules allow AI tools. They allow open-source code if we respect its licence and can
  list it. Ask me before you copy outside code into a solver.

## Repo layout

```
local_scorer.cpp   the organizers' scorer: input, read-only
samples/           the two examples of the statement
solver/            our solvers. One .cpp file is one solver, and one submission
tools/             our tools around a solver
research/          notes, papers and reference code
scratch/           throwaway scripts, binaries, instances and outputs (gitignored)
```

`solver/` and `tools/` do not exist yet. Create each one with its first file.

Read the map of `research/`,
[research/CLAUDE.md](research/CLAUDE.md), before you read or change a file in it. The
structure of `research/` can change to fit the task. If a part of it gets in the way of
the work, tell me.

## Commands

A solver is C++. The submit page offers `GNU G++17 7.3.0`, `GNU G++20 13.2 (64 bit, winlibs)`
and `GNU G++23 14.2 (64 bit, msys2)`. The last two are GCC builds for Windows, so the judge
runs Windows. On this Mac, `g++` is Apple clang, so build with `g++-14`, the GCC 14.2 of
Homebrew. Build every binary into `scratch/bin/`.

```bash
mkdir -p scratch/bin
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/local_scorer local_scorer.cpp
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/<name> solver/<name>.cpp
scratch/bin/<name> < samples/01.in > scratch/01.out
scratch/bin/local_scorer samples/01.in scratch/01.out
```

On this Mac, `g++-14` prints `clang: warning: overriding deployment version` at each build.
Ignore that line.

For a valid order, the scorer prints `valid`, `cost`, `gain`, `risk` and `points`, and its
exit code is 0. For an invalid order, it prints `valid: no`, the reason and 0 points, and
its exit code is 1. Its exit code is 2 if it cannot read its arguments or a file.
`samples/01.out` gets 14.0714859355 points, and `samples/02.out` gets 0.1836316438.

## Code

- A solver is one C++ file in `solver/`. That file is the submission, so all its code and
  tuned values live inside it.
- A solver reads one instance from standard input and prints one order to standard
  output. It has 5 s and 256 MB for one instance.
- The judge is a different machine from this Mac. Time a solver on instances with $N = 500$
  before I submit it, and keep a margin below 5 s.

## Agent skills

### Issue tracker

None. If a skill says to publish to an issue tracker, give the result in the chat.

### Domain docs

Single context, and the repo keeps no ADRs. The glossary is the `Words` table of
[task_description.md](research/notes/task_description.md). Add each settled term there. Never create a
`GLOSSARY.md`, even when a skill says so.
