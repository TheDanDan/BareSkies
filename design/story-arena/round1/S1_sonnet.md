# BareSkies: The Long Noon

## 1. Title and logline

**The Long Noon.** You wake up in a sky where it has never once been truly dark, discover why, ring the whole world into a fever to reach the exhausted creature holding it up, and climb to give it its first night's sleep in nine hundred years.

The shape of the game is one day: **Noon** (cozy), **Golden Hour** (wonder), **Dusk** (the ritual), **Fever** (danger), **The Climb** (dread, then resolve), **Night** (release). Every act changes the sky colour, the soundscape and what the player is afraid of.

---

## 2. Premise and lore

### The truth
The islands float because something is holding its breath.

**Vess, the Held Breath**, is a wind spirit the size of a house. Nine centuries ago the ground below the clouds drowned, and Vess drew in one breath and lifted what it could: forests, ruins, a volcano, a great tree. As long as Vess doesn't exhale, the islands stay up.

The people it saved, the Bellwrights, made it a promise: *every evening we will ring you to sleep, and for the night we will hold the islands ourselves.* They kept the promise for three generations. Then there were fewer of them, then one, then nobody, and nobody rang.

Vess has been awake ever since. That is why the nights here are bright (the existing full-bright rule becomes the central mystery). It's afraid that if the dark comes it will doze, and if it dozes everyone falls. It is feverish with exhaustion, and it no longer remembers who it is holding the islands *for*.

### What the ritual means
You can't lull something this far gone. The Bellwrights' last book describes the only cure: **draw the fever out first.** Ringing the Fever Bell pulls Vess's sickness out of its body and into the islands. The islands burn so Vess can think. One island, the one you ring on, is spared and becomes your sanctuary.

So the Nether phase is something you *choose to do to a world you have come to like*. That guilt is the hinge of the story.

### What the Guardian is
Vess is the boss and isn't the villain. You fight it because a feverish thing thrashes. The last third of its health bar can't be taken off with a sword. It comes off with the lullaby.

### Tone
Aether sunshine and Miyazaki melancholy. Short sentences, warm, a little funny early on, very quiet late. No exposition dumps: the entire script is **about 500 words**, delivered as:

- **One written book** in your hotbar on first join (*Notes for Whoever Comes Next*, 6 pages, by the last Bellwright).
- **Item lore** on every story item (2 lines each). Example, on the gold bell: *"Cast to say one word. / The word is 'rest'."*
- **Chat lines in grey italic** from Vess, one per milestone, escalating from incoherent to lucid:
  - Act I: `*...who is walking on me...*`
  - Act II: `*...don't put me down, I'll drop them...*`
  - Act IV, second knot: `*...oh. there were children. I was holding them for the children...*`
  - Boss, phase 3: `*...is it evening? you can tell me if it's evening...*`
- **Titles** for act changes, **action bar** for small flavour, **sounds** for everything else.

### The one motif
Every 4–7 minutes, from Act I onward, all players hear a long, low **breeze inhale** from high above the World Tree, and no exhale. New players won't register it. By hour two they will have noticed that it never breathes out. **The first and only exhale in the game plays when Vess falls asleep.**

---

## 3. Acts and time budget

Target: **3:40** for a first-time solo player.

```
tension
  high │                              ▲ritual    ▲knot 3       ▲▲ Vess
       │                             ╱ ╲        ╱ ╲           ╱  ╲
       │                  ▲ Ember   ╱   ╲  ▲   ╱   ╲    ▲    ╱    ╲
  mid  │         ▲ keel  ╱ ╲  ▲    ╱     ╲╱ ╲ ╱     ╲  ╱ ╲  ╱ lull ╲
       │   ▲    ╱ ╲     ╱   ╲╱ ╲  ╱         ▼       ╲╱   ╲╱  -aby  ╲
       │  ╱ ╲  ╱   ╲   ╱        ╲╱       sanctuary   vigil          ╲
  low  │─╱   ╲╱     ╲─╱                                              ╲___ stars
       └──────┬──────────────────────┬─────┬────────────────┬────────┬───
       0:00  0:35                   1:50  2:08             3:00     3:30  3:40
         NOON        GOLDEN HOUR     DUSK         FEVER       CLIMB   NIGHT
```

The pacing rule: **no more than 15 minutes of rising tension without a guaranteed safe beat**, and every safe beat hands the player a new toy.

### Act I: Noon (0:00–0:35)
- **Goal:** Make stone tools, make iron tools, cross to your first other island.
- **Islands:** Home Forest + 1–2 neighbours, player's choice.
- **Learns:** Mining, smelting, bridging, that the void is forgiving once and expensive twice. Reads the book. Gets the Chart.
- **Danger:** Almost none. No hostile mobs spawn until a player has set foot on a third island. Cave spiders exist in keels for the curious.
- **Sky:** Vanilla blue.
- **Emotional beat:** *I want to live here.* This act exists to make the ritual hurt. We want them to build a silly house.
- **Set-piece, "First Crossing" (~0:25):** The first time any player stands on a non-home island, the server plays `ui.toast.challenge_complete`, shows the island's name as a title ("Cherry Grove") with a subtitle from the book ("*they planted these for a wedding*"), and fires a burst of 40 `cherry_leaves`/`end_rod` particles outward. Each island type has its own title and subtitle, once per world. It costs one string table and turns every new coastline into a reveal.

### Act II: Golden Hour (0:35–1:50)
- **Goal:** Cast the Fever Bell and collect the four Offerings.
- **Islands:** All six guaranteed pilgrimage islands, in any order, plus whatever optional ones tempt them.
- **Learns:** Each island teaches one verb (table in §4). Diamonds. Night flyers. Vess is alive.
- **Danger:** Moderate and opt-in: Drifters at night, Hangers under keels.
- **Sky:** Drifts warmer in two steps, after the 2nd and 4th story item (blue → pale gold → amber). Nobody announces this.
- **Emotional beat:** *This place is wonderful, and something is wrong with it.* Each Offering collected triggers a Vess line and a 3-second gust of particles across the sky.
- **Set-piece, "The Cough" (scripted on the 3rd Offering, ~1:25):** The inhale plays, but this time it *hitches*. Half a second of silence. Then every player gets a title `the islands dropped` and a small downward velocity impulse, dust falls from the sky, and all loaded islands play a stone-grinding sound. Nothing is damaged. It's eight seconds long, and it's when the players understand what happens if they fail.

### Act III: Dusk (1:50–2:08)
- **Goal:** Choose a sanctuary. Prepare it. Ring the bell.
- **Islands:** One.
- **Learns:** Where they want "home" to be for the rest of the game.
- **Emotional beat:** *Are we really doing this?* There is deliberately no timer. Groups will go on a last tour, take screenshots, carry a cherry sapling back. Let them.
- **Set-piece, "Seven Strokes":** The ritual (§6). Ninety seconds, ending with the archipelago catching fire from the horizon inward.
- **Followed by five minutes of enforced safety:** no mobs spawn, soft ember particles, and the first new recipe (the Grapple) is revealed by a line in the book that appends a seventh page. Horror, then a toy.

### Act IV: Fever (2:08–3:00)
- **Goal:** Find and break the three **Fever Knots**, each buried deep in the keel of a different burning island.
- **Islands:** At least three burning islands, usually five, because routes chain.
- **Learns:** The grapple. Listening. Edge-combat. The Sleepless. That the islands they loved are still under there (their own bridges and holes are exactly where they left them, now in netherrack).
- **Danger:** High on islands, very high in keels, zero at sanctuary.
- **Sky:** Deep red fog, sun locked at the horizon (time frozen at 12800). Permanent sunset.
- **Emotional beat:** *I know this place and it's wrong.* Then, by knot two, sympathy for Vess.
- **Set-piece, "The Third Knot" (~2:55):** Breaking the third knot drops the island's heartbeat to silence. Every red sky turns **dead calm grey** for 20 seconds. Then, above the World Tree, fourteen slabs of white cloud appear one after another, bottom to top, each with a rising note-block chime, until a staircase disappears into the sky. No text. Everyone looks up.

### Act V: The Climb (3:00–3:30)
- **Goal:** Ascend. Break the fever. Sing.
- **Islands:** The World Tree (itself burning, unless it's the sanctuary) and the arena above it.
- **Learns:** Everything they know, combined: grapple between stairs, bridge a missing stair, stare down Sleepless, read telegraphs.
- **Emotional beat:** Dread on the stairs, fury in phases 1–2, tenderness in phase 3.
- **Set-pieces:** The ~8-minute ascent with a rest landing halfway where the last Bellwright's final sign stands (*"If you have come this far to hurt it, please read page six again."*). Then Vess (§8).

### Epilogue: Night (3:30–3:40)
- **Goal:** None.
- **Set-piece, "The Exhale":** Vess sleeps. The breath the player has been waiting three and a half hours to hear plays out over six seconds. The sky goes dark for the first time in the game: real Minecraft night, stars, moon, shadows. The players' torches matter for the first time ever. One by one, outward from the sanctuary, the burning islands turn green again. A written book lands in each hotbar with the credits: player names, hours, void falls, deaths, and the sanctuary island's name (*"They rang from the Mushroom Fields, which was a strange choice."*).

---

## 4. Progression

### Seed robustness
The generator already solves most of this. `init_layout()` in `src/world.c:512` guarantees **Forest, Crystal Grove, Ember Isle, Cloud Sea, World Tree, Sky Ruins, Badlands, and one of Sky Meadow / Lush Caves** in every world. The design makes exactly those eight roles required and makes nothing else required. **No new guarantee rule is needed.**

- Required content uses only the eight guaranteed slots.
- The one either/or slot (Meadow or Lush) has two recipes for the same item.
- Everything else (Cherry, Highlands, Mushroom, Ice Spikes, the other lake type, repeats) gives **optional relics**, so a lucky seed feels lucky and no seed is broken.

### Island roles

| Island (guaranteed) | Verb it teaches | Take | Becomes | Gate it opens |
|---|---|---|---|---|
| Forest (home) | **Build** | Lapis ore | The Chart (map) | Knowing the shape of the world |
| Badlands | **Mine** | Gold ore (needs iron pick) | Body of the Fever Bell | Ritual |
| Crystal Grove | **Listen** (clusters chime when you pass within 6 blocks) | Amethyst cluster (needs iron pick) | Bell clapper; Breath Jars | Ritual; vertical traversal |
| Cloud Sea | **Go under** (the lights hang from the underside) | Pearlescent froglight | **East Offering**: Light | Ritual |
| Ember Isle | **Go up** (magma sits on the mesa tops) | Magma block | **South Offering**: Heat | Ritual |
| Sky Ruins | **Go in** (dig to the cavern ceiling) | Lodestone | **West Offering**: Memory | Ritual |
| World Tree | **Climb** (the flowers are in the crown) | Flowering azalea leaves | **North Offering**: Life | Ritual |
| Sky Meadow *or* Lush Caves | **Dive / descend** | Sponge *or* glow berries | **Balm** (healing) | Surviving Fever and Vess |

Every island has a different verb so that eight island visits don't feel like eight fetches.

### The chain

```
wood ─► stone ─► IRON ────────────┬─► Badlands gold ──┐
          │                       └─► Crystal amethyst┴─► FEVER BELL ──┐
          └─► Cloudline (bridging)                                     │
                  │                                                    │
                  ├─► Cloud Sea  froglight ─┐                          │
                  ├─► Ember Isle magma     ─┤                          ├─► RITUAL
                  ├─► Sky Ruins  lodestone ─┼─► FOUR OFFERINGS ────────┘     │
                  └─► World Tree azalea    ─┘                                ▼
                                                                       FEVER PHASE
                         DIAMOND pick (from the same islands) ─┐             │
                         weeping vines ─► GRAPPLE ─────────────┼─► 3 FEVER KNOTS
                         nether quartz ─► FEVER BLADE ─────────┘             │
                                                                             ▼
                                                                     THE STAIR
                                                                             ▼
                                                  VESS  (sword for 2/3, bell for 1/3)
                                                                             ▼
                                                                          NIGHT
```

### Tool and gear ladder

| Tier | Gear | Typical time | What it unlocks |
|---|---|---|---|
| 0 | Wooden tools | 0:03 | Stone |
| 1 | Stone tools | 0:12 | Iron, copper, coal at speed |
| 2 | Iron pickaxe + sword | 0:30 | Gold, amethyst, diamond |
| 2+ | **Cloudline** (traversal) | 0:35 | 30–40 block gaps in under a minute |
| 3 | Diamond pickaxe + sword | 1:20 | Crying obsidian (Fever Knots can't be broken without it) |
| 3+ | **Breath Jar** (traversal) | 1:30 | Vertical: a 10-block launch to mesa lips and the next island up |
| 4 | **Grapple** (traversal) | 2:12 | 24-block pull to any solid block: keels, spires, stairs |
| 4+ | **Fever Blade** | 2:30 | The damage needed to make Vess a 10-minute fight instead of a 25-minute one |
| 5 | **Vess's Feather** | 3:35 | Post-game: permanent slow falling and double jump |

Note how traversal escalates: **horizontal, then vertical, then free.** Each upgrade makes the previous act's hardest route trivial, which is the best-feeling thing a progression can do.

### Living with 9 slots
The hotbar limit is a feature if the design respects it:

1. **Tools replace themselves.** Crafting a higher-tier pickaxe or sword uses the old one as an ingredient. You never carry two.
2. **Offerings are deposited, never carried around.** Mining a signature for the first time on its island sets a world flag, and the Offering appears in the ritual circle when the bell is placed. You mine it, you see the title, you keep the block or throw it away.
3. **The offhand is the relic slot.** Holding a signature block in the offhand grants its effect. Zero recipes, one meaningful choice at a time.

| Offhand relic | From | Effect |
|---|---|---|
| Spore blossom | Cherry Grove (optional) | Slow Falling |
| Ochre froglight | Sunlit Highlands (optional) | Speed I |
| Shroomlight | Mushroom Fields (optional) | Jump Boost II |
| Blue ice | Ice Spikes (optional) | Fire Resistance (superb in Fever) |
| Pearlescent froglight | Cloud Sea (guaranteed) | Regeneration I while standing still |
| Lodestone | Sky Ruins (guaranteed) | Knockback immunity (the sleeper pick against Vess) |

A typical loadout tells you what act you're in:

- **Act I:** pick, axe, sword, planks, cobble, logs, coal, torches, free.
- **Act II:** pick, sword, Cloudline ×16, Breath Jar ×8, Balm ×4, planks, ore, free, free.
- **Act IV:** pick, Fever Blade, Grapple, Cloudline ×16, Breath Jar ×8, Balm ×6, Vigil, free, free.
- **Vess:** Fever Blade, Grapple, Balm ×8, Breath Jar ×16, Cloudline ×16, Fever Bell, pick, free, free. Offhand: lodestone or blue ice.

---

## 5. Recipes

**12 new recipes.** Smelting is a rule, not a recipe: right-click a furnace holding raw iron or raw gold with coal in your hotbar, and one ore becomes one ingot with a 2-second crackle.

| # | Result | Inputs (grid) | Notes |
|---|---|---|---|
| 1 | Iron pickaxe | 3 iron ingots on top, stone pickaxe centre, 1 stick below | Consumes the old pick |
| 2 | Iron sword | 2 iron ingots stacked over a stone sword | Consumes the old sword |
| 3 | Diamond pickaxe | 3 diamonds on top, iron pickaxe centre, 1 stick below | |
| 4 | Diamond sword | 2 diamonds stacked over an iron sword | |
| 5 | **Cloudline** ×8 (string) | 3 planks + 1 stick, T shape | Use facing a gap: a 1-wide wool path 8 blocks long unrolls, fades after 60 s |
| 6 | **Breath Jar** ×8 (wind charge) | 1 amethyst cluster + 2 copper ingots or raw copper, column | Use: 10-block upward launch, next landing does no fall damage |
| 7 | **Fever Bell** (bell) | Row 1: gold, gold, gold. Row 2: gold, amethyst, gold. Row 3: stick, _, stick | 5 gold ingots, 1 cluster |
| 8 | **Balm** ×4 (honey bottle) | 1 sponge, shapeless | Meadow worlds. Drink: heal 8 |
| 9 | **Balm** ×4 (honey bottle) | 3 glow berries, row | Lush worlds. Same item |
| 10 | **Grapple** (fishing rod) | 3 sticks diagonal + 2 weeping vines down the side (vanilla rod shape, vines for string) | Fever only, since vines only exist then |
| 11 | **Fever Blade** (netherite sword model, custom name) | 2 nether quartz stacked over a diamond or iron sword | Iron path exists so unlucky diamond hunters aren't stuck |
| 12 | **Vigil** (soul lantern) | 3 soul soil row + 1 coal above centre | Place it: your personal respawn point until you break it or place another |

New items besides these: ingots, raw ores, diamonds, quartz, glow berries, two books, the Chart, the Feather. Comfortably inside the 50–70 item budget with the existing set.

---

## 6. Ritual design: Seven Strokes

### Ingredients
- The **Fever Bell** (crafted).
- All **four Offering flags** (light, heat, memory, life).

### Place
**Anywhere you choose, on any island, on open ground with a clear 7×7.** The book says only: *"Ring it where you would like to wake up."* The island under the bell becomes the sanctuary, with every build intact, for the rest of the game.

This is the most important decision in the playthrough and it isn't a menu. Some groups will pick home because of the house. Some will pick an island next to where they suspect the deep keels are. Some will pick the Mushroom Fields because it's funny. All are correct.

### Action
1. **Place the bell.** If anything is missing, it gives a flat `thunk` and the action bar names one missing element poetically (*"It has no heat yet."*).
2. **If complete, the circle assembles.** Over 4 seconds the four Offering blocks appear 3 blocks from the bell at N/E/S/W, each with its own sound, each throwing a particle stream into the bell. Birdsong cuts out.
3. **Every online player must stand within 6 blocks.** Action bar: `2 of 3 are here`. In multiplayer this produces the best screenshot in the game.
4. **Ring the bell seven times.** Any player may ring, at any pace, 2 seconds minimum between strokes. Each stroke is lower in pitch than the last and takes something:

| Stroke | What happens |
|---|---|
| 1 | All ambient sound stops. |
| 2 | Time runs forward to sunset over 3 seconds. |
| 3 | Petals, leaves and snow particles fall *upward* around the circle. |
| 4 | The four Offerings ignite (flame and soul-flame particles). |
| 5 | Vess, in chat: `*...no, please, it's hot, what are you...*` |
| 6 | Sky snaps to blood orange. Heartbeat sound begins, once per second. |
| 7 | Silence for 2.5 seconds. Then it starts. |

Players can walk away any time before stroke 7 and the ritual resets. Stroke 7 is the point of no return, and the action bar says so before it: *"Once more, and it can't be unrung."*

### Effect
All non-sanctuary phase bytes are committed **atomically at stroke 7** and saved immediately. The *presentation* is staggered: the server resends terrain **farthest island first, nearest last, about 2 seconds apart**, each with a distant `entity.lightning_bolt.thunder` and a column of flame particles at its centre. From the sanctuary the players watch a ring of fire close in on them over 20 seconds. The last island to turn is the one right next door.

Then a title: **FEVER** / *the islands will burn until it can sleep*.

This staggering is nearly free. The chunk streamer already needs to resend these islands; we only choose the order and space it out, which also spreads the Pico's bandwidth spike.

### What happens to other islands and their edits
- Terrain regenerates in Nether materials with identical geometry (existing phase-1 path). Signatures become glowstone, ores become quartz and nether gold, roots become weeping vines.
- **All player edits are kept exactly.** Placed blocks stay, dug holes stay. Your oak-plank bridge is now an oak-plank bridge over hell. This is deliberate: finding your own stupid Act I dirt tower standing in a crimson forest is one of the strongest emotional hits available, and it costs nothing.
- Players off the sanctuary are moved to it (normally nobody, due to step 3; this covers joins mid-presentation).

### Reversibility
**One-way until the ending, fully reversed by it.** A ritual you can undo from a lever isn't a ritual. Beating Vess clears every phase byte and the world blooms back with all edits intact, so "irreversible" lasts about an hour and costs nobody their builds.

### Position on the End
**No End phase. The End is an arena.** A third full-world regeneration would double the content surface for perhaps 30 minutes of play and would break the day-shaped arc. The sky above the World Tree is the third place, and Night is the third phase.

---

## 7. Moment-to-moment systems

### Traversal
The core question of every minute is "how do I get *there*?", and the answer improves four times.

- **Planks** (Act I): place them one by one over the void. Slow, scary, yours. Crouch-bridging a 12-block gap for the first time is a real moment.
- **Cloudline** (Act II): 8 blocks of wool unroll in front of you with a `wool.place` arpeggio, and each block fades **60 seconds** after it appears, the near end first. A 32-block gap becomes: unroll, run, unroll, run, don't stop. Because Cloudline blocks are temporary they live in a small RAM ring and **never touch the 4,096-edit budget**, which planks would otherwise exhaust.
- **Breath Jar** (late Act II): throw at your feet, go up 10. Mid-air jars chain. Skilled players will find island-to-island skips within minutes.
- **Grapple** (Act IV): right-click a block within 24. You get yanked to it. This turns the keels from mines into playgrounds and turns a knock off an edge into a save: fall, look up, hook the underside, swing back in. **The void-save is the signature skill expression of the game.**

### Exploration rewards
Three layers, so there's always one paying out:
- **Every 2–3 minutes:** ore, a view, a small feature.
- **Every 10 minutes:** a new island title card, a cavern broken into by digging (cave reveal plays `block.amethyst_block.resonate` once), or a relic.
- **Every 25–30 minutes:** a story item and a Vess line.

### Keels and caves: risk and reward
Depth is the difficulty slider, and the player holds it. Ore quality and spawn weight both scale with distance below the island's surface:

| Depth below surface | Reward | Threat |
|---|---|---|
| 0–15 | Coal, iron, copper | Night Drifters only |
| 16–40 | Gold, diamond, amethyst | Hangers |
| 40+ and caverns | Densest diamond; Fever Knots | Hangers in pairs; in Fever, the Sleepless |

No markers on any of it. You dig, and sometimes the wall opens into a cavern with something breathing in it.

### Combat
- Mobs are few and each one asks a single question (below). Never more than **3 hostiles targeting one player**.
- **Every attack has an audio cue at least 0.6 s before damage.**
- **The edge is the real weapon, both ways.** Most enemy damage is modest and most enemy knockback is large, and your knockback on them is large too. Knocking a Fever Boar off an island is funny every single time.
- Failure is cheap but not free: the existing doubling void penalty, and in Fever, the run back from your Vigil.

### What makes each 10-minute slice fun
A slice should contain **one trip out, one scare or surprise, one thing carried home**. The design enforces this through placement: every required resource sits behind a verb (go under, go up, go in, climb) that produces the scare, and every one of them upgrades something.

---

## 8. Mobs and the boss

Four enemy types plus Vess. Global cap: **10 hostiles**, 3 per player.

| Name | Model | Where / when | Question it asks | Behaviour | Counter |
|---|---|---|---|---|---|
| **Drifter** | Phantom | Island surfaces at night, Act II onward, max 1 per player | *Are you looking up?* | Circles 15 up, screeches, dives after 0.8 s in a straight line at where you **were** | Sidestep, hit it at the bottom of the dive. Never dives at a player within 3 blocks of an edge (no cheap deaths in Act II) |
| **Hanger** | Cave spider (no poison) | Undersides and caverns | *Did you check the ceiling?* | Idle on ceilings with a quiet chitter, drops when a player passes below | Listen, then look up and hit first. 2–3 hits |
| **Fever Boar** | Hoglin | Burning island surfaces | *Do you know where the edge is?* | Paws the ground for 1 s with smoke particles, then charges 14 blocks in a locked line. Heavy knockback. **Doesn't stop at cliffs** | Stand at the edge, step aside at the last moment, watch it go |
| **The Sleepless** | Creaking | Fever keels, knot chambers, the Stair | *Can you keep your eyes on it?* | **Moves only while no player is looking at it.** When unobserved it doesn't walk at you: it takes the longest step that ends behind the nearest player's view cone. Creak sound on every move | Solo: back against a wall, mine sideways. Co-op: "I've got it, you dig." This is the smart one, and it is a dot product per player per tick |

### The boss: Vess, the Held Breath

**Model:** Breeze, `scale` attribute 2.5, custom name, white boss bar.
**Health:** 300 + 150 per extra player.
**Summoning:** Step onto the top of the Stair with the Fever Bell in your hotbar. All players in the world get a 10-second `climb or watch` prompt; players still below are lifted to the landing.
**Arena:** A generated cloud disk, radius 16, at y≈238 above the World Tree. Four calcite pillars at radius 10 (cover and grapple points), a low 1-block lip with four 5-wide gaps (the ring-out zones). Falling off returns you to the rest landing, 25 seconds from the fight, with the normal void cost.

#### Phase 1: The Cough (100% to 66%)
| Attack | Telegraph | Damage | Counter |
|---|---|---|---|
| Gale | Particles stream **into** Vess for 1.2 s, rising inhale sound | 4 + massive knockback in a 60° cone | Get behind a pillar, or grapple one |
| Drop | Vess leaps; a ring of `end_rod` particles marks the landing spot for 1.0 s | 8 in radius 3 | Leave the ring. Vess is stunned 2 s after: the main damage window |
| Spit | Three clicks, then three wind charges in sequence | 3 each | Strafe; the third leads your movement |

#### Phase 2: The Fever (66% to 33%)
The disk's edge darkens, the sky goes red, Vess's particles turn to flame. Keeps phase 1 attacks 20% faster and adds:

| Attack | Telegraph | Damage | Counter |
|---|---|---|---|
| Undertow | Low drone; everything is pulled toward Vess for 3 s, then a burst | 10 in radius 5 at the end | Grapple a pillar and hang on. Lodestone offhand ignores the pull, but then you're the one it targets next |
| Scorch | A quadrant of the floor sparks for 1.5 s, then becomes magma for 6 s | Magma contact damage | Change quadrant |
| Night Terrors | Once at 50%. Every froglight in the arena flickers | Summons 2 Sleepless (co-op) or 1 (solo) | Now you have to watch a mob *and* read a boss |

#### Phase 3: The Lullaby (33% to sleep)
At 33% the boss bar **stops going down**. Hits pass through with a soft wool sound. Vess drifts to the ceiling and curls up, and the bar's title changes to `Vess is so tired`. Chat: `*...is it evening? you can tell me if it's evening...*`

The bar turns purple and becomes a **sleep meter**, running upward.
- Place the Fever Bell in the centre and ring it. **Eight strokes fill the meter.**
- A stroke counts only if it lands on the chime, a note-block beat every 3 seconds. Off-beat strokes do nothing.
- Vess thrashes in its half-sleep: slow tornado columns (particle cylinders) wander the arena, and one Gale fires every 12 s. Being hit while within 3 blocks of the bell knocks one stroke off the meter.
- With each good stroke one layer of the world gets quieter and the sky gets one step darker. By stroke six the first star is out. The tornadoes slow down. On stroke eight there are none.

Silence for four seconds. Then the exhale.

Title: **goodnight**

#### AI
Designed attacks plus a weighted scorer. **5 offensive attacks (Gale, Drop, Spit, Undertow, Scorch) × 8 features = 40 int8 weights.** Features: target distance, target's distance to a gap in the lip, players clustered, players behind cover, time since this attack last fired, Vess's health, target airborne, damage taken in the last 3 s. Argmax with a small random term and a no-repeat rule. Tuned in the PC sim against scripted players for a target of **2.3 wipes on average before a first solo kill** and a successful fight of 9–12 minutes. Wipes restart at the start of the phase reached.

#### Reward and ending
- Real night, the islands blooming back, the credits book.
- **Vess's Feather**: offhand relic, permanent slow falling and one double jump.
- **The bell keeps working.** After the game, ringing it at dusk gives a true dark night; not ringing it leaves the old bright one. The players are the Bellwrights now. That's the last page of the book, and it's the only place the game says so.

#### Position on shared progress
**Per world.** Story flags, earned tool tier and Offerings belong to the world. A friend who joins in hour three gets the world's gear and can fight Vess tonight.

---

## 9. Guidance without markers

In descending order of how much players will lean on each:

1. **The Chart.** Craft nothing; it arrives with the first lapis mined at home. A vanilla filled map of the archipelago, rendered by the server from the generator: every island is an **ink outline**, and an island fills with colour once any player has stood on it. No icons, no arrows, no resource pins. It answers "where haven't we been?" and nothing else.
2. **The book's riddles.** Page 4 is the pilgrimage, written as what the islands look like and never as their names:
   > *Light hangs under the white country. You will not see it from on top.*
   > *Heat sleeps highest where the ground is black.*
   > *We buried what we remembered beneath the arch.*
   > *Life flowers where only birds go.*
   > *The bell's body is in the red country, and its tongue is in the singing one.*
3. **Landmarks.** The arch and the World Tree are visible from far off and are both objectives. Every island is visible from another, so "go to the black one" is always an actionable plan.
4. **Sound as hot-and-cold, in Fever.** Each Fever Knot emits `entity.warden.heartbeat`, audible from 64 blocks, faster and louder as you close in. You find them by walking, stopping, and saying "shh, it's louder this way." Nothing is drawn on screen. Knots are placed deterministically in the deepest keels of three non-sanctuary islands, chosen from seed + sanctuary id, so they cost no storage.
5. **Failure text.** Every gate tells you what it wants in one line when you touch it too early. A stone pick on gold: action bar *"Your pick skates off it."* A bell with no magma: *"It has no heat yet."*
6. **Vess.** If no story flag has changed in 15 minutes, the next inhale carries one chat line hinting at the lowest unfinished requirement: `*...something warm is missing... up high, in the black...*`. An in-fiction stuck detector.

---

## 10. Story state

**14 bytes per world**, alongside the existing per-island phase bytes.

| Bytes | Field |
|---|---|
| 1 | `act` (0 Noon, 1 Golden, 2 Fever, 3 Climb, 4 Night) in bits 0–2; `tool_tier` earned by the world in bits 3–5; `chart_given`; `stair_rest_reached` |
| 2 | `visited` bitmask, one bit per island slot (11 used): title cards and Chart colouring |
| 1 | `offerings` 4 bits (light, heat, memory, life); `bell_crafted`; `cough_played`; `grapple_page_added`; `feather_granted` |
| 1 | `sanctuary` island index in bits 0–3; `knots_broken` 3 bits; `vess_asleep` 1 bit |
| 1 | `vess_checkpoint` (boss phase reached, 2 bits); `vess_lines_heard` 6 bits |
| 4 | `deaths` (u16), `void_falls` (u16), for the credits |
| 2 | `play_minutes` (u16), for the credits and the stuck hint |
| 2 | reserved |

Deliberately **not** stored: knot positions, stair geometry, arena geometry (all derived from seed + flags), Cloudline blocks, mob state, boss health.

Vigils are ordinary placed blocks in the edit table. A player's active Vigil is RAM only and falls back to the sanctuary after a reboot.

---

## 11. New server rules

| Rule | Code | RAM | Notes |
|---|---|---|---|
| Story flags + act transitions, saved with the world header | S | 14 B | |
| Restore kit on join: earned pick, sword and unique items from flags | S | 0 | **Needed.** Today a disconnect clears inventory, which would wreck a 3-hour game |
| Furnace right-click smelting | S | 0 | No furnace UI or block entity |
| 12 recipes + tool-tier harvest gates | S | 0 | Table rows in flash, ~400 B |
| Offhand relic effects (mob effect packets) | S | 4 B | |
| Titles, sounds, particles, script text | M | 0 | ~6 KB flash for all strings |
| Cloudline temporary blocks | M | ~1 KB | Ring of 128 {pos, expiry}; consulted like an edit overlay |
| Breath Jar launch | S | 16 B | Velocity packet + one fall-immunity bit per player |
| Grapple | M | 32 B | Server raycast ≤24 blocks against the point sampler, then velocity |
| Sky and act biomes (gold, amber, fever, grey) | M | 0 | A few extra registry entries; resend chunk biomes on act change |
| Night ending: second dimension type without `ambient_light 1.0`, switched via respawn packet | M | 0 | **Prototype first.** The whole ending leans on it. Fallback: night sky biome + `darkness` effect pulses |
| The Chart | M | ~256 B | Map pixels generated row by row into the existing send buffer, never held whole. ~16 KB on the wire, sent rarely |
| Ritual state machine + staggered terrain resend | M | 24 B | Reuses the phase byte and streamer |
| Fever Knots (placement function + heartbeat) | S | 8 B | |
| Stair + arena as a generator layer gated on `act` | M | 0 | Pure function of seed and position |
| Vigil respawn point | S | 48 B | 4 players × position |
| Mob framework: 10 slots, straight-line steering, spawn rules | L | ~1.5 KB | The big one, and needed by any design with enemies |
| Four mob behaviours | M | (in slots) | Sleepless is a dot product; Boar and Drifter are locked-vector moves |
| Vess: attacks, phases, scorer, sleep meter, boss bar | L | ~512 B | 40 bytes of weights in flash |

Estimated total: **~55–70 KB flash, ~5 KB static RAM** on top of today's 105 KB / 92 KB, inside both budgets.

**Cut order if flash runs short:** the Chart, then Drifters, then Spit, then the sky colour steps in Act II. Never cut the staggered ritual, the inhale/exhale or the night ending, which are cheap and carry the game.

---

## 12. Fun check

### The three best moments
1. **The ring of fire closing in.** You rang the bell, there are two and a half seconds of silence, and then the farthest island on the horizon ignites. Then the next. Then the cherry grove where you built the dumb tower. You did this.
2. **The void-save.** Hour 2:40, a Fever Boar clips you off a crimson cliff with 6 HP and a doubled void penalty waiting. You're falling past the keel. You turn around, hook a weeping-vine spire thirty feet above you, and get yanked back up. Your friends are screaming. Nobody scripted it.
3. **The exhale.** For three and a half hours a sound has gone in and never come out. You ring the eighth stroke, everything stops, and it breathes out. Then it gets dark, properly dark, for the first time, and there are stars.

### The biggest risk
**Act II turns into a 75-minute shopping list.** It's the longest act, it has six required islands and little threat, and a player who reads it as "fetch six blocks" will quit at 1:15.

Fixes, in order of leverage:
- Each required island has a **different verb**, so the activity changes every 12 minutes.
- **Toys arrive mid-act.** Cloudline at the start, diamond at the middle, Breath Jar near the end. The player's movement is visibly different in minute 100 from minute 40.
- **The Cough** is pinned to the third Offering, so a narrative jolt lands in the middle of the act regardless of island order.
- **Order is free**, and the Chart filling with colour gives a completionist pull.
- Measure it: if playtests put Act II over 85 minutes, cut to **any three of the four Offerings** (one comparison against a popcount) without touching anything else.

Runner-up risk: phase 3's rhythm ringing frustrates players with high ping or poor rhythm. Fix: the on-beat window is ±0.6 s, and it widens by 0.2 s after every ten missed strokes.

### Solo versus 2–4 players

| | Solo | 2–4 friends |
|---|---|---|
| Feel | Melancholy. Vess's lines feel addressed to you | A road trip that goes wrong |
| Act II | One route, island by island | Split up. "I found the black one, someone bring jars." Title cards fire for everybody, so discoveries are shared |
| The ritual | A lonely, heavy act | An argument about where to live, then everyone crowded round one bell going quiet at the same time |
| The Sleepless | Horror. You mine with your back to a wall | Comedy and tactics. One stares, one digs, someone blinks |
| Vess, phases 1–2 | Pattern mastery | Positioning. The scorer punishes clumping with Undertow and punishes spreading with Drop |
| Vess, phase 3 | Ring, dodge, ring | One ringer and up to three bodyguards who bait tornadoes and Gales away from the bell. The person who put the god to sleep will be talking about it for a week |
| Time | ~3:40 | ~3:00–3:15 |
