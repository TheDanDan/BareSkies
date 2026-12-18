# The Keeper Who Held Its Breath

**Logline:** Cross a broken sky, unmake the lullaby that keeps it suspended, and teach its lonely guardian that a living world can survive change.

## Premise

Long ago the world below was dying. Its guardian, a wind given the shape of a Breeze, tore thirteen fragments free and held them aloft on one long breath. It also trapped the world's last fire beneath the islands: fire could destroy the refuge, but without it the land cannot renew itself. Generations later the islands are beautiful, sterile remnants. The Guardian mistakes stillness for protection. The ritual returns the fire to the sky; the final fight persuades the Guardian to let the world breathe.

The tone is wistful and hopeful, not a revelation that the guardian is evil. A short, weathered book recovered at home tells the first half. Three one-line discoveries, delivered through item lore and shared chat when a role resource is first collected, complete it. The Guardian speaks only three lines through titles/chat: “I kept you safe,” “You would let the fire in?” and, on victory, “Then let us breathe.” No cutscene, NPC, texture pack or audio asset is required.

## Journey: 3 hours 30 minutes

These are first-time solo targets, including one or two deaths and ordinary crafting. Friends can split tasks but the shared gates still require the group to travel. A short recovery is included in each combat segment.

| Time | Goal and island visits | Learning, emotion and set-piece |
|---|---|---|
| 0:00–0:30 | Gather wood and stone on Forest, make a table, pick and bridge blocks. Find the book in the starting inventory; mine home lapis for the first clue. | The islands are pieces of a refuge, not ruins to rebuild. The first 8–20 block crossing is a small triumph. |
| 0:30–1:15 | Visit a guaranteed Light island, then a guaranteed Root island; collect one signature from each and iron from their keels. Craft iron tools and two Keepsakes. | The Guardian took light and life with it. The first blind dig opens a cave with a dangerous mob and a rich iron seam; no surface mark gives it away. |
| 1:15–1:55 | Visit Sky Ruins for its lodestone and the arch, and another island for diamond. Make a diamond pick and the Breath Key; bring the three Keepsakes to the chosen refuge island. | The arch once released the trapped fire. A crossing under night pressure and the first view of the arch give the trip shape. |
| 1:55–2:10 | Perform the ritual on the chosen island. | Safety has a cost. The other islands darken in stages, fungus appears, and the arch becomes a way to reach the Guardian. |
| 2:10–2:55 | Revisit at least two changed islands, fight for two Cinders, craft the Wind Bell. Restock and build a route to the arch. | The same landscape is newly dangerous, but familiar paths still matter. A descent into a crimson keel for the second Cinder is the test. |
| 2:55–3:30 | Ring the Bell at the arch, fight the Guardian, and return to the refuge. | The fight is a conversation in movement. After victory the sky brightens and the islands remain changed: the world has a future rather than a reset button. |

## Progression and seed contract

Generate 9–11 islands including **Forest, Sky Ruins, at least one Light island and at least one Root island**. Light is Cloud Sea or Sunlit Highlands; Root is World Tree or Cherry Grove. Pick the remaining types freely, including repeats. Assign roles before generating terrain; preserve the visibility and coast-gap constraints. Every non-home island has coal, iron and diamond at stated depths, with sufficient exposed stone and hidden caves to locate them; home has coal and iron. Ruins is always reachable through the island adjacency graph. At least two non-refuge islands remain after the ritual, each able to yield a Cinder. These are generator guarantees, not a search for a lucky seed.

| Role | Signature and acquisition | Unlock and gate |
|---|---|---|
| Home | Lapis ore drops lapis with a stone pick or better; one visible in ordinary stone strata, not a cave marker. | Lapis makes the blue Keepsake and introduces the lost sky. |
| Light | Pearlescent or ochre froglight, mined with stone pick, drops itself. | Either makes a Light Keepsake. |
| Root | Flowering azalea leaves or spore blossom, mined with any tool, drops itself. | Either makes a Root Keepsake. |
| Ruins | Lodestone, mined with iron pick, drops itself. The single generated arch remains the landmark. | Lodestone and diamond make the Breath Key. |
| Other islands | Common ores and local blocks. | Iron opens lodestone; diamond pick opens the key recipe and gives an efficient combat weapon. Optional signatures are useful as building material and trophies, not mandatory extra item types. |
| Changed islands | First Cinder mob kill on each distinct changed island yields a Cinder, with guaranteed hotbar delivery. | Two Cinders plus the Key make the Wind Bell. Ring it at the Ruins arch to challenge the boss. |

The Keepsakes are renamed vanilla items distinguished by components and fixed server IDs. They stack only with the same kind. The first role pickup produces the corresponding story line; crafting the keepsakes is tangible preparation, not a separate quest menu. The Breath Key is a renamed compass; the Bell is a renamed bell item. Vanilla item models and names are sufficient. No custom physics item is necessary.

**Gear ladder:** wooden pick mines stone and coal; stone pick mines iron, lapis and Light; iron pick mines gold, lodestone and diamond; diamond pick mines all of these faster. Wooden, stone, iron and diamond swords provide successively higher damage. Add iron and diamond pick/sword recipes below; no durability means an upgrade is a permanent investment. There are no armor slots or hunger mechanics. Bridging uses plentiful planks or stone; ladders and water placed at the shore make return routes. A death keeps inventory and the existing escalating void penalty remains. Avoid a grapple or wearable boots: each would add a large new movement and synchronization surface for a modest benefit.

A practical exploration hotbar is pick, sword, 64 bridge blocks, logs, torches, food-free spare blocks, Light/Root resource, quest item, ladder; the offhand holds another block stack. A 9-slot chest at the refuge stores keepsakes and surplus. Progression pickups never silently vanish when full: reserve a pending reward per player until an inventory slot opens, and tell them why. Ordinary drops retain existing rules with a prominent full-hotbar warning. Persistent player inventory across disconnect is a prerequisite, not a story flag.

## Recipes and acquisition

All recipes use a crafting table unless marked 2×2. Ingredients are consumed. Alternate inputs in one row are one logical recipe each. Existing plank, stick, table, wooden/stone tools, furnace, torch, ladder and chest recipes remain.

| New recipe | Inputs → output |
|---|---|
| Iron pick | 3 iron ingots + 2 sticks → iron pick, vanilla pick shape |
| Iron sword | 2 iron ingots + stick → iron sword, vanilla sword shape |
| Diamond pick | 3 diamonds + 2 sticks → diamond pick |
| Diamond sword | 2 diamonds + stick → diamond sword |
| Sky Keepsake | 1 lapis + 1 plank → Sky Keepsake, 2×2 |
| Light Keepsake | 1 pearlescent **or** ochre froglight + 1 plank → Light Keepsake, 2×2 |
| Root Keepsake | 1 flowering azalea leaves **or** spore blossom + 1 plank → Root Keepsake, 2×2 |
| Breath Key | 1 lodestone + 1 diamond + 1 iron ingot → Breath Key |
| Wind Bell | Breath Key + 2 Cinders → Wind Bell |

Nine logical recipes, eleven if alternates are separate table entries. Furnace smelting must be implemented: one iron ore plus one coal as fuel yields one ingot, with a visible progress indicator; coal has eight operations of fuel. Diamond ore drops one diamond with iron pick or better. Cinders are renamed blaze powder awarded on the first eligible kill per changed island, not an extra recipe. The Bell is reusable so death or a full inventory cannot permanently lock a world. If lost, a completed ritual allows a replacement using the same recipe; Cinders can be obtained again by killing the same eligible mobs, with the distinct-island requirement enforced at Bell crafting through the world bitmask, not through item provenance.

## The unbinding ritual

Choose any island as refuge by placing the three different Keepsakes, each as an item used on a natural stone block within six blocks of the player, then using the Breath Key on that same block. The first three uses consume the items and set three temporary world bits tied to the chosen island; chat names each offering. The fourth action requires all three and a live Key in hand. Key is retained. A 10-second visible countdown of rising smoke, low wind and a deep bell gives everyone time to step back; right-clicking the stone again cancels and returns the offerings, with overflow held pending. Only one ritual can be active. No generated altar or artificial surface marker is required.

At completion freeze interactions, move every player outside the refuge to a safe generated surface position on the refuge, preserving inventory and health; notify them first. Commit the selected refuge ID, phase bytes and ritual flag as one durable transaction before showing the new world. On save failure abort and retain offerings, with no partial transformation. Fade with particles, thunder and title “The fire returns”; update biome sky colours and resend affected chunks, throttled to existing streaming budget. The refuge keeps its terrain and all builds exactly. Every other island switches its deterministic base generator to a Nether interpretation of its own shape: crimson, warped or soul-sand palette selected by seed, with fungus trees. Its saved player edits remain overlaid at identical coordinates, including bridges and chests; if an edit would float after terrain changes, it still remains. This protects work and avoids deletion, though a build may be partly buried. Tell players before confirmation that other islands' surroundings will change and that they will be moved.

The change is **irreversible**: the story's turning point has weight, and keeping two entire editable phase histories would complicate persistence. The refuge is the player's permanent place in the old sky. The End is a boss encounter at the existing arch, not a third terrain phase or a separate dimension. After victory, the changed islands remain explorable and building continues.

## Moment-to-moment play

Every ten minutes should contain a choice: spend blocks crossing or detour to a closer coast; dig an iron-rich keel or return with what is already safe; make a sword now or save iron for a pick; fight an enemy for a shortcut or build a protected stair around it. Islands provide local wood, stone and distinctive building materials even when their signature is not a gate. The player sees neighbouring coasts and can build a generous two-block-wide bridge, using island stone to refill. Void returns preserve equipment but repeated falls quickly cost health; two minutes of safe work resets the streak.

Keels hold higher ore density and increased enemy pressure with depth, so ladders and a short lit tunnel are useful investments. Hidden caves are generated underground with no surface markers: digging toward deeper ore is the discovery mechanism. Torches aid the player in reading space, not mob suppression, since the world is fully lit. Limit enemy spawns to valid ground away from the immediate spawn point and outside a small safe radius around a player's respawn. Never spawn inside blocks or directly behind a player. Provide enough common ores in accessible strata that a player can recover without finding a particular cave.

## Enemies and Guardian

Use four vanilla models, with shared navigation and a small attack state enum. Maximum eight hostile entities globally including the boss; reserve one boss slot and despawn distant non-boss enemies. Day surface has sparse encounters; night roughly doubles the surface spawn rate. Caves and lower keels use a higher rate regardless of time. A 2-second initial cue gives a newly visible enemy room to be understood.

| Model | Where | Behaviour and counter |
|---|---|---|
| Zombie, “Drifter” | Forest and green islands, day/night | Approaches slowly, pauses 0.7 s before a melee swing. Sidestep or strike during its pause. |
| Skeleton, “Hush” | All keels and caves | Rattles and draws for 1.2 s before a straight projectile. Break line of sight behind stone; it repositions only after shooting. |
| Magma Cube, “Cinder” | Any changed island, especially lower strata | Swells and emits smoke for 1 s before a short hop and landing shock within two blocks. Back away then strike; no splitting. First kill on an island sets its bit and grants a Cinder; later kills can grant replacements. |
| Breeze, Sky Guardian | Ruins arch, summoned only | The wind itself, using the patterns below. |

The arch's immediate generated ground is widened into a roughly 25-block natural stone clearing, with a low continuous rim and a few uneven boulders generated from the seed. It is not a new structure; player edits remain. Using the Wind Bell on the arch starts a five-second warning and spawns the Guardian if all living participants are within 40 blocks. One shared boss health bar; health 160 solo plus 40 per additional nearby participant at summon, fixed for the attempt. Death returns players home with inventory; the boss resets only after all participants are dead or outside 80 blocks for 30 seconds. A respawned player can return while another remains. A failed summon retains the Bell.

At 100–51% health it chooses **Gust** or **Sweep**. Gust: inhale sound and particles point at a player for 1.5 s, then a slow visible projectile deals 3 HP and modest knockback; move sideways or shelter behind a boulder. Sweep: the Guardian circles low with a 2-second wind-up and travels across a visible straight lane, dealing 4 HP; step off the lane. At 50% it pauses for 3 seconds, says “You would let the fire in?”, then adds **Updraft**: a 2-second spiral of particles marks a 4-block radius around its target; leave the circle before it lifts and drops players. A landed hit costs 3 HP; existing gentle fall rules apply. After each attack it rests on the ground for 2 seconds, vulnerable to melee. It cannot target players outside the arena through blocks. Use integer timers and a weighted scorer over distance, previous attack and player position; prevent repeating the same attack more than twice. No unavoidable damage, terrain destruction or void-directed knockback. The rim helps, and a void recovery follows existing rules.

A typical boss hotbar: diamond sword, pick, 64 stone, 32 planks, torches, ladders, Wind Bell, spare blocks, empty reward slot; offhand stone. No consumable healing is assumed: health replenishes on the existing death/respawn loop, and the fight is tuned for a full-health solo player to survive several clearly signalled hits. On victory the boss disappears in a burst of white particles; a persistent victory flag changes the sky to a warmer colour and delivers the final line and a renamed lodestone trophy to a pending reward slot. The book gains a final lore page via a replacement item if practical; the chat ending is authoritative even if the book was lost.

## Guidance without arrows

The starting book contains a small prose itinerary: “Take a blue fragment from home; seek a light above white or golden ground, a living branch among pink or ancient boughs, and the stone that remembers north beneath the arch.” It names the three Keepsakes and the Key recipes. First role pickups add one shared chat clue each. After the ritual, a title says “Find fire on two changed islands; carry it to the arch.” The book describes how to repeat the ritual offering sequence and summon the Guardian. On joining, a compact status line reports the current act and missing role names, never coordinates. Players use the visible silhouettes and the unique arch for navigation. No cave markers, compass targets or required map rendering. A lost book can be recreated by using one plank on a crafting table; this interaction returns a replacement book and consumes no plank, avoiding a progression lock.

## Saved state and resource budget

World story state uses **8 bytes**, excluding the existing per-island phase array and seed: byte 0 bit 0 ritual complete, bit 1 Guardian defeated, bits 2–4 three offering bits, bits 5–7 first-discovery bits; byte 1 refuge island ID (0–10, 255 unset); bytes 2–3 Cinder island mask (11 bits); byte 4 pending ritual island ID (255 unset); bytes 5–7 reserved. While a ritual is pending, its stone position is not saved: cancel and refund offerings before a normal shutdown, and on crash recovery refund them through a shared pending-offerings chest interface at refuge/spawn based on the three saved bits. Commit each offering bit with consumption; implement the operation transactionally. Reward delivery and player inventory persistence are player-save data, separately budgeted, not world story state. A defeated boss need not persist its HP; restart resets an active attempt. Phase changes, refuge selection and ritual completion commit atomically with the edit overlay and durable save generation.

Estimated **incremental** costs are rough engineering budgets, not measurements. S: ≤2 KiB flash / ≤256 B static RAM; M: ≤8 KiB / ≤2 KiB; L: ≤24 KiB / ≤8 KiB. Multiple entries may share code; sums below conservatively count their upper bounds.

| New server rule | Code / RAM | Scope |
|---|---|---|
| Seed role guarantees, ore placement, changed palettes and clearing | L / M | Deterministic on-demand generation; no stored structures. |
| Pick tiers, drops, recipes and furnace | M / M | Fixed tables and one small furnace state per active furnace; cap active furnaces at four. |
| Nine-slot chest and persistent player inventories | L / L | Bounded storage, four players and capped chests; save with existing edit records. Disconnect must not erase progress. |
| Book, item components, clues and status | M / S | Fixed strings and per-world bits; no map database. |
| Ritual transaction, teleport, chunk resend and crash recovery | L / M | Existing phase and streaming facilities reused; atomic save is the high-risk work. |
| Four mob models, navigation and attack timers | L / M | Eight total entities, shared fixed-size pool; no per-mob path maps. |
| Guardian scorer, encounter and boss bar | M / M | Approximately 40 integer weights, PC simulation for tuning, no floating point. |
| Guaranteed rewards and overflow | M / M | Fixed one pending stack per player plus shared recovery slots; deny further progression pickup until claimed. |

Upper-bound sum is about 112 KiB flash and 22 KiB static RAM, putting the brief's approximately 105 KiB / 92 KiB baseline at approximately 217 KiB / 114 KiB, below 256 KiB / 140 KiB. This is provisional: packet buffers, save serialization, chest capacity and generated terrain CPU must be measured on hardware; reduce caps or scope if they exceed budget. A full phase resend is bandwidth-heavy and must be spread across ticks, with interaction frozen until each player's nearby chunks are coherent. No assumption that existing decorative chests or furnaces already work.

## Fun check

The three peak moments are the first hand-built bridge across open sky, digging into a perilous unseen cave for the iron that makes the arch reachable, and watching familiar islands become strange as the refuge stays green. The final fight pays off the myth by making the Guardian's fear legible in its attacks and its surrender.

The greatest frustration risk is a player spending an hour searching for a missing signature or losing a unique item to a full hotbar. Guaranteed roles, a written description of their visible island silhouettes, guaranteed critical delivery, replacement paths and shared progress address that; validate target times across seeds and adjust role placement and ore density if the median first-time run exceeds four hours.

Two to four players can bridge toward different coasts, carry complementary tools and fight as a team, then choose the refuge together. The ritual and boss are world-shared, not per-player; the group should announce before committing the irreversible change. Cinder island bits prevent one player farming a single easy island for everyone, while any player can deliver the Bell. Solo gets the same gates with no simultaneous switches, and boss health scales only at the start of an attempt.
