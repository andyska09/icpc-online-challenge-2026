#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=27_blocks BASE="2.0 300 12 1 1"
build "$BIN" experiments/27_long_blocks/main.cpp
sweep off 0
sweep share10 10 6
sweep share25 25 6
sweep share25_short 25 4
sweep share50 50 6
against off share10 share25 share25_short share50
