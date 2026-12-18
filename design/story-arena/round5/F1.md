# Changelog
- S1, S2: Expanded both draft lessons into distinct checkpointed routes.
- T1, T2, T3: Added validated refuge recovery and full-cap crossings.
- S1, S2: Respawn at refuge and stage retries near the arch.
- T1, T2, T3: Fixed arena boundaries, roster, death and disconnect rules.
- S1, S2: Limited arch stuns and boss damage openings.
- T1, T2, T3: Specified anti-perch, anti-box and anti-stagger mob behavior.
- S2, T2: Added a late-parry lesson before the encounter.
- T1, T3: Saved each quiet response before acknowledgement.
- S1, T1: Gave each registration a distinct accessible spatial challenge.
- T1, T3: Made route and resource guidance available on request.
- T1: Made the seven tolls player-paced and named the answers.
- S1, T3: Preserved solo alternatives, visible landings and unlimited retries.
- T2, T3: Specified concurrent lesson completion and recovery transactions.
- S1, S2: Retained the Guardian's nonviolent resolution and the first tether.
- T1, T2: Made the changed islands visibly settle when each lesson finishes.

# The Last Bell of the Held Sky

## 1. Title and logline

A frightened guardian has held the sky motionless for centuries; cross its islands, ring warmth into their frozen roots, and teach it to trust the world enough to exhale.

## 2. Premise and lore

When the land below failed, the Guardian lifted fragments into the sky. It held its breath because the first falling stone frightened it: if the wind changed, surely everything would fall. Its long vigil saved people, but also stilled the fire in the islands. Bright nights and a distant, recurring inhalation are evidence of care that has become a prison. The Guardian is a Breeze, neither villain nor final casualty. The bell asks it to listen while the islands learn to hold their own warmth.

A survivor's field book has short pages, not a narrated cutscene. The first reads: “The wind stopped the day the ground went. We thanked it. We forgot to tell it when we were safe.” On registering Light: “It used to turn the leaves over to show us rain.” On Root: “I planted this while it was watching. It waited until I was done.” On Memory: “The bell was a way to say: I am here, and you can stop listening for a moment.” The book is a server-issued written book, reissued on request without cost when there is a free slot. Its pages reflect shared flags; its loss never blocks play.

The Guardian speaks briefly as it learns: “I kept you safe.” “If I let go, what holds you?” At the turn: “You would wake the fire?” After the first lesson: “I can feel it holding.” Before the final encounter: “Stay where I can see you.” At the end: “Then let us breathe.” These lines are world chat, delivered once per milestone. The ending is hopeful but does not pretend the changed islands were untouched: warmth and the first moving clouds return; the chosen refuge remains a reminder of what was protected.

## 3. Acts and pacing

First-time solo target: **3 hours 30 minutes**, including building, mistakes, death and a boss retry. Four players may finish sooner, target 3–3:20, but parallel progress is limited to the two lessons. These are hypotheses for timed tests, not measured results. Workshop paper runs found 2:15?2:45 in the previous draft; the expanded routes must be timed, and the 3?4 hour goal remains unverified.

| Time | Goal and place | Choice, learning and set-piece |
|---|---|---|
| 0:00–0:35 | Forest, then the nearest shore. Gather wood, stone and iron; make a tether. | Bridge a safe lower line or build to a high launch point. On first landfall, the breath briefly falters and dust falls; no damage. The player feels the thing protecting them is tired. |
| 0:35–1:30 | Explore Light and Root shores in either order; collect their signatures and home lapis. | Each crossing offers a direct bridge or a longer chain of shorter tether approaches. Reach a high shelf for Light and explore a rooted ledge for Root. On the third registration the islands visibly dip for a moment, without moving collision. |
| 1:30–2:05 | Visit Ruins, make the bell, choose a refuge. | Carry memory home or make the Ruins itself the refuge. Seven tolls and fire moving inward turn a familiar horizon strange. |
| 2:05–2:55 | On two changed islands, open a sheltered draft and a rising draft. | Choose their islands and order. One teaches cover and interruption; the other teaches using the wind to reach a ledge. A new lift upgrade makes the return routes different. |
| 2:55–3:30 | Prepare at refuge, reach the arch, face the Guardian. | Choose bridge or tether route; then use learned counters and finally put away the sword to answer with the bell. The sky exhales. |

Each leg should have a shore in view, a choice of approach, a short task and a tangible change. The timing depends on discovery and danger, not a mandatory long dig. If a tester completes both lessons in 15 minutes, do not insert arbitrary waits: improve their spatial decisions and redistribute time, then reassess the stated playtime.

## 4. Progression and the seed contract

`init_layout()` currently fixes Forest, Crystal, Ember, Cloud Sea, World Tree, Sky Ruins and Badlands, with other slots varying. Change generation deliberately: 8–11 islands, Forest at index 0, at least one Light (Cloud Sea or Sunlit Highlands), one Root (World Tree or Cherry Grove), and Sky Ruins, all distinct. Preserve other eligible types and repeats. Pick roles from actual generated types with deterministic selection, not an assumption that a random draw contains them. Build a connected parent-coast graph, each gap 8–40 blocks; validate reachable surfaces and use a fixed valid fallback if bounded attempts fail. The fallback and every generated island must have a walkable landing and at least two changed candidates for lessons regardless of refuge.

| Role | Resource and action | Result / gate |
|---|---|---|
| Home | Mine lapis with stone pick; use it on natural stone. | Register Sky, no carried quest item. |
| Light | Mine pearlescent or ochre froglight with stone pick; register at any natural stone. | Light flag and lift recipe material. |
| Root | Harvest flowering azalea leaves or spore blossom; register at natural stone. | Root flag. |
| Memory | Mine Ruins lodestone with iron pick. | Bell; the arch is the eventual meeting place. |
| Any two different changed islands | Complete the shelter and lift lessons, in either assignment. | Two shared lesson flags unlock the arch encounter. |
| Optional keels | Iron, coal and diamond in normal strata, including after the turn. | Better tools and optional exploration; none gates the ending. |

Registration using a carried resource consumes one immediately and durably sets the corresponding world flag; empty-hand contact with the exposed signature is an alternative requiring no item or edit. Anyone may contribute, at different times and places; no one must hold offerings at the ritual. Repeated registration consumes nothing. A status message identifies missing flags. Generate at least eight accessible units of each role signature. Keep the lodestone deposits and the Ruins arch and its natural stone footing in both phases, explicitly overriding the current phase behavior that removes the arch and converts signature blocks. Preserve ordinary iron, coal and diamond ore positions and drops through the phase switch; other base terrain still becomes Nether themed. The unchanged refuge has its original resources as well. Normal mining remains an edit, not a free renewable source.

The Sky lapis is exposed beside a home chimney; Light sits under a reachable rim; Root grows atop a climbable crown with a safe stair. Empty-hand contact registers each. A Hush may challenge the crown but a player can avoid it. The gear ladder is wood pick → stone pick → iron pick and sword → tether → bell → lift-upgraded tether; diamond equipment is optional. Tether requires iron from the home island, so the first crossing does not depend on finding Light. Use a named fishing rod on a solid block within 20 blocks and clear line of sight to receive a capped pull ending short of the block, once per airborne stretch and with a three-second cooldown. It does not magically bridge 40 blocks: build an intermediate perch or take a parent route. The lift upgrade, made after a draft, adds a modest upward impulse on a separate cooldown when used while sneaking. It is not flight; it makes a vertical ledge or return from a keel more approachable. Client reconciliation and collision must be proven with the unmodified client before tuning distances.

Sneaking target players consent to a Catch: a clear-ray tether use pulls them toward the user with the same speed cap. An unsneaking target cannot be pulled. Catch helps a falling friend but is never required. A bridge is slower and permanent; a tether route needs a landing and attention. A player can choose either each time, including on the return.

Nine slots during exploration: pick, sword, tether, blocks, ladders, logs, bell, resource, empty slot; offhand carries more blocks. Registration clears signature slots. A nine-slot chest stores supplies; cap at 16 chests and four persisted players. A full inventory leaves a harvested block unchanged and reports the problem; carried-item registration commits only when its item can be consumed; direct registration needs no item. Death retains inventory and respawns at the refuge after the ritual. Existing void return costs 3, 6, 12 HP in a streak, reset after two minutes, and death before the ritual respawns at home. These costs still matter; no hunger or durability system is added.

## 5. Recipes and recovery

All recipes use vanilla item models and server-recognized components; inputs are consumed. Existing wood/stone tools, furnace, planks, sticks, ladders, torches and chests remain. The named rod and bell are reusable and have no durability.

| Recipe | Inputs |
|---|---|
| Iron pick | 3 iron ingots + 2 sticks, vanilla shape |
| Iron sword | 2 iron ingots + stick, vanilla shape |
| Diamond pick | 3 diamonds + 2 sticks |
| Diamond sword | 2 diamonds + stick |
| Tether | 2 iron ingots + stick |
| Bell | lodestone + 3 iron ingots + stick |
| Lift tether, pearlescent | tether + pearlescent froglight + quartz |
| Lift tether, ochre | tether + ochre froglight + quartz |

Eight recipe entries. Iron ore smelts to an ingot; coal fuels eight smelts. Quartz comes from changed terrain. Preserve Light signatures through both phases so either upgrade remains craftable. Registered flags do not require recipes or occupy hotbar slots. Generation supplies accessible iron and coal on every island, including a shallow pocket on every possible refuge, and preserves these pockets through changes. For exhausted or discarded materials, using an empty hand on the arch after the ritual requests a free plain loaner bell and tether, one of each per player inventory, delivered only with room. This is an explicit server recovery rule, not an extra recipe; it works after a wipe or disconnect. Starter wood and stone are available on every refuge via preserved small surface deposits and renewable fungal or normal wood; the server also permits a free basic pick at the arch if the player has none. Loaners cannot be used as an item duplication exploit: check the requesting player?s inventory and offhand before issuing, and they are ordinary nonstackable tools. Even with inaccessible private storage, duplicate loaners have no progression value.

## 6. The seven tolls

After all three flags and a bell, use the bell on natural stone on the island to be the refuge. The first use displays the actual island name, lists the consequences and says “The seventh toll cannot be unrung.” Use again within ten seconds to begin. Cancellation or timeout changes nothing. Any player may start; the initiator need not have registered any resource. The flags are already durable, so no participant inventory slots are reserved, no remote contributor is required, and disconnecting a contributor has no effect. If the initiator leaves before commit, cancel safely; another player may restart.

Seven player-initiated bell uses, with the first at least five seconds after confirmation and the rest at least five seconds apart, take at least 35 seconds; there is no maximum interval. Each use plays one audible stroke. The first three answer with echoes from different shores. On strokes four to six, one capped ordinary enemy approaches along the refuge coast if a safe spawn exists; fighting it is optional and the ceremony cannot be failed by a blocked spawn. Players can defend, use cover, or simply stand clear. On stroke six all enemies stop briefly and turn toward the bell. Before stroke seven the initiator can cancel by sneaking and using the bell; death or disconnect cancels. At the seventh, commit the phase transaction; then show farthest islands igniting first, working toward the nearest. This is a staged visual announcement, not seven partial durable terrain changes. Smoke, sound and a warm sky follow the confirmed commit; the player is never shown a successful irreversible event if saving failed.

All islands except the refuge regenerate with crimson, warped or soul-sand surfaces and fungus trees. Before commit, compute safe two-block-high landing positions on the unchanged refuge, checking the edit overlay and four-player capacity; if unavailable, refuse with an explanation until the player clears space. At commit, relocate every online player to these positions and hold them safe while affected chunks are resent in bounded batches. Offline players are relocated on next join before world interaction. Do not release a player into stale terrain. Save refuge index, phase and story flags atomically in a journal together with player locations and the current edit/container snapshot; the previous complete generation remains valid until the new one is verified. Save failure aborts before commit. Reboot before commit restores the old world; reboot after commit reloads new phases before clients see chunks. Simulate power loss at each write boundary.

Keep the existing single coordinate edit overlay, including mined air, bridges and chest identities. It is applied over the new deterministic base, so a building may float or be buried; the warning says so. Containers retain their contents. The refuge is exactly unchanged. The transformation is irreversible; after the ending the changed terrain remains, but its sky visibly moves and warms. There is no separate End dimension or third terrain phase.

## 7. Wind lessons and exploration

The book explains that the islands must learn to carry warmth without the Guardian. The two drafts are not kill quotas. Both are generated on every changed island, with different natural coast approaches, and can be done in either order on two distinct indices. The book names a parent route and, on arrival, the lower shelf. After five minutes it repeats the local direction. Sites are exposed to the coast; caves have no markers. A generator validation walks a two-block-clear route from each landing to each site, with slopes no steeper than one block per step. When a site is obstructed by an old edit, the player can remove that edit without allocating a new record. Reject new obstruction in the narrow route, never delete a chest or other existing build.

**Shelter:** a 30-block shelf has four natural cover rocks, each no more than eight blocks from the next. Ring at its near end. Three successive crossings each require reaching the far end: the first has a straight sweep, the second a sweep and return, the third two perpendicular sweeps. A 1.5-second tell precedes each sweep; sweeps repeat every six seconds until the far end is reached. Each deals 3 HP and pushes two blocks, with no knockback toward a drop. Two rocks have Embers near them, spawned within the ordinary cap; they can be avoided or interrupted. Progress saves at each end, not on a timer. Ringing the far stone settles that stage. Natural cover always works, including with a full edit table. The island settles visibly; the Guardian says, ?I can feel it holding.?

**Rising:** a winding keel face has five broad ledges and a continuous updraft at each. Ring at the foot, ride each draft or climb a natural stair; gusts crossing the stairs every four seconds teach their timing. Each ledge is a checkpoint and a fall returns to the last ledge for 3 HP, with no reset of completed ledges. A Hush on the fourth ledge teaches dodging its locked shot. Lift is slow, continues indefinitely, and deposits a player on the next ledge without a precision jump. Ring at the top. Three gust sequences, each with a 1.5-second visual tell, must be traversed during the climb. At completion the island settles and the Guardian says, ?The fire holds.? This is an exploration encounter, not five mandatory mob kills. A finished island says ?This shore has settled. Try another? when selected for the other lesson.

The first completion unlocks the optional lift tether; the second opens the arch. Commit the lesson flag and island index together; serialize simultaneous finishes, revalidate different indices, and leave a rejected second completion repeatable elsewhere. The two islands answer in different bell pitches, a short sound-only flourish. Quartz and an additional Light signature are exposed and available for the optional upgrade. Bright nights increase danger without darkening blocks. Optional keels and hidden caves offer diamonds and routes; retreat restores 1 HP every three seconds after eight seconds without damage, except during an encounter. A ten-minute slice offers a landing choice, a dangerous traversal and a concrete reward.

**Recovery and edit cap.** On every island a natural landing is a recovery point, reachable via the generated coast route. Empty-hand use opens a free book, stone pick, plain tether, bell after the ritual, or 64 basic blocks; issue only with a free slot and report which slot is needed. Check only the requesting player's hotbar and offhand for duplicate tools. The book is also reissued by using a plank on a crafting table without consuming it. Blocks are renewable. To make a full edit table survivable, every graph edge has a deterministic, collision-checked chain of natural stepping stones with gaps at most 12 blocks and a two-way walkable landing; these are base terrain in both phases, not edits. They are visible stepping stones, not cave markers. Tether may pull to each stone; where a gap cannot be walked, the free tether crosses it. Validate both directions on an unmodified client. Existing edits in protected access corridors can be removed at capacity by deleting their edit record; base terrain in those corridors cannot be removed. Show the specific obstruction and how to remove it. Four landing positions have headroom; refuse ritual commit with exact clearance instructions if all are blocked. A full inventory leaves an item-producing block intact with a clunk and slot message. A signature can also be registered directly with empty hand, without an item or edit; this sets the same flag and gives no material. The book names all three roles at first join and explains the shallow home iron pocket.

## 8. Enemies and the Guardian

All distances are blocks, times seconds, HP points (20 is a player's full health); server tick is 50 ms. All attacks require a clear collision ray unless stated. Fixed-point movement and bounded entities avoid per-mob maps. Hostile cap is eight including the reserved boss slot; no ambient mob spawns while the boss is active. Every 10 s, attempt one spawn within 16-28 blocks of a living player, at a solid floor with two blocks headroom, at least eight blocks from any landing or player. Day surface chance 10%, night surface 30%, keel/cave 40%; night keel 60%. Green surface selects Drifter; green keel selects Hush; changed surface selects Ember; changed keel alternates Hush and Ember. Cap ordinary mobs at seven globally and two per target. Despawn after 30 s beyond 32 blocks from all players, or after three seconds without a path or exposed line of sight, without loot. No spawning inside solid blocks. Each chooses the nearest living visible player within 24, ties by player slot, reselecting every second. Local steering checks floor and two-block headroom one step ahead; never voluntarily path into void. A telegraphed charge can be dodged, but no accidental void fall gives loot.

| Model | HP; speed | Attack, exact timing and response |
|---|---|---|
| Drifter, zombie | 20; 2.5 blocks/s | Within 2 blocks raises arms 0.8 s, hits for 4 HP and 2-block push, 1.5 s recovery, 3 s cooldown. Any sword hit during windup cancels and stuns 1.5 s. |
| Hush, skeleton | 16; 2 blocks/s | Within 18 blocks rattles 1.2 s; locks the target position at the end, fires a straight projectile at 12 blocks/s, 4 HP, max lifetime 2 s. Recovery 2 s, cooldown 4 s. Move after the lock or break sight. |
| Ember, magma cube, no split | 24; 2.2 blocks/s | Within 4 blocks smokes 1.2 s, then shock in radius 4 for 5 HP, 2 s recovery, 4 s cooldown. A sword hit in the last 0.6 s cancels and stuns 1.5 s; earlier hits do not cancel. |

Drifter and Ember answer an exposed target 2-8 blocks higher and within 10 horizontally with a visible 1.2 s windup and a straight pressure projectile at 10 blocks/s, 3 HP, lifetime 1.5 s, 2 s recovery and 5 s cooldown. Solid cover blocks it. A target inside a sealed box cannot be hit through it; after three seconds without path or sight the mob disengages. Stuns grant three seconds immunity after recovery, with a distinct sound; one interrupt per windup. Player damage has 0.8 s non-extending immunity; mob knockback is capped at two blocks and zero toward a drop within three blocks. Mobs cannot be repeatedly knocked into the void for drops.

**Arena and entry.** The preserved Ruins arch stands in a deterministic radius-12 level natural clearing, floor Y, with two natural cover stones at (-5,0) and (5,0), each 2 wide and 2 high; arch legs at (0,-4) and (0,4), four blocks high. Generate solid floor throughout the disk and a safe approach with headroom; combat volume extends Y-2 through Y+10. The arch and floor persist through both phases. At summon, report the first obstruction by coordinates and allow its existing edit to be removed for free even at capacity; never erase builds or containers. Reject new placements and mining within the volume during the attempt. A player may cancel and retain all edits. This avoids masking a chest or trapping a player. The two generated stones provide intended cover. A valid summon requires clear floor and headroom throughout; no consumption on refusal.

After both lessons, use the bell on the arch. A five-second warning lets up to four living players inside the disk join; snapshot their identities when it expires. Late arrivals wait at a protected staging point until the next attempt; outsiders cannot damage or influence the boss. Boss HP is 240 plus 120 per extra participant, fixed for the entire attempt. A disconnect removes that player from targeting and returns them to staging on reconnect; server timers continue. Death retains inventory and respawns at refuge; dead players wait for the next attempt. When the last participant dies or leaves, immediately reset combat HP and announce it. After the first summon a refuge bell use gives a three-second safe transfer to the Ruins staging point. The nonviolent stage, once committed, never resets to combat. No passive regeneration or free healing in combat. A player crossing the radius or falling returns to an inner landing, loses 4 HP, and has one second of immunity with outgoing damage disabled; disconnecting cannot defer or cancel an attack to gain damage.

The Guardian is a Breeze, 2 blocks/s, knockback immune, confined to radius 10 and heights Y+1 to Y+4. A collision failure cancels the attack and returns it to its last safe point after 1 s, without changing HP or granting an opening. Targets are the closest active living roster member within the arena, ties by slot. Attacks cannot hit through cover. Every attack has a distinct sound and visible tell, and ends with a ground-level two-second opening; the boss accepts sword damage only during openings or a four-second stagger. At most three hits per player per normal opening, six per stagger, one hit per 0.6 s per player; iron sword deals 6 HP, diamond 7, bare hand 1. Other times attacks chime harmlessly. During a stun the boss cannot attack; ten seconds of audible stagger immunity begin afterward. No interrupt during immunity. Projectiles and outside attacks never damage it.

| Action | Tell, effect, recovery and cooldown |
|---|---|
| Gust | 1.5 s marked 2-block-wide line to target's locked position, range 24; then 3 HP and 2-block push on the line. Solid natural cover stops it; sidestep. 2 s opening, 4 s cooldown. |
| Dive | 1.2 s whistle, locks target position at the end; travels at 10 blocks/s, up to 24 blocks, then hits within radius 2 for 5 HP. Move after lock. 2 s opening, 5 s cooldown. Hitting an arch leg after target moves at least 2 blocks gives a 4 s stagger; each leg can do so once per attempt and obeys immunity. Keystone deflects without stagger. |
| Inhale, below 50% HP | 2.5 s cue, pulls visible participants at 1 block/s toward boss; at end deals 7 HP within 8 blocks, blocked by natural cover. A sword hit during final 0.6 s cancels once and staggers 4 s; early hits forfeit that player's parry for this cast. 2 s opening on completion, 7 s cooldown. |
| Reposition | Move at 2 blocks/s for up to 2 s toward a clear point within 6 blocks of target; no damage, then select again. Cooldown 3 s. |
| Recover | Remain still 2 s at ground level, accepting opening damage; selected only if no attack is eligible. |

Scorer: five rows above, eight signed integer features, values 0 or 1: bias, target beyond 8 blocks, two participants within 4 of target, below half HP, target in sight, target within 3 of rim, previous action same, cooldown ready. Initial weight rows in order: Gust [3,3,1,0,2,0,-5,1]; Dive [3,1,2,0,1,2,-5,1]; Inhale [2,-2,2,3,1,0,-5,1]; Reposition [0,2,0,0,-2,0,-2,1]; Recover [0,0,0,0,0,0,0,0]. Exclude attacks on cooldown or without a valid target and Inhale above half HP. Highest score wins, ties in listed order; no attack more than twice consecutively. After two successive non-attacks force an eligible attack. If a player remains above Y+6 for two seconds, force a Dive; combat tether endpoints are limited to visible floor or cover faces inside the disk, and lift is disabled. Every floor tile must be tested against the attack sequence; moving and the taught cover counter remain viable.

At zero HP, durably commit combat resolved before dialogue. The Guardian asks ?If I let go, what holds you?? Three visible natural points activate sequentially, with no timer or attacks. Empty hand or bell answers: ?The roots hold,? ?The fire holds,? and at the arch, ?We hold each other.? Save response index after each before acknowledgement; replay the prompt after interruption. The Guardian echoes the notes in reverse, then says ?Then let us breathe.? Commit victory before the moving clouds, warmer sky and long exhale. The final book page reads: ?Today the wind moved the leaves. We did not fall.? No inventory slot or item is required to finish. A typical loadout is sword, pick, tether, blocks, ladders, bell, spare blocks, optional tool, empty slot, with blocks offhand.

### Cheese audit

| Exploit | Fix | Fair solo consequence |
|---|---|---|
| Box, roof, pillar, tunnel or prebuilt bunker | Validate clearing; reject edits during fight; existing obstructions removable at cap | Clear instructions, no build deleted; natural cover remains. |
| Perch, tether arch top or shoot from outside | Floor-height endpoints, forced Dive, no outside damage | Ordinary movement and cover still work; attacks are telegraphed. |
| Rim lure or boss fall | Boss confined, safe-point return, no fall damage | Player can still bait each leg once for a real opening. |
| Escape a pending hit by void or disconnect | Boundary return costs HP; server advances timers, absent player staged | Brief arrival shield prevents unavoidable repeat hits. |
| Heal at range or rotate deaths | No combat regen; fixed roster; last departure resets; dead wait | A solo death retries near the arch with retained inventory. |
| Late arrivals manipulate scaling or idle alt tanks | Fixed roster and HP; only active entrants targeted; outsiders cannot attack | A solo summon always has solo HP. |
| Spam parry, chain stagger or knockback | One late parry per cast, early-hit forfeiture, ten-second immunity, capped knockback | The cue is audible and a dodge or cover always works. |
| Camp under arch or a safe corner | Two leg stuns per attempt, targeted line Gust and scorer diversity | An honest first successful bait is rewarded; cover blocks individual attacks. |
| Stand and swing through tells | Damage only in bounded openings | Every attack supplies a ground-level opening, including without parries. |
| Pillar or seal away ordinary mobs, stunlock, lure them off cliffs | Ranged pressure, sight checks, disengage without loot, stun immunity | Cover and retreat remain safe; no enemy teleports into a shelter. |
| Skip draft danger from outside, or stair through it | Presence checkpoints and crossing gusts, including on the stairs | Safe natural cover and indefinite lift give solo alternatives. |

## 9. Guidance

The field book gives all recipes, explains iron in ordinary stone and notes that caves have no markers. On join and on each milestone, a shared status line names the next task and actual available island types. For a route, the book derives a sequence of neighbouring islands from the validated coast graph, using each real name and relative direction; identical types include their compass direction. It never reveals ore or cave positions. At the ritual it explicitly names the selected refuge; after it, directions name two changed islands and their visible coastal shelves. A 15-minute no-progress hint repeats the next step once. The book may be requested again by using a plank on a crafting table; the plank is not consumed and issuance waits for a free slot. A map is optional, not part of the critical path.

## 10. State and all-refuge audit

Four story bytes: byte 0 bits 0–2 are Sky, Light and Root registrations, bit 3 ritual committed, bits 4–5 shelter and rising drafts, bit 6 combat resolved, bit 7 victory. Byte 1 stores refuge index 0–10 or 255 before the ritual. Bytes 2–3 store the two four-bit draft island indices, 15 meaning unset, with remaining bits reserved. The two indices enforce different islands across restart. Role assignment and route graph derive from the seed. Boss HP, transient wind and ceremony timers are ephemeral. Player inventory, positions, chests and edit data are separate bounded save payloads, not included in the four-byte claim. Draft and victory flags are durably committed before acknowledgement.

For **any seed**, layout validation supplies home, Light, Root, Ruins, connected coasts, the required resources and both lesson sites on every non-refuge island. Fallback supplies the same contract. Before the turn, visit the three roles in either order, register, and obtain Ruins lodestone and iron for the bell. If supplies are lost, their preserved accessible deposits permit replacement. If a resource was already registered, it is never needed again for the ceremony.

For **Forest refuge**, it stays green with shallow recovery resources; all other islands turn, including Ruins, whose protected arch and lodestone remain. For **Ruins refuge**, its arch remains as originally generated and at least seven other islands change; select any two. For **Light or Root refuge**, their original deposits remain and every other island, including the other role and Ruins, changes; signatures and ores needed for replacement persist. For **every other eligible island, including a repeat**, that exact indexed island remains untouched; Ruins and enough other distinct islands change. Thus every refuge leaves at least seven candidates, and any two support both lessons. Lost tools and the book are recovered at any landing; generated stepping stones and the free tether keep the arch reachable even at the edit cap. With full inventory, clear a slot before taking a loaner; no flag or kill reward is lost. With an exhausted edit budget, the reserved/access rules permit required interaction. For a disconnected player, shared milestones persist and their location is checked on return. If all four players disconnect during the ceremony before commit it cancels; after commit the new world loads atomically. This audit depends on the proposed generator, recovery and save rules, not on current code already providing them.

## 11. Server rules and budget

S/M/L are estimates for code and static RAM respectively: S ≤2 KiB flash / 256 B RAM, M ≤8 KiB / 2 KiB, L ≤24 KiB / 8 KiB. They are ceilings per row, not measured builds. Baseline is roughly 105 KiB flash and 92 KiB static RAM; the hard targets are 256 KiB and 140 KiB, with runtime stack and network buffers also measured.

| Rule | Code / RAM | Risk |
|---|---|---|
| Seed roles, route validation, retained ores and arch, shelf generation | L / M | Fallback geometry, chunk CPU and approach validation. |
| Item components, eight recipes and registration | M / S | Vanilla client item encoding and content table count. |
| Persistent inventories, 16 nine-slot chests, four player records | L / L | Save payload, flash endurance, identity and reconnect. |
| Book, seed-aware text and hints | M / S | Packet and bounded string buffers. |
| Tether, lift and Catch | M / S | Client movement correction and collision. |
| Atomic ritual, edits, chunk resend | L / M | Journal, bandwidth and peak streaming buffers. |
| Three mobs, draft lessons, recovery and boss | L / M | Tick cost, scorer tuning and simultaneous players. |

Summed ceilings add 114 KiB flash and about 17 KiB static RAM, projecting 219 KiB and 109 KiB before unaccounted integration costs; these are estimates, not evidence of fit. Two alternating bounded save generations must include up to 4,096 edits, 144 chest slots and four inventories, checksums, sequence and commit marker; measure the actual serialized bytes, flash erase geometry and wear before adopting the journal. Do not count external flash as available without verifying hardware. Check linker map, worst stack, simultaneous chunk buffers and four clients on the target. If over budget, cut Catch and the lift upgrade first, keeping the rising-draft stair alternative, then shorten book text; never cut recovery, atomicity or the arch guarantee. Reassess pacing after any cut.

## 12. Fun check and validation

The three peaks are the first pull onto a ledge over the void; the seventh toll as fire comes inward toward the shore the party chose to keep; and walking through a quiet arena to answer a frightened Guardian with the same bell that changed the world. The risk is that the middle becomes two brief errands padded by crossing. Test first-time players' actual travel, search, draft and retry times separately. If it is short, improve landing choices and spatial encounter design before making players repeat actions; if it is long, shorten parent routes and make shelf approaches clearer.

Solo has every counter, stair alternative and unlimited retry. Two players can split draft assignments or combine cover with a bell response. Three or four can scout routes, protect a builder, and Catch a consenting falling teammate; shared flags keep a late arrival in the same story. No action needs concurrent players. Test every refuge on generated and fallback layouts, empty inventories, obstructed sites, full edit and entity pools, transaction interruption, save exhaustion, reconnects and four concurrent clients. Validate the claimed 3–4 hours, combat tells and client movement on hardware before treating this as a shipping plan.
