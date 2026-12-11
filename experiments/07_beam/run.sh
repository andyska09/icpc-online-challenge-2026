#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$root"
screen() { bash tools/measure.sh screen "$@" | tail -12; }
screen experiments/05_list_moves/main.cpp 07_base 0.3 0.001 8 50 1 1
screen experiments/07_beam/main.cpp 07_beam 1 0
screen experiments/07_beam/main.cpp 07_guess 1 1
for share in 0.2 0.5; do
    for hot in 0.3 0.03; do
        screen experiments/07_beam/main.cpp "07_then_s${share}_h${hot}" "$share" 0 "$hot"
    done
done
screen experiments/07_beam/main.cpp 07_then_s0.2_h0.3_g1 0.2 1 0.3
screen experiments/07_beam/main.cpp 07_then_s0.1_h0.3 0.1 0 0.3
tmp=scratch/07_beam/tmp
mkdir -p "$tmp/discard" "$tmp/greedy"
sed 's/if (BEAM_SHARE > 0) order = beam_search/if (BEAM_SHARE > 0) beam_search/' experiments/07_beam/main.cpp > "$tmp/discard/main.cpp"
sed "s|const int max_w = 100'000'000 / (8 \* n + 500);|const int max_w = 1;|" experiments/07_beam/main.cpp > "$tmp/greedy/main.cpp"
screen "$tmp/discard/main.cpp" 07_ctrl_discard 0.2 0 0.3
screen "$tmp/greedy/main.cpp" 07_ctrl_greedy 0.2 0 0.3
uv run experiments/07_beam/report.py
