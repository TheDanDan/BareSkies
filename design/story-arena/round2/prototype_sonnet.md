# BareSkies: The Relief Watch

*Prototype by the Claude Sonnet 5.5 judge, built from the five round-1 entries.*

## Lineage

| Element in this prototype | From | What changed here |
|---|---|---|
| Held inhale that never exhales; bright nights as the mystery; first real night as the reward | S1 | Kept as the spine. |
| Islands as lifeboats with boilers; the guardian as a crew member nobody relieved; Breeze becomes an Allay | S2 | Merged into the spine: the players are the relief shift, and the Nether phase is them taking the weight. |
| Tether Hook by minute ~30, and the Catch | S2 | Kept nearly as is. |
| Temporary bridge blocks outside the edit budget (Skyline) | S1 (Cloudline) | Kept; accepts crimson and warped planks so it still works after the ritual. |
| Vertical launch item | S1 (Breath Jar) + S2 (Gust Jar) | Merged into one charm. |
| One verb per required island; signatures set world flags and are never carried | S1 | Kept. |
| Offhand charms as classes | S2 | Cut from four to three. |
| Universal stagger, ending in a final parry | S2 | Extended: each of the three boilers rehearses one boss attack before the boss uses it. |
| Seven bell strokes; farthest-island-first ignition | S1 | Kept. |
| Coast assault during the ritual; mobs freeze and face the bell | S2 | Folded into strokes 4–7 of the same ritual. |
| All edits kept in place; reversed only by the ending | S1 (also T1, T3) | Kept. No phase-tagged edits. |
| Commit first, consume second; cancellable until the last step | T1, T2 | Kept. |
| Pending-reward rule for a full hotbar | T1 | Kept for the few unique items. |
| Guidance text that names this seed's real islands | T3 | Applied to the Log and the spyglass. |
| Spyglass island naming; ink-to-colour map; heartbeat hot-and-cold; stuck detector | S2; S1; S1/S2; S1 | Combined into one guidance ladder. |
| View-cone Creaking; cliff-charging hoglin | S1, S2 | Kept. |
| Contracting ring where the answer is to run inward | T3 | Becomes the boss's Updraft variant in phase 2. |
| Summon unlock saved as a flag | T3 | Kept: a wipe never costs an item. |
| **New in this prototype** | — | Boilers as boss rehearsal; a phase 3 played by ringing whichever bell is glowing (no timing window); a boss arena that depends on no landmark, because the arch and World Tree stop generating when their island turns (`world.c:854`); a full soft-lock audit built on the fact that turned islands have no iron, coal, copper or diamond (`world.c:613`). |

---

## 1. Title & logline

**The Relief Watch.** For six hundred years one crew member has stayed awake, holding their breath, so the islands won't fall; you are the next shift, three hundred watches late, and your job is to take the weight off them and put them to bed.

---

## 2. Premise & lore

### Why the islands float

When the ground below the clouds drowned, a fishing town cut its hills loose and rigged them as lifeboats. Each island got a boiler in its belly to hold it up, and one of the crew stood watch over all of them at night, ringing a bell at dawn to be relieved.

Then there was a winter when the boilers went out one by one and nobody could relight them. The crew member on watch that night was called **Wick**. Wick did the only thing left: took one long breath, and held the islands up on it.

Nobody came to relieve them. Wick is still on watch.

That explains three things the player notices in the first hour, none of which the game points out:

- **The nights are bright.** Wick is afraid that if it gets dark they will fall asleep, and if they fall asleep everyone falls.
- **Every few minutes there is a long, low inhale** from high over the home island. There is never an exhale.
- **Wick has no body.** Six centuries of holding one breath has worn them down to the breath. The Sky Guardian is a Breeze.

### What the ritual means

You can't tell Wick to sleep. If they sleep now, the islands drop. First something else has to hold the islands up, which means relighting the boilers, and the boilers will only take fire if the islands are hot.

The **Relief Call** is the bell signal for a change of watch. Ringing it throws heat into every island but the one you ring it on: that is the Nether phase. Then you go down into the burning keels and light three boilers. Then you climb up and tell Wick it's over. Wick, who has not slept in six hundred years and does not believe you, will need convincing.

So the middle of the game is something you choose to do to a world you have come to like, and the end of the game gives it back.

### Tone and delivery

Warm, wry, a little salty early; very quiet late. The whole script is under 3 KB.

- **The Log**, a written book in every player's hotbar on first join, written by the ship's cook. Three pages at first, more as the world earns them.
  - p.1: *"If you're reading this, good, a passenger. House rules. Don't eat the podzol. Don't dig straight down, it isn't very far. Don't answer the breathing."*
  - p.5: *"Took Wick soup tonight. Year forty. They said thank you without letting the breath out. I didn't know a person could do that."*
  - p.9 (after the ritual): *"So you rang it. It will look like you broke everything. It looked like that the first time we lit them, too."*
  - Last page (after the ending): *"Someone should still bring them soup."*
- **Wick's lines**, grey italic chat, one per milestone, getting more lucid:
  `...who is walking on me...` → `...don't put it down, I'll drop them...` → `...it's warm. why is it warm...` → `...that's a boiler. I know that sound...` → `...is it morning? is someone here to take over?`
- **Item lore** on every made item, two lines. The bell: *"Cast to say one word. / The word is 'relieved'."*
- **Titles** for act changes and island names, **action bar** for gates and flavour, **boss bar** for the ritual and the fight.

---

## 3. Acts and time budget

Target **3:30** for a first-time solo player, **3:00** for a group of four.

### Act I: New Hand (0:00–0:35)

- **Goal:** stone tools, iron pick, a Tether Hook, and one crossing.
- **Islands:** Home and one or two neighbours, player's choice.
- **Learned:** mine, smelt, bridge, fall and survive it, stagger a mob.
- **Emotional beat:** *I want to live here.* This act exists to make the ritual cost something. Let them build a stupid house.
- **Set-piece: First Landfall (~0:25).** The first time anyone stands on each non-home island, its name appears as a title with a line from the cook (`Cherry Grove` / *they planted these for a wedding*), once per world. The first one also carries a single Gullbat pass that shrieks past the bridge and deliberately misses.

### Act II: The Rounds (0:35–1:50)

- **Goal:** collect the four Voices and cast the bell.
- **Islands:** six guaranteed islands in any order: four for Voices, two for bell parts.
- **Learned:** one verb per island (go under, go up, go in, climb). Charms. The Caulker.
- **Emotional beat:** *This place is wonderful and something is wrong with it.*
- **Set-piece: The Hitch.** On the third Voice, wherever it happens, the inhale plays and catches halfway, like someone nodding off. Half a second of silence. Title: `the islands dropped`. Every player gets a small downward nudge, dust falls, stone groans for eight seconds, and then the breath picks up again. Nothing is damaged. Now they know what failure looks like.

### Act III: The Relief Call (1:50–2:08)

- **Goal:** choose a sanctuary, prepare it, ring the bell.
- **Islands:** one.
- **Learned:** what they would keep if they could keep one place.
- **Emotional beat:** *Are we really doing this?* No timer. Groups will take a last tour. Let them.
- **Set-piece: Seven Strokes** (§6), ending with a ring of fire closing in from the horizon. It is followed by five minutes with no hostile spawns.

### Act IV: Stoking (2:08–2:55)

- **Goal:** light three boilers in the burning keels. Make the Stoked Blade.
- **Islands:** three required, usually five or six visited on the way.
- **Learned:** listen for the heartbeat, dig to it, and hold it against a test. Each boiler quietly teaches one of the boss's attacks.
- **Emotional beat:** *I know this place and it's wrong*, turning by the second boiler into *it's working*. Their own Act I bridge is still there, oak over crimson.
- **Set-piece: The Third Boiler.** It catches, and for ten seconds every sound in the game stops. Then, above the home island, white cloud steps appear one at a time from the ground up, each on a rising note, until the staircase is out of sight. No text.

### Act V: Relieved (2:55–3:30)

- **Goal:** climb, fight, sing.
- **Islands:** the stair and the deck at the top.
- **Learned:** nothing new. Everything comes back.
- **Emotional beat:** dread on the stairs, fury for two phases, tenderness for the last.
- **Set-piece: The Exhale** (§8). The breath the player has been waiting three and a half hours to hear. Then it gets dark.

### Time check

| Segment | Solo | Cut lever if playtests run long |
|---|---|---|
| Act I | 35 min | Raise iron density on home |
| Act II | 75 min | Require any 3 of the 4 Voices (one popcount) |
| Act III | 18 min | Shorten the coast wave |
| Act IV | 47 min | Require 2 boilers |
| Act V: stair 6, fight with one wipe 19, ending 10 | 35 min | Lower boss HP |
| **Total** | **3:30** | Every lever is a constant |

---

## 4. Progression

### Seed robustness

No new guarantee rule is needed. `init_layout()` (`src/world.c:514`) already places Forest, Crystal Grove, Ember Isle, Cloud Sea, World Tree, Sky Ruins, Badlands and one of Sky Meadow / Lush Caves in every world. **The critical path uses only the first seven.** Everything else, including repeats, is optional.

One host test is added: over 10,000 seeds, each required signature has at least 6 minable blocks reachable by digging.

### Island roles

| Island | Verb | Where the signature is | Gives | Opens |
|---|---|---|---|---|
| Forest (home) | **Build** | Lapis, buried veins | The Manifest (map), handed over on first lapis mined | Seeing the shape of the world |
| Cloud Sea | **Go under** | Froglights hang from the underside of the keel | Voice of **Light**; froglight for the **Gust Charm** | Ritual; vertical movement |
| Ember Isle | **Go up** | Magma on the tall mesa tops, and in veins | Voice of **Heat** | Ritual |
| Sky Ruins | **Go in** | Lodestone lines the cavern ceiling and caps keel tips | Voice of **Memory**; lodestone for the **Anchor Charm** | Ritual; standing in wind |
| World Tree | **Climb** | Flowering azalea is scattered through the giant crown | Voice of **Life**; leaves for the **Choir Charm** | Ritual; healing friends |
| Badlands | **Dig** | Gold, iron pick required | Bell body | Ritual |
| Crystal Grove | **Listen** | Clusters chime when a player passes within 6 blocks | Bell clapper | Ritual |
| Meadow or Lush (guaranteed, optional) | **Dive** | Sponge, or glow berries | A richer Tonic recipe | Nothing. A comfort island |
| Cherry, Highlands, Mushroom, Ice Spikes, repeats | — | Their own signatures | Trinkets and Log pages | Nothing. A lucky seed feels lucky |

**A Voice is earned by mining its signature once, on its island.** That sets a world flag, plays a note and posts `Alex found the Voice of Heat.` Nothing has to be carried to the ritual, stored, or kept from getting lost. The block itself is the player's to keep, craft with or throw away.

### The chain

```
wood ─► stone ─► IRON PICK ──┬─► TETHER HOOK + SKYLINE          (cross anything)
                             │
                             ├─► Cloud Sea   LIGHT  ─┐
                             ├─► Ember Isle  HEAT   ─┤
                             ├─► Sky Ruins   MEMORY ─┼─► 4 VOICES ──┐
                             ├─► World Tree  LIFE   ─┘              │
                             │                                      │
                             ├─► Badlands gold     ──┐              │
                             └─► Crystal amethyst  ──┴─► THE BELL ──┤
                                                                    ▼
                                                            THE RELIEF CALL
                                                                    │
                                                              NETHER PHASE
                                                                    │
                                 blaze rods + quartz ─► STOKED BLADE
                                 heartbeat ─► 3 BOILERS LIT
                                                                    │
                                                                THE STAIR
                                                                    │
                                                  WICK (blade for 2/3, bells for 1/3)
                                                                    │
                                                         THE EXHALE ─► NIGHT
```

There is no End phase. The End is the deck at the top of the stair.

### Gear ladder

Each step changes how you move or fight. Times are typical solo.

| Time | Tier | What it changes |
|---|---|---|
| 0:04 | Wooden pick | You can take stone |
| 0:12 | Stone pick and sword | You can take iron; you can stagger reliably |
| 0:25 | Iron pick and sword | You can take gold, amethyst, lodestone, diamond |
| **0:30** | **Tether Hook** | Look at a block within 20, click, get flung to it. Cliffs, keels and undersides become routes. Also catches friends |
| **0:38** | **Skyline** | One click unrolls 8 blocks of bridge that last 60 s. A 32-block gap is unroll, run, unroll, run |
| ~1:05 | **A charm** | Your offhand becomes your class (below) |
| ~1:25 | Diamond pick and sword (optional) | Faster digging, +1 damage. **Nothing requires diamond** |
| **2:25** | **Stoked Blade** | Damage 9, and a staggered enemy stays stunned 3 s instead of 1.5 |
| 3:30 | **Wick's Feather** | Post-game: slow falling and one double jump |

The important pacing choice is the Hook at minute 30. It is the best toy in the game and it must exist for three hours of it, not the last one.

### The three charms

A charm works only in the offhand, so a player has one at a time. Solo players craft two and swap. Three friends each take one and have a party without any class-selection code.

| Charm | From | Role | Effect |
|---|---|---|---|
| **Gust** | Cloud Sea | Scout | Right-click: launch 10 blocks up, next landing is free. 4 s cooldown |
| **Anchor** | Sky Ruins | Warden | No knockback. Mobs within 12 blocks prefer you |
| **Choir** | World Tree | Medic | Sneak still for 2 s: you and allies within 6 blocks heal 2 HP/s for 4 s. 25 s cooldown |

### Living in nine slots

Three rules keep the hotbar a decision and stop it being a chore:

1. **Tools replace themselves.** An upgrade consumes the previous tier. You never carry two picks.
2. **Story progress is never an item.** Voices are flags, boilers are flags, the summon is a flag. The bell is the only story object, and it sits placed in the world.
3. **Unique rewards wait.** If a crafted Hook, charm or the Stoked Blade has nowhere to go, it is held for that player and delivered when a slot opens: *"Your hands are full. It'll wait."*

| Stage | Typical hotbar | Offhand | The squeeze |
|---|---|---|---|
| Act I | pick, axe, sword, planks, cobble, logs, coal, raw iron, *free* | — | Do I carry the axe across? |
| Act II | pick, sword, Hook, Skyline ×16, cobble, Tonic, spyglass, *free, free* | a charm | Spyglass or a second loot slot? |
| Act IV | pick, Blade, Hook, Skyline ×16, netherrack, Tonic ×8, Vigil, quartz, *free* | a charm | Mining run or fighting run |
| Boss | Blade, Hook, cobble, Tonic ×16, Tonic ×16, Skyline ×16, spare charm, pick, *free* | a charm | Which charm starts the fight, which waits in slot 7 |

---

## 5. Recipes

**14 new recipes.** Smelting is a rule: right-click a furnace holding raw ore, with coal in the hotbar, and the stack smelts at one ingot per second.

| # | Result | Inputs | Note |
|---|---|---|---|
| 1 | Iron pickaxe | 3 iron ingots over a stone pickaxe + 1 stick | Consumes the old pick |
| 2 | Iron sword | 2 iron ingots over a stone sword | Damage 6 |
| 3 | Diamond pickaxe | 3 diamonds over an iron pickaxe + 1 stick | Optional |
| 4 | Diamond sword | 2 diamonds over an iron sword | Damage 7, optional |
| 5 | **Tether Hook** (fishing rod) | 2 iron ingots + 1 copper ingot + 1 stick, 2×2 | No durability |
| 6 | **Skyline ×8** (string) | 3 any-planks over 1 stick, T shape | Crimson and warped planks work |
| 7 | **Gust Charm** (wind charge) | 1 pearlescent froglight + 3 copper ingots, 2×2 | Not consumed on use |
| 8 | **Anchor Charm** (heavy core) | 1 lodestone + 3 iron ingots, 2×2 | |
| 9 | **Choir Charm** (flowering azalea) | 3 flowering azalea leaves + 1 iron ingot, 2×2 | |
| 10 | **Tonic ×3** (honey bottle) | 2 apples, shapeless | Apples already drop from oak leaves. Heals 8 |
| 11 | **Tonic ×8** (honey bottle) | 1 apple + 1 sponge *or* 1 apple + 2 glow berries | The comfort-island version |
| 12 | **The Bell** | Row 1: gold, gold, gold. Row 2: gold, amethyst, gold. Row 3: stick, empty, stick | The only ritual object |
| 13 | **Stoked Blade** (golden sword, glinting) | *Any* iron or diamond sword + 2 blaze rods + 1 nether quartz, 2×2 | Damage 9. No diamond gate |
| 14 | **Vigil ×2** (soul lantern) | 3 soul soil + 1 nether quartz | Place it: your respawn point until you place another |

Also passive: 1 HP every 4 s after 8 s without taking damage. There is no healing in the game today, and without a rule the best potion is dying.

---

## 6. The ritual: Seven Strokes

### Ingredients
The Bell, and all four Voice flags.

### Place
**Anywhere you choose, on open ground with a clear 7×7.** The Log says only: *"Ring it where you would like to wake up."* The island under the bell is the sanctuary. It keeps its terrain and every build exactly as they are.

### Action

1. **Set the bell down.** If a Voice is missing it gives a flat thunk and the action bar says which, in character: *"It has no heat yet."*
2. **The Voices arrive.** If all four are found, four blocks appear around it one by one (froglight, magma, lodestone, flowering leaves), each with its own note, each throwing particles into the bell. Birdsong cuts out. These are displayed by block packets and are never stored.
3. **Gather.** Every online player must be within 8 blocks: `2 of 3 are here`. If someone is AFK, sneaking at the bell for 20 s overrides it.
4. **Ring it seven times.** Any player, any pace, at least 2 s apart. In a group the chat names each ringer, which is enough to make everyone want a stroke. Each stroke is lower than the last and takes something:

| Stroke | What the players see and hear |
|---|---|
| 1 | All ambient sound stops. |
| 2 | Time runs forward to sunset in three seconds. |
| 3 | Petals, leaves and snow fall *upward* around the circle. |
| 4 | The four Voices catch fire. **Things start climbing over the nearest coastline:** 2 Deckhands solo, 4 in a group. They walk at the bell. |
| 5 | Wick, in chat: `...no, it's hot, what are you doing, I'll drop them...` Another wave. |
| 6 | The sky goes blood orange. A heartbeat starts, once a second. Last wave. Before the next stroke the action bar says: *"Once more, and it can't be unrung."* |
| 7 | **Every Deckhand on the island stops and turns to face the bell.** Two and a half seconds of nothing. Then it starts. |

Walking more than 20 blocks away, or a wipe, any time before stroke 7 resets the ritual at no cost.

### Effect

- All non-sanctuary phase bytes and the story flag are committed in one journalled write **before anything is shown**. If the write fails, the bell thunks and nothing has changed.
- Anyone on another island (late joiners) is moved to the sanctuary first.
- The presentation is staggered: terrain is resent **farthest island first, nearest last, two seconds apart**, each with distant thunder and a column of flame at its centre. From the sanctuary, the fire closes in over about twenty seconds. The last island to turn is the one next door. The stagger also spreads the Pico's bandwidth spike.
- Title: **RELIEF CALL** / *keep the fires until morning*.

### Other islands and their edits

Same shapes, Nether materials: crimson, warped and soul-sand surfaces, fungus trees, glowstone where the signatures were, weeping vines where the roots were. **Every player edit stays exactly where it is.** Bridges, holes, houses, chests. Finding your own dirt tower from minute nine standing in a crimson forest costs nothing and is one of the best moments in the game.

### Reversibility

**One-way until the ending, fully undone by it.** Players cannot reverse it themselves. Beating the boss clears every phase byte and the islands bloom back with all edits intact, including ones made while they were burning. No phase-tagged edits and no second snapshot.

---

## 7. Moment-to-moment play

### Traversal: four ways over a gap

- **Blocks** are slow, safe and permanent. You will still build the important bridges by hand, because they are yours.
- **Skyline** is fast and temporary. The blocks live in a 128-entry RAM ring, fade from the near end after 60 s, and never touch the 4,096-edit budget.
- **The Hook** is for anything you can see and reach in one look: a cliff face, an overhang, a keel cave mouth, the underside of the ledge you just fell off.
- **The Gust Charm** is for up.

They combine. Gust up, Hook to the far overhang at the top of the arc, is a move players find on their own and feel clever about for a week.

**The Catch.** The Hook's raycast also hits players, and hooking a player pulls them to you. A friend falling past the coast can be yanked back before the void takes them. Chat: `Sam caught Alex.` It also works as a prank. That is intended.

### Keels and caves: push your luck

Depth is the difficulty slider and the player holds it.

| Depth below surface | Reward | Threat |
|---|---|---|
| 0–15 | Coal, iron, copper (quartz after the ritual) | Deckhands at night only |
| 16–40 | Gold, lapis, diamond where the island has it | One Caulker at a time |
| 40+ and caverns | Signatures on cavern ceilings, boilers, Log pages | Caulkers, plus Stokers after the ritual |

Caverns have no surface marker. You find one because you dug toward something and the wall opened. Breaking through plays a single amethyst resonance. Digging within one block of open sky plays wind, which is the only warning you get that the next block is the void.

### Combat: one rule

Every enemy attack has a sound and a pose at least 0.6 s before it lands. **Hit an enemy during its wind-up and the attack is cancelled and the enemy is stunned for 1.5 s.** That is the whole combat system. You learn it on a husk at minute 12, use it on a blaze at hour 2, and it is the input that beats the boss's worst attack at hour 3.

The second layer is free: every coastline is an edge. Mobs shove hard, and so do you.

### What a 10-minute slice feels like

| Minute | Beat | Choice | Payoff |
|---|---|---|---|
| 0–2 | Look across a gap, spyglass the island: *"The Stove. Black decks, tall funnels."* | Which island, which loadout | A plan |
| 2–4 | Cross | Build it, Skyline it, or Hook it | An arrival, or a good fall |
| 4–7 | Take the island: a fight, a way down | Through the mobs or under them | The signature or the vein |
| 7–9 | Hotbar full, something creaking behind you | One more, or leave | Getting out with it |
| 9–10 | Home, craft | What to make first | The next gap looks smaller |

---

## 8. Mobs and the boss

### Mobs

Five types. Cap of 12 entities including the boss, at most 3 targeting one player, no spawns within 12 blocks of a player or a Vigil. Spawn weight rises with depth and doubles at night.

| Name | Model | Where | Its one question | Behaviour | Counter |
|---|---|---|---|---|---|
| **Deckhand** | Husk (zombified piglin after the ritual) | Surfaces at night; the ritual | *Where is the edge?* | Circles to your inland side, raises arms 0.7 s, shoves for 4 HP with big knockback | Stagger it, or put your back to a tree |
| **Gullbat** | Phantom | Over gaps, Act II onward, max 1 per player | *Are you looking up?* | Only targets players with void under their feet. Screeches 1 s, then dives at where you were. 3 HP, small push | Keep moving, or swing at the bottom of the dive |
| **Caulker** | Creaking | Keels and caverns | *Can you keep your eyes on it?* | **Moves only when no player has it in a 50° view cone.** When unobserved it takes the step that ends behind the nearest player. Creaks on every move. 7 HP hit | Solo: back to a wall, mine sideways. Co-op: "I've got it, you dig" |
| **Bolter** | Hoglin | Burning surfaces | *Can you wait?* | Paws the ground 1 s, then charges 14 blocks in a locked line. **Does not stop at cliffs** | Stand at the edge. Step aside late. Watch it go |
| **Stoker** | Blaze | Burning keels, boilers. Drops blaze rods | *Will you step in?* | Spins up 1 s, fires three bolts for 3 HP each, then vents for 2.5 s at head height | Break line of sight, then punish the vent |

The Caulker is the owner's "very smart mob", and it costs one dot product per player per tick.

### The three boilers: the boss, rehearsed

Three boilers are placed deterministically on the cavern floors of three non-sanctuary islands (chosen from seed + sanctuary index, among islands deep enough to have a cavern; there are always at least three). Lighting one is a 45-second test. Each test is one of the boss's attacks, slowed down and with nothing else going on.

| Boiler | The test | What it teaches | Where it comes back |
|---|---|---|---|
| First | Steam vents fire in straight lines across the room, drawn in particles 2 s ahead | Read a line, step off it | **Gale** |
| Second | Pressure rings spread from the boiler. Standing in one launches you to a valve on the ceiling that must be hit | Sometimes the telegraph is an invitation | **Updraft** |
| Third | The boiler inhales, pulling you in, and bursts. A hit on it in the last 0.8 s cancels the burst | Walk toward the scary thing and stagger it | **Inhale** |

Failing a test costs some health and restarts the 45 seconds. By the time Wick uses these attacks, the player already knows all three answers and the fight is about doing them under pressure.

### Wick, the Sky Guardian

**Model:** Breeze, `scale` 2.5, white boss bar. **Health:** 240 solo, +120 per extra player, fixed at the start of the attempt.

**Summoning.** The third boiler opens the stair over the home island and sets a flag. Reaching the top starts the fight 10 s later. No item is spent, so retrying is free. The stair and the deck are generated from the seed, the home island's position and that flag. They depend on neither the arch nor the World Tree, both of which stop generating when their island turns.

**Arena.** A round cloud deck, radius 16. Four calcite pillars at radius 10 for cover and Hook points, a bell hanging on each. A one-block lip with four wide gaps. Falling off returns you to the landing halfway up the stair, 20 s from the fight, with the normal void cost.

**Damage rule.** Wick takes 60% damage normally and 150% while stunned. Someone who never learns to stun can still win; someone who does wins twice as fast.

#### Phase 1: On Watch (100–66%)

| Attack | Telegraph | Effect | Counter | Stun |
|---|---|---|---|---|
| **Gale** | A line of cloud particles along the floor, 1.3 s | 6 HP, 12-block push | Step off it, or get behind a pillar | — |
| **Updraft** | A 4-wide ring of gust particles, 1.8 s | Launches you 10 up | Step out, **or step in and hit Wick in the air** | 3 s |
| **Dive** | Wick rises on a climbing whistle, 1.2 s | 8 HP at where you stood when the whistle ended | Stand in front of a pillar and move late: Wick hits the bell | 5 s |

#### Phase 2: Delirious (66–33%)

The deck darkens at the rim and Wick's particles turn to flame. Phase 1 attacks come 15% faster, plus:

| Attack | Telegraph | Effect | Counter | Stun |
|---|---|---|---|---|
| **Scorch** | An outer ring of floor sparks and contracts toward Wick over 2 s | 8 HP everywhere outside 4 blocks of Wick | **Run in.** The only safe place is next to the boss | — |
| **Inhale** | Everyone is dragged toward Wick for 2.5 s while the charge sound climbs | 12 HP to all players in line of sight | Hide behind a pillar, **or land a hit in the last 0.8 s** | 7 s |

One Caulker drops onto the deck at 50%. Now you have to read a boss and keep your eyes on something.

#### Phase 3: Lullaby (33% to sleep)

At 33% the health bar stops moving. Swords pass through with a soft wool sound. Wick drifts to the middle, curls up, and the bar is renamed **Wick is so tired**.

`...is it morning? is someone here to take over?`

The bar turns purple and becomes a sleep meter, filling upward. **One of the four bells glows. Go and ring it.** It stays lit until someone does; there is no timing window. When it is rung another lights, across the deck. Ten bells fill the meter.

In between, Wick thrashes in their half-sleep: slow tornado columns wander the deck and a Gale fires every 10 s. Being knocked off the deck costs one bell of progress. In co-op, two bells light at once and must be rung within 4 s of each other, so the last phase of the game is friends shouting "now" across the arena.

Every bell makes the sky one step darker and takes one layer out of the soundscape. At six the first star is out. At eight the tornadoes slow. At nine there are none, and the tenth bell is a long walk across a silent deck.

Ring it.

Four seconds of silence. Then, for the first time in the game, **the exhale**.

#### AI

Attacks are hand-written state machines. Choosing between them is a weighted scorer: **5 attacks (Gale, Updraft, Dive, Scorch, Inhale) × 8 features = 40 int8 weights**. Features: target distance, target's distance to a lip gap, players clustered, players behind cover, time since this attack, lowest player HP, target airborne, damage taken in the last 3 s. Argmax with a small random term and no attack twice in a row. Tuned in the PC sim for a 7–9 minute winning solo fight and roughly one wipe first. A wipe restarts at the start of the phase reached and Wick never heals from player deaths.

#### The loadout

```
[1] Stoked Blade      damage and stagger
[2] Tether Hook       pillars, pillars, pillars
[3] Cobblestone x64   emergency cover from Inhale
[4] Tonic x16         sustain
[5] Tonic x16         sustain
[6] Skyline x16       bridging the lip gaps
[7] spare charm       Anchor for phase 2, Gust for phase 3
[8] pick              removing your own bad walls
[9] free
[offhand] Gust Charm  Updraft follow-ups
```

A party splits it: the Warden stands in Gales, the Scout Catches people going over the lip, the Medic keeps a Choir ring behind a pillar.

### The ending

The Breeze settles onto the deck and, where it was, there is an **Allay**: small, blue, asleep. Title: **relieved**.

Then, in order, over about ninety seconds:

1. The sky goes properly dark. Stars, moon, shadow. Torches matter for the first time in the game.
2. Far below, the islands bloom back to green one at a time, outward from the sanctuary.
3. The three boilers thump once, together. The islands hold.
4. Each player receives **Wick's Feather** and a credits book: names, hours, void falls, deaths, Catches, who rang the last bell, and one line about their choice (*"They called for relief from the Mushroom Fields, which was a strange choice."*).

The world stays playable. The Allay sleeps at the home island. From now on the bell at the sanctuary works: ring it at dusk and the night is dark; don't, and it stays bright. The players are the watch now.

---

## 9. Guidance without markers

Nothing is ever drawn on a hidden thing. Islands aren't hidden, so the game helps with *which island* and leaves *where underneath* to the player. Six layers, from always-on to last resort:

1. **Landmarks.** Every island is visible from another, so "go to the black one" is always a usable plan.
2. **The Log.** Each new page ends with one lead, describing the next island by look and naming its direction on *this* seed, computed from the layout: *"Heat next. Black ground, tall tables of rock. From the house it's off past the pink one."*
3. **The spyglass.** Hold it on an island for 2 s and the action bar names it with a line of character: *"The Purse. Gold in its bones, bring iron."* In a group this creates a lookout for free.
4. **The Manifest.** The owner's map quest. A vanilla filled map, handed over with the first lapis. Islands are faint ink outlines and fill with colour once anyone has stood on them. No pins, no icons, no resources. It answers exactly one question: where haven't we been?
5. **Sound, underground.** Unlit boilers beat like a slow heart, audible within 48 blocks through rock and faster as you close in. No direction, no particles. You walk, stop, and say "shh, it's louder this way."
6. **Gates and Wick.** Touching a gate too early says what it wants (*"Your pick skates off it."* *"It has no heat yet."*). And if no story flag has changed in 15 minutes, the next inhale carries one chat line about the lowest unfinished requirement: `...something's missing... something green, up where the birds go...`

---

## 10. Story state

Shared per world. Inventory and charms are per player. **16 bytes**, saved beside the existing per-island phase bytes.

| Byte | Contents |
|---|---|
| 0 | Voices found (bits 0–3); bell crafted; ritual committed; stair open; Wick asleep |
| 1 | Sanctuary island index (bits 0–3); act (bits 4–6); manifest given |
| 2–3 | Islands visited, one bit per island slot (11 used): title cards and Manifest colouring |
| 4–5 | Boilers lit, one bit per island slot |
| 6–7 | Log pages unlocked (bits 0–11); boss phase checkpoint (bits 12–13); the Hitch has played; dark-night setting |
| 8–9 | Play time in minutes, for credits and the stuck hint |
| 10–11 | Deaths, for credits |
| 12–13 | Void falls, for credits |
| 14 | Catches, for credits |
| 15 | Format version |

Deliberately not stored: ritual strokes, boiler test timers, boss HP, bell-meter progress, mobs, Skyline blocks, cooldowns. Boiler positions, stair and deck geometry are functions of the seed and these flags. A power cut restarts the current set-piece and loses nothing else.

---

## 11. New server rules and cost

Estimates against today's ~105 KB flash / ~92 KB static RAM and the 256 KB / 140 KB budget. S, M, L are code size; none of these has been measured.

| # | Rule | Code | ~Flash | ~RAM | Note |
|---|---|---|---|---|---|
| 1 | Per-player inventory persists by name | S | 2 KB | 0.2 KB | **Prerequisite.** Today a disconnect clears it |
| 2 | 9-slot chests, 16 max | M | 4 KB | 1 KB | Chests are decorative today |
| 3 | Furnace smelting rule | S | 1 KB | <0.1 KB | No furnace UI or block entity |
| 4 | 14 recipes, tier gates, "it'll wait" delivery | S | 3 KB | 0.1 KB | |
| 5 | Passive regen and Tonics | S | 1 KB | <0.1 KB | |
| 6 | Tether Hook, including player targets | M | 3 KB | 0.1 KB | Raycast through the point sampler, then a velocity packet |
| 7 | Skyline temporary blocks | M | 2 KB | 1 KB | 128-entry ring, consulted like the edit overlay |
| 8 | Three charms | S | 2 KB | 0.1 KB | |
| 9 | Mob core: 12 slots, spawning, steering, stagger | **L** | 14 KB | 2 KB | The big one; any design with enemies pays it |
| 10 | Five mob behaviours | M | 5 KB | 0 | |
| 11 | Ritual state machine, journalled flip, staggered resend | M | 5 KB | 0.2 KB | Highest correctness risk; test power loss at every step |
| 12 | Three boilers: placement, heartbeat, three tests | M | 5 KB | 0.1 KB | Tests reuse the boss's attack code |
| 13 | Stair and deck as a flag-gated generator layer | M | 3 KB | 0 | |
| 14 | Wick: attacks, phases, scorer, bell phase, boss bar | **L** | 11 KB | 0.5 KB | |
| 15 | Titles, Log, chat, island names, sky biomes | M | 6 KB | 0.2 KB | ~3 KB of it is text |
| 16 | Spyglass naming and stuck hint | S | 1 KB | 0 | |
| 17 | The Manifest | M | 3 KB | 1 KB | Drawn row by row into the send buffer. First thing cut |
| 18 | Dark night after the ending | M | 2 KB | 0 | A second dimension type without `ambient_light 1.0`. **Prototype this first.** Fallback: night sky plus the Darkness effect |
| 19 | Story struct, journal, ending | S | 2 KB | <0.1 KB | |
| | **Total** | | **~75 KB → ~180 KB** | **~7 KB → ~99 KB** | |

**Cut order if it doesn't fit:** Manifest, Gullbat, Choir charm, Scorch. Never cut the inhale/exhale, the ring of fire or the Catch; all three are cheap and they carry the game.

### Soft-lock audit

A turned island has no coal, iron, copper or diamond. Every step after the ritual is checked against that.

| After the ritual, the player needs | Always obtainable because |
|---|---|
| Something to break a path to a boiler | An iron pick was required to make the bell; netherrack needs no tier at all |
| Bridging material | Netherrack everywhere; fungus trees give planks for Skyline |
| The Stoked Blade | Accepts an iron sword; blaze rods and quartz exist only *because of* the ritual |
| A lost sword or Hook | Iron and copper still generate on the sanctuary, which is always an overworld island |
| Healing | Regen needs nothing; oak leaves survive on the sanctuary, and Log p.9 says to bring apples |
| Three boilers | At least three non-sanctuary islands with caverns exist on every seed (Ember, World Tree, Crystal, Badlands and Sky Ruins are all guaranteed and all deep); covered by the 10,000-seed test |
| The boss arena | Generated from a flag; uses no landmark |
| To retry anything | No ritual, boiler or summon step consumes an item after stroke 7 |

---

## 12. Fun check

### The three best moments

1. **The ring of fire.** You ring the seventh stroke. Everything climbing at you stops and turns to look at the bell. Two and a half seconds of nothing, and then the farthest island on the horizon goes up. Then the next one. Then the cherry grove where you built the dumb tower. You did this.
2. **The first Catch.** Somewhere in Act II a Deckhand shoves your friend off a mesa. Half a second of "oh no", you flick the Hook without thinking, and they slam back onto the rock at 2 HP. Chat says `Sam caught Alex.` Nobody scripted it, and it's the story they'll tell.
3. **The tenth bell.** No attacks left, no wind, one star-filled quarter of sky, and one bell glowing on the far side of the deck. You walk over and ring it. Then the sound you have been waiting three and a half hours for plays, and it gets dark.

### The biggest risk, and the fix

**Act II becoming a 75-minute shopping list.** It is the longest act and it has six islands in it.

- The Hook and Skyline both arrive *before* it starts, so crossings are play from the first trip.
- Each island has a different verb, so the activity changes every 12 minutes.
- The Hitch is pinned to the third Voice, so a story jolt lands mid-act whatever order they pick.
- A Voice is one block mined once. Nothing is hauled home or farmed.
- **Playtest rule:** no more than 90 seconds between leaving one coast and doing something interesting on the next. If Act II still runs past 85 minutes, require any three Voices.

Second risk: the Caulker is too frightening for a solo player underground. Cap it at one per solo player and let a placed block between you and it count as looking at it for 5 s.

### Solo and groups

| | Solo | 2–4 friends |
|---|---|---|
| Feel | A letter from a dead cook and a voice that seems to be talking to you | A road trip that goes badly |
| Falling | The Hook on the ledge you fell from is your save | You are each other's save |
| Act II | One route, island by island, swapping two charms | Split up: a Scout, a Warden, a Medic, and a lookout shouting island names |
| The Caulker | Horror | Comedy, then tactics |
| Choosing the sanctuary | A private, slightly heavy decision | A political event |
| Boilers | Three tests in sequence | One runs the test, the others hold the Stokers off |
| Wick, phase 3 | A slow, lonely walk between bells | Paired bells, timed by shouting |
| Time | ~3:30 | ~3:00 |

Story progress is per world. A friend who joins in hour three gets the world's Voices and can be on the deck for the exhale tonight.
