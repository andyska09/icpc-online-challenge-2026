# Coding standards

The rules for code and tests in this repo. `/code-review` checks a diff against them.

## Code style

- Blunt, minimal code. Ideally one file readable top to bottom. KISS and DRY.
- **No comments and no docstrings.** `tools/check_comments.py` fails on one. Just design and write better code. If a rule must hold, write a test for it.
  Three things stay: a `#!` line, the `# ///` block that names the packages of a script, and
  the docstring of a script that prints it as its `--help` text.

## A solver

- One `.cpp` file in C++20, with the standard library only. That file is the submission,
  so all its code and tuned values live inside it.
- It builds with `-O2 -Wall -Wextra` and gives no warning of its own.
- The random generator starts from a fixed seed.

## Tests

- A test checks behaviour that matters: a rule of the problem, the points of an order, or
  a promise that other code relies on.
- Keep each test fast: small instances and a short time limit.
