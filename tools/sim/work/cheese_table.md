### Cheese suite: Wick (expert-level adversarial bots, up to 3 attempts with phase checkpoints, 300 fights per row)

Honest expert baseline: attempt-1 win 84%, win within 3 attempts 100%, 3.15 min to win, 22.4 damage taken.

| exploit | rule | rule state | attempt-1 win | win in 3 attempts | min to win | dmg taken/attempt-run | result |
|---|---|---|---|---|---|---|---|
| pillar up | edit_lock | on | 82% | 100% | 3.25 | 25.3 | PASS |
|  | edits refused | 900 / 900 |  |  |  |  |
| pillar up | edit_lock | OFF (exploit) | 0% | 0% | 0.00 | 62.5 | contained by AI |
|  | edits refused | 0 / 900 |  |  |  |  |
| dig down | edit_lock | on | 85% | 100% | 3.20 | 23.6 | PASS |
|  | edits refused | 900 / 900 |  |  |  |  |
| dig down | edit_lock | OFF (exploit) | 0% | 0% | 0.00 | 70.0 | contained by AI |
|  | edits refused | 0 / 24300 |  |  |  |  |
| box in | edit_lock | on | 0% | 0% | 0.00 | 60.9 | PASS |
|  | edits refused | 1500 / 1500 |  |  |  |  |
| box in | edit_lock | OFF (exploit) | 0% | 0% | 0.00 | 72.0 | contained by AI |
|  | edits refused | 0 / 1500 |  |  |  |  |
| wall Wick off | edit_lock | on | 83% | 100% | 3.20 | 24.0 | PASS |
|  | edits refused | 22455 / 22455 |  |  |  |  |
| wall Wick off | edit_lock | OFF (exploit) | 11% | 30% | 5.37 | 91.5 | contained by AI |
|  | edits refused | 0 / 43155 |  |  |  |  |
| void hop / lip | pending_hits | on | 0% | 0% | 0.00 | 108.7 | PASS |
| void hop / lip | pending_hits | OFF (exploit) | 0% | 0% | 0.00 | 108.7 | contained by AI |
| void hop / lip | landing_return | on | 0% | 0% | 0.00 | 108.7 | PASS |
| void hop / lip | landing_return | OFF (exploit) | 0% | 0% | 0.00 | 105.4 | contained by AI |
| Hook onto pillar top | anchor_limit | on | 51% | 100% | 3.84 | 39.8 | PASS |
| Hook onto pillar top | anchor_limit | OFF (exploit) | 0% | 0% | 0.00 | 66.3 | contained by AI |
| Hook out of every attack | - | on | 88% | 100% | 3.13 | 21.4 | PASS |
| retreat to heal (leash reset) | roster_fixed | on | 52% | 93% | 3.96 | 32.1 | PASS |
| retreat to heal (leash reset) | roster_fixed | OFF (exploit) | 100% | 100% | 3.13 | 26.4 | EXPLOIT (rule needed) |
| die on purpose | roster_fixed | on | 23% | 75% | 4.51 | 38.2 | PASS |
| die on purpose | roster_fixed | OFF (exploit) | 100% | 100% | 3.09 | 29.5 | EXPLOIT (rule needed) |
| relog to heal (E3) | health_persist | on | 18% | 70% | 4.64 | 28.7 | PASS |
| relog to heal (E3) | health_persist | OFF (exploit) | 100% | 100% | 2.97 | 21.7 | EXPLOIT (rule needed) |
| autoclicker (20 cps) | dmg_windows | on | 53% | 95% | 4.10 | 51.2 | PASS |
| autoclicker (20 cps) | dmg_windows | OFF (exploit) | 96% | 100% | 1.59 | 16.8 | EXPLOIT (rule needed) |
| parry spam | parry_forfeit | on | 48% | 96% | 4.30 | 54.3 | PASS |
| parry spam | parry_forfeit | OFF (exploit) | 96% | 100% | 2.89 | 14.2 | EXPLOIT (rule needed) |
| camp / out-range | - | on | 0% | 0% | 0.00 | 110.3 | PASS |
| /gamemode creative (E2) | fight_lock | on | 84% | 100% | 3.15 | 23.5 | PASS |
| /gamemode creative (E2) | fight_lock | OFF (exploit) | 100% | 100% | 7.74 | 0.0 | EXPLOIT (rule needed) |
|  | honest expert pair: attempt-1 89%, 3 attempts 100%, 3.70 min |  |  |  |  |  |
| honest | - | on | 9% | 58% | 10.37 | 83.1 | PASS |
|  | (row above: an expert plus an idle alt, compared with the expert alone) |  |  |  |  |  |
| honest | roster_fixed | on | 85% | 100% | 3.18 | 11.8 | PASS |
| honest | roster_fixed | OFF (exploit) | 100% | 100% | 1.68 | 5.6 | EXPLOIT (rule needed) |
|  | (row above: summon solo, a friend walks in after the snapshot; compared with the expert alone) |  |  |  |  |  |
| Lullaby safe spot | geometry | on | ring spots exposed to the centre Gale: 48 / 48 | covered ring spots: 0 |  | PASS |

### Cheese suite: ordinary mobs (expert-level bots, 300 fights per row)

| exploit | rule | rule state | kills | despawns | end HP | result |
|---|---|---|---|---|---|---|
| pillar up (1 Deckhand) | deckhand_gaff | on | kills 94% (honest 99%) | despawned 0.06 | end HP 18.2 | PASS |
| pillar up (1 Deckhand) | deckhand_gaff | OFF (exploit) | kills 93% (honest 99%) | despawned 0.07 | end HP 20.0 | contained |
| pillar up (3 mixed mobs) | mob_disengage | on | kills 44% (honest 97%) | despawned 0.53 | end HP 7.8 | PASS |
| pillar up (3 mixed mobs) | mob_disengage | OFF (exploit) | kills 45% (honest 97%) | despawned 0.00 | end HP 8.2 | contained |
| ledge out of reach (1 Bolter) | mob_disengage | on | kills 0% (honest 93%) | despawned 1.00 | end HP 20.0 | PASS |
| ledge out of reach (1 Bolter) | mob_disengage | OFF (exploit) | kills 0% (honest 93%) | despawned 0.00 | end HP 20.0 | contained |
| box in (3 mixed mobs) | - | on | kills 10% (honest 97%) | despawned 1.57 | end HP 17.9 | PASS |
| stare at Caulker (1 Caulker) | caulker_invuln | on | kills 98% (honest 96%) | despawned 0.00 | end HP 14.5 | PASS |
| stare at Caulker (1 Caulker) | caulker_invuln | OFF (exploit) | kills 98% (honest 96%) | despawned 0.00 | end HP 20.0 | contained |
| stare at Caulker (1 Caulker) | pressure_nostag | on | kills 98% (honest 96%) | despawned 0.00 | end HP 14.5 | PASS |
| stare at Caulker (1 Caulker) | pressure_nostag | OFF (exploit) | kills 98% (honest 96%) | despawned 0.00 | end HP 20.0 | contained |
| hug Stoker (1 Stoker) | stoker_puff | on | kills 98% (honest 98%) | despawned 0.02 | end HP 18.9 | PASS |
| hug Stoker (1 Stoker) | stoker_puff | OFF (exploit) | kills 95% (honest 98%) | despawned 0.04 | end HP 19.0 | contained |
| autoclicker (20 cps) (3 mixed mobs) | counted_gate | on | kills 97% (honest 97%) | despawned 0.09 | end HP 18.6 | PASS |
| autoclicker (20 cps) (3 mixed mobs) | counted_gate | OFF (exploit) | kills 97% (honest 97%) | despawned 0.09 | end HP 18.5 | contained |
| lure non-charging mobs into the void (novice, no knockback tricks) | steering | on | void deaths 0.03/fight (all from player knockback) |  |  | INFO |
