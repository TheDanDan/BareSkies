# tools/sim status (checkpoint, 2026-12-16)

Host-only combat simulator and AI trainer for BareSkies mobs and the boss. No firmware is touched.

## Where things stand

### Done (v1, against the original brief; code in `old/`)
- Deterministic 20 TPS simulator (`old/sim_v1.c`): player physics (walk 4.3, sprint 5.6, gravity 0.07, jump, knockback),
  void edges with the 3/6/12 void streak, island patches with trees/rocks, the round boss deck with lip, gaps and pillars,
  telegraph assertion (aborts on any attack landing before its full wind-up), interrupts/stuns, 50 ms latency.
- Scripted player bots at three skill levels plus a parameterised "learned player" (`old/bots_v1.c`).
- Integer-only tactician inference shared with firmware: `src/ai.h`, `src/ai.c` (utility scorer or int8 MLP, masks).
- Trainer (`old/train_v1.c`): OpenAI-ES with antithetic sampling and Adam on int8 weights, 12 threads, co-evolution against a
  hall of fame of learned players, held-out seeds (>= 1,000,000), curves in CSV, header export, ASCII replay.
- Finding from v1: with the original brief's numbers (vanilla mob HP, sprint-knockback into the void, interrupt on any
  wind-up hit, boss slower than a sprinting player) training cannot make mobs or boss threatening. Scorer training
  plateaued: groups of 3 killed intermediates 0-3%, experts beat the boss ~98%. This is a design ceiling, not a learning
  failure (see replays via `bs replay`).

### Retarget (in progress)
The parent switched the design to "The Relief Watch" (`design/A_final.md` §8 and §11 authoritative, plus `design/judge_opus.md` §4
and `design/judge_sol.md` §4, `design/S2.md`, `design/T2.md`). v2 rewrites the simulator around it:
Deckhand / Caulker / Bolter / Stoker, Wick with openings (2 counted hits per player), stuns (5 hits x1.5, 120 t immunity),
shuffle bag + 5x8 scorer + `rng & 31`, phases at 60% / 20%, anti-hug / anti-perch overrides, fixed roster, reset to phase
start, soup budget, no regen, counted-hit gate (12 t), parry forfeit on early swing, Hook with arena anchor limits,
edit lock, void return to farthest inner landing with pending hits, plus a cheese-test suite (scripted adversarial players).
`src/` holds the shared inference code (`ai.c/h`) and `src/mob_tune.h`, the v2 tunables table transcribed from the docs
(every mob, Wick attack, deck and rule number, TUNE-marked knobs). `src/sim.h` (v2) defines the world, players, mobs, Wick, rule switches (each design fix can be turned off to
reproduce its exploit in the cheese suite) and the trainer-tunable knobs. `src/arena.c` (v2) is ported and compiles: island patches, the spec deck (r16, lip with axis gaps, 2x2 pillars at
(+-7,+-7) h6), 3D voxel ray, the single edit gate. v2 `sim.c/bots.c/train.c` are next; the v1
files in `old/` show the physics, LOS, threading and ES code to port.

## Current best results vs targets
Only v1 results exist (original brief design, superseded). None of the hardness targets were met under v1 design numbers.
No v2 numbers yet.

## Rebuild / run (v1, for reference)
```
source C:/Users/Danny/pico-tools/env.sh   # or put w64devkit/bin on PATH
export PATH=/c/Users/Danny/pico-tools/w64devkit/bin:$PATH
cd tools/sim
gcc -O2 -o out/bs_v1 old/train_v1.c old/sim_v1.c old/bots_v1.c src/ai.c -Iold -Isrc -lm -pthread
./out/bs_v1 report work/boss_s1.pol work/mobs_s1.pol 400
./out/bs_v1 train-boss scorer 150 work/boss_s1.pol work/boss_s1.pol   # resume from saved weights (+ .hof)
```
(v1 sources include "sim.h"; copy `old/sim_v1.h` to `old/sim.h` before building.)

## Next, in priority order
1. Finish v2 simulator per the final design (Wick + four mobs + rules), keep the telegraph assertion.
2. v2 bots (novice/intermediate/expert per the brief and judge_opus 4.G), soup, Hook, parries, bell baits.
3. Cheese suite: every exploit in the parent's list + S2 E2/E3/E5, rule-on and rule-off variants, pass/fail table.
4. Train Wick scorer (40 weights, plus learned glide positioning) and mob scorers with checkpointing every few minutes;
   escalate to int8 MLP if the scorer can't reach targets.
5. Tune only the allowed knobs (HP base/per player, opening length, IDLE length) toward the brief's targets; report
   anything unreachable within the docs' fairness contract.
6. RESULTS.md, `out/ai_weights.h`, README, firmware rule list.

## Open problems
- The brief's expert boss target (50-75% win) conflicts with the docs' fairness contract (judge_opus targets expert >= 95%):
  with generous telegraphs and a movement answer to every attack, a bot that dodges reliably rarely loses. Needs either
  more attrition (soup budget, HP, opening length) or an explicit decision from the owner.
