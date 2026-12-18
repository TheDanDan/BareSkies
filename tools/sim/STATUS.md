# STATUS (2026-12-18): v3 FINAL (Wick redesign, arena-chosen kit)

Done and pushed on t3/mob-ai-combat-training. The integrator on t3/full-survival-progression merges:
`src/mob_tune.h` (Wick v3 section), `out/ai_weights.h`, `RESULTS.md`, `play/wick.html`.

- Results: RESULTS.md §1. Every target is met except tempo: P1 is about 1.5x v2's attack rate against the owner's 2–3x; P3 is about 2x.
  Margins are thin: expert solo 82.6%, end HP 49%, 4p co-op 81.3%.
- Final knobs: the defaults in `src/mob_tune.h` (also listed in `work/v3_knobs.txt`). No BS_CFG needed.
- Final Wick scorer: `work/wick3_final.pol` (8x8 + 8 glide, 72 B), with its hall of fame in `work/wick3_final.pol.hof`.
- Reproduce: `sh reproduce.sh` (report 2000, cheese 600, eval 3000, export).
- Playtest: open `play/wick.html` (self-contained, same constants and weights).

## Resume point
- To speed up P1: retrain at `BS_CFG=wk_idle_p1=26,wk_idle_p2=21,wk_idle_p3=17` (see the RESULTS §3 table). The fitness must
  penalise intermediate wins above 35% as well as expert wins below 80%. Start with
  `cp work/wick3_final.pol work/wick3_fast.pol; cp work/wick3_final.pol.hof work/wick3_fast.pol.hof; BS_CFG=... ./out/bs train-wick 40 work/wick3_fast.pol resume`.
- Ordinary mobs were not retrained in v3 (the v2 state is in git history; out of reach under the design numbers).
- Debug: `./out/bs movetest` checks bot dodges for each move, `./out/bs gusttest` checks wind-charge bursts. BS_HITS=1 replays hit logs.

## Build
```
export PATH=/c/Users/Danny/pico-tools/w64devkit/bin:$PATH
cd tools/sim && sh build.sh   # -> out/bs
```

---
(Older notes from v1/v2 follow.)

# STATUS (2026-12-17): FINAL

Done. See RESULTS.md (targets, cheese table, firmware rules, knobs, cost) and play/wick.html (playable boss).
Final knobs: work/final_knobs.txt. Final weights: work/wick_final.pol (Wick), work/mobs_s.pol (mobs) -> out/ai_weights.h.
Reproduce: sh reproduce.sh.
Open items: mob targets unreachable under the design numbers (RESULTS §3 recommendation); expert end HP 56% (target ≤ 50%);
co-op experts about +8 points over solo.

---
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

## v2 progress (resumed session)
- v2 sim loop (`src/sim.c`), bots (`src/bots.c`), trainer/evaluator/cheese suite (`src/train.c`) written and building with
  `./build.sh`. Doc-default Wick (720 HP, opening 36, idle 30/20, 8 soups), doc weights, solo: novice 15%, intermediate 79%,
  expert 99% in ~2.2 min. Too easy; co-op easier than solo. Next: train weights, tune knobs.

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

## v2 implementation notes (decisions already made, for the next session)
- Authority: A_final §8/§11, then judge_opus §4 / judge_sol §4 for gaps. Where they conflict: Gale lane length 32
  (sol, kills the far-side safe zone), soup = 8 credits per attempt with a 400 t cooldown (sol), an override consumes its
  bag bit if present (sol), Dive f3 weight starts at -2 (opus), weights clamped to -16..15 (opus).
- Knockback and pushes are applied as swept displacement over 10 t (sol), so coastline danger is kept; the player
  knockback gate is 30 t; Wick's attacks ignore i-frames and hit each player at most once per attack.
- Wick damage only in openings (sink 6 t, then 36 t, 2 counted hits per player, Blade 9) and stuns (5 hits, x1.5 floored =
  13, then 120 t immunity). Updraft stun: a counted hit while the hitter's feet are > +1 during the lift (the trigger hit
  itself deals no damage). Bell stun: the dive path crosses a pillar, the target moved >= 2 after the lock, and that bell is
  unused this phase. Parry: a counted hit in the last 16 t of Inhale, forfeited by any swing since cast start.
- Learned parts of Wick within the docs' contract: the 40 scorer weights (order and target inside the shuffle bag) plus an
  optional 8-weight glide-point scorer that picks among the docs' 8 legal compass points (same constraints a-c). Mobs: the
  docs' default goals (Deckhand 2 inland, Caulker 2 behind) stay as the default macro; a scorer may choose flank/behind/
  hold/attack-now within the docs' triggers, attack tokens (<= 2 winding up per player) and stall rules.
- Bots: reaction novice 400+-150 ms, intermediate 280 (brief) / 250+-80 (opus), expert 180-200 +-40 ms; a dodge is
  attempted when time left <= reaction + travel + margin; expert parry 85%, cover 95%; experts step into Updraft to stun when
  Wick isn't immune, bait bells, run in on Scorch, eat soup at <= 10 HP when safe.
- Cheese suite design: each exploit is a STRAT_* scripted player (see sim.h). Pass = cheese win rate <= honest expert + 5
  points, or a win at least 1.5x slower / with more damage taken. Rule tests (edit lock, anchors, gamemode, relog, void
  elevator) run rule-on (must hold) and rule-off (shows the exploit and how the AI responds).
- Targets: the brief's bands (novice < 5%, intermediate 10-30%, expert 50-75% solo; 2 experts 50-80%; mobs: 3-mob group
  kills intermediate > 40%, expert 10-25%; single mob beaten by intermediate > 85%), evaluated solo and 2-4 players
  separately (solo must not be worse than co-op by more than ~15 points).
