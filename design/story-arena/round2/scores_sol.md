# BareSkies round 2 · GPT-6.2 Sol scores

Scores use the arena's 1–10 scale. The weight vector is 3, 3, 2, 2, 2, 2, 1, 1. Deal-breakers are scored as submitted, with proposed fixes kept out of the totals.

| Rank | Entry | Weighted total | Verdict |
|---:|---|---:|---|
| 1 | S1 · The Long Noon | **123/160** | The story becomes something players do, though the last hour needs a smaller implementation. |
| 2 | T3 · The Atlas of the Last Ascent | **119/160** | The most coherent buildable route and recovery contract. It needs a stronger reason to enjoy the next crossing. |
| 3 | S2 · Keelsong | **118/160** | The best co-op and combat interactions. The world flip needs a different commit contract. |
| 4 | T2 · The Long Way Up | **115/160** | The best pure traversal ladder. Its phase transition erases the infrastructure that ladder teaches players to build. |
| 5 | T1 · The Keeper Who Held Its Breath | **107/160** | A strong emotional premise with too many similar collection gates and a missing post-ritual landmark rule. |

## S1 · The Long Noon

| Criterion | Score | Reason |
|---|---:|---|
| Fun, minute to minute | 9 | “Go under,” “go up,” “go in” and “climb” make successive resource trips test different skills, even with basic blocks and ladders. |
| Progression & tools | 8 | Planks → Cloudline → Breath Jar → Grapple transforms routes, but diamond-only Knots and a preferred Fever Blade stack two harvest gates onto the same stretch. |
| Story & lore | 9 | The recurring inhale without an exhale folds the existing bright nights into the fiction, and the final bell transfers the Bellwrights' job to the player. |
| Pacing, 3–4 h | 7 | The Cough and sanctuary give 3:40 a strong shape, but six pilgrimage stops and three deep searches make the middle and late timings seed-sensitive. |
| Boss & mobs | 8 | Creaking gaze and the lullaby work as player verbs, while 8–10 HP hits, heavy push and a beat window can compound on the arena lip. |
| Fit to constraints | 5 | Fourteen story bytes are credible, but ephemeral collision overlays, repeated biome resends and actual darkness need more than the budget assigns them. |
| Guidance without markers | 7 | The silhouette Chart and material riddles orient well, but three underground targets guided by 64-block heartbeats can produce ambiguous blind digs. |
| Co-op | 7 | One player staring while another mines is excellent, while requiring every online player at the ritual gives an idle connection a veto. |

**Deal-breakers.** The three Knots require the “40+” depth tier, but selection is specified only as three non-sanctuary islands derived from the seed. Shallow keels are eligible under that rule. Guarantee valid solid hosts after sanctuary selection, or remove the hard depth requirement. True night is also an implementation dependency rather than a proven existing capability. The server sends no light data in its current full-bright mode. Changing the dimension type or applying Darkness alone leaves the promised torch-lit ending unverified.

**Three strongest ideas**

1. Vess's inhale with one final exhale.
2. The sanctuary watches the transformation approach after the last strike.
3. The final health segment changes the objective from hitting Vess to ringing it to sleep.

## T3 · The Atlas of the Last Ascent

| Criterion | Score | Reason |
|---|---:|---|
| Fun, minute to minute | 7 | A direct bridge versus an island-chain detour and a deeper vein versus a safe return are real decisions, but traversal plays the same at hour one and hour three. |
| Progression & tools | 7 | Role substitutions and an iron-sufficient route are sound, but the survey lens adds information while ladders and blocks do all the physical work. |
| Story & lore | 8 | “We left. It did not.” pays off the four distributed atlas leaves and recontextualizes the keeper in one sentence. |
| Pacing, 3–4 h | 7 | The four acts fit 3:30 on paper, but the 70-minute two-echo-and-finale stretch has little inner escalation. |
| Boss & mobs | 8 | The falling ring rewards stepping toward the boss, and the repeated-note finale gives readable timings with distinct recovery windows. |
| Fit to constraints | 8 | One edit overlay, ten story bytes and an unchanged anchor arena keep scope bounded, with map packets and storage listed as real work. |
| Guidance without markers | 8 | The shore book names the actual generated witnesses and the map teaches coastline reading without exposing caves or deposits. |
| Co-op | 7 | Parallel surveys, shared offerings and bait-and-punish combat work, though the encounter provides few moments that make another player's presence memorable. |

**Deal-breakers.** None established. The hot-role table says a stone pick mines witnesses, while ordinary Badlands gold requires iron. Give its generated witness the stated special harvest rule or make the higher tier explicit. The proposal's repeated books and durable boss unlock handle several otherwise easy soft-locks.

**Three strongest ideas**

1. The seed-specific shore book names the roles players can actually visit.
2. The lodestone unlocks future retries when it accepts the chord.
3. The falling ring has a safe centre and a safe exterior, so getting closer can be the right answer.

## S2 · Keelsong

| Criterion | Score | Reason |
|---|---:|---|
| Fun, minute to minute | 9 | The Catch turns a missed crossing into a rescue, and the ordinary stagger rule makes the first Husk teach a skill used in the finale. |
| Progression & tools | 8 | Iron Hook and Gangplank arrive before the long expedition and offhand choice matters, but four charms, a second blade and fight-specific rods crowd the ladder. |
| Story & lore | 8 | The cook's “make sure someone brings them soup” gives the fleet and Aster a human scale, but a free final hit is a weak handover. |
| Pacing, 3–4 h | 6 | The 3:35 target packs in six signature trips, a timed defence, three repeat holds and a long encounter with retries. |
| Boss & mobs | 8 | Riding enemy updrafts and baiting dives into bell posts are strong counters, but floor loss, strong knockback and 25% baseline damage can force a narrow solo loadout. |
| Fit to constraints | 4 | A packed story record fits, but the per-island atomic swap language fails the whole-world contract and the edit histories need a real capacity policy. |
| Guidance without markers | 7 | The spyglass names visible islands in-world, but finding several identical boilers by heartbeat risks a long repeat of the same search. |
| Co-op | 8 | Catches, stagger call-outs and the ringer/defender split are distinctive, though involuntary hooking is open to griefing and simultaneous boiler waves need an explicit cap policy. |

**Deal-breakers.** “Each island's swap is atomic” does not guarantee the required single durable commit for all phases and player relocation. A swap queue is safe only after one complete commit. Preserve and reverse both edit histories within one 4,096-record budget, with cross-phase writes, shared chests and saturation specified. The recipe list is 15 rows and 16 input patterns if the two Tonic inputs are counted individually. That is a scope warning rather than a hard failure.

**Three strongest ideas**

1. A Hook that gives a friend one chance to Catch a falling player.
2. Interrupt a Deckhand's windup, then recognize that exact opportunity in Aster's Inhale.
3. Turn an attack to your advantage by riding its updraft or baiting its dive into a bell post.

## T2 · The Long Way Up

| Criterion | Score | Reason |
|---|---:|---|
| Fun, minute to minute | 8 | Sail launches and tether pulls turn cliffs into routes, but the final three breaths are mostly palette collection. |
| Progression & tools | 8 | Bridge kit → sail → tether changes the route players see, and the bounded generator guarantees the stops, though motion reconciliation is unproven. |
| Story & lore | 7 | The phrase “It showed us its roots” suits the inversion, but the last melee hit has little to do with the steward learning to trust the sky. |
| Pacing, 3–4 h | 7 | Landing a sail and discovering an underside are solid beats, while the last 65 minutes ask for three breaths, travel, prep and the whole fight. |
| Boss & mobs | 7 | Crosswind's two fixed lanes have clear counters, but the other attacks lean on the same sidestep-and-hit window. |
| Fit to constraints | 6 | Four world bytes and bounded entities help, but a functional furnace, storage, movement extensions and destructive save migration make its incremental budget uncertain. |
| Guidance without markers | 6 | The field book describes white cloud and the arch, but the connected graph alone gives little help selecting a route past intermediate islands. |
| Co-op | 7 | Defending the ten-second hold and scouting from a high ledge work for a group without requiring any synchronized input from solo players. |

**Deal-breakers.** None established for seed availability. The atomic commit does need an explicit ownership fix. “Only after success consume the offering” is safe if consumption is included in the payload being committed and only published after success. If it is a separate inventory write, a power cut can leave the committed world with an unspent offering. Discarding edits on changed islands is allowed by the brief, but repeating bridge construction is a substantial pacing and trust cost.

**Three strongest ideas**

1. A sail makes a high coast useful even when it is farther away.
2. A short line-of-sight tether opens ledges without a rope simulation.
3. The hold can be abandoned before the commit, and one player can complete it.

## T1 · The Keeper Who Held Its Breath

| Criterion | Score | Reason |
|---|---:|---|
| Fun, minute to minute | 6 | Coast detours and deeper ore offer choices, but pre-ritual travel is repeated block bridging and the post-ritual hunt repeats the same mob kill. |
| Progression & tools | 6 | The Light and Root fallbacks are clear, while the listed Breath Key recipe requires one diamond rather than the claimed diamond-pick gate. |
| Story & lore | 8 | “I kept you safe” and “Then let us breathe” frame the keeper as a caretaker whose understandable decision has outlived its purpose. |
| Pacing, 3–4 h | 7 | The 3:30 route is readable and includes recovery, but three keepsakes followed by a key and a bell are similar errands wearing different names. |
| Boss & mobs | 7 | Fixed Sweep and Updraft telegraphs plus a safe rim make a fair fight, though the design gives players little to master beyond sidestepping. |
| Fit to constraints | 7 | Static costs and the capped pool are called out, but staged consumption, refund ownership and disconnect recovery add save interactions. |
| Guidance without markers | 7 | Blue, white/gold and pink/ancient silhouettes give clear clues, though the one-line status tracks requirements more than routes. |
| Co-op | 6 | Shared Cinder island bits prevent one camp supplying the whole gate, but all-living-participants-nearby can hold the summon and combat roles are generic. |

**Deal-breakers.** The finale requires the original Ruins arch even if another island is spared. The current generator skips the arch when that island has any nonzero phase, and T1 does not declare a landmark exception. Its ritual trigger also accepts a natural stone that the save cannot identify after a restart, so the proposed refund needs an actual claim rule. The arch needs a deterministic exception to prevent a legal refuge choice stranding the ending.

**Three strongest ideas**

1. Let any island become the refuge through an action performed in the world.
2. Apply the same coordinate edit overlay across the transformation, including bridges and excavations.
3. Count distinct changed islands in a world mask so repeated kills at one camp cannot finish the gate.

## Best-elements harvest

| Source | Keep | Why |
|---|---|---|
| S1 | Bright nights are a symptom of the Guardian's endless watch. | Gives an existing renderer decision story meaning. |
| S1 | One recurring inhale and one ending exhale. | A sound the player learns over hours lands without exposition. |
| S1 | Give each required signature a distinct verb. | An underside approach and a crown climb feel like different objectives. |
| S1 | Put a midgame story shock on a milestone, independent of island order. | Creates a turn during exploration without enforcing a timetable. |
| S1 | Make the final boss action an act of care. | Pays off the bell and the reason the player crossed the sky. |
| S1 | Draw progress on an outline map by visiting islands. | Makes the map a record of exploration, using surface information only. |
| S2 | The first common enemy teaches a windup interrupt. | Carries one learned skill from ordinary combat into the boss. |
| S2 | Ride an enemy's updraft into an attack opening. | A threat is also a positional opportunity. |
| S2 | Bait the Guardian into a bell post. | A landmark earns a combat function and a clear co-op call. |
| S2 | Catch a falling friend with the same tool used for navigation. | One mechanic produces a specific story people can tell afterward. |
| S2 | Refuse a critical harvest when the receiving inventory is full. | Gives actionable feedback without managing overflow items. |
| T2 | A bounded line-of-sight pull, with a solid target and cooldown. | Delivers much of a grapple's play at lower physics cost. |
| T2 | Make the ritual hold abortable until the visible commitment. | Gives solo and co-op time to choose where to stand and build. |
| T2 | Explicitly regenerate the arch so it remains recognizable. | Makes any sanctuary choice compatible with the finale. |
| T3 | Name the actual seed's destinations in a repeatable book. | Lets terrain supply landmarks instead of placing markers over hidden resources. |
| T3 | Accept the boss unlock once, then make retries free. | Keeps repeated attempts focused on the fight. |
| T3 | A falling ring with a safe centre and exterior. | Rewards choosing whether to close distance or disengage. |
| T1 | Preserve edits in one common overlay. | Makes the ritual payoff personal and keeps the existing edit cap meaningful. |
| T1 | Distinct-island progress as a small world mask. | Makes parallel expeditions cooperate without personal quest state. |

## Cuts

| Idea | Reason |
|---|---|
| S1 Cloudline and chainable Breath Jars, T2 sail and updraft, and S2 Gangplank and four charms in the same build | They overlap the tether's payoff and require separate movement, temporary collision or balance rules. Keep ordinary blocks as the permanent, low-tech alternative. |
| S1 true darkness and whole-world rebloom as ending dependencies | Full-bright chunk lighting and a second terrain resend put the emotional payoff on the riskiest technical path. The first exhale, night sky and continued arches can carry it. |
| S1 deepest-Knot and S2 repeated boiler searches | Mandatory hidden chambers turn a rewarding blind dig into a time gate. Put the post-ritual material on exposed natural shelves. |
| S1 narrow rhythm input, S2 repeatable nine-toll defence, and online-player quorum | Latency, a missed cue or one idle player taxes a shared emotional beat. Keep a player-driven pause and an explicit final strike. |
| S2 uninvited player Hook, broken deck tiles, and Stay/Sail reset | Forced movement creates griefing, disappearing floors multiply wipe causes, and a fresh seed is outside the ending's core payoff. |
| S2 phase-tagged hidden histories and T2 deletion of changed-island edits | Both undermine familiar routes or complicate their capacity. The shared overlay makes the ritual a reveal of the player's own work. |
| T1 tier gates past iron, duplicate Keepsake crafting, and mob-only Cinder farming | These repeat ingredient handling and make combat an acquisition toll. Use one Bell and give danger and exploration independent value. |
| T3 shard provenance on every item and a mandatory map recipe | A world mask tracks exactly the relevant fact. A free surface-only map is enough for navigation. |

## Code checks

- [World layout and landmarks](../../../src/world.c) guarantee the roster cited by S1 and S2, with optional duplicate types after the base slots. Phase suppresses the ancient tree and Ruins arch in the current landmark pass. This is a compatibility finding, not an objection to explicitly proposed generator changes.
- [Server](../../../src/server.c), [inventory](../../../src/inventory.c) and [README](../../../README.md) corroborate the current full-hotbar loss, locked storage, decorative furnace/chest and disconnect-clears-inventory baseline.
- [Persistence](../../../src/persist.c) already saves the phase array with world edits. An entry still needs to give its new flag, inventory and phase changes one transaction boundary.
