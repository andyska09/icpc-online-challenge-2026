# Experiment logs

One file for each experiment: `<NN>_<name>.md`, a number and some words, for example
`02_time_limit.md`. An experiment is one question and the runs that answer it. You pick
the question, and you run the experiment without the user's approval. YOU MUST KEEP EACH LOG AS SHORT AS POSSIBLE. Do not add information that is already elsewhere or unimportant facts.

Write every file in the
[simple-english](../../../.claude/output-styles/simple-english.md) output style.

## Pick the question

The logs are the memory of the project. Read what we know before you pick:

```bash
grep -h -E '^(# |\*\*(Question|Answer|Judge):)' research/notes/experiment_logs/[0-9]*.md
```

Pick the question whose answer can raise our score the most.

## The design

Write the top of the file before the first run:

```markdown
# 02_time_limit

**Question:** How many points does a longer search give?
**Setup:** `solver/main.cpp` orders the agents of 50 instances with 500 agents each, and the organizers' scorer gives the points.
**Test:** the time limit of the search, three values.
**Runs:** `bash experiments/02_time_limit/run.sh`
```

- The **Setup** line is one sentence in plain words. It names the solver, the instances
  and what we measure. It holds no table of values, and it names no other experiment.
- The **Test** line names what changes between the runs, and how many values each thing
  takes. It does not list the values, because the rows of the results table show them.
- The **Runs** line gives the command that runs the experiment.

The design stays as it is after the first run. A new idea is a new experiment.

## The results

After the runs, add the answer and the table:

```markdown
**Answer:** 4 s gives 0.8 more points for each instance than 1 s.

## Results

| time limit | mean points | ... |
```

- The `**Answer:**` line goes under the `**Runs:**` line. It is one sentence with the
  numbers that answer the question. An experiment with a bad result gets its answer too.
- Under `## Results`: one table, with no text around it. The table answers the question.
- The points in it come from the organizers' scorer. Each row runs on the same instances,
  with the same time limit.

## Measure

One command builds a solver, runs it on dev instances, and compares it with the best
solver:

```bash
bash tools/measure.sh screen <file>.cpp <name> [solver arguments]
bash tools/measure.sh confirm <file>.cpp <name>
```

- **Screen:** the 108 dev instances with N >= 200, with a time limit of 2 s. It picks
  between variants. Two searches give the same points on the small instances, so the
  screen leaves them out.
- **Confirm:** all 180 dev instances, with the time limit of the file. Run it only for the
  winner of a screen.
- A solver reads its time limit in seconds from its first argument, if there is one.
- The name `best` is the best solver. Its results are `scratch/runs/screen/best.tsv` and
  `scratch/runs/confirm/best.tsv`. Measure it again when `solver/main.cpp` changes.
- A timed pass waits for a lock and then uses all 8 fast cores. Start each other heavy
  run with `uv run tools/locked.py <command>`. It waits for the same lock.
- `uv run tools/check_solver.py <file>.cpp` is the standard check of a solver. An
  experiment writes its own test only for what this check does not cover.
  A new move gets its test in `tools/check_moves.cpp`, which is a part of this check.
- `uv run tools/compare.py <base>.tsv <new>.tsv intervals` splits a difference by one part
  of the variant of an instance.
- If a change acts only on some kinds of instance, time only those instances. A test at
  fixed work proves that the orders of the other instances stay the same.
- `tools/safety.sh` is a debug tool. Run it only when a submission fails on the judge.

## The best solver

`solver/main.cpp` is the best solver, and the user submits it. An experiment builds its
own solver in `experiments/<NN>_<name>/`: one file, and a variant is an argument of it.

An experiment accepts its solver if all of these hold:

- The standard check passes.
- In a confirm pass, it prints a valid order for each instance, and each run ends in less
  than 4.5 s on this Mac.
- On the instances where the change acts, its mean points are higher than those of the
  best solver, by more than two standard errors of the difference for each instance.

An accepted solver replaces `solver/main.cpp`.

## The commit

Work on the branch `autoresearch`. If it does not exist, create it from `main`:
`git switch -c autoresearch main`.

Before the commit, clean `experiments/<NN>_<name>/`: delete each file that the
**Runs** line does not need, and move code that a second experiment needs to `tools/`.
After the commit, delete `scratch/<NN>_<name>/`.

End each experiment with one commit. Add only the files of the experiment: its log, its
folder in `experiments/`, and what it changed in `solver/`, `tools/` and `research/`. The
message is the name of the experiment and its answer:

```
02_time_limit: 4 s gives 0.8 more points for each instance than 1 s.
```

When the user tells you the judge's score of a commit, add this line to the log of the
last experiment in it: `**Judge:** <score> on the 25 preliminary tests, <date>`.
