#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=35_lists BASE="2.0 300 12 1 1 1000 4"
build "$BIN" experiments/35_valid_lists/main.cpp
sweep off 0
sweep share30 30
sweep share60 60
sweep share100 100
against off share30 share60 share100
