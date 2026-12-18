# The Relief Watch integration

Integration owner Codex on t3/full-survival-progression, based on main 3950d8e.
Do not push main or modify t3/mob-ai-combat-training. Only the integrator edits this file.
Clean base passed all eight suites. Pico Release text 105308 B, data 0, BSS 92080 B.
Hard final limits 262144 flash and 143360 RAM. Count shared allocations once.
Shared contract b87ed75 passed 8/8, Pico 106372/94452 B. All workers started from that commit. Next review each completed branch, stage a combined build before committing each merge, measure size, then flash COM5 and test via USB. Baseline bridge on port 25565 must be stopped before flashing. Training merge pending STATUS on origin/t3/mob-ai-combat-training.

| Stream | Owner | Branch | State | Next | Added flash/RAM KiB |
|---|---|---|---|---|---|
| Inventory | Codex | t3/inventory-click-modes | merged 65acdba | combined 107668/94500 B, delta 3832/48, 8 suites passed | 8/1 |
| Recipes | Sonnet | t3/recipes-smelting-stream | merged 7ba9f90 | 110524/94500 B, delta 2856/0, 9 suites and recipe bot passed | 14/2 incl stations |
| Combat | Opus | t3/combat-stream | merged 54cd0be | 118660/95416 B, delta 6512/816, 11 suites and combat demo bot passed | 16/6 |
| Ordinary mobs | Codex | t3/ordinary-mob-engine | merged 3aa42a6 | 137604/97788 B, delta 18944/2372, 12 suites passed | 20/3 |
| Wick | Codex | t3/wick-boss-stream | merged ee93017 | 172956/99088 B, delta 12768/528 before weight sync, 15 suites passed | 12/2 |
| Story | Opus | t3/story-progression | merged 84acdc7 | 160188/98560 B, delta 16648/488 (flash over estimate), 14 suites passed | 7/1 |
| Travel | Codex | t3/implement-travel-stream | merged 50f4aa1 | 143540/98072 B, delta 5936/284, 13 suites, Lean, travel and mobs bots passed | 3/0.5 |
| Saves | Sonnet | t3/implement-saves-stream | merged a80a767 | 112148/94600 B, delta 1624/100, 10 suites and records bot passed | 2/2.5 incl players |

## Dec 18 reset window

08:07-13:07 Toronto. Reserve 45 min minimum (12:22 onward) exclusively for integration and board tests. Five interrupted workers resumed on original checkouts at 08:07 with instructions to commit and push immediately. Generated-token planning caps (including reasoning, not measured billing): combat 7500, story 14500, travel 4500, mobs 6500, Wick 8500. Total 41500 worker tokens. Allot 22500 to integration (at least 9600 reserved for final verification). Separate training agent shares quota, outside these estimates. 08:21 all workers finished and pushed. Self-reported generation since reset 7k combat, 13.5k story, 3.4k travel, 5.5k mobs, 7k Wick = 36.4k, integration ~8k so far. Exact billing unavailable.
Training final export 837c9ff pushed, awaiting v3 report/STATUS. Wick next, then sync knobs and weights, board probes and release. Build_pc and build_pico are release. build_dev (PC) and build_probe (Pico) include test commands. Rebuild both variants before bots. Copy tools/test_*.js into %TEMP%/work/client. Stop existing bridge before flashing. Test default firmware last and leave bridge running.

## Integration checks

The default build disables development commands. 8/8 host tests, lake build and test_watch.js release checks passed. Pico Release 103836/94452 B. build_probe configured with BARESKIES_TEST_COMMANDS=ON measures tick peaks and uses separate flash slots (105668/94520 B). Run test_watch.js with fourth argument load after merging mobs, then restore the default build and run it without load. Keep the test firmware off public networks. Clean base bench_world on PC for 100 spawn views measured 7,632,224 wire bytes over 12,100 chunks (630.76 B/chunk). Recheck after integration and report live Pico measurements separately.
Review Anchor combat and targeting, arena cooldown, nonduplication of station vs player slots, command gates, story items and all branch contracts during merging. Test worktrees should use the test option for bots requiring creative. Rebuild after each merge and record actual deltas below.

08:11 estimate 29400 workers reported plus Wick up to 8500 and integration ~3200 generated tokens. Combined progression workers exceed the 12 KiB flash allocation in isolation. Optimize integrated image and measure. No hardware touched yet.

08:13 all workers pushed. Worker token reports total ~36400 generated since reset. Next merge mobs 3aa42a6 then travel 50f4aa1 then story 84acdc7 and Wick ee93017. See tests/WICK.md there for tuning sync.

## Worker instructions

Work only on your own T3 worktree branch. No delegates, no hardware, no main pushes.
Read README, relevant C and tests, design/story-arena/round5/A_final.md, both judge documents section 4 and round4/workshop/S2.md and T2.md as relevant. Protocol 772 on RP2040, 200 MHz, no FPU. Keep solo viable, hotbar only plus four armor cells and offhand, automatic respawn with inventory, void streak 3/6/12, no free table. No production cheats. Avoid heap, large stack frames or per-tick world scans. Chunk target 6 ms and 611 B average. Do not weaken existing tests or size gates. Aim within stated budget, optimize and report any excess precisely. Checkpoint commits often. Push your branch to origin. Claude commits MUST end with Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>

Use Git Bash (C:/Program Files/Git/bin/bash.exe -lc), starting EVERY build command with
`source /c/Users/Danny/pico-tools/env.sh; export PATH=$T/w64devkit/bin:$HOME/.elan/bin:$PATH;`
Configure cmake -S . -B build_pc -G Ninja -DCMAKE_BUILD_TYPE=Release and cmake -S pico -B build_pico -G Ninja -DCMAKE_BUILD_TYPE=Release. Build both (-j3), run all ctest --test-dir build_pc --output-on-failure and arm-none-eabi-size build_pico/bareskies.elf before handoff. Report results and exact SHA. Avoid newline churn (repo tracked files mostly LF). Add host and exploit tests in tests/, Lean properties where cheap, tools/test_<stream>.js mineflayer packet coverage where applicable. Use a unique port and private cwd for host clients and world.bin. Use NODE_PATH=$TEMP/work/client/node_modules. Don't modify another stream's tests. For server tests you can include a uniquely named tests/<stream>.inc in tests/test_server.c and invoke your test after main's server_init, restoring state, or use separate CMake tests.

## Interfaces

include/game.h defines shared state, IDs and units. src/game_api.h and src/server.c define static hooks. Replace only your own stub file(s), preserve signatures. Include files share server.c scope so prefix private helpers. Edit narrowly elsewhere as necessary. Mock dependencies in tests locally. game_refresh() invalidates chunk windows. world_layers[LAYER_STORY or LAYER_WICK] callbacks in include/world.h override terrain and edits. Register in your init hook, use tight bounds. Coordinates in blocks except entity_spawn, player_velocity and combat_los use 1/256 units. combat_damage returns true on player death. entity_spawn sets fresh eid and initializes entities[slot] immediately. entity_remove clears slot immediately. mob_hit and wick_hit apply HP, stagger, death/drop and return true for a counted hit. Combat worker calls these, then entity_hurt for surviving counted hits. Slot 0 Wick/Allay, 1-8 hostiles, 9 pot. Mob wave target is connection index, -1 any. Never share persistent state with client prediction.

storage_open handles chest/furnace menus, calls furnace_sync on open. Smelting calls send_inventory for active matching furnace viewers on changes. g_game is authoritative and saved whole. Save worker owns saved_player_t, food baseline, join/leave/snapshot hooks. Inventory worker owns all click paths, must exclude external contents from player slots and protect I_LOG against loss. Armor order network slots 5-8 helmet to boots. Recipes worker owns stack limit exception for soup (4), trigger gear flags on actual crafts and gate bell on story.metal. Story owns story_t flags except boss_phase and asleep (Wick), pot/jump/hitch (travel), first_mob (mobs). story.ritual nonzero means committed, sanctuary index, boilers bitmask 7 unlocks Wick. story_peace true during Long One. Story owns Log and reissue, seeps, blade, bell use and ending after Catch. Wick calls story_finish after Catch, story handles First Watch and restoration. wick_active(c) is per player. Travel checks wick_consume_soup, wick_hook (returns true if legal arena anchor, Wick owns arena cooldown), wick_active and story_trial. Calls with y=-1 are use in air. Sneak in conn_t, tick timestamps in server ticks. New Wick kit and armor rules supersede old design. Integration owns command lockdown, measuring tick and bandwidth, hardware, final training merge, docs and end-to-end fixes.
