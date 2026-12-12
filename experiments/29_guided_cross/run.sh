#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=29_cross BASE="2.0 300 12 1 1"
build 29_check tools/check_moves.cpp -DSOLVER="\"$PWD/experiments/29_guided_cross/main.cpp\""
scratch/bin/29_check cross 20000 7 instances/plain/plain_uniform-{none-pinned,none-mixed,layers-pinned,chains-full,many-mixed,none-wide,local-pinned,none-full}-*_n150_*.in
build "$BIN" experiments/29_guided_cross/main.cpp
sweep off 0
sweep every100 100 3
sweep every300 300 3
sweep every1000 1000 3
sweep every300_reach5 300 5
sweep every300_reach1 300 1
against off every100 every300 every1000 every300_reach5 every300_reach1
