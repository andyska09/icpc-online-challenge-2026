# Sources

The index of what we read and use: papers, pages and code. Add a row when a source shapes
an experiment or a solver.

- A paper goes in `research/papers/` as a PDF, with its transcript next to it:
  `pdftotext -layout <file>.pdf <file>.md`. Grep the transcript, and open the PDF only for
  figures.
- A code base goes in `research/code_sources/<owner>__<repo>/`. It is a read-only
  reference.
- Git ignores both folders. This index is the part that git tracks.
- The contest allows open-source code in a solver if we respect its licence, and the
  organizers can ask for the list. So a row for code names its licence, and each solver
  that holds a part of it.

| source | where | what it gives us |
|:--|:--|:--|
| Contest rules, 2026-11-19 | [Google Doc](https://docs.google.com/document/d/1y_U1fJpahNUthKYFg1o3E2n99lO1tm7cyjf7_NrGJSo/) | One person with one account, and no work with another person. AI tools are allowed, also for a whole submission. Open-source code is allowed with its licence. The problem materials are confidential. The system can limit the submission rate, and the rules give no number |
| Contest announcement and the organizers' comments | [blog entry 159049](https://codeforces.com/blog/entry/159049) | Start on Tue 8. 12. 2026 at 12:00 Prague time, end on Tue 22. 12. 2026 at 12:00. A prize needs an ICPC Global account and a [registration](https://icpc.global/regionals/finder/Online-Challenge). Random numbers are allowed, and the organizers recommend a fixed seed. The organizers do not publish the test generator |
| Codeforces contest 2251, August 2026: the contest before this one | [organizers' comments](https://codeforces.com/api/blogEntry.comments?blogEntryId=155646) | A source file had a limit of 64 KB. A program was not allowed to submit. The final ranking used other tests than the public ones, and people wrote that the two rankings differed |
| Submit form of the problem page, 2026-12-09 | not saved | The C++ compilers of the judge: `GNU G++17 7.3.0`, `GNU G++20 13.2 (64 bit, winlibs)`, `GNU G++23 14.2 (64 bit, msys2)` |
| Smith 1956, "Various optimizers for single-stage production", Naval Research Logistics Quarterly 3:59-66 | cited from memory, not read | Smith's rule: the sort by O / p^in gives the least cost without constraints. [points_bound.md](notes/points_bound.md) proves it again |
| Kuhn 1955, "The Hungarian method for the assignment problem", and the cp-algorithms page "Hungarian algorithm" (text under CC BY-SA 4.0) | cited from memory, not read | The O(N^3) assignment step of `tools/bound.cpp`. No solver holds it |
| Kelley 1960, "The cutting-plane method for solving convex programs", J. SIAM 8:703-712 | cited from memory, not read | The search for the best tangent point G0 in `tools/bound.cpp` |
| Sion 1958, "On general minimax theorems", Pacific J. Math. 8:171-176 | cited from memory, not read | The best tangent equals the best fractional assignment, so the tangent loses nothing |

A research agent read the first three sources on 2026-12-11 through a tool that summarizes
each page. So the words in their rows are not the organizers' words.
