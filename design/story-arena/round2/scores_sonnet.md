# Round 2 scores: Claude Sonnet 5.5 judge

Rubric: `JUDGING.md`. Weights: Fun ×3, Progression ×3, Story ×2, Pacing ×2, Boss ×2, Fit ×2,
Guidance ×1, Co-op ×1. Maximum 160.

## Code facts used in scoring

I checked these before scoring, because several entries lean on them.

1. **The seed guarantee already exists.** `src/world.c:514` places Forest, Crystal Grove, Ember Isle,
   Cloud Sea, World Tree, Sky Ruins, Badlands and one of Sky Meadow / Lush Caves in every world. S1 and S2
   found this. T1, T2 and T3 price guarantees they mostly get for free.
2. **A Nether-phase island has no coal, iron, copper or diamond.** `src/world.c:613–615` swaps the ore table
   for quartz and nether gold, and the rare vein becomes magma (`:136`). Any post-ritual step that needs an
   overworld ore can only be served by the one spared island.
3. **Diamond is not on every island.** It is the rare vein on Meadow, Cloud Sea, Cherry, Highlands,
   World Tree, Sky Ruins, Mushroom and Lush. Forest, Ember, Badlands, Crystal and Ice Spikes have none.
4. **The arch and the giant tree stop generating when their island turns.** `src/world.c:854` skips
   landmarks when `phase[i]` is set. Any design that fights at the arch or climbs the World Tree after the
   ritual needs a code change, or needs to stop depending on them.
5. **Signatures are underground or underneath, mostly.** Lodestone and sponge appear on keel tips and cavern
   ceilings (and some tall peaks), froglights hang under the Cloud Sea keel, flowering azalea is in the World
   Tree crown (`:633–650`, `:706`). "Mine lodestone at the arch" is false today.
6. **Apples already drop from oak leaves** (`src/survival.c:73`), and there is no health regeneration today.
   A design with no healing rule has no healing.
7. **Nether trees do generate** on crimson and warped surfaces (`:892–896`), so planks and bridging material
   remain available after the ritual.

---

## T1: The Keeper Who Held Its Breath — **92 / 160**

| Criterion | Score | Wt | Pts | Reason |
|---|---|---|---|---|
| Fun, minute to minute | 5 | 3 | 15 | Traversal stays "plenty of planks or stone" for all 3.5 hours; it explicitly rejects a grapple and boots, so hour 3 moves like minute 10. |
| Progression & tools | 5 | 3 | 15 | The ladder is wood → stone → iron → diamond, which is vanilla. Keepsakes are "1 signature + 1 plank" tokens that do nothing for play. |
| Story & lore | 6 | 2 | 12 | "Teach its lonely guardian that a living world can survive change" is a good core, but delivery is three lines and a book; no image I would retell. |
| Pacing | 7 | 2 | 14 | Six segments with real times that add to 3:30 and include deaths; the 45-minute Cinder phase has little in it beyond two kills. |
| Boss & mobs | 6 | 2 | 12 | Clean telegraphs and "rests on the ground for 2 seconds, vulnerable to melee", but three attacks with the same answer (step aside) and no combined test. |
| Fit to constraints | 7 | 2 | 14 | The most careful about transactions, refunds and pending rewards. But "every non-home island has coal, iron and diamond" is new generator work, and there is no healing except dying. |
| Guidance | 6 | 1 | 6 | A prose itinerary plus an act-status line on join works; nothing reacts when a player is stuck. |
| Co-op | 4 | 1 | 4 | "Bridge toward different coasts, carry complementary tools" is generic; no mechanic needs or rewards a friend. |

**Deal-breakers:** none hard. Flags: arch-based finale depends on a landmark that vanishes if Ruins is not the refuge; "health replenishes on the existing death/respawn loop" makes suicide the heal.

**Strongest ideas**
1. Cancellable ritual with a 10-second warning and refunded offerings, committed only after a durable save.
2. Pending-reward slot: a progression item is held for the player until a hotbar slot opens, so it can't vanish.
3. Per-island Cinder bitmask: the post-ritual objective has to come from *different* islands, so nobody farms one.

---

## T2: The Long Way Up — **96 / 160**

| Criterion | Score | Wt | Pts | Reason |
|---|---|---|---|---|
| Fun, minute to minute | 7 | 3 | 21 | Sail plus tether is a real movement kit: "a sail turns height into range; tethering makes vertical island geometry useful." Combat is thin between them. |
| Progression & tools | 6 | 3 | 18 | Bridge kit → sail → tether is a good ladder, but it is complete by 1:30 and nothing new changes play afterwards. The tether gate assumes lodestone at the arch; it is in the keel. |
| Story & lore | 6 | 2 | 12 | "It has mistaken stillness for safety" and "Let it move" are fine; four book pages and no standout scene. |
| Pacing | 6 | 2 | 12 | Four acts of 40–65 minutes with few internal beats; 2:25–3:30 is one row covering all of the Nether phase and the boss. |
| Boss & mobs | 6 | 2 | 12 | Three phases with sensible recovery windows and "never target a just-respawned player for 5 seconds"; patterns are competent and unmemorable. |
| Fit to constraints | 5 | 2 | 10 | "Edits on those islands are discarded, including containers and their contents" fights the owner's forgiving preference, and the free cloud-core exchange is a patch for self-inflicted softlocks. |
| Guidance | 6 | 1 | 6 | Recraftable field book that repeats current prerequisites; otherwise clue text only. |
| Co-op | 5 | 1 | 5 | Scout/bridge and draw/heal splits are described, but no rule creates them. |

**Deal-breakers:** none hard. The deletion of builds and chest contents on every other island is the closest; it is warned, but it punishes exactly the players who built the most.

**Strongest ideas**
1. The sail: a feather in the offhand that caps fall speed, so height becomes horizontal range with no new physics.
2. The offering is consumed only *after* the phase journal commits.
3. "Required resources are visible on guaranteed islands; caves are rewards, never mandatory searches" as a stated rule.

---

## T3: The Atlas of the Last Ascent — **100 / 160**

| Criterion | Score | Wt | Pts | Reason |
|---|---|---|---|---|
| Fun, minute to minute | 6 | 3 | 18 | "A keel descent is a gamble: build a ladder, hear a mob, choose whether the next deposit justifies the return climb" is right, but there is no movement tool at all. |
| Progression & tools | 6 | 3 | 18 | Wet/living/hot/anchor roles are clean and seed-aware (the wet role needs a new guarantee), but the only new-feeling item is a map. |
| Story & lore | 7 | 2 | 14 | Four short books with real voice; "There was no last battle. We walked down through the clouds" is the best single line in the Terra entries. |
| Pacing | 6 | 2 | 12 | Only four rows; the final 70 minutes is "explore two changed islands, make the chord, fight", which is under-filled. |
| Boss & mobs | 7 | 2 | 14 | The contracting ring with a safe centre and the three sequential notes are distinct, teachable patterns. Gustling and Cinder have clear tells. |
| Fit to constraints | 6 | 2 | 12 | Small recipes, edits kept, regen rule included. The rendered map is an L-cost item on the critical guidance path, and gold as a stone-pick witness conflicts with its own tier table. |
| Guidance | 8 | 1 | 8 | The book names *this seed's* actual islands ("Water: the Meadow; Life: the World Tree; Heat: the Badlands") and the map has no pins. |
| Co-op | 4 | 1 | 4 | One paragraph; "one player baits a gust while another attacks" is the whole of it. |

**Deal-breakers:** none. Flag: the Highlands alternative for the anchor needs a lodestone placed at a stone circle, which the generator does not do.

**Strongest ideas**
1. Guidance text generated from the seed, naming the real islands that fill each role.
2. The falling-ring attack where the correct answer is to run *inward*.
3. Summon unlock is saved as a flag, so a wipe never costs the summoning item again.

---

## S1: The Long Noon — **123 / 160**

| Criterion | Score | Wt | Pts | Reason |
|---|---|---|---|---|
| Fun, minute to minute | 8 | 3 | 24 | Each required island has its own verb ("go under", "go up", "go in", "climb"), which also matches where signatures actually generate. Act II is still 75 minutes of fetching. |
| Progression & tools | 7 | 3 | 21 | Cloudline → Breath Jar → Grapple is "horizontal, then vertical, then free". Marked down hard for the diamond soft-lock below, and the Grapple arrives only at 2:12. |
| Story & lore | 9 | 2 | 18 | Best in the field. The bright-night rule becomes the mystery, and "the first and only exhale in the game plays when Vess falls asleep" is a buildable, unforgettable payoff. |
| Pacing | 8 | 2 | 16 | A tension curve, a stated safe-beat rule, a mid-act jolt pinned to the third Offering, and an explicit cut if Act II overruns. A 9–12 minute fight plus 2.3 expected wipes will strain the 3:40. |
| Boss & mobs | 8 | 2 | 16 | A phase that can't be won with a sword is the right climax, and the Sleepless is the owner's "very smart mob" for a dot product. On-beat ringing is latency-sensitive over a USB bridge. |
| Fit to constraints | 6 | 2 | 12 | Excellent cost thinking (temporary Cloudline blocks outside the edit budget, staggered resend). But it has a soft-lock, and the ending leans on an unproven second dimension type (flagged, with a fallback). |
| Guidance | 8 | 1 | 8 | Ink-to-colour Chart, riddles that describe islands by look, failure text on every gate, and an in-fiction stuck detector. |
| Co-op | 8 | 1 | 8 | "I've got it, you dig" for the Sleepless, and a ringer with bodyguards in phase 3. |

**Deal-breakers:** **soft-lock on common choices.** Fever Knots are crying obsidian that "can't be broken without" a diamond pickaxe, but the bell does not require one, the ritual is one-way until the ending, and Nether-phase islands generate no diamond. Ring the bell on Forest, Ember, Badlands, Crystal or Ice Spikes without a diamond pick and the world cannot be finished. Fixable in one line (make the knots breakable with iron).

**Strongest ideas**
1. The inhale that never exhales, paid off by the first exhale and the first real night.
2. Temporary Cloudline bridges held in a RAM ring, so traversal stops eating the 4,096-edit budget.
3. The ring of fire: commit phases atomically, then resend farthest island first so the fire closes in on the players.

---

## S2: Keelsong — **128 / 160**

| Criterion | Score | Wt | Pts | Reason |
|---|---|---|---|---|
| Fun, minute to minute | 9 | 3 | 27 | Best in the field: a cheap Hook by minute 35, the Catch ("one extra branch in the raycast"), shove-off-the-edge mobs on every coastline, and one stagger rule that carries from the first husk to the last parry. |
| Progression & tools | 8 | 3 | 24 | Hook, Gangplank and four offhand charms each change how you play, and the critical path uses only guaranteed islands. Stoked Blade needs a diamond sword, which may be unobtainable after mooring (recoverable only because the ritual is reversible). |
| Story & lore | 8 | 2 | 16 | Islands as ships with jobs, a cook's log, "make sure someone brings them soup", and the Breeze becoming an Allay. Slightly more exposition-shaped than S1, and it has no sensory motif as strong as the exhale. |
| Pacing | 7 | 2 | 14 | Five acts that add up, but Act II asks for four islands and Act III two more plus a vigil, and the toys nearly all land in the first 40 minutes. |
| Boss & mobs | 8 | 2 | 16 | Stuns are earned three different ways (air hit, bell bait, rod), and the last parry reuses a taught input. Six mobs is at the cap, and 25% base damage will feel broken to players who never discover stuns. |
| Fit to constraints | 7 | 2 | 14 | Honest itemised costs, 15 recipes, 16 bytes exactly. Phase-tagged edits add a second rule system to every edit lookup, and hiding a friend's build behind a phase bit is subtle to get right. |
| Guidance | 8 | 1 | 8 | Spyglass naming ("The Stove. Black decks, tall funnels. Bring something to stand on.") is the best single guidance verb, and it doubles as a co-op lookout role. |
| Co-op | 9 | 1 | 9 | The Catch, charm roles with no class-selection code, rod call-outs, and "Sam caught Alex." in chat. |

**Deal-breakers:** none. Flags: Grounding Rods need copper, which exists only on the Mooring after the ritual; Stay/Sail puts `/newworld` one bell ring away and needs a confirm.

**Strongest ideas**
1. The Catch: the traversal hook also pulls a falling friend back.
2. One universal stagger rule taught on the first mob and required for the final parry.
3. Spyglass island naming as the main navigation verb.

---

## Ranking

1. **S2 Keelsong: 128.** The most fun to actually play, and the best co-op by a distance.
2. **S1 The Long Noon: 123.** The best story and ending. Would be first without the diamond soft-lock.
3. **T3 The Atlas of the Last Ascent: 100.** Best Terra entry: good books, good seed-aware guidance, thin middle.
4. **T2 The Long Way Up: 96.** Good movement kit, undermined by deleting builds at the ritual.
5. **T1 The Keeper Who Held Its Breath: 92.** Very safe engineering around a game with no new toys.

---

## Best-elements harvest

| # | Element | Source | Why it earns a place |
|---|---|---|---|
| 1 | The held inhale that never exhales; first exhale is the ending | S1 | The strongest story device in the field, and it costs one sound and a timer. |
| 2 | Bright nights are the mystery; the reward is the first real dark night | S1 | Turns an existing technical rule into the plot. |
| 3 | The Catch: hook a falling friend back | S2 | The best co-op moment for the least code. |
| 4 | Tether Hook by ~minute 35, cheap, pre-ritual | S2 | The movement tool has to exist for most of the game, not the last third. |
| 5 | Temporary bridge blocks in a RAM ring, outside the edit budget | S1 | Cost-saving rule that also fixes bridging tedium. |
| 6 | One verb per required island (under, up, in, climb) | S1 | Stops six fetches feeling like one fetch six times; matches where the generator puts signatures. |
| 7 | Signature mined once sets a world flag; offerings are never carried | S1 | Removes most nine-slot and lost-item problems at once. |
| 8 | Offhand charms as classes, with no class-selection code | S2 | Build choice for solo, party roles for co-op. |
| 9 | Universal stagger: hit during a wind-up to cancel it; final parry is the same input | S2 | Gives combat one learnable skill with a three-hour arc. |
| 10 | Ritual strokes on a bell, each taking something from the world | S1 | Feels like a ritual and not a menu; cancellable until the last stroke. |
| 11 | Enemies climb over the coast during the ritual, and all freeze to face the bell on the last stroke | S2 | Gives the ritual gameplay and gives it a picture. |
| 12 | Farthest-island-first ignition, spaced for bandwidth | S1 | The best set-piece, and it also spreads the chunk resend. |
| 13 | All edits kept in place through the flip ("your oak bridge, over hell") | S1, T1, T3 | Forgiving, free, and emotionally strong. Simpler than phase-tagging. |
| 14 | Heartbeat sound as hot-and-cold for boilers in keels | S1, S2 | Guidance to hidden things with no marker drawn. |
| 15 | View-cone Creaking that only moves unobserved | S1, S2 | The owner's "very smart mob" for one dot product. |
| 16 | Charging hoglin that doesn't stop at cliffs | S1 | Edge combat that is funny and self-explanatory. |
| 17 | Spyglass names islands; ink-to-colour map for the owner's map quest | S2, S1 | Guidance that rewards looking and still draws nothing on hidden things. |
| 18 | In-fiction stuck detector: the next inhale carries a hint after 15 idle minutes | S1 | Saves a stalled session for a few bytes of strings. |
| 19 | A final phase that cannot be won with a sword; the Breeze becomes an Allay | S1 + S2 | Climax and release using two vanilla models. |
| 20 | Commit first, consume second: items are taken only after the phase journal is durable | T1, T2 | Cheap insurance on a board that can lose power. |

## Ideas I would cut, and why

- **Deleting edits and chest contents on other islands** (T2). It punishes the players who engaged most, for no gameplay gain.
- **Phase-tagged edits and player-operated reversal** (S2). It adds a second visibility rule to every edit. Keeping all edits and reversing once, at the ending, gives nearly all the value.
- **Diamond as a hard requirement for anything after the ritual** (S1's Fever Knots, S2's Stoked Blade). Diamond does not exist on turned islands.
- **On-beat ringing for the final phase** (S1). Timing windows over USB or Wi-Fi with vanilla latency will fail for reasons the player can't see. Keep the lullaby, make the input "ring the bell that is glowing".
- **25% damage outside stuns** (S2). A player who misses the lesson gets a half-hour fight. Use 60%.
- **Boss healing 5% per death** (S2). It can make a struggling solo player's fight longer every time they struggle.
- **Summoning at the arch after the ritual** (T1, T2). The arch stops generating when Ruins turns. Summon at geometry gated on a story flag.
- **Keepsake crafting (signature + plank)** (T1). A recipe whose only output is a key is a step with no decision in it.
- **Magma-cube kill tokens as the whole Nether objective** (T1). Two kills is not an act.
- **Bridge kit that places four blocks from your own stack** (T2). Strictly worse than temporary bridges or a hook, and it spends the edit budget.
- **Sugar cane → paper → map chain** (T3). Three steps and a new plant for guidance the server can hand over.
- **Sail to `/newworld` as an ending bell** (S2). One mis-click from destroying a finished world. Leave new worlds to the existing confirmed command.
