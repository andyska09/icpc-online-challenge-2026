#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=31_cross BASE="2.0 300 12 1 1"
build "$BIN" experiments/31_best_cross/main.cpp
sweep off 1000 4 0 3
sweep every300 1000 4 300 3
sweep every300_reach1 1000 4 300 1
sweep every100 1000 4 100 3
sweep every1000 1000 4 1000 3
sweep every300_no_pairs 0 4 300 3
sweep every100_no_pairs 0 4 100 3
against off every300 every300_reach1 every100 every1000 every300_no_pairs every100_no_pairs
