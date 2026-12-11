# Experiment logs

One file for each experiment: `<name>.md`. An experiment is one question and the runs
that answer it. The name is a number and some words, `02_time_limit`.

A file holds the design and one table of results. What we do next goes into the question
of the next experiment.

Write every file in the
[simple-english](../../../.claude/output-styles/simple-english.md) output style.

## The design

The top of the file. Before the run, the agent writes a draft and lists its picks. The
user edits it:

```markdown
# 02_time_limit

**Question:** How many points does a longer search give?
**Setup:** `solver/<name>.cpp` orders the agents of 50 instances with 500 agents each, and the organizers' scorer gives the points.
**Test:** the time limit of the search, three values.
**Runs:** `bash scratch/02_time_limit/run.sh`
```

- The **Setup** line is one sentence in plain words. It names the solver, the instances
  and what we measure. It holds no table of values, and it names no other experiment.
- The **Test** line names what changes between the runs, and how many values each thing
  takes. It does not list the values, because the rows of the results table show them.
- The **Runs** line gives the command that runs the experiment.

The design is done when the user pushes the file. The push is the approval.

## The results

Under `## Results`, after the run: one table, with no text around it.

- The table answers the question of the experiment.
- The points in it come from the organizers' scorer. Each row runs on the same instances,
  with the same time limit.
- Before the run, the user and the agent agree in the chat what the table holds. No
  script fixes the table, and no file holds its plan.
- After the run, the agent builds the table.
