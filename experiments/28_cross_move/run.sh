#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=28_cross BASE="2.0 300 12 1 1"
build 28_check tools/check_moves.cpp -DSOLVER="\"$PWD/experiments/28_cross_move/main.cpp\""
scratch/bin/28_check cross 20000 7 instances/plain/plain_uniform-{none-pinned,none-mixed,layers-pinned,chains-full,many-mixed,none-wide,local-pinned,none-full}-*_n150_*.in
build "$BIN" experiments/28_cross_move/main.cpp
sweep off 0
sweep share5 5 3 48
sweep share10 10 3 48
sweep share20 20 3 48
sweep share10_reach1 10 1 48
sweep share10_reach6 10 6 48
sweep share10_near16 10 3 16
against off share5 share10 share20 share10_reach1 share10_reach6 share10_near16
