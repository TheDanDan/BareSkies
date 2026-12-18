# Wick firmware integration

The standalone build uses the WK constants from simulator revision 2c8f69c,
with the five-charge firmware limit, WICK_DOC from train.c and a nearest-point
glide preference. The earlier five-row ai_weights.h cannot score this kit.
No interim training result is shipped.

## Final weights

Use the trainer's **final** eight-action export and matching knobs. In the
integration checkout run the following, substituting the actual paths.

```sh
python tools/sync_wick.py /path/to/tools/sim --knobs /path/to/final_knobs.txt
```

This reads src/mob_tune.h and out/ai_weights.h under the supplied simulator
directory. It copies only the Wick defines and two validated int8 tensors
into src/wick_trained.h in this checkout. The optional knobs file overrides
the export comment, which overrides the header defaults. Verify HP, idle
times, P3 tell, hug threshold, soup credits and gust bag against the training
report. A WK_GUST_IFRAMES definition enables the newer charge-only damage
gate. The firmware always fires five shots per burst, distributed across the
party. It caps live shots at five. Commit the generated header on the
integration branch. Use clean builds after adding or removing the header
because the compiler checks its existence with __has_include.

Fixed-point headings, planar cover, player motion and knockback approximate
the simulator. Combat owns armor, melee validation and Anchor knockback.
Travel owns healing and movement. The arena adds a 240-tick Hook cooldown
and an attempt-wide soup budget. The shared save needs boss_phase values
0 through 4 inclusive. Phase 4 starts Lullaby. Catch persists asleep,
spawns the Allay and calls story_finish. Story resumes First Watch on load.
Keep the column_ground exclusion when merging server.c.

## Checks

Run the wick CTest for the deterministic arena sweep, party and exploit
cases, move tests, scripted solo phase and Catch paths and four-player soak.
The scripted solo test injects counted hits at the melee boundary and
advances real ticks for the moves and ending. It measures progression,
not player win rates. Soak timing excludes transport, saves and chunk work.

With Mineflayer available in NODE_PATH, run
`node tools/test_wick.js build_pc/wick_tests.exe 28764` on an unused local
port. The test executable creates a fixture on a private loopback server.
The client checks deck blocks, boss bar, attack cue, particles, health and
return teleport. There is no production command to enter the fixture.
Measure the integrated Pico tick cost separately on hardware.
