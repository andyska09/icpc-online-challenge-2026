# Experiment logs

One file for each experiment: `<NN>_<name>.md`, a number and some words, for example
`02_time_limit.md`. An experiment is one question and the runs that answer it. You pick
the question, and you run the experiment without the user's approval. YOU MUST KEEP THEM MINIMAL AS POSSIBLE. Do not add information that is already elsewhere or unimportant facts.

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
**Runs:** `bash scratch/02_time_limit/run.sh`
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

## The best solver

`solver/main.cpp` is the best solver, and the user submits it. An experiment builds its
own solver in `scratch/<NN>_<name>/`.

An experiment accepts its solver if both of these hold, on the same instances as the best
solver:

- It prints a valid order for each instance, and each run ends in less than 4.5 s on this
  Mac.
- Its mean points are higher than those of the best solver, by more than two standard
  errors of the difference for each instance.

The first solver needs only the first of the two. An accepted solver replaces
`solver/main.cpp`.

## The commit

Work on the branch `autoresearch`. If it does not exist, create it from `main`:
`git switch -c autoresearch main`.

End each experiment with one commit. Add only the files of the experiment: its log, and
what it changed in `solver/`, `tools/` and `research/`. The message is the name of the
experiment and its answer:

```
02_time_limit: 4 s gives 0.8 more points for each instance than 1 s.
```

When the user tells you the judge's score of a commit, add this line to the log of the
last experiment in it: `**Judge:** <score> on the 25 preliminary tests, <date>`.
