# research/ — notes, papers and the reference code

- `notes/` — working notes. `task_description.md` holds our words, the contest rules and the
  organizers' statement. `experiment_logs/` holds the experiments, one file each.
  `submissions.md` lists the submissions to Codeforces.
  `literature/` holds the studies of the topics of our problem. `learning/` holds
  explainers of the theory.
- `code_sources/` (GITIGNORED) — reference code, **not ours**. Treat every tree in it as
  a read-only reference unless the user says otherwise. **To run** one, read
  [reference_code.md](notes/reference_code.md).
- **Papers: grep the transcript, don't open the PDF.** Every PDF in `papers/` has a
  `pdftotext -layout` transcript as a sibling `.md`; open the PDF only for figures.
  [bibliography_index.md](papers/bibliography_index.md) is the entry point — a tracked
  table of paper → files → one-line summary. Add a row whenever a PDF is added, and
  generate its transcript with `pdftotext -layout <file>.pdf <file>.md`.
- The PDFs and their transcripts are gitignored. Of `papers/`, only
  `bibliography_index.md` is tracked.
