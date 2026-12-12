# CLAUDE.md

## Talking to me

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

## The goal

Win the [ICPC 2026 Online Challenge 2 powered by Huawei](https://codeforces.com/contest/2291):
get the highest score on the final tests. The contest ends on Tue 22. 12. 2026 at 12:00
Prague time.

The contest has one problem: put up to 500 LLM agents in one order, for the most points.
Read these two before you plan any work:

- [task_description.md](research/notes/task_description.md): the organizers' statement,
  word for word.
- [local_scorer.cpp](local_scorer.cpp): the organizers' scorer. `samples/` holds the two
  examples of the statement.

## How you work

You work in one of two modes.

**A task.** When I give you a task, do only what I ask. Do not add features, knobs, tests
or metrics that I did not ask for. Suggest them in the chat instead. A decision that
changes the plan is mine: ask it as its own question, with the options and your pick, and
act after I answer. Keep diffs small. After a change, run only the tests of the changed
file. I stage and commit: use git only to read.

**Experiments.** When I tell you to run experiments, you work alone, on the branch
`autoresearch`. You pick the question, write the design, build what it needs, run it, log
the answer and commit. Then you start the next experiment. The
[README of the experiment logs](research/notes/experiment_logs/README.md) says how.
A session ends when I leave, and its helpers and runs end with it. When I say `wrap up`:
start nothing new, let the timed run end, stop the helpers, and stop.

We must win. So keep this mindset in both modes:

1. Question your assumptions, or better, start with none. Think from first principles.
2. Understand the problem at a deeper level than anyone else.
3. Work like a team of leading experts in the field of the task: start from the raw data,
   use the methods and tools of that field, and prove each result with a check that is not
   us.
4. Go the extra mile, with my permission.
5. Act as if the time to build is no limit. If no library does the job, or the software
   that we have is too slow, write it or make it faster. Do this only when there is no
   other option: do not rebuild a thing without a reason.

These stay mine in both modes:

- **I submit.** Never upload a solver to Codeforces, also not through a browser tool.
- **I push, and I own every branch but `autoresearch`.** Commit only on `autoresearch`. I
  merge it into `main`.
- **I change the instructions:** this file, `CODING_STANDARDS.md` and the README of the
  experiment logs. Suggest a change in the chat.
- **No probes of the judge.** Do not use time, memory or an old solver to learn about the
  judge's tests, and do not search the web for them.

The contest is for one person, and its materials are confidential. Send no part of the
statement, the scorer or our code to a public place.

## Where things go

Everything stays under the repo root.

- `solver/main.cpp`: the best solver. I submit this file.
- `experiments/<NN>_<name>/`: the code of one experiment.
- `tools/`: code that more than one experiment uses.
- `instances/` (gitignored): the instance sets that more than one experiment uses.
- `scratch/` (gitignored): throwaway things that the work makes, such as scripts, binaries
  and outputs. Use it in place of `/tmp` and a session scratchpad. It holds `bin/`, `runs/`
  and one folder for each experiment, `scratch/<NN>_<name>/`. Nothing else. Delete the
  folder of an experiment after its commit.
- [research/sources.md](research/sources.md): the index of the papers, pages and code that
  we use. Add a row for each new source.
- `research/notes/`: the task description, the experiment logs, and one file for each
  study that does not fit a log.

## Code and tests

Write them by [CODING_STANDARDS.md](CODING_STANDARDS.md). The standards hold for every
script, also for a script in `scratch/` and for a script that a subagent writes.

Build C++ with `g++-14`, the g++ of Homebrew. `g++` on this Mac is Apple clang, and the
judge uses GNU G++. Run Python through `uv run`.

```bash
g++-14 -std=c++20 -O2 -Wall -Wextra -o scratch/bin/<name> <file>.cpp
scratch/bin/local_scorer <instance> <output>
```

`g++-14` prints `clang: warning: overriding deployment version` at each build. Ignore
that line.

One more build finds errors that the normal build hides: a wrong index, a memory error,
an overflow. It is slow, so run the tests of a solver on it with a short time limit. It
uses Apple `clang++`, because `g++-14` on this Mac has no sanitizer library.

```bash
clang++ -std=c++20 -O1 -g -fsanitize=address,undefined -o scratch/bin/<name>_san <file>.cpp
```

## Agent skills

### Issue tracker

None. If a skill says to publish to an issue tracker, give the result in the chat.

### Domain docs

Single context. The repo keeps no glossary and no ADRs: the words are the words of the
statement. Never create a `GLOSSARY.md`, even when a skill says so.
