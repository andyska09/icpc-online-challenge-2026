#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
out=scratch/30_candidate
mkdir -p "$out" scratch/bin
uv run tools/check_solver.py experiments/30_candidate/main.cpp
bash tools/measure.sh confirm solver/main.cpp 30_best
bash tools/measure.sh confirm experiments/30_candidate/main.cpp 30_candidate
uv run tools/compare.py scratch/runs/confirm/30_best.tsv scratch/runs/confirm/30_candidate.tsv
quiet() { "$@" 2> >(grep -v 'overriding deployment version' >&2); }
quiet g++-14 -std=c++20 -O2 -o scratch/bin/30_best solver/main.cpp
quiet g++-14 -std=c++20 -O2 -o scratch/bin/30_candidate experiments/30_candidate/main.cpp
for name in best candidate; do
    uv run tools/evaluate.py "scratch/bin/30_$name" scratch/instances/plain "$out/${name}_plain.tsv" > "$out/${name}_plain.log"
done
uv run tools/compare.py "$out/best_plain.tsv" "$out/candidate_plain.tsv"
bash tools/safety.sh experiments/30_candidate/main.cpp 30_std
bash tools/safety.sh experiments/30_candidate/main.cpp 30_hard "n500:301:1500 locopt_tight:1501:4000 pinned:501:1500"
