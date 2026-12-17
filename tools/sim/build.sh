#!/bin/sh
# Build the host-only simulator/trainer. Needs gcc (w64devkit on Windows).
set -e
cd "$(dirname "$0")"
mkdir -p out
CC=${CC:-gcc}
$CC -O2 -march=native -Wall -Wextra -Wno-unused-parameter -o out/bs src/train.c src/sim.c src/bots.c src/ai.c -lm -pthread
echo built out/bs
