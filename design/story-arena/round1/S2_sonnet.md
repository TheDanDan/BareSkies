# BareSkies: Keelsong

## 1. Title & logline

**BareSkies: Keelsong.** *The islands you stand on are lifeboats, their deep keels are hulls, and the last crew member has been singing them aloft, alone, for six hundred years. Wake the engines, climb to the helm, and convince them to let someone else take the wheel.*

Design thesis: **every system is a question about what goes in your nine slots, and every good moment is one a friend can ruin or save.**

---

## 2. Premise & lore

### Why the islands float

Six centuries ago the ground burned. Eleven-odd hill towns did the only thing left: they cut their hills free, hollowed the rock beneath into hulls, lit boilers in the deepest rooms, and sang them into the sky. Each island was a **ship with a job**:

| Island type | Ship name | Job |
|---|---|---|
| Forest (home) | the *Hearth* | flagship, where people lived |
| World Tree | the *Mast* | held the fleet's sail-song |
| Cloud Sea | the *Canvas* | caught wind |
| Crystal Grove | the *Lantern* | navigation |
| Ember Isle | the *Stove* | fire for every boiler |
| Sky Ruins | the *Chapel* | where the bells were cast |
| Badlands | the *Purse* | gold, for bell-metal |
| Sky Meadow / Lush Caves | the *Cistern* | water |
| Cherry Grove, Highlands, Mushroom, Ice Spikes | the *Garden*, the *Signal*, the *Pantry*, the *Icebox* | optional ships |

Then the boilers went out, the crew grew old, and the fleet stopped. One person refused to let it fall: **Aster, the helmsman**, who took over the song alone. The islands still float because Aster has not stopped singing. That was six hundred years ago. Aster has become the **Sky Guardian**, a Breeze (breath with no body left around it), and remembers only one rule: *nobody touches the engines, because if anything changes, they might fall.*

### What the ritual means

The **Keelsong** is the shift change. You cast a bell, give it the fleet's four voices, and hold a vigil through nine tolls. The boilers catch. The islands run hot (that is the Nether phase: decks scorching, fungus blooming off the heat) and the fleet can carry itself again. Aster hears it and takes it for an attack.

The boss fight is therefore a handover. You are beating someone until they are tired enough to put a job down.

### Tone and delivery

Warm, wry, nautical, a little sad. Never grimdark, never exposition-heavy. Total written text is under 3 KB of flash, delivered through:

- **The Log**: a written book every player gets on first join. It has 3 pages at the start and gains pages as the world earns them (13 pages total). Voice: a ship's cook with opinions.
  - p.1: *"If you're reading this then the Hearth has a passenger again. Rules: don't eat the podzol. Don't dig straight down. Don't answer the singing."*
  - p.6: *"Took the captain soup today. Year 41 of the song. Captain said thank you without stopping. I did not know a person could do that."*
  - p.13 (after the boss): *"Whoever you are. If it's over, make sure someone brings them soup."*
- **Item lore** on signatures: Magma Block, *"A coal from the Stove. Still cross about it."*
- **Chat lines from Aster**, rare and escalating: `<...> someone is walking on my ships` → `<...> please put that back` → `<...> I am so tired. Come up, then.`
- **Titles** for act changes, **action bar** for island names, **boss bar** for the vigil and the fight.

---

## 3. Act structure and time budget

Target: **3 h 35 min** first run. A fast group does 2:50, a dawdling solo player about 4:10.

### Act I: Landfall (0:00–0:40)

- **Goal:** iron pickaxe, Tether Hook, first crossing.
- **Islands:** Hearth plus its nearest neighbour.
- **Learned:** wood → stone → furnace → iron; bridging; that keels are hollow (most players break into their first cave while chasing an iron vein); that the void is forgiving once and expensive four times.
- **Emotional beat:** "I'm very small and that's a long way down."
- **Set-piece: the first crossing.** A one-wide bridge over 15–25 blocks of nothing. At the midpoint, the first Gullbat (phantom) is scripted to make one pass, shrieking, without hitting anyone. Title: **The Hearth** / *1 of 9 ships still answering* (numbers from the seed).

### Act II: The Four Voices (0:40–1:50)

- **Goal:** collect the four Voices in any order: Root (*Mast*), Glass (*Lantern*), Ember (*Stove*), Cloud (*Canvas*). Craft a first Charm.
- **Islands:** four guaranteed islands plus whatever lies between them.
- **Learned:** each ship has a different danger (climb, dark, edges, open air); Charms define roles; spyglass reading names distant islands.
- **Emotional beat:** competence. "I know how to take an island now."
- **Set-piece: the Caulker in the *Lantern*.** The first descent into Crystal Grove's keel for amethyst wakes a Caulker (Creaking model). It only moves while nobody is looking at it. Solo players learn to mine backwards. Groups discover the sentence "do NOT stop looking at it" and say it for the rest of the game.

### Act III: The Keelsong (1:50–2:25)

- **Goal:** gold from the *Purse*, lodestone from the *Chapel*, cast the bell, **choose which island to moor on**, survive the vigil.
- **Islands:** Badlands, Sky Ruins, then the chosen Mooring.
- **Learned:** the Mooring island is the only one that keeps its face. Players must decide what they love.
- **Emotional beat:** commitment, then awe.
- **Set-piece: the Vigil.** Nine tolls, darkening sky, things climbing up over the coastline, and on the ninth toll every other island in view turns crimson.

### Act IV: Running Hot (2:25–3:08)

- **Goal:** find and light **3 boilers** in the keels of any three Nether-phase islands; diamond gear; Stoked Blade; Grounding Rods.
- **Islands:** any three or more changed islands. The group picks its own route.
- **Learned:** familiar geometry, hostile materials. The cave you found in Act II is still there, and it is now full of soul fire.
- **Emotional beat:** homecoming to a place that has changed.
- **Set-piece: holding pressure.** Lighting a boiler starts 45 seconds of Stokers (blazes) while someone must stay within 4 blocks of it. The third boiler makes a pillar of cloud erupt from the Hearth's spawn point, visible from everywhere.

### Act V: The Helm (3:08–3:35)

- **Goal:** pack nine slots, step into the updraft, beat Aster.
- **Islands:** the Helm, a deck generated 70 blocks above the Hearth.
- **Learned:** nothing new. Every mechanic of the game comes back as a counter.
- **Emotional beat:** mastery, then tenderness.
- **Set-piece:** the three-phase fight, and then the Breeze sitting down on the deck.

---

## 4. Progression chart

### Seed robustness

**No new generator guarantee is needed.** `world.c:514` already places Forest, Crystal Grove, Ember Isle, Cloud Sea, World Tree, Sky Ruins, Badlands and one of {Sky Meadow, Lush Caves} in every world, then fills slots 9–11 with random types. The critical path uses exactly those eight roles. Extra islands, including duplicates, are optional ships that add boilers, ore and Log pages, and never gate anything.

The only new requirement is a **minimum yield** rule: each critical island's generator pass must produce at least 12 minable signature blocks. A host test over 10,000 seeds verifies it.

### The chain

```
ROLE (island)          SIGNATURE              UNLOCKS                 GATE IT OPENS
-------------------------------------------------------------------------------------------
Hearth   (Forest)      logs, iron             iron tools, Tether Hook leaving home safely
Mast     (World Tree)  flowering azalea  ──┐   Choir Bloom charm       VOICE OF ROOT
Lantern  (Crystal)     amethyst shard    ──┤   Spyglass, Ember Lens*   VOICE OF GLASS
Stove    (Ember)       magma block       ──┤   Ember Lens charm        VOICE OF EMBER
Canvas   (Cloud Sea)   pearl froglight   ──┘   Gust Jar charm          VOICE OF CLOUD
Purse    (Badlands)    gold ore          ──┐   Bell metal
Chapel   (Sky Ruins)   lodestone         ──┘   Bell, Anchor charm      THE BELL
Cistern  (Meadow|Lush) sponge | glow berries   Tonics (healing)        surviving the Vigil
                                                     │
                                   BELL + 4 VOICES + 9-TOLL VIGIL
                                                     │
                                          ═══ THE KEELSONG ═══
                                                     │
                    NETHER PHASE: quartz, nether gold, glowstone, blaze rods
                                                     │
                        Stoked Blade + Grounding Rods + 3 BOILERS LIT
                                                     │
                                          UPDRAFT TO THE HELM
                                                     │
                                       ASTER, THE SKY GUARDIAN
                                                     │
                                            STAY  or  SAIL
```
*\*needs a second signature as well.*

*(\* Ember Lens is Stove + Lantern. It is the only charm that needs two ships.)*

### Optional ships (never required)

| Island | Bonus |
|---|---|
| Cherry Grove (*Garden*) | Tonics crafted from spore blossom come out 8 at a time instead of 4 |
| Highlands (*Signal*) | Standing in a stone circle and using the spyglass names every island in view at once |
| Mushroom (*Pantry*) | Shroomlight fed to a boiler counts as lighting it with no Stoker wave (one use per world) |
| Ice Spikes (*Icebox*) | Blue ice placed on the Helm deck is slippery for Aster's dive: a dive over it skids into a 4 s stun |

### Gear ladder

There are only **four tool tiers and four charms**. Armour slots are locked, so armour does not exist. Defence is charms, blocks and footwork.

| Tier | Items | Unlocks | Typical time |
|---|---|---|---|
| 0 Wood | pickaxe, axe, sword | stone | 0:05 |
| 1 Stone | pickaxe, sword | iron and copper ore | 0:15 |
| 2 Iron | pickaxe, sword, **Tether Hook**, **Gangplank** | gold, lodestone, diamond ore; fast crossings | 0:35 |
| 3 Diamond → Stoked | pickaxe, sword → **Stoked Blade** (Act IV) | fast keel digging to boilers; boss-viable damage (9) | 2:35 |

**Charms only work in the offhand.** You carry one active effect, so the offhand slot is your class.

| Charm | Role | Effect |
|---|---|---|
| **Gust Jar** (Cloud) | Scout | Jump again in mid-air once per 4 s. Resets on landing on a block. |
| **Choir Bloom** (Root) | Medic | Sneak still for 2 s: you and allies within 6 blocks heal 2 HP/s for 4 s. 25 s cooldown. |
| **Ember Lens** (Ember + Glass) | Striker | Fire immune. +3 damage to stunned targets. |
| **Anchor Stone** (Chapel) | Warden | No knockback. Mobs within 12 blocks prefer to target you. |

Solo players craft several and swap them through the hotbar, at the cost of a slot. A group of four each takes one and has a full party without any class-selection code.

### How it works in nine slots

The hotbar is designed to be **one slot short of comfortable** at every stage:

| Stage | Typical hotbar | The squeeze |
|---|---|---|
| Act I | pick, axe, sword, logs, planks, cobble, coal, raw iron, *free* | "Do I carry the axe across?" |
| Act II | pick, sword, Hook, Gangplank, cobble, Tonic, spyglass, signature, *free* | One free slot for loot means one ship per trip, or a camp chest. |
| Act IV | pick, Blade, Hook, cobble, Tonic, copper, quartz, fuel, *free* | Mining run or fighting run, not both. |
| Boss | Blade, Hook, cobble, Rods, Tonic, Tonic, Gangplank, pick, *flex* | The flex slot is the build decision (see §8). |

Chests (9 slots) are the pressure valve. A forward camp with a chest on each ship becomes a natural, player-invented base network.

---

## 5. Recipes (15 new)

Smelting is a furnace rule and not a recipe: hold raw iron, copper or gold, right-click a furnace with coal in the hotbar, and one coal smelts up to 8 over 4 seconds.

| # | Result | Inputs | Shape / note |
|---|---|---|---|
| 1 | Iron Pickaxe | 3 iron ingot, 2 stick | vanilla |
| 2 | Iron Sword | 2 iron ingot, 1 stick | vanilla, 6 dmg |
| 3 | Diamond Pickaxe | 3 diamond, 2 stick | vanilla |
| 4 | Diamond Sword | 2 diamond, 1 stick | vanilla, 7 dmg |
| 5 | **Tether Hook** (fishing rod) | 2 iron ingot, 1 copper ingot, 1 stick | 2×2 |
| 6 | **Gangplank ×8** (scaffolding) | 3 planks over 2 sticks | 3×2 |
| 7 | Spyglass | 1 amethyst shard, 2 copper ingot | vanilla |
| 8 | **Tonic ×4** (honey bottle) | 1 apple + 2 glow berries, *or* 1 apple + 1 sponge | heals 8 HP; stacks to 16 |
| 9 | **Gust Jar** (wind charge, never consumed) | 1 pearlescent froglight, 3 copper ingot | 2×2 |
| 10 | **Choir Bloom** (flowering azalea) | 3 flowering azalea leaves, 1 iron ingot | 2×2 |
| 11 | **Ember Lens** (fire charge) | 2 magma block, 1 amethyst shard, 1 iron ingot | 2×2 |
| 12 | **Anchor Stone** (heavy core) | 1 lodestone, 3 iron ingot | 2×2 |
| 13 | **The Bell** | 5 gold ingot, 1 lodestone, 1 stick | 3×3, gold in a dome |
| 14 | **Stoked Blade** (golden sword, glinting) | 1 diamond sword, 2 blaze rod, 1 quartz | 2×2, 9 dmg |
| 15 | **Grounding Rod ×3** (lightning rod) | 3 copper ingot, 1 quartz | 2×2 |

Iron sources are on every island, so losing a tool is never a softlock. Tools still have no durability. Signature blocks refuse to break if your hotbar has no room for the drop (action bar: *"Your hands are full."*), so a Voice can never be silently lost.

---

## 6. Ritual: the Keelsong

### Ingredients
The Bell, plus one of each Voice: **flowering azalea leaves, amethyst shard, magma block, pearlescent froglight**.

### Place
**Any island you choose**, under open sky. That island becomes the **Mooring** and keeps its terrain and every build exactly as they are. This is the best decision in the game, and groups will argue about it. Most moor on the Hearth because their house is there. Some will moor on the Cherry Grove because it's pretty, and then spend Act IV living with that.

### Action, in four beats

1. **Hang it.** Place the Bell. Right-click it empty-handed. Every player sees the title **"Who is calling?"** and the action bar shows four empty notes: `♪ ♪ ♪ ♪`.
2. **Give it the four voices.** Right-click the Bell with each Voice. Each one is consumed, plays a different note of a chord, fills one note on the action bar, and changes the air:
   - **Root**: leaves spiral up out of the ground around the Bell (`cherry_leaves` particles).
   - **Glass**: amethyst chimes, `end_rod` sparks shooting outward in a ring.
   - **Ember**: a low rumble, `lava` particles popping along the ground.
   - **Cloud**: the rain level packet ramps to 0.4 and the sky goes pewter.

   In a group, the game asks each player to give a different Voice if possible. There is no enforcement; the chat line says `Alex gave the Bell its Root.` and that is enough to make people want their turn.
3. **Keep the Vigil.** A boss bar appears: **The Keelsong, 0/9**. Every 10 seconds the Bell *hums* (note particles for 2.5 s). **Somebody must strike it during the hum.** A good strike advances the toll. A missed hum costs nothing but time. Meanwhile Deckhands climb over the nearest coastline, 2 at tolls 1–3, 3 at tolls 4–6, 4 at tolls 7–8 (halved solo), and they walk toward the Bell. A Deckhand that touches the Bell knocks one toll off.

   With one player this is a rhythm: fight, fight, run back, ring. With four it becomes a ringer and three defenders, then somebody gets shoved off the edge at toll 7 and the ringer has to decide whether to hook them out of the air or keep the beat.
4. **The ninth toll.** No mobs. Every Deckhand stops and turns to face the Bell.

### Effect
- Thunder level ramps to 1.0 and time sweeps to dusk over 4 seconds.
- Silence for 1.5 s. Then the ninth strike with `bell_resonate` and `warden.sonic_boom` at low pitch.
- Title: **KEELSONG** / *the boilers are catching*.
- A wave of `flame` particles rolls outward from the Mooring's coastline, and islands flip in order of distance, **one island every 1.2 seconds**, nearest first, so players watch the change travel to the horizon. (Each island's swap is atomic; the stagger is just the order of the queue.)
- Resent chunks carry Nether-phase biome ids, so the sky and fog over changed islands turn rust-red while the sky over the Mooring stays blue. Standing on the Mooring at the end, you are on the last blue island in the world.
- Chat, after 6 seconds of nothing: `<...> what have you done to my ships`

### Other islands and their edits
Every other island regenerates as crimson, warped or soul-sand. **Edits are tagged with the phase they were made in.** An overworld-phase edit on a changed island is kept but not applied. Edits made in Nether phase apply only in Nether phase. Edits over the void belong to no island and always apply, so **your bridges survive**, and because the geometry is identical they still connect. Players standing on a changing island are lifted to the Bell first. Chests on a changed island keep their contents and reappear in place (the chest is the one block exempt from hiding).

### Reversibility
**Yes.** Use a sponge or a Tonic on the Mooring Bell while sneaking: *"Bank the fires?"* Sneak-use again within 5 s to confirm. All islands flip back, the hidden overworld builds return, the Nether builds go to sleep, and lit boilers stay lit. Re-kindling needs a fresh Vigil but no new Voices. Reversal costs almost nothing in code once edits are phase-tagged, and it removes the single scariest thing about the ritual: ruining a friend's house.

**Position on the End:** not a third terrain phase. A third full palette and a second ritual add cost and dilute this one. The End is the boss arena.

---

## 7. Core systems and moment-to-moment fun

### Traversal
Three tools, three feelings.

- **Blocks**: slow, safe, permanent. Act I.
- **Gangplank**: one use lays 6 planks in a straight horizontal line from the edge you're facing. A 30-block gap is 5 clicks and roughly 8 seconds, which is just enough time for a Gullbat to notice you.
- **Tether Hook**: use it while aiming at any block within 20 blocks and you are flung toward that point (server raycast + one velocity packet, 2.5 s cooldown). Aim at a cliff face on the next island to take a gap in one swing. Aim at the underside of an overhang to reach a keel cave mouth.

**The Catch.** The Hook's raycast also hits players, and hooking a player pulls *them to you*. A friend falling past the coast can be yanked back before they hit the void. This is one extra branch in the raycast and it will produce most of the stories people tell about this game. A successful Catch plays the levelup sound for both players and posts `Sam caught Alex.` in chat.

It works as a prank too. That is intended.

### Edges are the real enemy
The generator already knows each column's distance to the coast. Deckhands use it: they path to the side of you *away* from the edge and shove. So every surface fight has a positional layer for free: fight with your back to a tree, build a kerb, kite them to the coast and make them shove each other off. No arena design is needed, because every coastline is one.

### Keels and caves: push your luck
Depth is the difficulty slider. Mob spawn weight rises with depth below the island's surface, and so does ore value (diamond is already restricted to 20+ blocks down). Two rules create the tension:

- Your hotbar fills as you go, so every good vein is a question of "one more or go home".
- Breaking through the underside is possible. A player strip-mining low in a keel can open a hole straight into the sky. You hear wind (a looped `elytra.flying` sound at low volume) one block before it happens. That is the only warning.

### Exploration rewards
Every natural cave on a seed hashes to one of four contents: an ore pocket (50%), a diamond seam (20%), a Caulker nest with a double seam (20%), or a **Log page** carved on a sign in a tiny room (10%). Deterministic from the seed, nothing stored but the page bitmask.

### Combat
Short and readable. 20 HP, no armour, no hunger. You regenerate 1 HP per 3 s after 8 s without taking damage; Tonics heal mid-fight. Every enemy attack has a tell of at least 0.6 s. The universal skill is **stagger**: hitting an enemy during its wind-up cancels the attack and stuns it for 1.5 s. Players learn it on Deckhands in Act I and use it to beat the boss in Act V.

### What a 10-minute slice feels like

| Minute | Typical beat |
|---|---|
| 0–2 | Look across a gap. Spyglass it: *"The Purse. Gold in its bones."* Argue about loadout. |
| 2–4 | Cross. Something goes slightly wrong. |
| 4–7 | Take the island: surface fight, find a way down, mine. |
| 7–9 | Hotbar is full, something is following you. Push or leave. |
| 9–10 | Get home with it, craft the thing, see the next gap differently. |

---

## 8. Mobs and the boss

### Mobs (6 types, hard cap 12 entities)

| Mob | Model | Where / when | Behaviour | Tell and counter | Co-op moment |
|---|---|---|---|---|---|
| **Deckhand** | Husk | Surfaces at night; Vigil | Circles to your inland side, then shoves (4 dmg, big knockback) | Raises arms 0.7 s. Stagger it or sidestep. | Two players back to back are unshovable in practice. |
| **Bilge** | Silverfish | Keels | Sleeps in rock. Wakes in threes when you mine 6 blocks quickly. 2 dmg. | Scratching sound first. Mine slower, or wall them off. | The fast miner aggroes, the other one guards. |
| **Gullbat** | Phantom | Over gaps, night | Only targets players with void under their feet. 3 dmg + knockback. | Screech 1 s before the dive. Get to solid ground or swing. | One bridges, one rides shotgun. |
| **Caulker** | Creaking | Deep caves, Crystal keel | **Moves only when no player has it within a 50° view cone.** Fast, 7 dmg. | Wood creak when it starts moving. Keep eyes on it. | "Don't stop looking at it" / "I blinked." |
| **Stoker** | Blaze | Nether phase, boilers | Three fireballs as instant ray attacks, 3 dmg each, then vents for 2.5 s and sinks to head height | Spins up with smoke 1 s. Break line of sight, punish the vent. | Warden draws the volley, Striker punishes. |
| **Ash Deckhand** | Zombified Piglin | Nether phase surface | A Deckhand that calls one friend when first hit, unless it is staggered by the first hit | Snort 0.6 s. Open with a stagger. | Whoever lands first decides how big the fight gets. |

State per entity is about 28 bytes (type, HP, position, velocity, state, timer, target), so 12 slots is under 400 bytes of RAM.

### Boss: Aster, the Sky Guardian

**Model:** Breeze. **HP:** 300 solo, +150 per extra player. **Target length:** 7–10 minutes for a winning attempt.

**Summoning.** Light the third boiler and a column of cloud particles rises from the Hearth's spawn point. Stepping into it applies Levitation until you reach the Helm, 70 blocks up. The fight begins when every online player is on the deck, or 30 s after the first one.

**Arena.** A round deck of dark oak, radius 18, no railing, a ship's wheel of fences in the middle and four bell posts at the compass points. The deck is divided into 8×8 tiles for crumbling, tracked in a 64-bit mask that is never saved.

**The one rule that makes it a skill test:** Aster takes **25% damage normally and 150% while stunned.** Button-mashing takes half an hour. Earning stuns takes eight minutes.

#### Phase 1: The Watch (100–66%)
*Teaches the three counters.*

| Attack | Telegraph | Effect | Counters | Earns a stun? |
|---|---|---|---|---|
| **Gale** | Aster turns to a player; a line of `cloud` particles draws along the floor for 1.3 s | 6 dmg, 12-block knockback along the line | Step off the line. Or place a block in it: blocks stop wind. Anchor Stone ignores the push. | No |
| **Updraft** | A 4-wide ring of `gust` particles on the deck for 1.8 s | Launches anyone inside 10 blocks up | Step out. **Or step in on purpose**, rise to Aster's hover height and hit it in the air. | Yes, 3 s, on an airborne hit |
| **Dive** | Aster rises, a `whistle` rises in pitch for 1.2 s, the target glows | Slams the target's position *as it was when the whistle ended*, 9 dmg | Move late. **Stand in front of a bell post and dodge at the last moment**: Aster hits the bell. | Yes, 5 s, on a bell |

#### Phase 2: The Storm (66–33%)
*Takes away the floor and tests the loadout.*

- Every dive that hits the deck permanently (for this attempt) removes a tile. The Hook and Gangplank are now mobility tools.
- New attack, **Lightning**: a ring of `electric_spark` appears under one player for 2 s, then a bolt hits for 10 dmg in a 3-block radius. **A Grounding Rod placed within 10 blocks pulls the bolt to itself.** A rod within 4 blocks of Aster stuns Aster for 6 s.

The expert play is baiting: place a rod, then lure Aster over it with a dive. In a group this becomes a call-out. "Rod's by the north bell, bring it to me."

#### Phase 3: The Last Watch (33–0%)
*Tests nerve.*

- The music disc `otherside` starts for all players. A wind now blows constantly, shown by drifting particles, and rotates 90° every 20 s with a 3 s warning.
- New attack, **Inhale**, every 25 s: everyone is pulled toward Aster for 2.5 s while the Breeze charge sound climbs, then a burst deals 14 dmg to all players in line of sight.
  - Survive it: get behind placed blocks.
  - **Beat it: land a hit in the last 0.6 s.** That is a parry. Aster is stunned for 7 s and the burst never happens. This is the stagger rule players have been using since their first Deckhand.
- At 5% HP, Aster stops attacking. Boss bar name changes to **Aster, very tired**. The final hit is free.

#### Failure and retry
Death sends you to the Hearth as normal, with inventory. The updraft is right there, about 25 s back to the fight. **Each death while the fight is live heals Aster 5%.** If all players are off the deck for 60 s, the fight resets to the start of the highest phase reached, with tiles restored.

#### AI
Attacks are hand-authored state machines. Choosing between them is a weighted scorer: **5 options (Gale, Updraft, Dive, Lightning, Inhale) × 8 features = 40 signed bytes**, with features such as nearest-player distance, players airborne, players clustered, blocks placed in the last 5 s, lowest player HP, time since this attack, deck remaining and phase. Tuned in a PC sim against scripted players toward a 35–50% first-attempt win rate. Effects fall out on their own: turtle behind walls and it prefers Lightning; bunch up and it prefers Updraft.

#### The nine-slot loadout

A recommended solo kit, with the reason each slot is there:

```
[1] Stoked Blade     damage
[2] Tether Hook      crossing missing tiles
[3] Cobblestone x64  Gale walls, Inhale cover
[4] Grounding Rod x6 Lightning, stuns
[5] Tonic x16        sustain
[6] Gangplank x16    rebuilding deck
[7] Diamond Pickaxe  removing your own bad walls
[8] Spare Charm      swap Gust <-> Ember between phases
[9] FLEX             more rods? blue ice? a second Tonic stack?
[offhand] Gust Jar
```

A four-player party instead splits it: the Warden brings walls and stands in Gales, the Scout brings the Hook and Catches people falling off broken tiles, the Striker brings nothing but damage and waits for stuns, the Medic brings rods and Tonics and runs the lightning game.

### Reward and ending
Aster sinks to the deck and the Breeze model is replaced by an **Allay**: small, blue, and finally not singing. Title: **You can stop now.** Every player receives **Log page 13** and a named item, *Aster's Whistle*. All islands cool back to the overworld in the same travelling wave as the ritual, in reverse, and a scoreboard book is handed out: total time, deaths, void falls, Catches, and who rang the ninth toll.

Then two bells on the deck:
- **Stay.** Ring the port bell. The world continues forever, the Allay lives at the Hearth, and the Keelsong can be rung for fun.
- **Sail.** Ring the starboard bell, all players within 30 s. It runs the existing `/newworld` with a fresh seed, and each player keeps their offhand charm. New Game+, for about twenty lines of code.

---

## 9. Guidance without markers

Nothing points at anything hidden. Islands aren't hidden, so the game helps with *which* and leaves *how* and *where underneath* to the player.

1. **The Log.** Each page that unlocks ends with one plain lead, naming a ship and describing it by look. *"Glass next. The Lantern is the one that glitters after dark."*
2. **The Spyglass.** Hold a spyglass on a distant island for 2 s and the action bar names it with a line of character: *"The Stove. Black decks, tall funnels. Bring something to stand on."* One raycast against island bounds. This is the main navigation verb, and in co-op it makes a lookout.
3. **The Manifest** (the owner's map quest). A vanilla filled map found in the Hearth's first crafted chest. The server draws it from the generator: unvisited islands are faint grey silhouettes, and setting foot on one inks it in colour with its ship name. It never shows caves, ores or boilers.
4. **Landmarks.** The World Tree and the Sky Ruins arch are visible from far off and are both critical stops.
5. **Sound, underground only.** Boilers thump like a slow heartbeat, audible within 24 blocks through rock and louder as you dig closer. There is no direction arrow and no particle. You find them with your ears.
6. **Aster's chat lines.** They react to progress and double as a nudge. If no story flag has changed in 20 minutes, one hint fires: `<...> at least you have not found the gold`.
7. **The sky.** After the ritual, blue sky means unchanged. After the third boiler, the cloud column over the Hearth is the only instruction needed.

---

## 10. Story state bits (16 bytes)

Per world. **Position: story progress is shared per world**, gear and charms are per player. Co-op falls apart if one friend is on a different act.

```c
struct story {                 // 16 bytes, saved beside the island phase bytes
    uint8_t  flags;            // 0 bell placed, 1 ritual done, 2 fires banked, 3 helm open,
                               // 4 boss dead, 5 manifest found, 6 pantry skip used, 7 sailed
    uint8_t  voices;           // low nibble: 4 Voices given; high nibble: highest boss phase reached
    uint8_t  mooring;          // low nibble: island index; high nibble: Aster chat line reached
    uint16_t visited;          // 11 bits: islands inked on the Manifest
    uint16_t boilers;          // 11 bits: boilers lit
    uint16_t log_pages;        // 13 bits: Log pages unlocked
    int16_t  bell_x, bell_z;   // Mooring bell position
    uint8_t  bell_y;
    uint16_t minutes;          // play time, for the ending book and the hint timer
};  // packed
```

Not saved on purpose: Vigil tolls, boss HP, crumbled tiles, mobs, cooldowns. A power cut restarts the current set-piece, which is fine.

---

## 11. New server rules and cost

Estimates against the current ~105 KB flash / ~92 KB RAM and the 256 KB / 140 KB budget.

| # | Rule | Code | ~Flash | ~RAM |
|---|---|---|---|---|
| 1 | Per-player inventory persists by name across disconnects (today it is cleared, which would break a 3-hour game played over two evenings) | S | 2 KB | 0.2 KB |
| 2 | Working chests, 9 slots, 16 chests max | M | 4 KB | 1 KB |
| 3 | Furnace smelting rule | S | 1 KB | <0.1 KB |
| 4 | 15 recipes, signature drops, "hands full" rule | S | 2 KB | 0 |
| 5 | Minimum signature yield in generator + host test | S | 1 KB | 0 |
| 6 | Regen and Tonic healing | S | 1 KB | <0.1 KB |
| 7 | Tether Hook raycast, including player targets | M | 3 KB | 0.1 KB |
| 8 | Gangplank line placement | S | 1 KB | 0 |
| 9 | Four offhand Charms | M | 3 KB | 0.1 KB |
| 10 | Mob core: 12 slots, spawning, pathing on heightfield, stagger | **L** | 14 KB | 2 KB |
| 11 | Six mob behaviours (shove, view cone, void-target, etc.) | M | 6 KB | 0 |
| 12 | Phase-tagged edits + reversal (1 bit per edit) | M | 2 KB | 0.5 KB |
| 13 | Atomic island flip queue, player relocation, biome resend | M | 3 KB | 0.1 KB |
| 14 | Keelsong state machine, particles, weather and time packets | M | 4 KB | 0.1 KB |
| 15 | Boilers placed deterministically in keels + heartbeat sound | M | 3 KB | 0 |
| 16 | Cave content hash and Log pages | S | 2 KB | 0 |
| 17 | Written books, titles, boss bars, all text | M | 6 KB | 0.2 KB |
| 18 | Spyglass island naming | S | 1 KB | 0 |
| 19 | Manifest map drawn from the generator, sent in strips | M | 3 KB | 1 KB |
| 20 | Helm deck + tile mask + levitation column | S | 3 KB | <0.1 KB |
| 21 | Aster: attacks, phases, 40-byte scorer | **L** | 10 KB | 0.5 KB |
| 22 | Story struct, save/load, ending, Stay/Sail | S | 2 KB | <0.1 KB |
| | **Total** | | **~77 KB → ~182 KB** | **~6 KB → ~98 KB** |

Fits with about 70 KB of flash to spare. **Cut order if it doesn't:** Manifest (19), cave content hash (16), Ash Deckhand, Sail ending. Nothing on the critical path is in that list.

The one bandwidth risk is the island flip: every visible island resends at once. Staggering one island per 1.2 s, which the ritual wants anyway for drama, keeps it inside the existing 35 ms streaming budget.

---

## 12. Fun check

### The three best moments

1. **The first Catch.** About 50 minutes in. A Deckhand shoves someone off the *Stove*. There is half a second of "oh no" in voice chat, a friend flicks the Hook without thinking, and the falling player slams back onto the deck at 2 HP. Chat says `Sam caught Alex.` Nobody scripted it, and it is what they will tell other people about.
2. **The ninth toll.** Every mob stops and turns to the Bell. Silence, one strike, and then the colour red travels outward island by island to the horizon while the players stand on the last blue one, which they chose.
3. **The last parry.** Phase 3, 12% boss health, half the deck gone, the Inhale dragging everyone in and the charge sound climbing. One player walks *toward* it and lands a hit in the last half second. It is the exact input they learned on a husk three hours earlier.

### Biggest risk, and the fix

**Risk: bridging fatigue plus hotbar admin.** With 8–11 islands, gaps up to 40 blocks and nine slots, a careless version of this game is twenty minutes of placing cobblestone and ten of shuffling items. That would sink it around the 75-minute mark, in the middle of Act II.

**Fix, in layers:**
- The Tether Hook arrives by minute 35, *before* the game asks for four crossings. It is the most important item in the progression and its recipe is deliberately cheap.
- Gangplank turns a 30-block bridge into five clicks.
- Bridges survive the ritual, so no crossing is ever built twice.
- Signatures are needed in ones and threes, never in stacks. No recipe or gate asks for more than 5 of anything.
- Playtest metric: **no more than 90 seconds between leaving one island's coast and doing something interesting on the next.** If a build fails that, raise Hook range before touching anything else.

**Secondary risk: a solo player walls on Aster.** Fixes already in the design: phase checkpoints on reset, scaled HP, the Icebox blue-ice trick as a discoverable easy stun, and the scorer is tuned separately for one target.

### Solo vs. 2–4 players

| | Solo | 2 players | 3–4 players |
|---|---|---|---|
| **Charms** | Craft two or three, swap through a hotbar slot | Pick a pair: usually Scout + Medic | Full party of roles |
| **Falling** | Gust Jar is your safety net | You are each other's safety net | A designated catcher emerges |
| **Caulker** | A horror game. Mine backwards. | One watches, one mines | One watches, the rest do something stupid |
| **Vigil** | Fight-run-ring rhythm, half waves, ~3.5 min | Ringer and defender | Defending a perimeter, ~2 min of shouting |
| **Mooring choice** | A private aesthetic decision | A negotiation | A political event |
| **Act IV boilers** | 3 boilers in sequence | Split to 2 at once, regroup | Split into pairs, race |
| **Aster** | A duel about timing: parries and bell-dives | Bait and punish | A raid: rod calls, catches off broken tiles, stacked stuns |
| **Length** | ~3:50 | ~3:25 | ~3:00 |

The same rules produce all four games. Nothing in the design checks player count except mob wave size and boss HP.
