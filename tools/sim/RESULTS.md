# BareSkies boss AI: training results (tools/sim v3, Wick redesign)

v3 replaces the v2 Wick, which only took damage in openings and stuns. The v3 Wick can be hit **at any time**, except during the phase change and its two **ARMORED** moves. It fires Breeze-like **tracking wind charges in bursts of 5**, has a melee Shove that punishes hugging, and plays at a much faster tempo across three phases.
All numbers come from the deterministic 20 TPS simulator with scripted player bots, on held-out seeds. Bots are not humans: use `play/wick.html` to check the feel.

Final constants: `src/mob_tune.h` (Wick section, v3). They are the simulator defaults, so no `BS_CFG` is needed.
Final scorer: `work/wick3_final.pol`, exported to `out/ai_weights.h`. Raw reports: `work/v3_report.txt`, `work/v3_cheese.txt`.

## 1. Results against the targets

| target | goal | result | met |
|---|---|---|---|
| Expert solo win | 80–90% | **82.6%** (report, 2000 fights); 83.4% (eval-wick, 3000) | yes (near the low edge) |
| Intermediate solo win | 15–35% | **27.3%** (27.6% eval-wick) | yes |
| Novice solo win | < 5% | **0.0%** | yes |
| Expert fight length | 3–6 min | **3.57 min** (winning fights) | yes |
| Expert end HP | ≤ 50% on average | **9.8 / 20 = 49%** | yes (just) |
| No move above 45% of uses | ≤ 45% | max **Shove 26%** | yes |
| Co-op expert win ≤ solo | ≤ 82.6% | 2p **75.1%**, 3p **61.6%**, 4p **81.3%** | yes (4p only 1.3 points under) |
| Cheese suite with the rules on | all PASS | **0 FAIL** (600 fights per row) | yes |
| Bots taught the counters; expert reaction 4–6 t | | expert reaction 5 ± 0.6 t; a counter for every move (§4) | yes |
| Integer-only inference, weights well under 4 KB | | Wick 72 B, all tables 720 B, no floats | yes |
| Live wind charges | ≤ 10 | hard cap 10 (`WK_MAX_CHARGES`) | yes |
| Faster tempo (owner: about 2–3x) | | P1 about **1.5x** v2's attack rate, P3 about **2x** (§3) | **partly** |

Intermediate groups: 2p 1.6%, 3p 0.0%, 4p 0.1%. Every row wins within 3 attempts ≥ 99.7% (phase checkpoints).

Expert solo attack mix: Gust Burst 14%, Shove 26%, Pressure Line 13%, Gale Ring 14%, Keel Ram 11%, Undertow 8%, Skyfall 6%, Pinwheel 7%.
Damage taken by source: Gust 26%, Shove 10%, Line 14%, Ring 27%, Ram 16%, Skyfall 3%, Pinwheel 4%.
Expert per fight: 7.1 Ram stuns, 2.3 bell stuns, 5.5 Skyfall stuns, 0.00 falls, 45.8 damage taken (soup heals the difference).

## 2. The arena-chosen kit (owner amendment #3) and phases

This is the kit chosen in the story arena (*The Relief Watch*, `design/story-arena/round5/A_final.md`) and fixed by owner amendment #3. Its numbers were starting values. Changes from tuning are marked **tuned**.

| phase | HP band | moves |
|---|---|---|
| 1 | 100–66% | Gust Burst, Shove, Pressure Line, Gale Ring, Keel Ram (ARMORED) |
| 2 | 66–33% | phase 1 plus Undertow (with a chain Shove), Skyfall (ARMORED while airborne), Pinwheel |
| 3 | 33–0% | the phase 2 kit, faster: tells ×0.8 (**tuned**, kit 0.7), recoveries ×0.7 (min 6 t), Gust 3 t apart at 6°/t (**tuned**, kit 7°/t), Ram ×1.3, Skyfall ring 1 block per 1.5 t, Pinwheel beat 7 t, ≤ 10 live charges |

Phase change: 30 t, invulnerable. Wick glides to the centre, live charges are cleared, bells and the bag reset. Death restarts the current phase.

Wick: HP 2300 solo, +2700 per extra roster member. Hover 2.0 (in sword reach), radius 0.75, height 2.5. Iron sword: 6 per counted hit, 9 during stuns and the Pinwheel opening (×1.5, floored).
Tempo: tell → attack → recovery → idle **31 / 26 / 21 t** (P1/P2/P3) → next pick. Wick glides at 0.20 b/t toward a scored point 5 blocks from its target during idle and non-bonus recovery.

Timings in ticks (20 t = 1 s), phases 1–2. Phase 3 scaling is in the table above.

| move | tell | what it does | damage / knockback | after |
|---|---|---|---|---|
| **Gust Burst** | 12 (spiral arms) | 5 wind charges, 4 t apart. Speed 0.70 b/t. Each homes for 20 t at 5°/t (6°/t in P3), launched in a fan. Radius 0.15 (vanilla wind charge), blocked by blocks, life 40 t. 10 t hurt i-frames apply, so at most every third charge of a burst can land. Groups: +2 charges per extra member, round-robin. | 1 / 2.5 per charge | recovery 12 |
| **Shove** | 8 (4 as a chain) | Radius-2.5 burst around Wick. Only eligible once the hug meter is at half. The meter forces it at 30 (21 in P3). | 3 / 4 | recovery 10 |
| **Pressure Line** | 10 | An 8-block bar, half-width 0.75, centred on the target's spot at the tell start. Groups: one bar per member. | 2 / 2 | recovery 8 |
| **Gale Ring** | 12 | A band 3–6 blocks from Wick hits feet below 1.5. Safe inside 3 or outside 6. | 2 / 2 | recovery 10 |
| **Keel Ram** (ARMORED) | 16 | The lane (half-width 1.05) tracks the target during the tell and locks at its end. Wick charges 10 blocks at 0.6 b/t (×1.3 in P3). | 5 / 6 | **stun 30**; rammed pillar: **bell stun 50** (once per pillar per phase) |
| **Undertow** (P2+) | 10 | Pulls everyone within 8 with line of sight 2.5 blocks toward Wick over 5 t. Anyone then within 2.5 gets a chain Shove with a 4 t tell. | via Shove | recovery 14 |
| **Skyfall** (P2+, ARMORED while airborne) | 12 (rises 3) | Lands, then a ground ring grows 0.5 b/t (P3 0.67) out to 6. It hits feet below 0.9 as it passes, so jump. | 4 / 3 | **stun 20** (the ring runs during it) |
| **Pinwheel** (P2+) | 20 | 4 arms (half-width 0.5, span 1.2–5.5) turn 90° per beat and strike on each of 4 beats (10 t; 7 in P3). Every strike falls on the same 4 lines, so the gaps are safe. Jumping (feet ≥ 0.9) also dodges. | 2 / 2 | **opening 12** (×1.5) |

Selection: a shuffle bag (each phase move ×1, Gust ×1, **tuned** from 2) with range gates (`act_ok`). The trained 8×8 int8 scorer picks among the legal moves, plus `rng & 31`. Overrides come first: the hug meter forces a Shove, which interrupts idle or non-bonus recovery; a perch (feet > 2.5 for 40 t) forces a Keel Ram. In groups, Wick never takes the same target 3 times in a row.
Wick's attacks (not the charges) ignore player i-frames, and their knockback is a sharp 6 t sweep.

Tuned deviations from the kit, each needed to hit the targets or make a move dodgeable:
- P3 tells ×0.8 instead of ×0.7. At 0.7, short tells (8–10 t) drop below a 5 t reaction plus a step, and P3 became a pure damage race.
- P3 Gust turn 6°/t instead of 7°/t. At 7°/t even perfect strafing took 3 of 5 charges.
- Charge radius 0.15 plus vanilla 10 t i-frames. With a larger radius and no i-frames, a burst was undodgeable.
- Gust is ×1 in the bag, not ×2, so the mix stays under 45% and the fight doesn't become all charges.
- Shove is only eligible at half the hug meter. Otherwise it was 50%+ of picks: free and unavoidable at melee range.
- Pinwheel turns smoothly and strikes on the beat. A 90° snap of 4 symmetric arms would look motionless and leave no safe gap.
- Idle 31/26/21 (kit: "much faster"). The trained scorer is far harder than hand weights, so the tempo had to give back some speed to keep experts at 80%+.
- Soup: 4 credits, 400 t cooldown, +8 HP.

## 3. Tempo compared with v2

One attack cycle (tell + attack + recovery or opening + idle), averaged over the mix:
- v2 P1: wind 24–36 + sink 6 + opening 30 + idle 26 ≈ **90 t** per attack.
- v3 P1: tell 8–16 + attack 1–20 + recovery 8–14 + idle 31 ≈ **60 t** per attack, about **1.5x**.
- v3 P3: about **40 t** against v2 P2's ~75 t, about **2x**.

Wick can also now be hit between and during most moves, so the player's damage tempo rose more than Wick's. The owner asked for 2–3x. Phase 3 reaches 2x, but phase 1 doesn't. A shorter idle breaks the skill bands (eval-wick, 2000 fights, solo):

| idle P1/P2/P3 | HP | expert | intermediate | expert min |
|---|---|---|---|---|
| 31/26/21 (final) | 2300 | 83% | 28% | 3.57 |
| 26/21/17 | 2300 | 69% | 13% | 3.59 |
| 26/21/17 | 1900 | 87% | 43% | 3.00 |
| 26/21/17 | 1700 | 94% | 63% | 2.68 |

At the faster tempo, the HP that restores expert wins lets intermediates in too and cuts the fight to 3 min. The tempo squeezes the expert/intermediate gap. The final values keep the bands and give up some tempo.

## 4. Bot counters (what the player bots were taught)

Expert: reaction 5 ± 0.6 t, dodge 0.97, strafe 0.97, jump timing 0.92, greed 0.95. Intermediate: 6.5 ± 1.2 t, 0.88 / 0.85 / 0.75 / 0.85. Novice: 9 ± 3 t.
- Gust: strafe tangentially around Wick (bending inward near the rim), so the turn-limited charges overshoot.
- Pressure Line and Keel Ram: sidestep out of the bar or lane, then punish the Ram stun. Experts bait Rams into unused pillars.
- Gale Ring: pick the inside (2.2) or outside (7.2) exit and hold it.
- Undertow: sprint away during the tell so the pull leaves you outside 2.5.
- Skyfall: jump as the ring arrives, then punish the stun.
- Pinwheel: stand in a gap between strike lines, jump on the beat, or back out of range. Then hit the opening.
- Stuns: punish, then step back as the stun ends. Hug discipline: leave the 3-block circle before the meter fills.
- Default stance: circle about 3.35 from Wick on its inner (deck-centre) side. Swing only when the gate is open. Don't swing at armor.

## 5. Firmware rule changes (v2 → v3)

New or changed for v3:
1. **Damage windows replaced.** Wick takes every counted hit, except during the 30 t phase change and while ARMORED (Keel Ram tell and charge; Skyfall tell and airborne rise), when hits clang. Stuns (Ram 30, bell 50, Skyfall 20) and the Pinwheel opening (12) deal ×1.5, floored. Parry and Inhale are gone.
2. **Counted-hit gate, v3 form:** ≥ 12 t between counted hits, and a swing before the gate opens restarts it, like the vanilla attack cooldown. This defeats autoclicking (cheese: 0% with the rule on, 96% with it off).
3. **Hook refused while Wick is in a tell or attack** (replaces the Inhale-only rule). Arena Hook cooldown 240 t. Anchor limit as before.
4. **Wind charges:** a projectile entity, speed 0.70, homing for 20 t at 5°/t (6°/t in P3), radius 0.15, stopped by blocks, life 40 t, 1 damage and 2.5 knockback. Vanilla 10 t hurt i-frames per player. **At most 10 live per boss.** Cleared at a phase change.
5. **Wick attack hits** (everything but charges) ignore player i-frames and the knockback gate. Knockback is applied over 6 t.
6. **Anti-hug meter:** +1/t within 3 blocks, −2/t outside, frozen during stuns and the Pinwheel opening. At 30 (21 in P3) it forces a Shove that interrupts idle or non-bonus recovery. Shove isn't picked below half the meter.
7. **Anti-perch:** feet > 2.5 for 40 t forces a Keel Ram at that player.
8. **Bells:** a Keel Ram into a pillar stuns for 50 t, once per pillar per phase. Reset at the phase change.
9. **Void return:** to the landing farthest from Wick, with a 20 t shield, for **3/6/12/24** HP by streak (the survival rule from `include/survival.h`). The streak resets after 2400 t. Pending hits: an attack under way when you leave still deals its damage (Gust 2, Shove 3, Line 2, Ring 2, Ram 5, Undertow 3, Skyfall 4, Pinwheel 2).
10. **Group scaling:** HP 2300 + 2700 per extra roster member. Gust gets +2 charges per extra member, round-robin. Pressure Line draws a bar on every member. No same target 3 times in a row.
11. **Soup:** 4 per attempt, 400 t cooldown, +8 HP.

Unchanged from v2 and still required: edit lock on the deck volume, no sky-catch, pending hits, fixed roster snapshotted at the summon (late joiners can't hit), health and void streak persist across relogs (disconnect = death), `/gamemode` `/spawn` `/island` refused on the roster, no regeneration on the deck, telegraph rule (no damage without the full tell), and the mob rules (Caulker, Stoker, Deckhand, disengage).

## 6. Cheese suite (expert-level adversarial bots, 600 fights per row, paired seeds)

Honest expert baseline: attempt-1 win 85%, 3.88 min.

| exploit | rule | rule on: attempt-1 win | rule OFF: attempt-1 win | result |
|---|---|---|---|---|
| pillar up / dig down / box in / wall Wick off | edit_lock | 86 / 86 / 0 / 85% (edits refused) | 0 / 0 / 0 / 2% | PASS (also contained by the AI) |
| void hop over the lip | pending_hits, landing_return | 0% | 0% | PASS |
| Hook onto a pillar top | anchor_limit | 75% | 0% | PASS |
| Hook out of every attack | Hook refused mid-attack | 86% | – | PASS |
| retreat to heal | roster_fixed | 57% | 100% | PASS (rule needed) |
| die on purpose and walk back in | roster_fixed | 34% | 100% | PASS (rule needed) |
| relog to heal | health_persist | 23% | 100% | PASS (rule needed) |
| autoclicker, 20 cps | counted_gate | 0% | 96% | PASS (rule needed) |
| swing through armor | dmg_windows (armor) | 0% | 0% | PASS |
| camp out of range | – | 0% | – | PASS |
| /gamemode creative | fight_lock | 88% | 0% | PASS |
| friend walks in after the summon | roster_fixed | 86% | 100% (2.21 min) | PASS (rule needed) |
| expert plus an idle alt (HP scaling) | – | 1% | – | PASS |

The ordinary-mob cheese rows all PASS. Full table: `work/v3_cheese.txt`.

## 7. Misses and next knobs

- **Tempo:** phase 1 is about 1.5x v2, short of the owner's 2–3x (P3 ≈ 2x). Shortening idle alone can't fix it (§3 table). The next step is to retrain the scorer at idle 26/21/17 with more weight on the intermediate band,. The training fitness has to reward intermediate losses as well as expert wins.
- **Margins are thin:** expert 82.6% (80–83.4% across seed sets), end HP 49%, 4-player co-op 81.3% vs solo 82.6%. A small change can push any of these out. `wk_hp_per` 2700 → 2900 would give 4p more room.
- **Kit deviations:** P3 tells ×0.8 (kit 0.7) and P3 Gust 6°/t (kit 7°/t) were needed for dodgeability (§2).
- **Ordinary mobs:** not retrained in v3. They are as in v2 (out of reach under the design numbers, see the v2 notes in git history).
- **Bots are scripted.** Human players read tells differently. Use `play/wick.html` to sanity-check.

## 8. Model and cost

| model | type | size | inference |
|---|---|---|---|
| Wick attack scorer | linear int8, 8 actions × 8 features (0–15) | 64 B | ≤ 8 × 8 MACs + `rng & 31` per eligible target |
| Wick glide-point scorer | linear int8, 8 features | 8 B | 8 candidates × 8 MACs |
| Mob macro scorers (unchanged) | 4 kinds × 162 int8 | 648 B | ≤ 9 × 18 MACs |
| **Total** | | **720 B** (budget 4 KB) | integer only |

Training: OpenAI-ES (antithetic, Adam) on the int8 weights, against a hall of fame of expert-variant players (reaction 4–6 t), held-out seeds ≥ 1,000,000. About 3000 simulated fights/s on 12 threads.
Cost on the Pico 2 W (estimated, not measured): an attack pick is ≈ 64 MACs plus features (one line-of-sight test), a few µs, once per attack. The glide point is ≈ 0.1 ms once per second. Charges: ≤ 10 × (one atan2, sqrt, block test) per tick. All of it is far below 1% of a 50 ms tick.
