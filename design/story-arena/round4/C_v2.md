# Changelog
- Restored the Ruins arch and footing in both phases, addressing the vanished-arena deal-breaker.
- Preserved ordinary ore strata and added renewable emergency equipment, addressing post-turn resource lockouts.
- Replaced Ember kill quotas with two different wind lessons, addressing the repetitive middle.
- Added a late vertical movement upgrade, addressing the flat gear ladder.
- Moved the first tether before the first crossing, addressing late traversal agency.
- Staged seven tolls and a visible far-to-near ignition, addressing the brief ritual.
- Added a nonviolent bell finale and a visible exhale, addressing the weak resolution.
- Gave the Guardian a developing voice and the book an eyewitness, addressing thin characterization.
- Made registration shared and durable before the ceremony, addressing offering ownership.
- Added explicit transaction and disconnect rules, addressing multiplayer and crash ambiguity.
- Protected required access from edit exhaustion, addressing the edit-cap soft-lock.
- Added seed-specific shore directions and bounded access, addressing directionless search.
- Specified attack features and anti-stagger behavior, addressing the scorer ambiguity.
- Added an all-refuge critical-path audit and measured-budget gates, addressing feasibility.

# The Last Bell of the Held Sky

## 1. Title and logline

A frightened guardian has held the sky motionless for centuries; cross its islands, ring warmth into their frozen roots, and teach it to trust the world enough to exhale.

## 2. Premise and lore

When the land below failed, the Guardian lifted fragments into the sky. It held its breath because the first falling stone frightened it: if the wind changed, surely everything would fall. Its long vigil saved people, but also stilled the fire in the islands. Bright nights and a distant, recurring inhalation are evidence of care that has become a prison. The Guardian is a Breeze, neither villain nor final casualty. The bell asks it to listen while the islands learn to hold their own warmth.

A survivor's field book has short pages, not a narrated cutscene. The first reads: “The wind stopped the day the ground went. We thanked it. We forgot to tell it when we were safe.” On registering Light: “It used to turn the leaves over to show us rain.” On Root: “I planted this while it was watching. It waited until I was done.” On Memory: “The bell was a way to say: I am here, and you can stop listening for a moment.” The book is a server-issued written book, reissued on request without cost when there is a free slot. Its pages reflect shared flags; its loss never blocks play.

The Guardian speaks briefly as it learns: “I kept you safe.” “If I let go, what holds you?” At the turn: “You would wake the fire?” After the first lesson: “I can feel it holding.” Before the final encounter: “Stay where I can see you.” At the end: “Then let us breathe.” These lines are world chat, delivered once per milestone. The ending is hopeful but does not pretend the changed islands were untouched: warmth and the first moving clouds return; the chosen refuge remains a reminder of what was protected.

## 3. Acts and pacing

First-time solo target: **3 hours 30 minutes**, including building, mistakes, death and a boss retry. Four players may finish sooner, target 3–3:20, but parallel progress is limited to the two lessons. These are hypotheses for timed tests, not measured results.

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

Registration consumes one resource immediately and durably sets the corresponding world flag. Anyone may contribute, at different times and places; no one must hold offerings at the ritual. Repeated registration consumes nothing. A status message identifies missing flags. Generate at least eight accessible units of each role signature. Keep the lodestone deposits and the Ruins arch and its natural stone footing in both phases, explicitly overriding the current phase behavior that removes the arch and converts signature blocks. Preserve ordinary iron, coal and diamond ore positions and drops through the phase switch; other base terrain still becomes Nether themed. The unchanged refuge has its original resources as well. Normal mining remains an edit, not a free renewable source.

The gear ladder is wood pick → stone pick → iron pick and sword → tether → bell → lift-upgraded tether; diamond equipment is optional. Tether requires iron from the home island, so the first crossing does not depend on finding Light. Use a named fishing rod on a solid block within 20 blocks and clear line of sight to receive a capped pull ending short of the block, once per airborne stretch and with a three-second cooldown. It does not magically bridge 40 blocks: build an intermediate perch or take a parent route. The lift upgrade, made after a draft, adds a modest upward impulse on a separate cooldown when used while sneaking. It is not flight; it makes a vertical ledge or return from a keel more approachable. Client reconciliation and collision must be proven with the unmodified client before tuning distances.

Sneaking target players consent to a Catch: a clear-ray tether use pulls them toward the user with the same speed cap. An unsneaking target cannot be pulled. Catch helps a falling friend but is never required. A bridge is slower and permanent; a tether route needs a landing and attention. A player can choose either each time, including on the return.

Nine slots during exploration: pick, sword, tether, blocks, ladders, logs, bell, resource, empty slot; offhand carries more blocks. Registration clears signature slots. A nine-slot chest stores supplies; cap at 16 chests and four persisted players. A full inventory leaves a harvested block unchanged and reports the problem; progress is committed only when the required item can be consumed. Death retains inventory. Existing void return costs 3, 6, 12 HP in a streak, reset after two minutes, and normal death respawns at home. These costs still matter; no hunger or durability system is added.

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

Eight recipe entries. Iron ore smelts to an ingot; coal fuels eight smelts. Quartz comes from changed terrain. Preserve Light signatures through both phases so either upgrade remains craftable. Registered flags do not require recipes or occupy hotbar slots. Generation supplies accessible iron and coal on every island, including a shallow pocket on every possible refuge, and preserves these pockets through changes. For exhausted or discarded materials, using an empty hand on the arch after the ritual requests a free plain loaner bell and tether, one of each per player inventory, delivered only with room. This is an explicit server recovery rule, not an extra recipe; it works after a wipe or disconnect. Starter wood and stone are available on every refuge via preserved small surface deposits and renewable fungal or normal wood; the server also permits a free basic pick at the arch if the player has none. Loaners cannot be used as an item duplication exploit: check inventory, offhand and known player chest contents before issuing, and they are ordinary nonstackable tools. Even with inaccessible private storage, duplicate loaners have no progression value.

## 6. The seven tolls

After all three flags and a bell, use the bell on natural stone on the island to be the refuge. The first use displays the actual island name, lists the consequences and says “The seventh toll cannot be unrung.” Use again within ten seconds to begin. Cancellation or timeout changes nothing. Any player may start; the initiator need not have registered any resource. The flags are already consumed and durable, so no participant inventory slots are reserved, no remote contributor is required, and disconnecting a contributor has no effect. If the initiator leaves before commit, cancel safely; another player may restart.

Seven audible strokes over roughly 35 seconds. The first three answer with echoes from different shores. On strokes four to six, one capped ordinary enemy approaches along the refuge coast if a safe spawn exists; fighting it is optional and the ceremony cannot be failed by a blocked spawn. Players can defend, use cover, or simply stand clear. On stroke six all enemies stop briefly and turn toward the bell. Before stroke seven the initiator can cancel. At the seventh, commit the phase transaction; then show farthest islands igniting first, working toward the nearest. This is a staged visual announcement, not seven partial durable terrain changes. Smoke, sound and a warm sky follow the confirmed commit; the player is never shown a successful irreversible event if saving failed.

All islands except the refuge regenerate with crimson, warped or soul-sand surfaces and fungus trees. Before commit, compute safe two-block-high landing positions on the unchanged refuge, checking the edit overlay and four-player capacity; if unavailable, refuse with an explanation until the player clears space. At commit, relocate every online player to these positions and hold them safe while affected chunks are resent in bounded batches. Offline players are relocated on next join before world interaction. Do not release a player into stale terrain. Save refuge index, phase and story flags atomically in a journal together with player locations and the current edit/container snapshot; the previous complete generation remains valid until the new one is verified. Save failure aborts before commit. Reboot before commit restores the old world; reboot after commit reloads new phases before clients see chunks. Simulate power loss at each write boundary.

Keep the existing single coordinate edit overlay, including mined air, bridges and chest identities. It is applied over the new deterministic base, so a building may float or be buried; the warning says so. Containers retain their contents. The refuge is exactly unchanged. The transformation is irreversible; after the ending the changed terrain remains, but its sky visibly moves and warms. There is no separate End dimension or third terrain phase.

## 7. The two drafts and moment-to-moment play

After the turn, the book names the two nearest eligible changed shores using actual island names and parent-route directions. Players may instead use any two different changed islands. Each contains two deterministic natural shelf sites, one for each lesson, at a reachable coast-to-keel height. A short, visible shelf approach is guaranteed; no hidden cave entrance, arrow or underground marker is generated. Sites are ordinary natural surfaces, not stored structures. A quiet wind sound begins only once the player reaches the shelf. Neither site requires digging through more than four natural blocks, and the player can interact with its exposed stone face if mining is blocked.

At a **shelter draft**, use the bell on the shelf stone. Wind gathers for 1.5 seconds, then sweeps across the shelf. Step behind natural stone or place a block, or interrupt the visible Ember's windup with a sword hit. After the sweep, ring again to settle the draft. No mandatory enemy kill, timed simultaneous action, or consumable. At a **rising draft** on another changed island, bell use starts a visible updraft and a whistle. Ride the slow lift or build a short stair to a higher shelf, then ring its natural stone. Both approaches work solo. The lift teaches that a wind attack can create an opening. Neither lesson expires; an unsuccessful attempt can be started again without cost. Each completion sets its shared flag before acknowledgement. Group members can open separate drafts at once; one can watch the sweep while another rings, but either can do everything alone.

The first completion makes the lift-tether upgrade available and the second permits summoning. Quartz for the upgrade is exposed on changed shelves, with at least eight units per changed island; it is optional to the ending. A ten-minute slice asks the player to pick a coast, choose a landing, manage a wind tell, and return with a new route or shared progress. Deeper keels offer diamond and more danger; caves remain unmarked surprises found by digging. Bright nights increase spawns rather than reducing block light. A player can retreat and regain 1 HP every three seconds after eight seconds without damage.

The edit cap is part of the route contract. Reserve 32 of the 4,096 edit records for critical harvest and access; ordinary edits cannot consume them. Required resources are exposed or within four blocks of a safe ledge. If a player places or mines over a site, its interaction uses the deterministic site coordinate and works from an adjacent accessible face; protected interaction volumes reject new blocking placements, while existing overlays remain removable without consuming a new record. If even the reserved capacity fills, interaction with the face records progress without mining it. Registration and lessons require no terrain edit. Validate approaches with the reserve full and with player-built obstructions, not just on pristine terrain.

## 8. Enemies and the Guardian

At most eight hostile entities globally, including a reserved boss slot. Use simple local steering, fixed timers, bounded projectiles and no per-mob navigation map. More enemies spawn at night and lower on keels; none spawn inside solid blocks or within eight blocks of respawn.

| Model | Place | Tell and response |
|---|---|---|
| Zombie, Drifter | Green surface and night | Raises arms for 0.8 s before a shove; move aside or strike during windup to stagger. |
| Skeleton, Hush | Keels and caves | Rattles for 1.2 s before a straight shot; break sight or close during recovery. |
| Magma cube, Ember | Changed shores, no splitting | Smokes for 1 s before a short shock; step back or interrupt. |
| Breeze, Guardian | Ruins arch | Gust, Dive and Inhale; learn from the drafts and Drifter. |

The arch and its footing are generated in both phases, in a roughly 25-block natural clearing. Edits remain authoritative; if a player has blocked the spawn, summoning refuses without cost and names the obstruction. The arch interaction itself stays available from an adjacent face, and the generator protects its immediate approach from new blocking placements. After both drafts, use the bell on the arch. A five-second warning and boss bar precede the spawn. The reserved slot prevents a full ordinary mob pool from blocking it. Players can retry indefinitely; no ingredient is consumed.

The Guardian has 160 HP solo plus 40 per additional participant within 40 blocks at summon, fixed for the attempt. It stays near the clearing and never destroys blocks. Above half health it uses Gust and Dive; below half it adds Inhale. Each attack ends in a two-second ground-level opening. Gust has 1.5 seconds of inward particles, then a modest charge for 3 HP; sidestep or shelter. Dive whistles for 1.2 seconds, locks the target position, then deals 5 HP; move after lock. Hitting the arch gives a four-second opening. Inhale has a 2.5-second rising cue, then deals 7 HP within six blocks; leave, shelter behind solid stone, or strike during the final 0.6 seconds to interrupt and stagger for four seconds. After a stagger, grant ten seconds of stagger immunity so four players cannot lock it down. Limit knockback so a hit from the clearing centre cannot send a player over its rim. Each attack has a distinct sound as well as particles.

The scorer has five action rows (Gust, Dive, Inhale, reposition, recover) and eight signed feature weights per row: bias, target distance, target clustering, boss health phase, line of sight, near rim, previous action, and cooldown readiness. Impossible actions are excluded before scoring; no attack repeats more than twice. Hand-authored states enforce tells and recovery regardless of score. Tune the 40 numbers in a PC simulation and confirm with real-client playtests; the table is not a claim that the fight is already balanced.

At zero combat HP the Guardian does not die. It stops attacking, becomes invulnerable, and asks “If I let go, what holds you?” Three bell responses appear in order at natural stone points around the clearing. Each can be reached on foot and remains active until rung; no timing window, no simultaneous players and no hostile attacks. The final response is at the arch. The player moves through the arena and rings, and the Guardian answers “Then let us breathe.” If the party leaves, the response stage persists; a reconnect can resume, with a replacement bell available at the arch. Save victory before presenting the exhale. Moving clouds, a warmer sky and a long audible exhalation give a visible and audible reward while block lighting remains bright. A final book page reads: “Today the wind moved the leaves. We did not fall.” No item reward is necessary for completion.

Boss loadout: sword, pick, tether, blocks, ladders, bell, spare blocks, optional diamond tool, empty slot; offhand blocks. Death returns home with inventory. Fight continues while anyone remains within 48 blocks; if nobody is present for 30 seconds, combat resets, but summon permission remains. A returning player can rejoin. The non-damaging final stage is saved separately and cannot reset to combat after its commit.

## 9. Guidance

The field book gives all recipes, explains iron in ordinary stone and notes that caves have no markers. On join and on each milestone, a shared status line names the next task and actual available island types. For a route, the book derives a sequence of neighbouring islands from the validated coast graph, using each real name and relative direction; identical types include their compass direction. It never reveals ore or cave positions. At the ritual it explicitly names the selected refuge; after it, directions name two changed islands and their visible coastal shelves. A 15-minute no-progress hint repeats the next step once. The book may be requested again by using a plank on a crafting table; the plank is not consumed and issuance waits for a free slot. A map is optional, not part of the critical path.

## 10. State and all-refuge audit

Four story bytes: byte 0 bits 0–2 are Sky, Light and Root registrations, bit 3 ritual committed, bits 4–5 shelter and rising drafts, bit 6 combat resolved, bit 7 victory. Byte 1 stores refuge index 0–10 or 255 before the ritual. Bytes 2–3 store the two four-bit draft island indices, 15 meaning unset, with remaining bits reserved. The two indices enforce different islands across restart. Role assignment and route graph derive from the seed. Boss HP, transient wind and ceremony timers are ephemeral. Player inventory, positions, chests and edit data are separate bounded save payloads, not included in the four-byte claim. Draft and victory flags are durably committed before acknowledgement.

For **any seed**, layout validation supplies home, Light, Root, Ruins, connected coasts, the required resources and both lesson sites on every non-refuge island. Fallback supplies the same contract. Before the turn, visit the three roles in either order, register, and obtain Ruins lodestone and iron for the bell. If supplies are lost, their preserved accessible deposits permit replacement. If a resource was already registered, it is never needed again for the ceremony.

For **Forest refuge**, it stays green with shallow recovery resources; all other islands turn, including Ruins, whose protected arch and lodestone remain. For **Ruins refuge**, its arch remains as originally generated and at least seven other islands change; select any two. For **Light or Root refuge**, their original deposits remain and every other island, including the other role and Ruins, changes; signatures and ores needed for replacement persist. For **every other eligible island, including a repeat**, that exact indexed island remains untouched; Ruins and enough other distinct islands change. Thus every refuge leaves at least seven candidates, and any two support both lessons. Lost bell or tether is recovered at the arch, while a basic pick and protected surface approaches make the arch reachable by ordinary bridging. With full inventory, clear a slot before taking a loaner; no flag or kill reward is lost. With an exhausted edit budget, the reserved/access rules permit required interaction. For a disconnected player, shared milestones persist and their location is checked on return. If all four players disconnect during the ceremony before commit it cancels; after commit the new world loads atomically. This audit depends on the proposed generator, recovery and save rules, not on current code already providing them.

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
