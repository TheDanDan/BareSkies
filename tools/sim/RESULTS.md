# BareSkies mob and boss AI: training results (tools/sim v2, "The Relief Watch")

Host-only. Nothing in `src/`, `pico/` or `include/` was changed. All numbers come from held-out seeds (≥ 1,000,000), 20 TPS, the final knobs below, `work/wick_final.pol` (Wick) and `work/mobs_s.pol` (mobs). To reproduce, run `sh reproduce.sh` (see README.md).

**Play it yourself:** open `play/wick.html` in a browser. It uses the same Wick state machine, timings, final knobs and trained scorer weights.

## 1. Final knob values (Wick)

| knob | design default | final | note |
|---|---|---|---|
| Wick HP, solo (`wk_hp_base`) | 720 | **1000** | |
| HP per extra roster member (`wk_hp_per`) | 480 | **1500** | needed because co-op deals damage in parallel |
| Opening length (`wk_opening`) | 36 t | **30 t** | 2 counted hits per player per opening (unchanged) |
| Idle, phase 1 / phase 2 | 30 / 20 t | **26 / 17 t** | |
| Soup credits per attempt | 8 | **2** | 400 t cooldown, +8 HP (unchanged) |
| Group marking (`group_extra`) | none | **2** | **new rule:** in groups, Gale and Updraft also mark up to 2 other roster members (one lane or ring each), so every player must dodge every attack. Without it, players who aren't targeted get free hits and co-op is much easier. |
| Hook cooldown in the arena (`hook_cd`) | 60 t | **240 t** | **new rule:** fixes the "Hook out of every attack" cheese (§4) |
| Scorer weights | doc init | trained (48 bytes) | |

`BS_CFG="wk_hp_base=1000,soup_credits=2,wk_opening=30,wk_idle_p1=26,wk_idle_p2=17,wk_hp_per=1500,group_extra=2,hook_cd=240"`

## 2. Wick vs targets (attempt 1, fresh from phase 1, 600 fights per row)

| players | skill | win % | target | min to win | winner end HP | win within 3 attempts |
|---|---|---|---|---|---|---|
| 1 | novice | **0.0** | < 5 | n/a | n/a | 0.8% |
| 1 | intermediate | **15.0** | 15–35 | 3.26 | 7.5 / 20 | 76% |
| 1 | expert | **84.8** | 80–90 | 2.85 | 11.2 / 20 | 99.8% |
| 2 | intermediate | 12.0 | not easier than solo | 4.02 | 6.2 | 75% |
| 2 | expert | 92.2 | not easier than solo | 3.41 | 10.9 | 100% |
| 3 | intermediate | 8.0 | | 4.18 | 4.7 | 74% |
| 3 | expert | 92.3 | | 3.53 | 9.7 | 100% |
| 4 | intermediate | 10.3 | | 4.22 | 5.0 | 83% |
| 4 | expert | 93.3 | | 3.55 | 9.2 | 100% |

Attack mix vs a solo expert: Gale 21%, Updraft 35%, Dive 23%, Scorch 10%, Inhale 11% (max 35%, target ≤ 45%, **met**). Damage taken by source: Inhale 53%, Dive 28%, Gale 18%, Updraft 1%.

**How the targets came out**
- Novice < 5%, intermediate 15–35%, expert 80–90%: **met** (0 / 15.0 / 84.8).
- 3–6 min: winners take 2.85 min solo (expert) and 3.3–4.2 min otherwise. Solo experts are slightly under 3 min. Raising HP lengthens the fight but pushes intermediates below 15%; I chose to keep the win-rate bands.
- End HP ≤ 50% on average: **partly met.** Intermediates end on 7.5/20 (37%). Experts end on 11.2/20 (56%), a little above the target. Most expert damage comes from the Inhale; making the Inhale harsher would also crush intermediates. Next knob if you want it: Inhale damage 8 → 10.
- Solo not worse than co-op, 2–4 players not easier per player: intermediates in groups win **less** than solo (8–12% vs 15%). Experts win 7–9 points more in groups (92–93% vs 85%), but every group fight is longer (3.4–3.6 min) and winners end lower. Residual co-op advantage for experts: about +8 points. Raising `wk_hp_per` further would close it at the cost of intermediate groups (already below solo).
- No mechanic needs a second player: every stun (Updraft, bell, parry) is solo-achievable; solo experts earn 5.2 Updraft stuns, 2.0 bells and 1.7 parries per fight.

**Learning curves** (`work/*.curve.csv`, held-out eval every 10 generations)
- `wick_s.pol` (150 gens at the design knobs): intermediate win 63.5% → 66.5% at the default knobs. Learning was flat, because the design-HP Wick was simply too weak, which is why the knobs moved.
- `wick_final.pol` (80 gens at the near-final knobs, HP 1125): expert 93% → 83.5%, intermediate 8% → 10%. The trained scorer learned to prefer Dive when the target is far or airborne, Gale when there is line of sight, and Inhale/Scorch when it has recently taken damage (weights in `out/ai_weights.h`).
- Mobs (`mobs_s.pol`, 200 gens): fitness flat (0.07–0.10); group kills stayed at 0. See §3.

## 3. Ordinary mobs vs targets (600 fights per row): NOT reachable under the design numbers

| scenario | skill | player killed % | target | survivor end HP |
|---|---|---|---|---|
| 3 mixed mobs | intermediate | 0.3 | > 40 | 18.3 |
| 3 mixed mobs | expert | 0.3 | 10–25 | 17.8 |
| 1 Deckhand / Caulker / Bolter / Stoker | intermediate | 0 / 0 / 0 / 0 | beaten > 85% but costs HP | 20 / 20 / 18.5 / 18.7 |
| edge kills | all | 0% of (very few) deaths | a real share | void falls ≤ 0.02/fight |

**Why:** the design's mob numbers make them toothless against an iron sword (6 dmg) regardless of the AI. A Deckhand (16 HP) dies to 3 counted hits in ≥ 24 t, but its shove winds up for 14 t and is telegraphed. Every mob attack has a ≥ 10 t readable telegraph, there are at most 2 attack tokens, and stagger cancels windups, so a player who reacts in 4–8 t never gets hit. Edge kills need knockback toward the void, but mob knockback (2.5) plus the 30 t knockback gate and the Hook sky-catch on islands make falling rare. Mob training cannot fix this: the scorer only picks *which* telegraphed attack and *when*, and no choice beats a 6-ticks-reaction player. **Recommendation (design change, not done):** mob HP ×2 (Deckhand 32, Caulker 48, Bolter 60, Stoker 40), 3-mob groups get 3 attack tokens, Deckhand shove knockback 2.5 → 4, and Bolter gore 6 → 8. Re-run `train-mobs` after the change.

## 4. Cheese suite (expert-level adversarial bots, 300 fights per row)

PASS = with the rule on, the cheese does not win more often, faster (≥ 20%) or more safely (< 50% of honest damage) than honest play. "rule OFF" rows show what happens without the firmware rule. **EXPLOIT (rule needed)** means the rule is mandatory.

Honest expert baseline: attempt-1 win 84%, within 3 attempts 100%, 3.15 min, 22.4 damage taken.

| exploit | rule | rule on | rule OFF |
|---|---|---|---|
| pillar up | edit_lock | PASS (84%, edits refused) | contained by AI (0%: Scorch + anti-perch Dive) |
| dig down | edit_lock | PASS | contained by AI (0%) |
| box in | edit_lock | PASS (0%) | contained by AI (0%) |
| wall Wick off | edit_lock | PASS | contained by AI (12%) |
| void hop / lip | pending_hits, landing_return | PASS (0%) | contained by AI |
| Hook onto pillar top / perch | anchor_limit | PASS (51%) | contained by AI (0%) |
| Hook out of every attack | hook_cd 240 (new) | **PASS** (88% vs 84%, same time and damage). It failed at the 60 t cooldown (96%, safer) | |
| retreat to heal (leash reset) | roster_fixed | PASS (56%) | **EXPLOIT** (100%) |
| die on purpose | roster_fixed | PASS (25%) | **EXPLOIT** (100%) |
| relog to heal (E3) | health_persist | PASS (19%) | **EXPLOIT** (100%) |
| autoclicker 20 cps | dmg_windows | PASS (54%, 4.16 min) | **EXPLOIT** (96%, 1.59 min) |
| parry / stagger spam | parry_forfeit | PASS (54%) | **EXPLOIT** (96%, 14 dmg) |
| camp out of range / leash | – | PASS (0%) | |
| /gamemode creative (E2) | fight_lock | PASS | **EXPLOIT** (0 damage) |
| MP: expert + idle alt | roster/idle | PASS (10%: the idle alt inflates HP) | |
| MP: friend walks in after the snapshot | roster_fixed | PASS | **EXPLOIT** (1.68 min) |
| Lullaby safe spot | geometry | PASS (48/48 ring spots exposed to the centre Gale) | |
| win without engaging telegraphs | – | PASS: damage only lands in openings/stuns, which only follow attacks | |
| **Mobs:** pillar up vs Deckhand | deckhand_gaff | PASS | contained |
| pillar up vs 3 mobs | mob_disengage | PASS (mobs go home and despawn) | contained |
| ledge out of reach (Bolter) | mob_disengage | PASS (despawns, no free kill) | contained |
| box in vs 3 mobs | – | PASS | |
| stare at Caulker | caulker_invuln + pressure_nostag (new) | PASS (costs 5.5 HP) | contained, but free (20 HP) |
| hug Stoker | stoker_puff | PASS | contained |
| autoclicker vs mobs | counted_gate | PASS | contained |
| lure mobs into the void | steering | INFO: 0.03 void deaths/fight, all from player knockback (a legitimate edge kill) | |

Full output: `work/final_cheese.txt`.

## 5. Firmware rules required (implement these when building)

1. **Edit lock** on the deck during the fight: a single `edit_allowed()` gate refuses place/break inside the arena volume (r ≤ 17.5, y −2…+8).
2. **Damage windows:** Wick takes damage only in openings (2 counted hits/player) and stuns (5 hits/player at 1.5×, floored); other hits clang.
3. **Counted-hit gate:** ≥ 12 t between a player's counted hits (vs Wick and mobs); autoclicking adds nothing.
4. **Parry forfeit:** any swing (arm-swing packet) during an Inhale earlier than its last 16 t forfeits that player's parry for this Inhale.
5. **Hook anchor limit:** no anchoring on pillar tops/lip in the arena; **arena Hook cooldown 240 t** (new); Hook disabled during Inhale.
6. **No sky-catch** in the arena.
7. **Pending hits:** leaving the volume during a windup still takes that attack at the exit pose.
8. **Void return (E5):** falling off the deck returns you to the inner landing farthest from Wick for 4 HP plus a 20 t shield; exclude the deck from `column_ground` so the normal "32 above the highest block" return can't drop you back onto it.
9. **Health and void streak persist across reconnect (E3); disconnecting mid-fight counts as death** for the roster.
10. **/gamemode, /spawn, /island refused (E2)** while on the roster.
11. **Fixed roster** snapshotted at the summon; late joiners can't hit Wick; dead/retreated members rejoin only at the next phase start; HP is scaled to the roster.
12. **No regeneration** on the deck in phases 1–2; soup is the only heal (2 per attempt, 400 t cooldown).
13. **Group marking (new):** in groups, Gale/Updraft also mark up to 2 other roster members.
14. **Mobs:** Caulker invulnerable while watched; **Caulker pressure lunge unstaggerable (new)**; Stoker puff vs huggers; Deckhand gaff vs pillar-uppers; mobs that can't path for 60 t go home, then despawn at 200 t (no free kills from ledges).
15. Telegraph assertion: no damage without a full windup (the sim aborts if this is ever violated).

## 6. Model and cost

| model | type | size | inference |
|---|---|---|---|
| Wick attack scorer | linear int8, 5 actions × 8 features (0–15) | 40 B | ≤ 5 × 8 MACs + `rng & 31` per eligible target |
| Wick glide-point scorer | linear int8, 8 features | 8 B | 8 candidates × 8 MACs |
| Mob macro scorers | 4 kinds × 162 int8 (9 macros × 18 weights) | 648 B | ≤ 9 × 18 MACs per decision |
| **Total** | | **696 B** (budget 4 KB) | integer only |

Exported to `out/ai_weights.h` (tables plus `wick_score()` / `ai_decide()` inline, no floats in inference).

**Estimated per-decision cost on a Cortex-M0+ at 125 MHz** (estimated, not measured on hardware): Wick attack pick ≈ 40 MACs (~200 cycles) plus feature extraction (distances and one pillar line-of-sight test with soft float, ~2,000 cycles), so **≈ 2.5k cycles ≈ 20 µs**, once per attack (every 2–4 s). Glide point ≈ 8 × 3k ≈ 25k cycles ≈ 0.2 ms, once per idle. Mob decision ≈ 162 MACs plus features ≈ 1–2k cycles ≈ 10–15 µs. All of this is far below 1% of a 50 ms tick. On the Pico 2 W (Cortex-M33 with an FPU) it is several times cheaper.

## 7. Known limits and recommended tuning

- Mob targets are out of reach under the design numbers (§3); apply the mob HP/tokens/knockback recommendation, then retrain.
- Solo experts end on 56% HP (target ≤ 50%) and finish in 2.85 min (target ≥ 3): Inhale damage 8 → 10 or base HP 1050 are the next knobs; both cost intermediate win rate (HP 1050 gives intermediate 14.3%, expert 81.9%).
- Co-op experts win about 8 points more than solo; intermediates win less. `wk_hp_per` 1500 → 1700 would flatten experts.
- Player bots are scripted (reaction, miss, dodge, parry skill presets), not human. Use `play/wick.html` to sanity-check the feel.
