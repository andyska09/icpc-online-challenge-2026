#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=38_hop BASE="2.0 300 12 1 1 1000 4"
build "$BIN" experiments/38_hop_moves/main.cpp
sweep off 0 0 4 0
sweep off2 0 0 4 0
sweep pins10 10 0 4 0
sweep pins30 30 0 4 0
sweep pins60 60 0 4 0
sweep all10 10 1 4 0
sweep all30 30 1 4 0
sweep all60 60 1 4 0
sweep guided30 30 1 4 1
sweep guided60 60 1 4 1
mean_of offmean off off2
against offmean pins10 pins30 pins60 all10 all30 all60 guided30 guided60
