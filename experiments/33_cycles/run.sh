#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=33_cycles BASE="2.0 300 12 1 1 1000 4"
build "$BIN" experiments/33_cycles/main.cpp
sweep one 1 0.1
sweep two_0.1 2 0.1
sweep two_0.03 2 0.03
sweep three_0.1 3 0.1
sweep two_0.3 2 0.3
against one two_0.1 two_0.03 three_0.1 two_0.3
