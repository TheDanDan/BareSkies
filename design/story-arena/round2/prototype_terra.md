# The Last Bell of the Held Sky

| Lineage | Adaptation |
|---|---|
| T1, S1 | A protective Guardian holds the world in an unchanging breath; the ending releases it compassionately. |
| S2 | A bell ritual, tether rescue and a boss parry turn that story into shared actions. |
| T2 | A bounded tether changes how players approach coasts and keels. |
| T3, T1 | Role alternatives, an atlas-like book and a preserved edit overlay make the journey seed-safe and protect builds. |

## 1. Title and logline

**The Last Bell of the Held Sky:** Cross a sky held motionless by a frightened guardian, ring fire back into the islands, and teach the wind to let them live again.

## 2. Premise and lore

When the world below failed, the Guardian lifted fragments into the air and held one impossibly long breath. Its vigilance stopped the fire beneath the islands as well as the disaster. The land survived, but nothing can change. A few human survivors left a field book explaining how to return warmth, but no one dared wake the Keeper.

The Guardian is a Breeze: a sentient weather system, protective rather than cruel. Its three lines are delivered in chat: “I kept you safe,” at the first offering; “You would wake the fire?” when the bell sounds; and “Then let us breathe,” after the fight. A short book in the starting inventory gives the journey, with three brief lore lines unlocked in shared chat when a role is collected. Its final page is offered again by using a plank on a crafting table; the plank is not consumed. No structure or NPC is needed at spawn. The tone is wistful and hopeful; the player changes a relationship rather than killing an evil god.

## 3. Acts and pacing: 3 hours 30 minutes

These are first-time solo targets including detours, inventory sorting, deaths and a retry, not a guaranteed completion time. Co-op can split material gathering but must reunite for the bell.

| Time | Goal and islands | Learning, feeling and set-piece |
|---|---|---|
| 0:00–0:35 | Forest: wood, stone, lapis, first tools; bridge to the nearest coast. | Read the book and see the first deep keel. The slow first crossing earns its view and teaches the forgiving but costly void return. |
| 0:35–1:15 | Collect iron and a Light signature from a white or gold island. Craft the tether. | A natural cave appears while digging; the first tether pull reaches a ledge that previously looked inaccessible. |
| 1:15–1:55 | Visit a Root island and Sky Ruins; recover living material and lodestone. Craft the bell and choose a refuge. | The landscape holds both life and memory. A night crossing under a Drifter's pressure makes the party protect its bridge. |
| 1:55–2:10 | Carry three offerings to the refuge and ring the bell. | After three slow tolls, every other familiar island turns strange; the chosen refuge stays green. |
| 2:10–2:55 | Visit two changed islands, defeat an Ember on each, then return toward the Ruins. | The same routes lead to unfamiliar fights. Choose whether to press deeper for optional diamonds or leave with the cinder already earned. |
| 2:55–3:30 | Prepare, summon and face the Guardian at the arch. | A move learned against a surface enemy interrupts the Guardian's final inhale. The sky warms and the islands continue in their changed form. |

Each act has a concrete next task; the target should be checked with first-time playtests. If a required crossing or ore search repeatedly takes more than ten minutes, improve guaranteed access and book hints before increasing rewards.

## 4. Progression and gear

**Seed contract.** Generate 9–11 islands including Forest, Sky Ruins, at least one Light type (Cloud Sea or Sunlit Highlands) and at least one Root type (World Tree or Cherry Grove). Remaining slots may use any eligible types and repeats. Select roles before generation with deterministic retries and a fixed fallback layout; guarantee a connected coast graph with 8–40-block gaps. Every role has at least eight harvestable signature blocks; common iron and coal are available in ordinary mineable strata on home and at least two other islands. The Ruins arch and its lodestone are always generated. The fallback is tested across seeds, not assumed from probability. No cave entrance or underground marker is added.

| Role | Signature and acquisition | Unlock and next gate |
|---|---|---|
| Home | Lapis ore drops lapis to a stone pick. | Sky offering, and the book explains the other roles. |
| Light | Pearlescent or ochre froglight drops itself with a stone pick. | Light offering and material for the tether. |
| Root | Flowering azalea leaves or spore blossom drops itself with any tool. | Root offering. |
| Memory | Ruins lodestone drops itself to an iron pick; extra lodestone blocks are generated in ordinary accessible stone. | Bell, the ritual instrument and later summon. |
| Any two changed islands | Ember enemies yield a repeatable cinder on death; kills set the island's bit. | When two different island bits are set, use the bell at the arch to summon. Cinders are optional trophies, not provenance-bearing keys. |
| Optional keels | Diamond ore drops diamond to an iron pick. | Faster tools and sword; never required for the ending. |

Wood pick obtains stone; stone pick obtains iron, lapis and Light; furnace-smelted iron makes the pick, sword and tether. The tether is a renamed fishing rod: use on a solid block within 20 blocks and clear line of sight to receive a short capped velocity toward it, stopping one block short, with a three-second cooldown. It does not require a projectile or rope simulation. It cannot cross every 40-block gap: build to a nearer point, use a higher coast, or take a neighbouring route. It changes the problem from only placing blocks to choosing a line and a landing. Test vanilla-client movement reconciliation and disable pulls into unloaded chunks.

When aimed at another consenting nearby player within the same range, the tether pulls that player toward the user instead; consent is enabled by the target sneaking. A falling teammate can hold sneak to request a Catch. Limit pull speed and require a clear ray; if not sneaking, nothing happens. Solo players retain the normal void recovery. No armor or hunger system is required. Death keeps inventory; void falls return the player high above their island with no fall damage and cost 3 HP, then 6, 12 and so on within a streak, which resets after two minutes.

Exploration hotbar: pick, sword, tether, blocks, ladders, logs, bell or offering, one resource, one empty slot; offhand holds blocks. A capped nine-slot chest at the refuge stores spare offerings. The server refuses a required pickup when there is no room and leaves its source intact; for an enemy reward, the progress bit is committed independently and no physical cinder is required. A clear action-bar message explains full inventory.

## 5. Recipes and resources

All named results use vanilla item models and server-recognized item components. Crafting consumes inputs. Shapes can be displayed in the book; alternate rows are separate recipe entries. Existing recipes for wood and stone tools, planks, crafting table, furnace, ladder, chest and torch remain.

| New recipe | Inputs → result |
|---|---|
| Iron pick | 3 iron ingots + 2 sticks → iron pick, vanilla shape |
| Iron sword | 2 iron ingots + 1 stick → iron sword, vanilla shape |
| Diamond pick | 3 diamonds + 2 sticks → diamond pick |
| Diamond sword | 2 diamonds + 1 stick → diamond sword |
| Tether | 2 iron ingots + 1 Light block + 1 stick → named fishing rod |
| Sky offering | 1 lapis + 1 plank → named blue dye |
| Light offering A | 1 pearlescent froglight + 1 plank → named yellow dye |
| Light offering B | 1 ochre froglight + 1 plank → same Light offering |
| Root offering A | 1 flowering azalea leaves + 1 plank → named green dye |
| Root offering B | 1 spore blossom + 1 plank → same Root offering |
| Bell | 1 lodestone + 3 iron ingots + 1 stick → named bell |

Eleven actual entries. Furnace: one iron ore yields one ingot; one coal fuels eight operations. Diamond ore drops one diamond. The bell and tether are reusable and can be recrafted from guaranteed surplus. Signatures and their drops must be added to the fixed item/block tables; no external assets are needed.

## 6. The three-toll ritual

Any island can be the refuge, including Ruins. Use each of the three offerings on the same natural stone block, then use the bell there. Chat names every accepted offering and warns before the last action: other islands will change, all their builds will remain as overlays but may be buried, and players will be moved. A second bell use within ten seconds starts the ceremony; otherwise nothing is consumed. No artificial surface marker points to a hidden location.

During the ceremony, three slow bell sounds alternate with rising smoke and cloud particles over ten seconds. Each toll is accompanied by a short line from the book. At the third, the Guardian asks its question, all players outside the refuge move to a checked safe surface position on it, and the screen receives a title and thunder sound. The refuge, including its blocks and buildings, remains exactly as it was. All other islands retain their silhouettes but their deterministic base surfaces become crimson, warped or soul-sand themed, with fungus trees. The server updates biome colours and streams changed chunks in bounded batches. Freeze affected interactions and hold relocated players safe until their nearby chunks are coherent.

**Edits:** retain the existing single coordinate overlay, including placed blocks, mined air, bridges, chests and container identities. The terrain base changes under it. This does not duplicate phase histories or spend thousands of edit slots; it can leave a build floating or surrounded by new natural blocks, which the warning states. Do not overwrite or delete chest contents. The 4,096 total edit limit still applies. The change is irreversible: this avoids a second editable phase and gives the refuge choice weight. The End is the existing arch encounter, not a third terrain phase or dimension. After victory the Nether islands remain playable.

Ritual state and offerings commit as a single durable transaction at the third toll, before showing transformed chunks. If the save fails, cancel, restore normal play, and consume nothing. Before commit the offerings remain in their players' inventory; reserve their slots during the ceremony and cancel if a participant disconnects. On restart before commit, no ceremony exists; after commit, reload the saved phase and refuge before sending chunks. Inventory, phase and story persistence need a common journal or equivalent atomic generation; this is a major engineering task, not a free bit flip.

## 7. Moment-to-moment play

A ten-minute slice has a visible coast to reach, a choice of route, a resource or fight, and a practical payoff. Bridges are permanent, cheap and safe when widened; the tether provides a faster but aimed approach and access to cliff faces. Neither supplies free blocks. On landing, the player can take surface signatures or dig for iron and diamond. Common ores are not locked behind finding a cave. Keels offer richer ore and more enemies as depth increases; a naturally hidden cave found through digging is a surprise rather than a GPS target. Torches aid reading dark shapes but do not affect spawning in this fully lit world.

Combat is about spacing and committing to a tell. A hit during a Drifter's windup staggers it once; the same rule later cancels the Guardian's inhale. Regenerate 1 HP every three seconds after eight seconds without damage, stopping upon damage, so recovery is possible without a food system. Night increases surface pressure without making the scene dark. Players can retreat to heal, build cover, or risk another vein; placing and removing their own blocks remains available in fights. Avoid spawning enemies inside blocks or within eight blocks of a respawn point.

## 8. Mobs and the Sky Guardian

Use at most eight hostile entities globally including the boss, with bounded projectiles and a reserved boss slot. Four models share simple local steering and fixed timers; there is no per-mob navigation map. At night surface spawn weight doubles; lower keels and caves have higher weight in either time of day.

| Enemy | Location and behavior | Tell and answer |
|---|---|---|
| Drifter, zombie | Green surfaces and night; approaches and shoves. | Raises arms for 0.8 s; step aside or hit to stagger. |
| Hush, skeleton | Keels and caves; fires one straight projectile, then pauses. | Rattles for 1.2 s; break line of sight or close during recovery. |
| Ember, magma cube | Any changed island, especially below surface; no splitting. | Smokes for 1 s before a short landing shock; back away then strike. One kill records that island. |
| Guardian, Breeze | Ruins arch after two island bits are set. | Boss patterns below. |

The arch sits in a generator-provided roughly 25-block-wide natural stone clearing with uneven boulders and a low rim. No new structure is stored. If the chosen refuge is Ruins, the arch stays unchanged and remains usable; the other eight or more islands can supply both Ember bits. Use the bell on the arch to summon after the two kills. A boss bar appears and a five-second sound warns all nearby players. The bell is retained. The player can retry indefinitely, even if the bell is lost, by crafting another. A failed summon due to a blocked spawn or full entity pool consumes nothing and gives a message; clear distant mobs to reserve the boss slot.

The Guardian has 160 HP solo plus 40 per additional participant within 40 blocks at summon, fixed for that attempt. It stays within the clearing, never destroys blocks, and takes ordinary sword damage. Each attack has a distinct sound and particle cue, followed by a two-second ground-level opening. Phase one runs above half health; phase two begins with a three-second pause and adds Inhale.

- **Gust:** a 1.5-second inward sound and particles point at the target, then a slow charge deals 3 HP and modest knockback. Sidestep or shelter behind a boulder.
- **Dive:** a 1.2-second rising whistle locks the target's position, then the Guardian dives for 5 HP. Move after the lock. If it hits the arch instead, it rests for four seconds; this rewards baiting without requiring it.
- **Inhale, phase two:** a 2.5-second rising sound and inward particles precede a 7 HP burst within six blocks. Leave the radius, shelter behind solid blocks, or hit the Guardian during the final 0.6 seconds to cancel the burst and stagger it for four seconds. The book explicitly recalls the Drifter lesson. It cannot immediately repeat Inhale.

A small integer scorer selects among available patterns using distance, clustering, previous attack and phase: five actions/features slots by eight signed weights, about 40 values. It cannot repeat any attack more than twice and uses hand-authored windup and recovery states; a PC simulation tunes timing for solo and groups. Damage, health and first-attempt win rate remain playtest targets, not demonstrated facts.

Death returns a player home with inventory. The fight continues while a participant remains within 48 blocks; if nobody remains for 30 seconds it resets. Returning players can rejoin. Healing between attacks is possible but damage interrupts it. Boss kit: sword, tether, stone, pick, ladders, bell, spare blocks, an optional diamond tool, and an empty slot; offhand more blocks. A group can bait the arch, protect a teammate preparing a parry, or rescue a consenting falling player; all these moves are optional for solo.

On victory the Breeze settles, the boss bar disappears, and the title reads “Then let us breathe.” A persistent victory bit warms the sky and unlocks a final field-book passage. A named bell trophy is offered only when there is space; the ending and victory do not depend on accepting an item. The refuge and transformed islands stay available for building.

## 9. Guidance without markers

The book gives explicit recipes and describes the visible islands: white cloud or gold upland for Light, pink grove or ancient tree for Root, and the stone arch for memory. It explains that iron is found by mining ordinary stone below surfaces and caves have no markers. On joining, a single shared status line names missing offerings, the need for two changed islands, or the arch. After 15 minutes without progress, repeat the current hint once. Holding the tether and looking at a visible island for two seconds may show its type name using island bounds, but never a cave, ore, or hidden direction; this optional feature is cut first under pressure. The story needs no generated map buffer or quest arrows.

## 10. Saved story state

Shared world progress; personal inventories and equipment remain per player. Exactly four packed story bytes, separate from the seed, existing island phase bytes, edits, inventories and container data:

| Byte | Bits |
|---|---|
| 0 | bit 0 ritual committed; bit 1 boss defeated; bits 2–4 first Sky, Light, Root discovery; bits 5–7 reserved. |
| 1 | refuge island index 0–10, 255 before ritual. |
| 2–3 | little-endian 11-bit mask of changed islands where an Ember was defeated; five bits reserved. |

Role assignment derives deterministically from the seed. Offerings and ceremony are ephemeral until the atomic commit; boss HP and timers reset on restart. Player inventories, chest contents and the journal are additional bounded persistence, not hidden inside the four-byte claim. Disconnecting during a ceremony cancels it before consumption. Boss victory and the kill mask must each be durably written before announcing success.

## 11. New server rules and costs

S/M/L describe estimated relative implementation and static RAM, not measured costs: S ≤2 KiB flash/256 B RAM, M ≤8 KiB/2 KiB, L ≤24 KiB/8 KiB. The conservative sum of these ceilings is roughly 128 KiB flash and 17 KiB RAM on top of the brief's ~105 KiB/~92 KiB baseline, but actual packet buffers, saves, stacks and linker output can exceed these estimates.

| Rule | Code / RAM | Main uncertainty |
|---|---|---|
| Deterministic role guarantees, signature supply, clearing and Nether generator | L / M | Placement fallback, generation CPU and visual chunk updates. |
| Drops, named components and eleven recipes | M / S | Vanilla item encoding and fixed content tables. |
| Furnace, bounded chests and persistent player inventory | L / L | Save size, flash wear and container identity; cap chests at 16 and players at four. |
| Book, status, hints and optional visible-island name | M / S | Fixed strings and packet support; cut island name if expensive. |
| Tether and optional Catch | M / S | Client reconciliation, collision and fixed-point movement. |
| Atomic ritual, relocation and edit overlay | L / M | Crash consistency across inventory, phases and world edits; streamed resend is bandwidth-heavy. |
| Mob pool, steering, attacks and regeneration | L / M | Server tick cost and bounded projectiles. |
| Boss state machine, scorer, bar and ending | M / M | Simulation and on-device tuning; no stored arena. |

Before shipping, test deterministic seeds and fallback, full hotbars, all refuge choices, edit and chest preservation, crashes at every transaction stage, disconnected players, four simultaneous clients and peak chunk-stream RAM. Measure firmware flash and RAM on the actual target. If over budget, cut optional island identification and player Catch first; preserve the ritual, terrain edits, core tether, boss and solo route.

## 12. Fun check

The three peaks are a first tether pull onto a hanging ledge; the third toll as the party watches a familiar horizon turn red around their refuge; and the final-second hit that interrupts the Guardian's breath using a skill first learned against a Drifter.

The main frustration risk is repeated long bridging and inventory shuffling. The tether arrives after the first Light visit, every mandatory offering costs one item, the book names roles, the generator guarantees supply, and bridges survive the ritual. Playtest first-time time-to-cross and time-to-find-iron separately; adjust the layout and ore supply if either dominates an act. The second risk is a boss wall: readable tells, safe retry, passive recovery and a ground-level opening give solo players a way to learn without grinding.

A solo player chooses a safe route, uses cover, and learns to bait and parry. Two players can gather different roles, then regroup for the ceremony; one can bait while the other attacks. Three or four can guard a builder, coordinate the bell and rescue consenting teammates with the tether. Shared bits mean everyone sees the same phase and ending; the solo path requires no second player and no timed simultaneous action.

