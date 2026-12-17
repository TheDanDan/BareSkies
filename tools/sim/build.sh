#!/bin/sh
# Build the host-only simulator/trainer. Needs gcc (w64devkit on Windows: put its bin/ on PATH).
set -e
cd "$(dirname "$0")"
mkdir -p out
CC=${CC:-gcc}
$CC -O2 -march=native -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -o out/bs src/train.c src/sim.c src/bots.c src/arena.c src/ai.c -Isrc -lm -pthread
echo built out/bs
