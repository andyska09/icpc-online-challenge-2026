# Coding standards

The rules for code and tests in this repo. `/code-review` checks a diff against them.

## Code style

- Blunt, minimal code. Ideally one file readable top to bottom. KISS and DRY.
- Comments: as few as possible. Write one only where the code cannot say it itself: a
  constraint, a non-obvious reason, a trap. Never restate what the line does.
- **Comments say what the code does now.** No history and no sources in code: git keeps
  the history, and `research/sources.md` keeps the sources. Only a licence notice that
  outside code needs stays in the code.

## A solver

- One `.cpp` file in C++20, with the standard library only. That file is the submission,
  so all its code and tuned values live inside it.
- It builds with `-O2 -Wall -Wextra` and gives no warning of its own.
- The random generator starts from a fixed seed.

## Tests

- A test checks behaviour that matters: a rule of the problem, the points of an order, or
  a promise that other code relies on.
- Keep each test fast: small instances and a short time limit.
