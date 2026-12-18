# The Relief Watch integration

Integration owner Codex on t3/full-survival-progression, based on main 3950d8e.
Do not push main or modify t3/mob-ai-combat-training. Only the integrator edits this file.
Clean base passed all eight suites. Pico Release text 105308 B, data 0, BSS 92080 B.
Hard final limits 262144 flash and 143360 RAM. Count shared allocations once.
Shared contract b87ed75 passed 8/8, Pico 106372/94452 B. All workers started from that commit. Next review each completed branch, stage a combined build before committing each merge, measure size, then flash COM5 and test via USB. Baseline bridge on port 25565 must be stopped before flashing. Training merge pending STATUS on origin/t3/mob-ai-combat-training.

| Stream | Owner | Branch | State | Next | Added flash/RAM KiB |
|---|---|---|---|---|---|
| Inventory | Codex | t3/inventory-click-modes | implementing | storage.inc, inventory.c, server menus | 8/1 |
| Recipes | Sonnet | t3/recipes-smelting-stream | implementing | recipes.inc and smelting.inc | 14/2 incl stations |
| Combat | Opus | t3/combat-stream | implementing | combat.inc, entities and melee | 16/6 |
| Ordinary mobs | Codex | t3/ordinary-mob-engine | implementing | mobs.inc, inference and retraining | 20/3 |
| Wick | Codex | t3/wick-boss-stream | implementing | wick.inc including stair, deck, Lullaby and Catch | 12/2 |
| Story | Opus | t3/story-progression | implementing | story.inc, outcrops, ritual, trials, ending | 7/1 |
| Travel | Codex | t3/implement-travel-stream | implementing | travel.inc, Hook, Breath, charms, soup | 3/0.5 |
| Saves | Sonnet | t3/implement-saves-stream | implementing | records.inc and persistence backends | 2/2.5 incl players |

## Integration checks

The default build disables development commands. 8/8 host tests, lake build and test_watch.js release checks passed. Pico Release 103836/94452 B. build_probe configured with BARESKIES_TEST_COMMANDS=ON measures tick peaks and uses separate flash slots (105668/94520 B). Run test_watch.js with fourth argument load after merging mobs, then restore the default build and run it without load. Keep the test firmware off public networks. Clean base bench_world on PC for 100 spawn views measured 7,632,224 wire bytes over 12,100 chunks (630.76 B/chunk). Recheck after integration and report live Pico measurements separately.
Review Anchor combat and targeting, arena cooldown, nonduplication of station vs player slots, command gates, story items and all branch contracts during merging. Test worktrees should use the test option for bots requiring creative. Rebuild after each merge and record actual deltas below.

## Worker instructions

Work only on your own T3 worktree branch. No delegates, no hardware, no main pushes.
Read README, relevant C and tests, design/story-arena/round5/A_final.md, both judge documents section 4 and round4/workshop/S2.md and T2.md as relevant. Protocol 772 on RP2040, 200 MHz, no FPU. Keep solo viable, hotbar only plus four armor cells and offhand, automatic respawn with inventory, void streak 3/6/12, no free table. No production cheats. Avoid heap, large stack frames or per-tick world scans. Chunk target 6 ms and 611 B average. Do not weaken existing tests or size gates. Aim within stated budget, optimize and report any excess precisely. Checkpoint commits often. Push your branch to origin. Claude commits MUST end with Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>

Use Git Bash (C:/Program Files/Git/bin/bash.exe -lc), starting EVERY build command with
`source /c/Users/Danny/pico-tools/env.sh; export PATH=$T/w64devkit/bin:$HOME/.elan/bin:$PATH;`
Configure cmake -S . -B build_pc -G Ninja -DCMAKE_BUILD_TYPE=Release and cmake -S pico -B build_pico -G Ninja -DCMAKE_BUILD_TYPE=Release. Build both (-j3), run all ctest --test-dir build_pc --output-on-failure and arm-none-eabi-size build_pico/bareskies.elf before handoff. Report results and exact SHA. Avoid newline churn (repo tracked files mostly LF). Add host and exploit tests in tests/, Lean properties where cheap, tools/test_<stream>.js mineflayer packet coverage where applicable. Use a unique port and private cwd for host clients and world.bin. Use NODE_PATH=$TEMP/work/client/node_modules. Don't modify another stream's tests. For server tests you can include a uniquely named tests/<stream>.inc in tests/test_server.c and invoke your test after main's server_init, restoring state, or use separate CMake tests.

## Interfaces

include/game.h defines shared state, IDs and units. src/game_api.h and src/server.c define static hooks. Replace only your own stub file(s), preserve signatures. Include files share server.c scope so prefix private helpers. Edit narrowly elsewhere as necessary. Mock dependencies in tests locally. game_refresh() invalidates chunk windows. world_layers[LAYER_STORY or LAYER_WICK] callbacks in include/world.h override terrain and edits. Register in your init hook, use tight bounds. Coordinates in blocks except entity_spawn, player_velocity and combat_los use 1/256 units. combat_damage returns true on player death. entity_spawn sets fresh eid and initializes entities[slot] immediately. entity_remove clears slot immediately. mob_hit and wick_hit apply HP, stagger, death/drop and return true for a counted hit. Combat worker calls these, then entity_hurt for surviving counted hits. Slot 0 Wick/Allay, 1-8 hostiles, 9 pot. Mob wave target is connection index, -1 any. Never share persistent state with client prediction.

storage_open handles chest/furnace menus, calls furnace_sync on open. Smelting calls send_inventory for active matching furnace viewers on changes. g_game is authoritative and saved whole. Save worker owns saved_player_t, food baseline, join/leave/snapshot hooks. Inventory worker owns all click paths, must exclude external contents from player slots and protect I_LOG against loss. Armor order network slots 5-8 helmet to boots. Recipes worker owns stack limit exception for soup (4), trigger gear flags on actual crafts and gate bell on story.metal. Story owns story_t flags except boss_phase and asleep (Wick), pot/jump/hitch (travel), first_mob (mobs). story.ritual nonzero means committed, sanctuary index, boilers bitmask 7 unlocks Wick. story_peace true during Long One. Story owns Log and reissue, seeps, blade, bell use and ending after Catch. Wick calls story_finish after Catch, story handles First Watch and restoration. wick_active(c) is per player. Travel checks wick_consume_soup, wick_hook (returns true if legal arena anchor, Wick owns arena cooldown), wick_active and story_trial. Calls with y=-1 are use in air. Sneak in conn_t, tick timestamps in server ticks. New Wick kit and armor rules supersede old design. Integration owns command lockdown, measuring tick and bandwidth, hardware, final training merge, docs and end-to-end fixes.
