#!/usr/bin/env bash
source "$(dirname "$0")/../../tools/lib.sh"
BIN=32_best BASE="2.0 300 12 1 1"
build "$BIN" solver/main.cpp
sweep every1000_size4 1000 4
sweep off 0 4
sweep every300_size4 300 4
sweep every500_size4 500 4
sweep every2000_size4 2000 4
sweep every300_size3 300 3
sweep every1000_size3 1000 3
against every1000_size4 off every300_size4 every500_size4 every2000_size4 every300_size3 every1000_size3
