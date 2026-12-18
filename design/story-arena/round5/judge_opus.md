# Final judgment: Claude Opus 5.5

Inputs: `BRIEF.md`, `JUDGING.md`, `round5/F1.md`, `round5/F2.md`. I checked these claims against the code:

| Claim | Code | Holds? |
|---|---|---|
| Seven types are in every world (F1 §4, F2 §4) | `world.c:514`: `biomes[]` fixes Forest, Crystal, Ember, Cloud Sea, World Tree, Sky Ruins, Badlands, and `ISLANDS_MIN` is 8 | Yes |
| The arch and giant tree vanish in the Nether phase (F2 §6) | `world.c:854` skips landmarks when `g_world.phase[i]` is set | Yes. F1 must override this; F2 relies on it |
| Health resets on join (F2 §11.2) | `server.c:471-472`: `join_world()` calls `life_spawn()`, which sets health to 20 and clears the void streak | Yes. F2 fixes it; **F1 never mentions it** |
| `C_SWING` is parsed (F2 §11.2) | `server.c:1029` | Yes |
| Breath is "one attribute" (F2 §7) | `server.c:427` already sends `PLAYER_GRAVITY` through `S_UPDATE_ATTRIBUTES` | Yes. Cheap |
| `column_ground` exists (F2 §8.4) | `server.c:877` | Yes |
| Cheat commands exist | `server.c:702-775`: `/gamemode creative`, `/spawn`, `/island n`, `/newworld confirm` | F2 refuses them; **F1 leaves them open** |
| Edit cap | `config.h:47`: `EDIT_MAX_RECORDS 4096` | Both respect it |

---

## 1. Rubric scores

### F1: "The Last Bell of the Held Sky"

| # | Criterion (weight) | Score | Reason |
|---|---|---|---|
| 1 | Fun, minute to minute (3) | **5** | The wind lessons are real spatial play ("three successive crossings… straight sweep, sweep and return, two perpendicular sweeps"), but much of the doc is process. The tether is deliberately capped ("does not magically bridge 40 blocks") and the free loaners ("64 basic blocks" at any landing) drain tension. The boss lasts about a minute (see 5). |
| 2 | Progression & tools (3) | **5** | The ladder is thin: "wood pick → stone pick → iron pick and sword → tether → bell → lift-upgraded tether; diamond equipment is optional." Signatures only set flags, and "none gates the ending." Seed robustness is excellent. |
| 3 | Story & lore (2) | **7** | A frightened Guardian holding its breath is a good premise, and the book lines land ("We forgot to tell it when we were safe"). The nonviolent answer ("We hold each other") is a gentle ending. Delivery is flat in places, and the text has encoding damage ("?I can feel it holding.?", "2:15?2:45"). |
| 4 | Pacing, 3–4 h (2) | **5** | It admits "paper runs found 2:15–2:45 in the previous draft… the 3–4 hour goal remains unverified." It gives no bottom-up budget and no levers, and names the risk itself: "two brief errands padded by crossing." |
| 5 | Boss & mobs (2) | **5** | Tells and cover are clear, and the leg stuns are a nice idea. But solo HP 240 against 18 per opening (3 × 6) is about 13 openings, roughly 60–90 s. Only one combat phase change ("Inhale, below 50%"). The three mobs (zombie, skeleton, magma cube) are generic, and the group scaling of +120 per player is broken (§2). |
| 6 | Fit to constraints (2) | **7** | 4 story bytes and 8 recipes are frugal. But it adds "16 nine-slot chests, four player records" (L/L). The "chain of natural stepping stones" on **every** graph edge is a visible artificial pattern the owner said not to make. And the arch must override current phase code. |
| 7 | Guidance (1) | **7** | The book derives routes from the coast graph and never reveals ores. The status line naming "the next task" is close to a quest marker, but acceptable. |
| 8 | Co-op (1) | **5** | Split drafts and a consensual Catch. Groups trivialise the boss: four players each get 3 hits per opening against only 2.5× HP. |
| | **Weighted total** | **90 / 160** | 15 + 15 + 14 + 10 + 10 + 14 + 7 + 5 |

### F2: "The Relief Watch"

| # | Criterion (weight) | Score | Reason |
|---|---|---|---|
| 1 | Fun, minute to minute (3) | **8** | The Build / Hook / Ride table makes every gap a choice. The Breath ("gravity drops from 0.07 to 0.012 for 15 s") is a signature verb that costs one attribute. The 10-minute slice table is believable. The chase, the Long One and the coal chute vary the middle. Docked: the sky-catch Hook ("fire the Hook once at empty sky… pulls them back") almost removes void-fall risk. |
| 2 | Progression & tools (3) | **7** | Hook, then charm, Long Hook, Stoked Blade, Feather: each step changes play. Seed-proof by construction ("the critical path uses only these seven"). Docked: the six non-path signatures don't matter. Voices are "struck once, even bare-handed" at an outcrop 6–14 blocks from the landing, so the "Daring" column gives nothing extra. And where charm materials come from before the ritual (froglight, lodestone items) is unclear when outcrops are struck, not mined. |
| 3 | Story & lore (2) | **9** | Wick, the cook's Log ("Someone should still bring them soup"), *I've Got You* teaching the Catch an hour in advance, and the exhale that is your own released sneak key. The best story in the arena, told entirely in chat, titles, books and one attribute. |
| 4 | Pacing, 3–4 h (2) | **7** | A bottom-up table ("Four trips × 12… Three × (travel 6, approach 4, trial 4, exit 3)") gives 3:16 with levers both ways, and it says "No wait timer is ever lengthened." Still unmeasured, and 3:16 sits near the low edge, so a fast group may finish under 3 h. |
| 5 | Boss & mobs (2) | **8** | Four mobs, each a lesson for one boss counter (Bolter for Dive, Stoker for Scorch, Trial 3 for Inhale). Three distinct phases, ticks everywhere, a damage rule, overrides and a shuffle bag. Docked for the gaps in §2 and §4 (where openings happen, late joiners, soup stacking). |
| 6 | Fit to constraints (2) | **7** | 16 story bytes, 12 recipes, a 28-byte `mob_t`, a ~204 KB / ~100 KB estimate, and a save-v4 byte count under 19,100 of 32,768. Docked: the unbreakable dripping "seep" in the front step and the floating deck at y 224 are artificial. Both are honest and diegetic, but they lean against "natural over artificial." |
| 7 | Guidance (1) | **8** | Log leads come from the parent links ("Past the pink one, then north"), sneak-look naming, a hum after five minutes, and Wick's delirious hints. Nothing drawn on a hidden thing. |
| 8 | Co-op (1) | **8** | The argument over the sanctuary, the coal chute, "RUN IN", four Hooks at the Catch. "They add jokes and witnesses and never a key." |
| | **Weighted total** | **123 / 160** | 24 + 21 + 18 + 14 + 16 + 14 + 8 + 8 |

No deal-breakers in either. Both keep story state tiny, store no structures (the deck, stair, firerooms, stepping stones and clearing are all seed-derived), and avoid soft-locks on any seed.

### Owner requirements

| Requirement | F1 | F2 |
|---|---|---|
| Fully playable and fun solo | **Pass.** Every lesson has a solo path; the boss summons at solo HP | **Pass.** "Solo is the reference design"; trial fallbacks; Caulker DORMANT window |
| Bosses and hard mobs can't be cheesed | **Partial.** Open: relog healing, creative mode, rim-hop, group scaling, arch-top perch, autoclicking mobs (§2) | **Partial, close to pass.** Open: walking friends in at the next phase, sky-catch in the arena, soup stacking, pillar bell farming, retreat contradiction (§2) |
| 3–4 hours | **Partial.** Author's own data says 2:15–2:45 | **Pass on paper.** 3:16 built bottom up with levers; needs a stopwatch |
| Buildable on the Pico | **Pass on paper.** ~219 KB / 109 KB estimated | **Pass on paper.** ~204 KB / 100 KB estimated, plus a cut order |
| Ready to build mob and boss AI from §8 and §11 | **Partial.** The scorer is complete (5 × 8 binary), but movement, positioning and mob telegraph mapping are thin, and the fight is undersized | **Partial, close to pass.** Ticks, structs, features, weights and tick order are all there; the gaps are filled in §4 below |

---

## 2. Exploits still open

### F1

| # | Exploit | How | Fix |
|---|---|---|---|
| 1 | **Relog to heal and reset the void streak** | `join_world()` resets health to 20 and clears the streak (`server.c:471`). F1 persists inventories and positions, not health. Get hurt in a lesson or by a mob, disconnect, rejoin at full health with a fresh streak. | Save health and void streak (plus a timestamp) in the player record and restore them on join. |
| 2 | **Creative mode, /spawn and /island during the fight** | `server.c:702-741` still accept them. Creative is invulnerable and can fly. | Refuse `/gamemode`, `/spawn` and `/island` in a story world. Make `/newworld` host-only. |
| 3 | **Rim-hop out of a pending hit** | "A player crossing the radius… loses 4 HP." Nothing says a pending attack still lands. Step off during Inhale (7 HP), pay 4, and land at an inner landing. | Any attack whose wind-up began while you were in the roster resolves against you after the return. Arrival shield: 20 t, and it never blocks an attack already locked. |
| 4 | **Multiplayer scaling** | HP is 240 + 120 per extra player, but each player keeps 3 hits per opening and only one player is targeted. Four players deal 72 per opening against 600 HP: 8 openings, versus 13 solo. | HP = 240 + 200 per extra player. In a group, every third action fires a second Gust at the next-closest roster member. Per-player caps stay. |
| 5 | **Arch-top perch** | Legs are 4 high and the forced Dive needs height above Y+6. A player standing on the keystone (about Y+5) is safe from Gust lines at floor height and can stall forever. | Force a Dive at feet above Y+2.5 for 40 t, and make the arch top a 3D Dive target. |
| 6 | **Autoclicking ordinary mobs** | The 0.6 s cap applies only to the boss. Mobs have no per-player hit rate, so the "any sword hit during windup cancels" rule plus an autoclicker cancels every attack. | Ordinary mobs take one counted hit per player per 12 t, the same rule as the boss. |
| 7 | **Building cover in the Shelter lesson** | "Natural cover always works." Nothing stops a player placing their own wall along the 30-block shelf. | Lock edits inside the lesson volume while a lesson is active (the same rule as the arena). |
| 8 | **Free blocks trivialise traversal** | Any landing hands out "64 basic blocks" on request. | Only when the player holds zero blocks: 16 blocks, once per 5 minutes per player. |
| 9 | **The boss is too short to be "hard"** | 240 HP at 18 per opening. | Two combat phases and HP of about 540 solo (the F2 model below would fix this). |

### F2

| # | Exploit | How | Fix |
|---|---|---|---|
| 1 | **Summon solo, walk friends in at the next phase** | §8.4 says "Late arrivals watch from the top step **until the next phase**," so they appear to join Phase 2 with HP still at solo scale (720). This contradicts its own cheese table ("summoning solo and walking them in… roster fixed"). | The roster can only shrink inside an attempt. Players absent at the snapshot never join that attempt. Only roster members who died or retreated rejoin at the next phase start (they are already counted in HP). Non-roster players are held on the top step, and their hits never count. |
| 2 | **Sky-catch Hook in the arena** | §7 lets an airborne player Hook empty sky and snap back to the last block they stood on. On the deck this cancels Updraft (4 HP landing), Gale push and any fall return. | Disable sky-catch inside the fight volume. The Hook pulls only to its listed anchors. |
| 3 | **A hotbar of soup** | The stack cap is 4, but the boss loadout already shows two stacks. Five slots of soup is 20 bowls, 160 HP, about one heal per 20 s for the whole fight. | Each player may eat 4 soups per phase attempt on the deck. A 5th bowl "won't go down" and isn't consumed. Cooldown 25 s. |
| 4 | **Farming bell stuns from one pillar** | Cover makes Gale and Inhale useless, and feature 3 raises Dive (+3) against a target in cover. Sidestepping 2 blocks after every Dive is an 80 t stun worth 65 damage, every bag. | Each pillar bell can stun once per phase; it dims until the phase changes (at most 4 per phase). Change Dive weight for feature 3 to −2, and make IDLE pick a glide point with a clear line to the target (§4.A). |
| 5 | **Retreat contradicts the exit rule** | Retreat is "sneaking 60 t on the top step," but "outside the volume for 40 t" sends you back to the deck. Retreat as written can't happen, or the top step becomes a safe spot. | The top step is a retreat pad outside the volume. Standing on it starts a 60 t retreat. Leaving it re-enters the fight. Attacks already winding up still resolve. A player on the pad can't deal damage. |
| 6 | **Standing still to become untargetable** | "Eligible targets are roster members who moved or attacked in the last 160 t." A solo player who stands still for 8 s has no eligible target (undefined behaviour). In a group, players can take turns idling to steer aggro. | Movement means ≥1 block of displacement; attacking means a counted hit (not a swing). If no one is eligible, every living roster member is eligible. Area attacks (Scorch, Inhale, Updraft ring) ignore eligibility. |
| 7 | **Ritual and void return land on the deck** | Already fixed (the deck is excluded from `column_ground`). | No change. Listed so the test plan covers it. |
| 8 | **Overrides chain** | Anti-hug and anti-perch "preempt the bag" with no limit. A hugging group could force endless Updrafts, each a stun chance. | An override does not consume a bag entry. At most one anti-hug per 200 t. Anti-perch has no limit (perching is the cheese). |
| 9 | **Mobs while the boss is active** | Spawning happens "on their island," and the deck isn't one, but the rule is implicit. | State it: no ambient spawns while Wick's slot is active, and ritual waves count toward the 8 hostile slots. |
| 10 | **The sky-catch makes void falls free outside the boss too** | Not boss cheese, but it breaks "forgiving with a cost." | The sky-catch costs 2 HP, and that HP counts toward the void streak. |

---

## 3. Verdict

**F2, "The Relief Watch," wins: 123 against 90.** It is the only finalist where every hour has its own verb and its own feeling. You build, hook and ride across gaps. The world drops you and apologises. You set fire to a place you like. The boss is somebody you know, and the last input of the game, releasing a held sneak key as the exhale, is the same mechanic the story has been teaching all along. It is also the more buildable spec: its boss is written in ticks with a 28-byte struct, a tick order, a save layout and a cut order, and its mobs exist to teach Wick's counters instead of filling a roster. F1 is a careful engineering document with admirable robustness (the all-refuge audit, the transaction rules), and several of its ideas should be grafted onto F2: a per-leg (here per-bell) stun limit, a per-tile avoidance test, and saving each response before acknowledging it. But F1's boss is a one-minute fight, its own data says the run is under three hours, and it leaves relog healing and creative mode open. F2's gaps are smaller and all fixable with numbers, which §4 supplies.

---

## 4. Mob and AI build spec addendum (for F2)

Units follow F2: ticks (t, 20 per second), blocks, blocks/s, and HP where 20 is a full player. All values live in one `const` tuning table, `include/mob_tune.h`, compiled into both the PC sim and the firmware. AI code uses 1/256-block fixed point and integer math, so the sim and the firmware are bit-identical, even though the target has an FPU and existing server code uses `double`.

### 4.A Wick: positioning and movement (missing in F2)

| Item | Rule |
|---|---|
| Server hitbox | Cylinder, radius 0.75, height 3.0 above Wick's feet, independent of the `scale 2.5` visual (which is cosmetic). Counted hits ray-test from the player's eye to the nearest point on this cylinder, reach ≤ 3.5 |
| Hover | Feet at floor +4.0. Openings at floor +0.2. Stuns at floor +0.0 |
| IDLE glide target | Among the 8 compass points at horizontal distance 6 from the target player, pick the first, in order N, NE, E, SE, S, SW, W, NW rotated by `rng & 7`, that is (a) within radius 13 of centre, (b) ≥ 3 from every pillar edge, and (c) has a clear ray from (point, +4) to the target's chest (feet +1.0). If none qualify, use the point at distance 6 toward centre. Glide at 6 blocks/s; IDLE ends after its 30 / 20 t even if not arrived |
| Wind-up position | Wick holds still during wind-ups, except Dive (climbs) and Scorch (moves to centre) |
| Opening location | Wick sinks in place over 6 t; the 36 t opening clock starts when it reaches +0.2. Gale: in place (≈6 from target, so 1.1 s of sprint). Updraft: at its post-lift point. Dive: at the impact point. Scorch: at centre. Inhale: in place |
| Leash | Clamp horizontal radius to ≤ 14 and feet to floor+0 … floor+8. If a path step would enter a pillar AABB (expanded 0.5), stop for 20 t and replay the wind-up from the start (F2's rule) |
| Phase transition | On crossing a threshold: clamp damage, 40 t invulnerable, glide to centre at +4, refill the bag with the phase's action set, set IDLE |

### 4.B Wick: attack geometry (exact)

| Attack | Exact rule |
|---|---|
| **Gale** | Lock the target's feet position P at wind-up start. Strip: from Wick's horizontal position W through P, length 20 from W, half-width 1.25. Hits players with feet ≤ floor +3.0 inside the strip whose chest-to-Wick ray is clear of pillar AABBs. 6 HP, and push along the strip direction at 0.85 blocks/t for 6 t (≈5 blocks), clamped to radius 14.5. Phase 3: the same strip at 4 HP, 26 t tell |
| **Updraft** | Ring centre = target feet at wind-up start, radius 2.0. At resolve, players inside get vertical velocity to reach +6 over 10 t, then descend at 0.15 blocks/t for 40 t (send velocity every 2 t). During the lift Wick moves to the point 3 blocks from the ring centre toward its own position, at +5. A counted hit while the hitter's feet are > floor +1.0 gives a 60 t stun. Otherwise 4 HP on landing. Opening after the 40 t |
| **Dive** | Climb from +4 to +7 over the wind-up. Lock the 3D point L (target feet, or the 3D position under anti-perch) when the whistle ends. Travel in a straight line W→L over 14 t. Every 0.5-block sample is tested against pillar AABBs expanded by 0.5. **Bell stun** only if a sample hits a pillar, the target's displacement from L is ≥ 2.0, and that pillar's bell is unused this phase: impact at the hit point, stun 80 t, bell dims. Otherwise the path skims 0.5 above the pillar top and impacts L: 8 HP within a 1.75 sphere |
| **Scorch** | Move to centre over 20 t (speed = distance ÷ 20, cap 14 blocks/s). Ring shrinks linearly from radius 16 to 5 over 52 t. At resolve, 8 HP to every living roster member with horizontal distance > 5.0 from centre. Ignores cover. Opening at centre |
| **Inhale** | Hold position at +4 for 34 t, sink to +1 over the last 16 t. Drag: horizontal velocity 0.08 blocks/t toward Wick, sent every 2 t, Hook disabled. Parry window: the last 16 t; any `C_SWING` stamped since cast start and before the window forfeits that player's parry. At resolve, 8 HP to players whose chest-to-Wick ray is clear. A parry gives a 100 t stun, then 120 t immunity (the sound drops an octave) |
| Player damage to Wick | Wood 3, stone 4, iron 6, **Stoked Blade 9** (fixed, whatever base it upgraded), bare hand 1. Stun multiplier ×1.5 rounded down (Blade 13, iron 9). Caps: 2 counted hits per player per opening, 5 per stun, ≥ 12 t between a player's counted hits |
| HP | Solo 720; per extra roster member +480. Phase 1 is 100–60%, Phase 2 60–20%, and Phase 3 replaces the last 20% with the sleep meter (damage stops at 1 HP). Reset: the highest phase saved, at that phase's start value for the **new** roster |

### 4.C Wick: the scorer (all 40 numbers defined)

- `x[f]` are integers 0–15, computed for each (action, eligible target) pair at PICK:
  - f0 = min(15, horizontal distance ÷ 2)
  - f1 = max(0, 15 − horizontal distance from the target to the nearest lip-gap centre (radius 16 on the axes))
  - f2 = min(15, 5 × other roster members within 6 of the target)
  - f3 = 15 if the ray from Wick (+4) to the target's chest hits a pillar, else 0
  - f4 = min(15, ticks since this action last resolved ÷ 20), set to 15 at attempt start
  - f5 = target's missing HP × 15 ÷ 20
  - f6 = 15 if the target's feet are > floor + 0.1 and not grounded, else 0
  - f7 = min(15, damage Wick took in the last 100 t ÷ 8)
- Starting weights: F2's table, except **Dive f3 = −2** (was +3), to stop pillar farming.
- `score = Σ w·x + (rng & 31)`. Generator: xorshift32 seeded from `seed ^ (attempt << 8) ^ phase`, so a sim can replay any fight.
- Bag: each legal action once. The first draw of a new bag may not repeat the last draw of the old bag. Overrides don't consume a bag entry. Anti-hug is limited to once per 200 t. Ties go in listed order.
- Targeting: eligible = alive, connected, in the roster, not in a 20 t return shield, and with ≥1 block of displacement or a counted hit in the last 160 t. If no one is eligible, all living roster members are. A player targeted twice running is excluded if another is eligible. The Anchor charm has **no** effect on Wick.

### 4.D Ordinary mobs: the missing rules

| Item | Rule |
|---|---|
| Zones | d = island.top − y at the spawn column. **Surface**: on the column's top block with sky above. **Shallow keel**: 1 ≤ d ≤ 15. **Deep keel**: d > 15. **Night**: time of day 13000–23000. **Burning**: the island's phase byte is 1 |
| Spawn roll | Every 40 t per player: pick one candidate point (F2 rules), find its zone, and list the eligible types with their weights (night doubles the surface weights). r = `rng % 16`. If r < Σ weights, choose a type by weight; otherwise no spawn. Respect per-type caps, 8 hostiles total, and 3 targeting each player |
| Hitboxes (server) | Deckhand 0.6 × 1.95, Caulker 0.9 × 2.7, Bolter 1.4 × 1.4, Stoker 0.6 × 1.8 (centre at hover +2) |
| Player hits on mobs | Weapon damage as for Wick, no multiplier. Knockback: Deckhand and Stoker 2.5 blocks, Bolter 1.2, Caulker 0. Each player can land one counted hit per mob every 12 t |
| Mob falls | Gravity 0.08 blocks/t², drag 0.98. Below island.top − 120, or y < `VOID_Y`: removed, no drop |
| Steering | Each tick, test 8 headings and take the one that most reduces distance to the goal, with floor within a 3-block drop, 2 blocks of air, and a step-up ≤ 1. A step over void is never chosen (the Bolter charge is the only exception). The Caulker climbs a blocking face at 2 blocks/s up to 6 when the target is higher. Stall: +1 per tick without a 1-block gain toward the goal; 60 t walk home, 200 t despawn |
| Attack tokens | At most 2 mobs winding up against the same player at once; a third waits in IDLE |
| Telegraphs to the client | Deckhand: the entity-flags "aggressive" bit (arms up) plus a groan. Caulker: its active metadata on at CREEP, off at FROZEN, plus a creak sound every 8 t. Bolter: a paw sound every 5 t, then the attack entity event at release. Stoker: the on-fire flag during spin-up. Wick: Breeze poses (inhaling for Inhale, shooting for Gale, sliding for glides, long-jumping for Dive) plus F2's sounds. Check the metadata and pose ids against `gen_data` for 1.21.8 before coding |
| Projectiles | Stoker bolts are server-side segments, 0.6 blocks/t, max 40 t lifetime, one flame particle every tick, and a hit test against a 0.3 radius around the player's chest. Not entities |
| Caulker watch test | Every 4 t, one ray per player within 24, up to 40 samples. While watched it is invulnerable (hits clang and don't count toward caps) |
| Bolter | The charge's direction locks at wind-up t 14. Speed 0.5 blocks/t, up to 28 t (14 blocks). Stone or log in the next step: self-stun 60 t. Void ahead: keep going, fall, removed |
| Breath and mobs | Mobs ignore the Breath (their gravity never changes). Only players get the attribute |
| During the ritual | Waves of Deckhands spawn at the coast point nearest the bell that passes the spawn rules. If none passes, skip the wave (it never blocks a stroke) |

### 4.E Arena and roster fixes (from §2)

1. **The roster can only shrink** inside an attempt. Absent players and non-roster arrivals are held on the top step, and their hits never count.
2. **Retreat pad** = the top step, outside the volume. 60 t of sneaking there retreats you. Stepping off the pad re-enters the fight.
3. **Sky-catch is disabled** in the volume. The Hook pulls only to the deck floor and to pillar faces ≤ +2.
4. **Soup**: 4 per player per phase attempt on the deck, 25 s cooldown.
5. **Pillar bells**: one stun each per phase.
6. **Attacks already winding up** resolve on players who fell, returned, retreated or disconnected (a disconnect counts as death; health is persisted).
7. **No ambient spawns** while slot 0 is active.

### 4.F Build order

1. **Shared core, host only (days 1–3).** `mob_tune.h`, fixed-point vector math, a 64-entry sine table, xorshift, the raycast against an abstract `block_at()`, and the `mob_t` / `wick_t` structs. Unit tests for the math.
2. **The PC sim (days 3–6).** A headless runner that links the same `mob.c` and `wick.c` against a stub world (the deck, pillars and lip; plus three island test maps from `world.c` built for PC). It includes player bots (§4.G) and writes per-fight CSV logs: actions, damage, time, stuns and the cause of death.
3. **Firmware plumbing (in parallel).** Entity spawn, despawn, relative move every 2 t, metadata, velocity packets, `C_INTERACT` attack mapped to the counted-hit check, `C_SWING` setting `swung_at`, and boss-bar packets. Health and void-streak persistence. The command lockdown.
4. **Mobs, in order:** Deckhand (steering plus a melee template), Stoker (projectile segments), Bolter (charge and void removal), Caulker (watch state machine). Each is tuned in the sim, then flashed and played.
5. **Wick Phase 1** (Gale, Updraft, Dive, bag, scorer), sim-tuned. Then **Phase 2** (Scorch, Inhale, overrides). Then the roster, reset and saving phase on entry.
6. Deck and stair generation, `edit_allowed()`, the retreat pad, return-to-landing.
7. Phase 3 bells, the Catch, First Watch. Firerooms come last, since their trials reuse Wick's attack code (Trial 1 = Gale geometry, Trial 3 = Inhale timing).

### 4.G Test plan

**PC simulator for tuning the boss scorer's weights**

- Bot profiles, sprint 5.6 blocks/s, walk 4.3:

  | Profile | Reaction | Parry success | Cover use |
  |---|---|---|---|
  | Novice | 400 ± 150 ms | none | 30% |
  | Competent | 250 ± 80 ms | 50% when the window is 16 t | 70% |
  | Expert | 180 ± 40 ms | 85% | 95% |

  Each bot tries to dodge when the time left in the tell exceeds its reaction time plus travel time to the nearest safe tile.
- 10,000 fights per (profile × roster size 1–4), one fixed seed set per run.
- Tune the 40 weights, clamped to [−16, 15], with (1+1)-ES or a coordinate hill-climb. Objective: the sum of squared misses against the targets below, plus a penalty when any action's pick share falls outside its band. Then freeze the weights and export them to `mob_tune.h` with the sim seed in a comment.
- Also tune only these tunables: HP base and per player, opening length, IDLE length. Wind-up lengths are part of the fair-telegraph contract; change them only if a target can't be met otherwise.

**Win-rate targets (sim, then confirmed by humans)**

| Case | Target |
|---|---|
| Solo competent, attempt 1 | 40% ± 10 |
| Solo competent, by attempt 3 | ≥ 85% |
| Solo novice, attempt 1 | ≥ 8% |
| Solo novice, by attempt 5 (phase checkpoints count) | ≥ 80% |
| Solo expert, attempt 1 | ≥ 95%; a no-damage run exists |
| Groups of 2, 3, 4 competent, attempt 1 | 45–60%, never more than 15 points above solo |
| Winning Phases 1+2, solo competent | 3:00–4:30; Phase 3 plus Catch 1:30–2:30; total 5–7 min |
| Group fight duration | 70–100% of solo |
| Action share in Phase 2 | each between 12% and 35% |
| Damage share | no attack deals more than 40% of a competent bot's damage taken |
| Bell stuns | ≤ 4 per phase in every run |

**Automated cheese tests** (`tests/cheese_*.c`, host build, deterministic; each must pass on every refuge index and the fallback layout)

1. Place or mine every cell of the volume and stair: 100% refused.
2. Perch bot above +2.5 for 40 t: the next action is a 3D Dive at it.
3. Hook a pillar face at +3 … +6: rejected. Sky-catch in the volume: rejected.
4. Void-hop during each of the 5 wind-ups: damage still applied, returned to the farthest landing, 4 HP lost, 20 t shield.
5. Disconnect during a wind-up: counts as death. Reconnect health equals disconnect health. Relog outside the fight keeps health and void streak.
6. A late joiner after the snapshot: zero counted hits, never enters the volume, the roster never grows. HP is recomputed only on reset.
7. Summon solo, then three players arrive before the 60% threshold: none join; HP stays at 720.
8. Stand-still solo bot: Wick still attacks it within 2 actions.
9. 20-cps autoclicker: ≤ 2 counted hits per opening, ≤ 5 per stun, and parry-spam (a swing every 2 t) gets 0 parries.
10. Stun-lock: no stun during the 120 t immunity window; each bell stuns at most once per phase.
11. 10⁶ random ticks of knockback and hook attempts: Wick never leaves radius 14 or floor … +8.
12. Hug bot within 5: an Updraft under it within 120 t of cumulative hugging, and no more than one per 200 t.
13. A one-shot damage spike clamps at 60% and at 20%.
14. Wipe mid-phase: the saved phase is unchanged and partial damage is gone.
15. The 5th soup in a phase is refused.
16. Each deck tile × each attack: a safe tile is reachable within the tell at 5.6 blocks/s (geometric check, F1's idea).
17. Mobs: the player on pillars 3, 4, 6 and 8 high, a 1×1 sealed box, and a ledge out of reach. Each mob either pressures (Gaff ≤ 6 / Volley) or disengages within 60 t, despawns by 200 t, and drops nothing. Bolter over the void is removed. Caulker takes 0 damage while watched. Stoker hug triggers Puff by 50 t cumulative.
18. Spawning: no spawns while Wick is active; ever ≤ 8 hostiles and ≤ 3 per target.
19. Firerooms: the trial clock is frozen with nobody inside; the shell refuses edits except the hatch.
20. Ritual: a bell > 2 from natural ground is refused; a stroke reset needs every participant gone; void returns don't reset it.
21. `/gamemode`, `/spawn` and `/island` are refused in a story world.

**On-device checks on the Pico** (over the USB bridge while Wi-Fi is unavailable)

1. Linker map: flash ≤ 256 KB and static RAM ≤ 140 KB after each build step; stack high-water mark ≥ 4 KB below the limit.
2. Tick budget: with 4 clients, 8 mobs and Wick, AI ≤ 3 ms of each 50 ms tick at worst; raycast samples ≤ 400 per tick (counted). Overrun rate < 1% over 10 minutes.
3. Movement reconciliation on vanilla 1.21.8: the Gale push, Updraft lift, Inhale drag and Hook pull reach within ±0.5 block of the sim; no rubber-banding on four clients.
4. The Breath attribute toggling mid-jump and the 7.5 s hitch: the client lands where the sim predicts (±1 block on a 20-block Ride).
5. Rendering: Breeze `scale` 2.5, poses, boss bar, the purple sleep meter, the Allay swap, flame segments visible at 16 blocks.
6. Saves: cut power during phase entry, Wick asleep, the ritual commit and disconnect saves; the world recovers to the last committed state. Forced saves per boss attempt ≤ 6, to protect flash wear.
7. Bandwidth during the boss: ≤ 6 KB/s per client.
8. Soak: 4 hours, 4 clients, mobs on. No leak (free heap is stable), no entity-slot exhaustion, and one full playthrough timed against the 3:16 budget.
