# The Atlas of the Last Ascent

**Logline:** Reconstruct a lost civilisation's scattered sky atlas, turn its failing anchor inside out, and persuade the wind guarding its empty home to let the islands rise again.

## Premise and lore

The islands are fragments of an ancient plateau held aloft by a lattice of resonant stone. Its builders, the Cartographers, separated the land to slow the lattice's decay and distributed an atlas so one lost book could not erase the instructions. They departed below the clouds. The Sky Guardian is a Breeze-shaped maintenance intelligence, still holding the lattice in its last safe configuration; it mistakes anyone changing the anchor for a threat. The Turning reverses the lattice's flow, bringing heat and buried materials to the other islands while the anchor stays unchanged. Tone: lonely, curious, ultimately hopeful.

Four short vanilla written books, reissued from accessible surface landmarks if lost, tell the story:

- Home, *The First Leaf*: “We cut the land into rafts so the stone could breathe. Follow the coasts; the ledger begins where the clouds touch the shore.”
- Shore, *A Surveyor's Note*: “The three witnesses do not agree on the colour of the stone. They agree on its song: water, growth, and fire.”
- Anchor, *The Turning*: “Offer the three witnesses to the lodestone. Stand within the ring when the low note sounds. The land under your feet will be spared.”
- Changed island, *The Last Correction*: “We left. It did not. Do not break the keeper; give it the sound of an open sky.”

## Acts: 3 hours 30 minutes

| Time | Goal and islands | Discovery, emotion and set-piece |
|---|---|---|
| 0:00–0:40 | Gather wood, make tools, read home book, cross to a neighbouring coast for the shore record. | The landscape is a broken document. Curiosity replaces isolation; the first bridge reveals an island's deep underside. |
| 0:40–1:35 | Visit separate wet and living witness islands, mine iron, make a survey lens. | The Cartographers separated the land deliberately. Dig into a keel, find an unmarked cave and climb out with ore. |
| 1:35–2:20 | Visit hot witness and anchor, prepare and perform the Turning. | The atlas instructs change. Three notes sound; familiar silhouettes return in strange colours. |
| 2:20–3:30 | Explore two changed islands for echoes, make the chord, return to the anchor and fight. | The final record reveals departure, not annihilation. A wind-torn fight ends in a quiet dawn. |

Books are easy to notice at surface landmarks. Caves offer resources and shortcuts, never the only mandatory clue.

## Progression and seed contract

Guarantee Forest plus four distinct non-home islands assigned wet, living, hot and anchor roles. Reserve compatible types before drawing remaining islands. Verify all islands connect through coast gaps of at most 40 blocks. Each other island offers common ore, building material or optional signature resources.

| Role | Eligible type and signature | Unlock and gate |
|---|---|---|
| Home | Forest: lapis ore | Lapis makes the survey lens. |
| Wet | Sky Meadow: sponge; Ice Spikes: blue ice | Mine signature for a named prismarine shard, the water witness. |
| Living | Cherry Grove: spore blossom; World Tree: flowering azalea leaves; Mushroom Fields: shroomlight; Lush Caves: cave vines | Mine signature for named green dye, the life witness. |
| Hot | Ember Isle: magma; Badlands: gold ore | Mine signature for named blaze powder, the heat witness. |
| Anchor | Sky Ruins: lodestone; Sunlit Highlands: ochre froglight | A generated lodestone at the arch or circle and the Turning book. Highlands receives a lodestone at its circle. |
| Changed islands | Any two distinct non-anchor islands | Mine one named amethyst echo shard from each to make the chord. |
| Anchor | Unchanged lodestone | Use chord to summon the Guardian and finish. |

Witnesses are special role- and phase-keyed drops with item components distinguishing them from ordinary items. Generate several accessible signature clusters per role island and more in its keel. Living signatures drop witnesses reliably without shears or leaf-decay randomness. The shore book names the actual generated witness islands, for example “Water: the Meadow; Life: the World Tree; Heat: the Badlands.”

**Gear ladder:** wood pick obtains stone; stone pick mines coal, copper, lapis and witnesses; iron pick mines gold, diamond and echo deposits. The furnace turns ore into ingots. Iron sword and pick suffice to finish; diamond tools are optional upgrades. The survey lens produces a coarse home-centred vanilla map of island silhouettes and player position, without quest pins. Ladders and player-built bridges provide traversal, including crouch-placing at edges.

A nine-slot expedition carries pick, sword, building blocks, ladders, map, two resource stacks, witness stack and one free slot; the map can move to offhand. Nine-slot chests allow caching. Implement real chest storage and furnace processing before relying on them: both are currently decorative. Add health regeneration of 1 HP per 8 seconds after 10 seconds without damage, capped at full.

## Recipes

Existing planks, sticks, wood/stone tools, table, chest, ladder, furnace and torch recipes remain. New recipes:

1. Iron ingot: smelt 1 iron ore with fuel; one coal smelts 8 items, one log smelts 1.
2. Gold ingot: smelt 1 gold ore using the same fuel rule.
3. Iron pickaxe: 3 iron ingots across top, 2 sticks vertically below centre.
4. Iron sword: 2 iron ingots vertically above 1 stick.
5. Iron axe: 3 iron ingots in an upper corner L, 2 sticks vertically below its inner top square.
6. Diamond pickaxe: 3 diamonds across top, 2 sticks vertically below centre.
7. Diamond sword: 2 diamonds vertically above 1 stick.
8. Paper: 3 sugar cane horizontally yields 3 paper. Generate cane on home and wet islands.
9. Survey lens: 1 lapis, 1 iron ingot and 1 paper, shapeless; yields a named filled map.
10. Open-sky chord: 2 echo shards from different islands and 1 iron ingot, shapeless; yields a named amethyst shard. Reject same-island pairs with an action-bar hint.

The ritual is an interaction, not a recipe. Gold and diamond are optional rewards.

## The Turning

At the guaranteed anchor, right-click its lodestone with each witness, in any order. Consume one per offer; water, leaf or ember particles pulse. Accepted offerings persist across disconnects. Interaction text names missing witnesses. Once all are offered, stand within three blocks and hold use on the lodestone for three seconds. Moving away cancels the hold without losing offerings.

A low bell sounds three times. Particles spiral upward, the title **THE SKY TURNS** appears, and distant terrain is resent with altered fog and grass colours. The anchor remains exactly as it was, builds included. Every other island keeps its silhouette but its generated surface becomes crimson nylium and fungus, warped nylium and fungus, or soul sand and basalt, selected by deterministic island hash. Echo deposits and stronger mobs appear. The ritual is irreversible for this playthrough. There is no third End phase; the final encounter is on the anchor.

**Preserve all edits as an overlay**, including air edits, blocks, excavations and bridges. Natural support under a build may change, so the book warns players to check foundations. No mass block writes occur; the 4,096-change limit remains.

Before committing, move connected players outside the anchor to a safe generated landing patch there, retaining health and inventory. If edits obstruct it, search a bounded radius; if no safe location exists, delay and explain. Save all island phase bytes and ritual state atomically in a journal; on failure leave the old world intact. Then invalidate and resend affected chunks in bounded batches. Freeze movement and damage until nearby safe chunks load; reconnecting players use the anchor safe spawn. A pre-activation message explains the change and preserved edits.

## Moment-to-moment play

A player chooses between a direct bridge and an existing island chain, arrives with limited carrying space, and reads the coast against the atlas. Upper layers supply building material and common ores; richer iron and optional diamond lie deeper. A keel descent is a gamble: build a ladder, hear a mob, choose whether the next deposit justifies the return climb. Caves are found only by digging and contain richer ore, not exclusive quest keys. Bridges and caches remain useful later.

Enemies telegraph and pause after committed moves. Bright nights remain bright but increase spawn attempts. Existing void falls retain inventory and cost 3, 6, then 12 HP within a streak, resetting after two minutes. Death returns players home with inventory. Add persistent inventories across reconnects: current disconnect-clears-inventory behaviour undermines a long session. Store each player's nine slots and offhand separately from shared story state.

## Mobs and Guardian

Cap hostiles at eight including the boss, at most two near a solo player. Spawn on solid ground at least 12 blocks from any player, more often at night and below the island surface. Use bounded attempts, integer local steering and distant despawning.

- **Drifter, Zombie model:** Forest and living islands. Raises arms for 0.7 seconds, then lunges. Sidestep or strike during recovery.
- **Ridge Archer, Skeleton model:** Dry and hot islands and deep strata. Draws for one second before a slow projectile; cover counters it.
- **Cinder, Blaze model:** Changed islands. Glows and rattles for one second, then fires a three-shot spread. Stays near ground and rests within sword reach.
- **Gustling, Breeze model:** Highlands and changed keels, rare. Puffs for 0.8 seconds, then emits a lateral gust; brace against blocks.

Normal melee hits deal about 3 HP, ranged hits 2, gusts 1 plus limited push. Gust immunity lasts 1.5 seconds to prevent chain knockback. Models, particles and sounds are vanilla; the server calculates movement and damage.

**Arena and summoning:** The generated anchor circle offers a roughly 25-block-wide combat space with low boulders. Right-click the lodestone with a chord. Consume it only after reserving a boss entity and verifying a safe spawn; save an unlocked flag so retries need no new chord. Never delete player blocks. Show a boss bar nearby. If everyone leaves, dies or disconnects, reset after 30 seconds; the lodestone can summon it again.

The Guardian has 120 HP solo, 160 for two, 190 for three and 220 for four, fixed at summon based on nearby participants. Late arrivals can help. Its moves never destroy blocks. It stays inside the arena and returns to melee reach after hops. A small integer weighted scorer uses distance, previous move and health, with around 40 tuning numbers; it cannot choose the same move three times consecutively.

1. **Measure, 100–61% HP:** Sweeping gust shows cloud particles and a rising whistle for 1.2 seconds, then pushes along a narrow line for 3 HP. Step sideways or shelter behind a boulder. The Guardian pauses in reach for 1.5 seconds. A close wind tap has a 0.7-second tell and deals 2 HP.
2. **Test, 60–26%:** Adds falling ring: particles contract for 1.5 seconds; the outer annulus deals 4 HP, while the central three-block radius is safe. Run in or retreat beyond the ring. It rests for two seconds. Moves never overlap.
3. **Release, 25–0%:** Adds three notes: three floor puffs appear sequentially over 2.4 seconds, each followed 0.8 seconds later by a 2 HP burst. Walk between them; the Guardian lands for three seconds.

Tune in a PC simulation and solo playtests for a 3–5 minute fight with iron sword, 20 HP and no armour slots. Loadout: iron sword, pick, blocks, ladders and map in offhand, with chord before summoning and free slots for loot. Passive recovery requires ten seconds disengaged, so boulders offer a reset without trivializing the encounter.

On defeat the Guardian dissolves into rising particles; **THE WAY IS OPEN** appears. The lodestone reissues a *Last Leaf* book: “There was no last battle. We walked down through the clouds. Thank you for keeping the light.” It also provides a named decorative compass if inventory has space. The changed world remains playable.

## Guidance without markers

The home leaf suggests surveying coasts. The lens map shows deterministic island footprints and player position, with no quest pin, cave marker or underground data. The shore book names the seed's actual witness islands; comparing silhouettes against the horizon becomes navigation. The anchor arch or stone circle supplies a distinct destination.

The Turning book explains the exact action and spared island. Afterward, the lodestone says “The keeper needs echoes from two different islands.” Small echo deposits occur visibly on changed surfaces as well as in keels; shard lore names their source. A close-range sound rewards finding one without pointing from afar. Books are repeatable, and the lodestone reports missing offerings or boss readiness without printing a route. Hidden caves have no surface markers or mandatory story objects.

## Persistent state

Progress is shared per world. Reserve ten bytes in addition to seed, existing island phase bytes and edit table:

| Bytes | Meaning |
|---|---|
| 0 | Bits 0–2: water, life and heat offered; bit 3: Turning committed; bit 4: chord accepted and boss unlocked; bit 5: Guardian defeated; bits 6–7 reserved. |
| 1–4 | Wet, living, hot and anchor island indices, one byte each. |
| 5–9 | Reserved for version and migration, initialized to zero. |

Echo provenance lives on each item. Commit each offering and item removal atomically or restore it on failure. Boss health, current move and ritual hold are transient; interruption resets the encounter. Defeat and reward unlock commit atomically. Phase bytes commit with byte 0; journal recovery chooses the last complete transaction. Player inventories and chest contents are separately bounded persistent storage, not story flags.

## New server rules and costs

| Rule | Code / RAM | Notes |
|---|---|---|
| Role guarantees, witness clusters, landmarks and books | M / S | Deterministic generation and shared text; no stored structures. |
| Vanilla map rendering and seed-specific text | L / M | Generate a shared map in a reusable buffer; measure packets and peak RAM. |
| Named drops, recipes and shard provenance | M / S | Fixed tags and tables; no per-block metadata. |
| Chest persistence, furnace and persistent player inventory | L / M | Bounded slots and journal. Set a fixed chest count and reject new storage before exceeding it; measure flash writes. |
| Regeneration and iron/diamond combat | S / S | Per-player timers and existing item tables. |
| Ritual transaction, safe teleport, terrain remap and chunk resend | L / M | Major risk: test power loss and bounded streaming; reuse chunk buffers. |
| Four mob behaviours and spawning | L / M | Fixed entity pool, integer steering and timers. |
| Guardian scorer, attacks and boss bar | L / S | One boss state, fixed-point tuning and bounded particles. |
| Save migration and journal | M / S | Test crash points and edit overlay. |

Target 30–50 blocks, 50–70 items and roughly 25 total recipes including existing ones. These are targets, not measured results. Verify flash below 256 KB and static RAM below 140 KB on the Pico. If the shared map buffer or mobs do not fit, simplify map detail and reduce ambient mobs first.

## Fun check

1. The first bridge reveals an island's underside; a dug tunnel breaks into an unmarked cave. The discovery belongs to the player.
2. The Turning makes known landmarks reappear in unfamiliar colours while player bridges and the anchor survive.
3. The player learns the three-note pattern, crosses into the safe centre and hears the keeper's story resolve as a farewell.

The biggest boredom risk is searching an enormous island or grinding a mandatory ingredient. Place multiple accessible witness deposits, name role islands in a repeatable book and make iron sufficient. The biggest frustration risk is a phase change stranding players or harming builds: preserve edits, teleport safely, explain the effect and test interruption.

Two to four players can survey different coasts, share discoveries, build bridges toward each other and cache supplies. One set of offerings suffices for the shared world. In combat one player baits a gust while another attacks during recovery. Solo players can complete every action without synchronized interactions or rare gear.

