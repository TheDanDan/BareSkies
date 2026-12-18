# The Long Way Up

**Logline:** Cross a broken sky on hand-built bridges, stolen currents and a tether, then turn the world inside out to persuade its frightened keeper to let it fly free.

## Premise & lore

The islands are fragments of a single land held aloft by the Breath: a circulation of air through roots, stone and cloud. The Sky Guardian, a Breeze-shaped ancient steward, has kept that circulation going for centuries by pulling it tight around the islands. It is not malicious; it is exhausted and has mistaken stillness for safety. The undersides are growing heavy. The ritual turns the circulation inside out, exposing the hot roots of the sky so players can release the pressure and reach the Guardian. The unchanged island is the anchor holding the living world in memory.

The tone is adventurous and a little wistful, with an uplifting ending. There is no required cutscene or NPC dialogue. A craftable field book has four short pages, unlocked as world events occur; its text is also sent once in chat. Example: “A bridge is a promise to the next shore.” After the ritual: “The wind did not burn the world. It showed us its roots.” On victory: “Let it move.” Vanilla named items, action-bar hints, sounds and titles carry the rest. Each player can recraft the book; no one can permanently lose the instructions.

## Four acts: 3 hours 30 minutes

| Time | Goal and route | Learning, emotional beat and set-piece |
|---|---|---|
| 0:00–0:40 | Forest: make wood and stone tools, gather lapis, craft a field book and bridge kit. Cross to the guaranteed Cloud Sea. | Learn that falling costs health but returns your possessions; a long, deliberately placed first bridge makes reaching a white shore feel earned. Collect a cloud core from froglight and learn a safe route home. |
| 0:40–1:30 | Cloud Sea, then the guaranteed Sky Ruins; optionally visit nearby ordinary islands for iron, foodless healing supplies and scenery. Build a sail and then a tether. | The sail makes a high launch over a gap possible, but landing still takes aim. At the arch, mine lodestone, craft the tether, and swing or pull onto a hanging underside ledge. The player discovers that a previously intimidating keel is a route, not a wall. |
| 1:30–2:25 | Visit the guaranteed Ember Isle and World Tree, gather their signatures, explore a buried keel, and prepare the anchor ritual on an island of the party's choice. | Heat and living roots are two halves of circulation. Descend into a deep dark cave for iron and a root fragment, then climb out using the tether. At sunset, perform the ritual and watch the horizon change around an untouched home. |
| 2:25–3:30 | Explore at least two transformed islands, gather three different Nether breaths, craft a wind key and summon the Guardian at the arch. | Familiar coastlines become strange, readable places. First cross a soul-sand gap with a sail in a hot updraft, then face the Guardian in its storm above the arch. Win by recognizing openings, not by out-grinding it; see the sky brighten and continue building. |

Times include retries and exploration, not enforced timers. Parties split material gathering but converge for the ritual and fight. A solo player can do every task without simultaneous switches.

## Progression and gear

**Seed contract:** exactly one Forest, Cloud Sea, Sky Ruins, Ember Isle and World Tree are guaranteed among 8–11 islands. Fill remaining slots from the other eight types, allowing repeats; ensure the island adjacency graph is connected, its neighbouring coast gaps are 8–40 blocks, and the four required destinations are reachable through it. Constrain generation by deterministic retry or a deterministic fallback, never by waiting for a lucky seed. Each required signature is renewable by deterministic regrowth or a small guaranteed surplus, detailed below. The rest of the islands matter as sources of common ores, alternate paths, safe landing places and Nether breaths; no optional type is required.

| Role | Resource and acquisition | Unlock and gate |
|---|---|---|
| Home / start | Forest lapis ore, stone and wood; lapis ore drops 2 lapis per block with stone pick or better | Field book and bridge kit; first crossing needs blocks, not a special jump. |
| Air / Cloud Sea | Pearlescent froglight, mined with stone pick or better; drops cloud core | Sail grants controlled descent and a first practical 20–40-block crossing from elevation. |
| Reach / Sky Ruins | Lodestone, mined with stone pick or better; drops anchor stone | Tether pulls toward solid blocks, opening keel ledges and safer approaches to the deep Ember and World Tree islands. |
| Heat / Ember Isle | Magma blocks, mined with stone pick or better; drop ember shard | Ritual ingredient; also allows the sail to gain lift near transformed updrafts. |
| Life / World Tree | Flowering azalea leaves, broken by hand; drop root tuft | Ritual ingredient. Some grow inside buried natural caves in the keel as well as in the crown. |
| Inversion / any chosen island | Cloud core + ember shard + root tuft, placed at a crafting table | Ritual turns other islands into their Nether versions. |
| Pressure / transformed islands | Crimson, warped and soul breaths dropped by respectively crimson roots, warped roots and soul sand, one breath per mined block | Wind key requires one of each; generator places all three surface types across at least two transformed islands. |
| Release / ruins | Wind key at the arch, after inversion | Guardian fight and ending. |

On generation guarantee at least 12 accessible signature blocks of each required kind; no unique item is consumed by the boss. Leaves and froglight need no special vanilla tool enchantment here. After inversion, the original signatures on transformed islands are no longer necessary: the ritual is the only consumer of ember and root, and the anchored island retains its original resources. To prevent losing a tool or needing an inaccessible ingredient after inversion, a cloud core and anchor stone are each returned from the ritual table when it completes; the unchanged island's table can exchange 4 common stone for either using a field-book instruction. This exchange is a server interaction, not an extra crafting recipe. Bridge kits, sails and tethers have no durability.

**Gear ladder:** bridge kit places up to four blocks from a matching held stack in a straight line at the edge, one per use, within normal reach; server verifies support, inventory and edit cap before each placement. It never makes free blocks. The sail is a named vanilla feather: hold in offhand while airborne to cap downward speed at 0.12 blocks/tick and steer with ordinary movement; no sustained flight, and release it to fall normally. A transformed magma updraft grants at most 8 blocks of lift, once per launch. The tether is a named fishing rod: use on a solid block within 16 blocks and clear line of sight to pull the player toward it for up to 1.5 seconds, stopping 1 block short; 3-second cooldown, no entity hook, no extra projectile entity required. It is a pull, not a physics swing. Each is a vanilla item plus server-side behavior; no client mod or custom animation required.

The hotbar forces choices without trapping players: a typical exploration bar is pick, sword, blocks, food/heal item, bridge kit, sail, tether, book and one free resource slot; put the sail in offhand when needed. Items stack by signature. A functional 9-slot chest at a safe base stores bulk; the book explains that direct-to-inventory drops need a free slot. If inventory is full, signature blocks do not break and show “Make room”; all other drops follow the game's normal rule. Persist player inventories across disconnect as a necessary new rule, while retaining them on death.

## New recipes

All recipes use the existing crafting grid; ingredients are consumed unless the result specifies otherwise. Named vanilla item representations carry distinct component IDs so normal items cannot trigger abilities. Recipes using signatures consume their dropped named items, not arbitrary lookalikes.

| Result | Inputs |
|---|---|
| Field book (written book) | 1 lapis + 1 plank |
| Bridge kit (named stick) | 2 sticks + 1 stone |
| Cloud sail (named feather) | 1 cloud core + 2 planks + 1 string |
| Sky tether (named fishing rod) | 1 anchor stone + 2 sticks + 1 string |
| String ×2 | 2 root tufts **or** 2 leaves from any tree; alternative recipes count separately |
| Anchor offering (named fire charge) | 1 cloud core + 1 ember shard + 1 root tuft |
| Wind key (named echo shard) | 1 crimson breath + 1 warped breath + 1 soul breath |
| Healing draught ×2 (named honey bottle) | 1 red mushroom + 1 brown mushroom + 1 glass bottle |
| Glass bottle ×3 | 3 glass in a V |

This is 10 recipe variants. Sand smelts to glass in a functional furnace using existing fuel; mushrooms occur on ordinary damp surfaces, including Forest, with at least six of each guaranteed per seed. Drinking a draught restores 6 HP over 3 seconds; it is interrupted by damage and consumes the bottle. Common tree leaves supply string before reaching the World Tree. Furnaces need fuel and output storage, and chests need real inventory; neither is assumed built today. Named materials use existing vanilla item bases and a compact component identifier; the total block and item catalogue remains subject to implementation audit against the brief's targets.

## The turning ritual

On any island, place a crafting table on solid ground with open sky and hold the offering while using it. The table shows no menu: for 10 seconds a spiral of cloud particles draws inward, bass notes sound, and the action bar says “Hold the anchor.” Stay within 4 blocks; moving away, damage, or another player interrupting cancels without consumption. Other players can defend or watch; one player suffices. On completion the title reads “THE SKY TURNS”; one low thunder sound plays, and the anchored island stays exactly as it was, including every edit. The sky shifts toward a warm violet using the phase's biome colours, subject to vanilla biome-colour limitations; use particles and title as reliable feedback where a dimension-wide sky change is unavailable.

Every other island retains its outline and keel shape but regenerates with crimson, warped and soul-sand surface patches, fungus trees and Nether mobs. Edits on those islands are **discarded**, including containers and their contents. Before the hold starts, the book and a prominent action-bar warning name the preserved island and say other islands' builds and stored items will be erased; using the offering a second time within 30 seconds starts the hold. No surprise irreversible loss. Players can move materials to inventories or the chosen island first. After inversion, a deterministic ruins arch remains recognizable on its island, including when ruins is not the anchor; if ruins is anchored it remains unchanged.

Completion is a server transaction: freeze interactions, compute and save the anchor ID, phases, state bits and surviving edits together to a recoverable journal, then commit; only after success consume the offering and broadcast. On failure leave the original world and offering intact. Move every player outside the anchor to a safe solid position on the anchor, protect them from fall damage during relocation, and resend affected chunks incrementally under the existing streaming budget. A reconnect during the transition lands at the anchor. Show a progress title while streaming. There is no reversal: the ending makes the new sky habitable rather than resetting the world. This keeps the edit-loss rule honest and avoids retaining a second world snapshot.

## Moment to moment

Every ten minutes should contain a direction choice, a short traversal problem, a find and a decision about a hotbar slot. Bridges are permanent infrastructure; a sail turns height into range; tethering makes vertical island geometry useful. Players can still place ordinary blocks, use ladders, or return by a known bridge. All traversal tools operate without required twitch-perfect input and retain the existing escalating void cost and two-minute reset. Landing after a void return is protected as in the existing rule; a death returns home with inventory.

Common ores become more concentrated lower in keels; buried caves have clustered ore and a few World Tree root tufts, but no surface marker, mandatory hidden cave, or unique progression item. Digging into a cave is a reward and shortcut, not an unrecoverable scavenger hunt. A shallow layer warns of the risk with occasional low sounds before mob encounters. Ordinary islands supply wood, stone, iron, mushrooms and shortcuts; their Nether versions supply breath types, so exploring the rest is useful even when the core signatures are guaranteed.

Limit active hostile mobs to eight globally, reserving one slot for the boss. Spawn checks use coarse height below local surface and night: low daytime surface rate, doubled at night, and doubled again below the surface, bounded by the global cap. No persistent per-mob navigation history; fixed cooldown and current target suffice. Enemies cannot spawn within 12 blocks of a player. A damaged player can retreat, place a wall and use a draught; no hunger system is required.

## Creatures and the Guardian

| Vanilla model | Where | Readable behaviour and counter |
|---|---|---|
| Zombie | Forest and other temperate islands; Nether variants reuse it | Slow pursuit and a 1-second raised-arm windup; step back or block with terrain. |
| Skeleton | Stone keels and caves, more often at night | Three-note rattle, then a single arrow; break line of sight. Keep at most two projectiles active globally. |
| Spider | Roots and World Tree, including Nether | Crouches for 0.8 seconds then leaps; sidestep, punish after landing. |
| Magma cube | Ember and transformed hot surfaces | Bright pulse then short hop; avoid contact until it settles. No splitting. |
| Breeze | Transformed exposed coasts | Audible inhale, then one slow wind charge aimed at the player's last position; evade sideways. Knockback is capped and cannot itself kill a full-health player. |

**Arena and summon:** use the wind key on the recognizable arch after inversion. The key is retained. A circular battle space of radius 18 blocks around the arch is determined from the generator; the player must stand on its island and the server checks for enough solid landing area. If the arch is obstructed, the key reports “Clear the arch” and identifies the obstructing block in text. Players may build here normally, including repair bridges; boss attacks never destroy blocks. All participants can rejoin after death from home, and the Guardian resets to full health if no living player remains within 48 blocks for 30 seconds. Its health does not regenerate while anyone is fighting. Arena bounds prevent it drifting into unreachable void.

The Guardian uses one Breeze model, 120 HP solo plus 30 per additional nearby player at summon (maximum 210), fixed for that attempt. Its decisions use a roughly 40-number integer weight table keyed by distance, height, health phase and cooldown; the PC simulator tunes weights across scripted skill levels before hardware testing. Never repeat the same attack three times. At 70% and 35% HP, pause for a 3-second title/sound transition and change the available moves:

1. **Gathering:** a 1.2-second inhale and particle line precede a charge toward the player's recorded position. Sidestep, then strike during its 2-second landing. A short gust pushes outward after a visible ring; move behind the arch or tether back.
2. **Crosswind:** adds two sequential, telegraphed lanes across the arena, each marked with particles for 1.5 seconds; stand between them or move after the first. The Guardian lands for 3 seconds after the second. No invisible tracking during a lane.
3. **Unbinding:** adds a rising spiral: 2 seconds of ascending particles, then a radial push. Tether to a solid wall or stand behind the arch. The Guardian rests for 4 seconds, taking normal damage. Its attacks do not overlap their own recovery windows.

Damage targets a 3–5 hit survival window at full health; playtest on Pico and adjust after measuring actual movement and latency. Leave at least one block-wide safe route around each lane, cap knockback, and never target a just-respawned player for 5 seconds. Suggested bar: sword, pick, blocks, tether, sail, three draught stacks, and a spare slot; sail in offhand. A player who falls uses the ordinary escalating void recovery; a wipe resets the encounter, not the world. On victory the wind quiets, all players receive the title “THE SKY BREATHES,” the book gains its final page, and a renewable cosmetic named feather is given to each participant with room; otherwise the arch offers it later. The world remains playable, with no third End terrain phase. The battle itself is the End-like finale, avoiding a second irreversible regeneration.

## Finding the way without markers

The field book gives material clues and recipes by chapter, never coordinates or arrows: “White cloud holds a pearl of light,” “the old arch holds a stone that remembers north,” and “heat and roots must meet beneath open sky.” On first collecting each signature, a short chat line describes its use. The arch and giant tree are visible landmarks; every island is visible from a neighbour, and the connected graph ensures exploration has a next shore. After inversion, the book describes the three surface colours and explains that they occur across at least two islands. No map pin points to caves. If a player is stuck, the book repeats current prerequisites and the ritual's edit warning. Guidance and progress are shared per world; each player can consult or craft a book independently.

## Saved world state

Use 4 bytes in addition to the already existing per-island phase bytes and normal block-edit storage:

- Byte 0: bits 0–3 = ritual state (0 untouched, 1 committed; other values reserved); bit 4 = boss defeated; bits 5–7 reserved.
- Byte 1: anchor island index 0–10; 255 before ritual.
- Byte 2: bits 0–3 = first acquisition of cloud core, anchor stone, ember shard, root tuft; bits 4–6 = first acquisition of crimson, warped, soul breath; bit 7 reserved. These flags unlock shared book hints, not item ownership.
- Byte 3: format version, initially 1.

A completed transaction and phases must be journaled atomically with surviving edits; an in-progress hold, confirmation window, combat HP and cooldowns are transient. Reboot before commit leaves the old state; reboot after commit resumes the new one. Inventory persistence is separate per-player save data, not story state. Boss defeat is shared; the arch remains usable to replay the fight for fun without changing the ending.

## New server rules and rough cost

S/M/L are engineering and incremental RAM estimates, not claims of measured usage; M means hundreds of bytes to a few KB, L means several KB or a significant systems change. Static RAM must remain under 140 KB and flash under 256 KB; profile on the Pico before committing to the feature set.

| Rule | Code / RAM | Notes |
|---|---|---|
| Seed guarantees, connected placement and Nether surface palette | L / S | Bounded deterministic attempts plus fallback; generator must meet size and render budgets. |
| Signature drops, named-item IDs, recipes, book chapters and safe full-inventory handling | M / S | Small tables; reuse vanilla component serialization. |
| Functional furnace, 9-slot chest, and disconnect inventory persistence | L / L | Storage and per-player data are the largest non-boss systems; flash wear and bounded container count need an explicit budget. Do not claim current decorative blocks already work. |
| Bridge kit, sail, tether and updraft | M / S | Fixed per-player timers and integer movement math; no rope simulation. Verify vanilla movement reconciliation and latency. |
| Ritual confirmation, journal, edit deletion, player relocation and chunk resend | L / M | Atomic persistence and existing edit table dominate; journal must fit flash and recover from power loss. Incremental streaming avoids RAM copies of terrain. |
| Three Nether breath drops and guaranteed surface distribution | M / S | Fixed role table and seed-derived patches. |
| Four non-boss mob behaviours and bounded spawning/projectiles | L / M | Shared fixed entity pool, <=8 hostile entities total; pathfinding kept local and bounded. |
| Guardian arena, weighted scorer, patterns and multiplayer scaling | L / M | One entity, fixed timers and integer table; PC sim is a development tool, not firmware. |
| Healing and non-destructive boss attacks | S / S | Timers per player; no hunger or block-damage simulation. |

These estimates are design targets, not a fit guarantee. If measured RAM or flash misses the cap, first reduce mob variety and container capacity, then simplify visual effects; retain the ritual transaction and the traversal ladder.

## Fun check

The three headline moments are stepping off a cliff and steering a sail to a shore that looked unreachable; pulling onto a keel ledge and discovering a cave from the inside; and watching familiar islands turn red and blue before returning to the arch for a fight fought with the tools earned along the way.

The biggest frustration risk is repeatedly falling while searching or losing builds to the ritual. Bridges provide a dependable alternative to the sail, the tether has predictable range, void recovery retains gear, and the explicit two-use warning plus anchor relocation makes the irreversible cost legible. Required resources are visible on guaranteed islands; caves are rewards, never mandatory searches.

In a group, one player bridges while another scouts from a high ledge; later one draws a mob while another mines or heals. Everyone shares the world's milestones and sees the same transformation, but each retains their own inventory and can craft tools. The ritual needs only one participant and the boss scales at summon, so solo players encounter the same complete story without coordination gates.
