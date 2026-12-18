# BareSkies: The Relief Watch

## Changelog

"All three", "two", "one" = how many verdicts raised the point.

1. Block lighting stays bright; the ending reveals moon and stars instead. *(Deal-breaker, two.)*
2. The path survives a full edit table: Voices are earned by touch, firerooms have their own door. *(Deal-breaker, one.)*
3. Boilers are named, smoking and have a visible door. *(Blind search, all three.)*
4. Firerooms are a generator layer that outranks player edits. *(Reachability, two; built-over rooms, one.)*
5. Nothing after the bell needs ore: tools are reissued, charms have glowstone recipes, the first boiler makes the Stoked Blade. *(Recovery, all three.)*
6. Removed the false claim of apples on every sanctuary. *(One.)*
7. Act II cut to four stops: any 3 of 4 Voices, plus gold *or* amethyst. *(Pacing, all three.)*
8. Skyline is cut, replaced by riding the Breath. Every crossing is Build, Hook or Ride. *(Skyline risk, all three.)*
9. The Catch requires the target to sneak. *(All three.)*
10. Lullaby: six bells, one at a time, no paired timing, no hazards on the last. *(All three.)*
11. Gale push 12 → 5, Inhale 12 → 8 HP, no Caulker on the deck, stagger immunity added. *(Finale, two; stagger-lock, one.)*
12. Retries, checkpoints and power cuts are defined. *(One.)*
13. Cut Manifest, Gullbat, Choir, Vigil, diamond tier and chests; re-estimated with go/no-go prototypes. *(Scope and budget, all three.)*
14. One save record on the existing two 32 KB slots, inventories included. *(Persistence, all three.)*
15. The horizon fire is long-distance particles, since the client renders only ~64 blocks of terrain. *(New, from the README.)*
16. Diamond has one use, the Long Hook. *(Dead content, one.)*
17. New set-pieces: the Jump in Act I, and in Act II the breath fails mid-jump and Wick catches you. *(Set-piece per act.)*
18. The last input of the game is catching Wick as they fall asleep. *(Gives the praised ending a verb.)*
19. Soft-lock audit for every sanctuary and every class of seed. *(Task requirement.)*

---

## 1. Title & logline

**The Relief Watch.** For six hundred years one crew member has stayed awake, holding their breath so the islands won't fall; you are the next shift, three hundred watches late, and your job is to take the weight off them and put them to bed.

---

## 2. Premise & lore

When the ground drowned, a fishing town cut its hills loose and rigged them as lifeboats, with a boiler in each island's belly to hold it up. Then came a winter when the boilers went out and nobody could relight them. The crew member on watch, **Wick**, did the only thing left: took one long breath, and held the islands up on it. Nobody came to relieve them. Wick is still on watch.

That explains four things the player notices early:

- **There are no stars.** Wick has hazed the night sky over. If it looked like night, they might believe it was time to sleep.
- **Every 45 seconds there is a long, low inhale** from overhead. There is never an exhale.
- **While the inhale lasts, you are light.** You jump higher and fall slower. You are standing in someone's lungful.
- **Wick has no body.** Six centuries have worn them down to the breath. The Sky Guardian is a Breeze.

**The ritual.** If Wick sleeps now, the islands drop. The boilers must hold them first, and boilers only take fire if the islands are hot. The **Relief Call** is the bell signal for a change of watch; ringing it throws heat into every island but the one you ring it on. So the middle of the game is something you choose to do to a world you have come to like, and the end gives it back.

**Delivery.** Warm and salty early, very quiet late, under 3 KB of script. The **Log** is a book given on first join, kept by the ship's cook, growing as the world earns pages:

- p.1: *"House rules. Don't eat the podzol. Don't dig straight down, it isn't very far. If you hear breathing, you can jump. I know how that sounds."*
- p.5, first Voice: *"Took Wick soup tonight. Year forty. They said thank you without letting the breath out. I didn't know a person could do that."*
- p.9, after the ritual: *"So you rang it. It will look like you broke everything. It looked like that the first time we lit them, too."*
- p.12, third boiler: *"When they finally go, they'll go all at once. Somebody be close. They never learned how to fall."*
- Last page: *"Someone should still bring them soup."*

**Wick's lines** are grey italic chat, one per milestone, getting more lucid:

`...who is walking on me...` → `...sorry. sorry. I've got you...` → `...don't put it down, I'll drop them...` → `...that's a boiler. I know that sound...` → `...is it morning? is someone here to take over?`

The bell's item lore: *"Cast to say one word. / The word is 'relieved'."* Titles carry act changes and island names; the boss bar carries the fight.

---

## 3. Acts and time budget

Playtest targets: **3:25** for a first-time solo player, about **3:00** for four friends.

**Act I: New Hand (0:00–0:35)**
- **Goal and islands:** iron pick and Tether Hook on Home, then one crossing to a neighbour.
- **Learned:** mine, smelt, bridge, stagger a mob, feel light in the Breath.
- **Beat:** *I want to live here.* This act makes the ritual cost something.
- **Set-piece: The Jump (~0:28).** The first time a player holds a Hook at a coastline, the action bar says *wait for it*. The inhale starts. *Jump.* They arc silently over twenty-five blocks of nothing and land on another island. Then, in chat: `...who is walking on me...`

**Act II: The Rounds (0:35–1:40)**
- **Goal and islands:** three of Cloud Sea / Ember / Sky Ruins / World Tree for Voices, one of Badlands / Crystal for bell metal.
- **Learned:** one verb per island. Charms. The Caulker.
- **Beat:** *Something is wrong with this place, and whatever it is likes me.*
- **Set-piece: I've Got You.** After the second Voice, the next time a player is riding the Breath over void, the inhale catches, like someone nodding off. Gravity returns. Title: `the islands dropped`. They fall twenty blocks. Then a huge gasp, a column of wind, and they are thrown up onto the landing they were aiming for, unhurt. `...sorry. sorry. I've got you.` It is the first thing Wick says *to* anyone. (If nobody rides within five minutes, it plays on the ground as a tremor and the same line.)

**Act III: The Relief Call (1:40–1:55)**
- **Goal and islands:** choose one island to keep, and ring the bell there.
- **Learned:** what they would keep if they could keep one place.
- **Beat:** *Are we really doing this?* No timer.
- **Set-piece: Seven Strokes** (§6), ending with fire on the horizon walking toward them.

**Act IV: Stoking (1:55–2:48)**
- **Goal and islands:** light boilers on three named, burning islands.
- **Learned:** each boiler teaches a boss attack. The Breath hitches now, so every Ride is a bet.
- **Beat:** *I know this place and it's wrong*, turning by the second boiler into *it's working*.
- **Set-piece: The Firerooms.** Three 45-second trials. When the third boiler catches, every sound stops for ten seconds, and white cloud steps appear above the sanctuary one at a time, each on a rising note, until they are out of sight. No text.

**Act V: Relieved (2:48–3:25)**
- **Goal and islands:** climb the stair, fight on the deck.
- **Learned:** nothing new. Everything comes back.
- **Beat:** dread on the stair, fury for two phases, tenderness for the last.
- **Set-piece: The Exhale** (§8). Wick falls asleep, rolls off the edge of the sky, and you catch them.

| Segment | Solo | Cut lever if playtests run long |
|---|---|---|
| Act I | 35 min | Faster seep rate |
| Act II | 65 min | Require 2 Voices |
| Act III | 15 min | Shorter coast waves |
| Act IV | 53 min | Require 2 boilers |
| Act V, with one wipe and the ending | 37 min | Lower boss HP |

---

## 4. Progression

### Seed robustness

No new island-selection rule is needed. `init_layout()` (`src/world.c:514`) already places Forest, Crystal, Ember, Cloud Sea, World Tree, Sky Ruins, Badlands and one of Sky Meadow / Lush Caves in every world. **The critical path uses only the first seven.**

The generator also already guarantees the story blocks. Every island's centre column is a keel tip (`world.c:307`), and its signature is painted or forced onto that tip (`world.c:635`, `world.c:311`). So **every world has a froglight, magma, lodestone, gold ore and an amethyst cluster at the lowest point under the centre of the matching island**, before any luck with veins. A host test over 100,000 seeds plus the fallback layout asserts this, and the flowering leaves in the giant crown.

### Island roles

Each Voice has an easy version and a daring one. The player picks.

| Island | Verb | Easy | Daring | Gives |
|---|---|---|---|---|
| Forest (home) | **Build** | Logs, stone, the ore seep | Lapis deep in the keel | Tools, the Hook |
| Cloud Sea | **Go under** | Froglights below the rim | The one under the centre | Voice of **Light**, Gust material |
| Ember Isle | **Go up** | Magma on mesa tops | Magma on the keel tip | Voice of **Heat** |
| Sky Ruins | **Go in** | Lodestone in the cavern ceiling | Lodestone on a spire under the keel | Voice of **Memory**, Anchor material |
| World Tree | **Climb** | Flowering leaves at the crown's low rim | High in the crown, with Caulkers | Voice of **Life** |
| Badlands | **Dig** | Gold veins, iron pick | Gold on the keel tip | Bell metal, deep note |
| Crystal Grove | **Listen** | Clusters that chime as you pass | The cluster under the centre | Bell metal, high note |
| All others | — | Food, a Log page | — | A lucky seed feels lucky |

**A Voice is earned by striking its signature block once, even bare-handed.** The strike sets a world flag and posts `Alex found the Voice of Heat.` No drop, no carrying, no edit record. Needing only three means a player who hates heights skips the Tree and one who hates caves skips the Ruins.

### The chain

```
wood ─► stone ─► IRON PICK ─► TETHER HOOK          (Build / Hook / Ride)
                                  │
              ┌───────────────────┼──────────────────┐
              ▼                   ▼                  ▼
       any 3 of 4 VOICES       charms         GOLD or AMETHYST
              │            Gust, Anchor          + copper
              └────────────────────────────────►  THE BELL
                                                     │
                                              THE RELIEF CALL
                                                     │
                                               NETHER PHASE
                                                     │
                                boiler 1: teaches Gale, gives STOKED BLADE
                                boiler 2: teaches Updraft
                                boiler 3: teaches Inhale, opens THE STAIR
                                                     │
                                 WICK: two phases fighting, one ringing
                                                     │
                                       CATCH THEM ─► EXHALE ─► STARS
```

The End is the deck at the top of the stair. There is no third terrain phase.

### Gear ladder

| Time, solo | Tier | What it changes |
|---|---|---|
| 0:04 | Wooden pick and sword | You can take stone and hit back |
| 0:12 | Stone pick and sword | You can take iron; you can stagger reliably |
| 0:24 | Iron pick and sword | You can take gold; fights get short |
| **0:28** | **Tether Hook** | Look at a solid block within 20, click, get flung to it. Cliffs and undersides become routes. It catches friends |
| ~0:55 | **A charm**, in the offhand | **Gust** (Scout): launch 10 up, free landing, 4 s cooldown. **Anchor** (Warden): no knockback, nearby mobs prefer you |
| ~1:15 | **Long Hook** (optional, 1 diamond) | Range 28, half the cooldown. The reason to go deep |
| **~2:10** | **Stoked Blade** | Damage 9; stuns last 3 s instead of 1.5 |
| 3:25 | **Wick's Feather** | Post-game: you keep the Breath |

The Hook arrives at minute 28 because it is the best toy in the game.

### Living in nine slots

1. **Tools replace themselves.** An upgrade consumes the previous tier.
2. **Story progress is never an item.** Voices, boilers and the summon are flags.
3. **Unique rewards wait** when the hotbar is full: *"Your hands are full. It'll wait."*
4. **Story tools are reissued.** Once the world has made its first iron pick, Hook or bell, a player with none sneak-uses the Log and is handed one.

| Stage | Typical hotbar (+ a charm offhand from Act II) |
|---|---|
| Act I | Log, pick, axe, sword, planks, cobble, logs, raw iron, *free* |
| Act II | Log, pick, sword, Hook, cobble, soup, spare charm, *free, free* |
| Act IV | Log, pick, Blade, Hook, netherrack, soup, spare charm, *free, free* |
| Boss | Blade, Hook, soup ×16, soup ×16, spare charm, pick, Log, *free, free* |

### Ore that can't run out

The generator puts one **seep** under the edge of home's landing: an iron and copper seam that never breaks and gives one raw ore every 4 s to a player holding fewer than six. Veins elsewhere are faster. Bad mining or a full edit table can't stop a world from making its Hook.

---

## 5. Recipes

**11 new entries.** Smelting is a rule: right-click a placed furnace holding raw ore, with coal or a log in the hotbar, and the stack smelts at one ingot per second.

| # | Result (vanilla model) | Inputs |
|---|---|---|
| 1 | Iron pickaxe | 3 iron ingots + 1 stone pickaxe |
| 2 | Iron sword, damage 6 | 2 iron ingots + 1 stone sword |
| 3 | **Tether Hook** (fishing rod) | 2 iron ingots + 1 copper ingot + 1 stick |
| 4 | **Long Hook** (glinting rod) | Tether Hook + 1 diamond |
| 5 | **Gust Charm** (wind charge) | 1 pearlescent froglight + 3 copper ingots |
| 6 | **Gust Charm**, after the ritual | 1 glowstone + 3 copper ingots |
| 7 | **Anchor Charm** (heavy core) | 1 lodestone + 3 iron ingots |
| 8 | **Anchor Charm**, after the ritual | 1 glowstone + 3 iron ingots |
| 9 | **The Bell**, deep | 3 copper ingots + 1 raw gold |
| 10 | **The Bell**, high | 3 copper ingots + 1 amethyst cluster |
| 11 | **Soup ×4** (mushroom stew), heals 8 | Any 2 of apple, glow berries, red or brown mushroom, crimson or warped fungus |

The Stoked Blade has no recipe. Passive healing is 1 HP every 4 s after 8 s without damage, so Soup is never required.

---

## 6. The ritual: Seven Strokes

**Ingredients:** the Bell and any three Voice flags.

**Place:** anywhere, on any island. The Log says only: *"Ring it where you would like to wake up."* That island becomes the sanctuary: it keeps its terrain and builds, and it is where you respawn until the ending.

**Action.**

1. **Set it down.** The bell appears as a display, never a placed block, so there is nothing to break and no edit to spend. If Voices are short it thunks: *"It has two voices. It wants three."*
2. **The Voices arrive** around it one by one, each with its note. A group that found all four hears the chord complete. That is its whole reward, and people will go back for it.
3. **Gather.** Every online player within 8 blocks: `2 of 3 are here`. Sneaking at the bell for 20 s overrides an AFK player.
4. **Ring it seven times,** at least 2 s apart. Chat names each ringer, which makes everyone want a stroke.

| Stroke | What players see and hear |
|---|---|
| 1 | All ambient sound stops. |
| 2 | Time runs forward to sunset in three seconds. |
| 3 | Petals, leaves and snow fall *upward* around the circle. |
| 4 | The Voices catch fire. **Something climbs over the nearest coastline:** 2 Deckhands solo, 4 in a group, walking at the bell. |
| 5 | `...no, it's hot, what are you doing, I'll drop them...` Another wave. |
| 6 | A heartbeat starts. Last wave. Action bar: *"Once more, and it can't be unrung."* |
| 7 | **Every Deckhand stops and turns to face the bell.** Two and a half seconds of nothing. Then it starts. |

Walking 20 blocks away, a wipe or a power cut before stroke 7 resets the ritual at no cost.

**Effect.**

- All phase bytes and the ritual flag are written as **one save** before anything is shown. The existing two-slot CRC save makes this atomic. If the write fails, nothing has changed.
- Players elsewhere are moved to the sanctuary and held until their chunks have been resent.
- **The fire comes in.** A column of flame and signal smoke stands up over the farthest island with a low boom, drawn in long-distance particles because its terrain is out of render range. Two seconds later, the next farthest, each boom closer. The last is the island next door, near enough that players watch its grass turn to nylium. The stagger also spreads the Pico's bandwidth spike.
- Title: **RELIEF CALL** / *keep the fires until morning*. When the flames fade, three columns of smoke are still standing. Those are the boiler islands.

**Other islands and their edits.** Same shapes, Nether materials, glowstone where solid signatures were. The arch and giant tree vanish with the phase change (`world.c:854`), and nothing later needs either. **Every player edit stays exactly where it is.** Finding your own dirt tower from minute nine standing in a crimson forest costs nothing and is one of the best moments in the game.

**Reversibility.** One-way until the ending, fully undone by it. The ending clears every phase byte: the islands bloom back, arch and World Tree included, with all edits intact, including ones made while they burned.

---

## 7. Moment-to-moment play

### Every crossing is a choice

| | **Build** | **Hook** | **Ride** |
|---|---|---|---|
| How | Place blocks | Look at something solid, click | Wait for the inhale, run, jump |
| Time | 1–3 min | Seconds | Up to 30 s waiting, 5 s flying |
| Range | Anything | 20 blocks | ~25 level, ~30 dropping, 40 with Gust |
| Risk | Low | Medium: you can end up hanging under a lip | High: botch the run-up and it's the void |
| You keep | A permanent road | Nothing | A story |

The interesting decision is which crossings deserve a road.

**The Breath** is a timer and one attribute. After a 4-second rising sound, player gravity drops from the game's usual 0.07 to about 0.012 for 15 s; a jump started in the window stays light until it lands. After the ritual **one inhale in three hitches** halfway, with a catch in the sound a second before. A player who listens can abort. A player already in the air needs a friend.

**The Catch.** The Hook also hits players who are **sneaking**, and pulls them to you. A friend falling past the coast holds shift, hands out, and you yank them back. Chat: `Sam caught Alex.` A player who doesn't want to be pulled never is.

### Keels and caves: push your luck

Depth is the difficulty slider and the player holds it. The top 15 blocks have coal, iron and night mobs. Below that are gold, lapis, diamond and one Caulker at a time. Past 40 blocks are caverns, keel tips, Log pages and packs of trouble. Caverns have no surface marker; you find one because you dug and the wall opened. Digging within one block of open sky plays wind, the only warning that the next block is the void. Some players will work out that the fastest elevator back up from a keel tip is letting go, paying 3 HP and dropping in from the sky.

### Combat: one rule

Every enemy attack has a sound and a pose at least 0.6 s before it lands. **Hit an enemy during its wind-up and the attack is cancelled and the enemy is stunned for 1.5 s.** You learn it on a husk at minute 12, use it on a blaze at hour 2, and it beats the boss's worst attack at hour 3. The second layer is free: every coastline is an edge. Mobs shove hard, and so do you.

### A 10-minute slice

| Minute | Beat | Choice | Payoff |
|---|---|---|---|
| 0–3 | A pale island 27 blocks off, lights under its rim | Build over, or wait 20 s and Ride | They Ride, and land in snow laughing |
| 3–5 | Dusk, two Deckhands | Fight on the flat, or bait them to the edge | Both go over |
| 5–8 | Small glows on strands, one big glow far underneath | Take a near froglight, or Hook under for the big one | They go under: Voice of Light |
| 8–10 | Hanging from a spire, 3 hearts left | Climb back, or let go | They let go, drop out of the sky onto the island, and craft a Gust Charm |

---

## 8. Mobs and the boss

### Mobs

Four types. Cap of 10 entities including the boss, at most 3 targeting one player, no spawns within 12 blocks of a player, landing or fireroom door. Spawn weight rises with depth and doubles at night.

| Name (model) | Where | Its question | Behaviour | Counter |
|---|---|---|---|---|
| **Deckhand** (husk; zombified piglin after the ritual) | Surfaces at night | *Where is the edge?* | Circles to your inland side, raises arms 0.7 s, shoves for 4 HP with big knockback | Stagger it, or put your back to a tree |
| **Caulker** (creaking) | Keels and caverns | *Can you keep your eyes on it?* | **Moves only when no player has it in a 50° view cone,** then takes the step that ends behind the nearest player. 7 HP hit | Back to a wall; a placed block between you counts as watching for 5 s. Co-op: "I've got it, you dig" |
| **Bolter** (hoglin) | Burning surfaces | *Can you wait?* | Paws 1 s, then charges 14 blocks in a locked line. **Does not stop at cliffs**; stuns itself on stone | Step aside late. This teaches you to bait Wick's Dive |
| **Stoker** (blaze) | Burning keels, fireroom tunnels | *Will you step in?* | Spins up 1 s, fires three 3 HP bolts that can't hit inside 4 blocks, then vents 2.5 s | Run in under them. This teaches you Wick's Scorch |

The Caulker is the owner's "very smart mob".

### The three boilers

**Where.** Take the five guaranteed deep islands (Ember, Badlands, Crystal, World Tree, Sky Ruins), rotate the list by the seed, and give a boiler to the first three that aren't the sanctuary.

**How you get in.** Each fireroom is a flag-gated generator layer: a 9×6×9 room under the island's landing with its own walls, and a 3×3 tunnel out to a plank gangway on the flank, visible from the next coast and smoking. Inside that volume the layer outranks player edits and refuses new ones. Two ways in:

- **The front door.** Hook or ladder down to the gangway and fight up the tunnel past two Stokers. Always works.
- **The coal chute.** Find where the heartbeat is loudest on the surface, dig ten blocks straight down, and drop in behind them. Feels like burglary.

**The trials.** Right-click the boiler, a blast furnace, to start 45 seconds. Trials go by count, so whichever island you visit first plays the first one.

| Boiler | The trial | Teaches | When it catches |
|---|---|---|---|
| First | Steam fires in straight lines, drawn in particles 2 s ahead | Step off a line: **Gale** | Your sword comes out of the firebox as the **Stoked Blade**. Every player gets one, swordless or not |
| Second | Pressure rings spread out. Standing in one launches you to a valve on the ceiling, which you must hit | Some telegraphs are invitations: **Updraft** | The Breath stops hitching for five minutes |
| Third | The boiler inhales, dragging you in, and bursts. A hit in the last 0.8 s cancels the burst | Walk toward the frightening thing: **Inhale** | Silence, then the stair |

Failing costs 4 HP and restarts the trial. One player can run any of them; friends hold the tunnel.

### Wick, the Sky Guardian

**Breeze**, scale 2.5, white boss bar. **240 HP solo, +120 per extra player**, fixed when the attempt starts.

**Summoning.** After the third boiler, sneaking for 3 s on the sanctuary's landing takes you to the foot of the last forty cloud steps. Climb them and the fight starts. No item, no landmark. Stair and deck are generated from the flag, above all terrain.

**Arena.** A round cloud deck, radius 16. Four calcite pillars at radius 10 for cover, Hook points and Dive bait, a bell hanging on each. A one-block lip with four gaps. Falling off returns you to the top of the stair for a flat 4 HP.

Wick takes 60% damage normally and 150% while stunned, and can't be stunned again for 6 s after a stun ends. Someone who never learns to stun can still win.

#### Phase 1: On Watch (100–60%)

| Attack | Telegraph | Effect | Counter | Stun |
|---|---|---|---|---|
| **Gale** | Line of cloud particles on the floor, 1.3 s | 6 HP, 5-block push; from inside the pillars it can't reach the lip | Step off, or get behind a pillar | — |
| **Updraft** | 4-wide ring of gust particles, 1.8 s | Launches you 10 up, sets you down gently | Step out, **or step in and hit Wick in the air** | 3 s |
| **Dive** | Wick rises on a climbing whistle, 1.2 s | 8 HP where you stood when the whistle ended | Stand before a pillar and move late: Wick hits the bell | 4 s |

#### Phase 2: Delirious (60–20%)

The rim catches fire. Phase 1 attacks come 15% faster, plus:

| Attack | Telegraph | Effect | Counter | Stun |
|---|---|---|---|---|
| **Scorch** | An outer ring of floor sparks contracts toward Wick over 2 s | 8 HP everywhere outside 4 blocks of Wick | **Run in.** The only safe place is next to the boss | — |
| **Inhale** | Everyone is dragged toward Wick for 2.5 s as the charge sound climbs | 8 HP to players in line of sight | Hide behind a pillar, **or land a hit in the last 0.8 s** | 5 s |

#### Phase 3: Lullaby (20% to sleep)

The health bar stops moving. Swords pass through with a soft wool sound. Wick drifts to the middle, curls up, and the bar is renamed **Wick is so tired**.

`...is it morning? is someone here to take over?`

The bar turns purple and becomes a sleep meter. **One bell glows. Go and ring it.** It stays lit until somebody does; then another lights, across the deck. Six bells, rung by anyone, with no timing window and nothing that takes progress away.

- **Bells 1–3:** Wick thrashes. A Gale every 8 s.
- **Bells 4–5:** no Gales, only two slow columns of wind. Each bell takes a layer out of the soundscape.
- **Bell 6:** nothing at all. No attacks, no wind, no music. Twenty blocks across a silent deck.

Ring it.

#### The Catch

The bar fills. Wick's eyes close. For a moment nothing happens, and then, very slowly, the sleeping Breeze tips sideways, rolls through a gap in the lip, and falls off the edge of the sky.

There is no prompt.

They sink at about a block a second, and every player is holding the thing they have used to stop people falling for three hours. Fire the Hook at Wick and they come back up over the lip and into your arms. Where the Breeze was there is an **Allay**: small, blue, asleep. Title: **i've got you**.

It can't be failed. After fifteen seconds an updraft puts Wick back on the lip to roll off again, and a bare-handed hit works too.

Four seconds of silence. Then, for the first time in the game, **the exhale**.

#### Retries and interruptions

- Death respawns you on the sanctuary and you can go back up at once. The fight continues while anyone is alive on the deck.
- If the deck is empty for 15 s, the attempt ends. The next starts at the **beginning of the highest phase reached**.
- The phase reached is saved on entry; health and bells within it are not. A power cut costs at most one phase.
- "Wick asleep" is saved before the ending plays. A power cut during the ending replays it.

#### AI

Attacks are hand-written state machines. A weighted scorer picks between them: **5 attacks × 8 features = 40 int8 weights** (target distance, distance to a lip gap, players clustered, players in cover, time since this attack, lowest player HP, target airborne, recent damage taken). No attack twice in a row. Tuned in the PC sim for a 7–9 minute winning solo fight and about one wipe first.

#### The loadout

Blade, Hook, two stacks of Soup, the spare charm (Anchor, for Gales), pick, Log, two free slots. Gust in the offhand for Updraft follow-ups.

### The ending

Over about ninety seconds:

1. The exhale runs on and on, and blows the haze off the sky. **A moon. Then stars, all of them, for the first time in the game.** The ground is as bright as it has always been.
2. Far below, the islands bloom back to green, outward from the sanctuary. The arch stands up again. So does the World Tree.
3. The three boilers thump once, together. The islands hold.
4. Each player receives **Wick's Feather** and a credits book: play time, deaths, void falls, Catches, and a line about their choice (*"They called for relief from the Mushroom Fields, which was a strange choice."*).

The world stays playable. The Allay sleeps on the home landing. A player who reads the Log's last page, makes a bowl of soup and uses it on them hears, very quietly, `...thank you...` and then a long breath out.

They can do that now.

---

## 9. Guidance without markers

Nothing is drawn on a hidden thing. The game helps with *which island* and leaves *where underneath* to the player.

1. **Landmarks.** Every island is visible from another, so "go to the black one" is always a usable plan.
2. **The Log.** Each new page ends with one lead for *this* seed, built from the layout's parent links: *"Heat, maybe. Black ground, tall tables of rock. From the house it's past the pink one, then north."* After the ritual it names all three boiler islands.
3. **Sneak and look** at an island for 2 s and the action bar names it: *"The Purse. Gold in its bones, bring iron."*
4. **Things that are really there.** Froglights glow under cloud rims. Clusters chime. A boiler island has smoke coming out of its flank.
5. **Sound, up close.** A fireroom beats like a heart within 32 blocks of its door. It starts only once you are at the right island, so it never invites an hour of blind digging.
6. **Wick.** If no story flag has changed in 15 minutes, the next inhale carries one chat line: `...something's missing... something that glows, down under the white one...`

The owner's map idea can come after the first release.

---

## 10. Story state

Shared per world; inventories and charms are per player. **16 bytes.**

| Byte | Contents |
|---|---|
| 0 | Voices found (bits 0–3); world has made an iron pick (4), Hook (5), bell (6); ritual committed (7) |
| 1 | Sanctuary island index (0–3); the Jump played (4); I've Got You played (5); stair open (6); Wick asleep (7) |
| 2 | Boilers lit (0–2); highest boss phase reached (3–4); bell is deep or high (5) |
| 3–4 | Islands visited, one bit per slot |
| 5–6 | Log pages unlocked |
| 7–8 | Play time in minutes |
| 9–10 | Deaths |
| 11–12 | Void falls |
| 13 | Catches (saturating) |
| 14 | Reserved |
| 15 | Format version |

Boiler islands, firerooms, the seep, the stair and the deck are functions of the seed, the sanctuary index and these flags.

**The save record.** The Pico already keeps two alternating 32 KB slots with a serial and CRC, and a full edit table is 18 KB. Save v4 adds, inside the same CRC, the 16 story bytes and eight 64-byte player records (name, hotbar, offhand, pending rewards): 528 bytes. Story flags and disconnects force a save. If all eight records are taken, a new player rebuilds their kit from the Log.

---

## 11. New server rules and cost

Estimates against ~105 KB flash / ~92 KB static RAM today and a 256 KB / 140 KB budget. None is measured yet.

| # | Rule | Code | ~Flash | ~RAM | Note |
|---|---|---|---|---|---|
| 1 | Save v4 with player inventories | M | 4 KB | 1 KB | **Prerequisite.** Today a disconnect clears the inventory |
| 2 | Furnace smelting rule | S | 1 KB | <0.1 KB | No UI, no block entity |
| 3 | Recipes, pending delivery, reissue | S | 3 KB | 0.1 KB | |
| 4 | Seep | S | 1 KB | <0.1 KB | |
| 5 | Regen and Soup | S | 1 KB | <0.1 KB | |
| 6 | Hook, with sneaking-player and Wick targets | M | 4 KB | 0.2 KB | Raycast, then a velocity packet |
| 7 | The Breath | S | 2 KB | 0.1 KB | Uses the attribute packet the server already sends |
| 8 | Two charms | S | 2 KB | 0.1 KB | |
| 9 | Mob core: 10 slots, spawning, steering, stagger | **L** | 18 KB | 2.5 KB | The big one |
| 10 | Four mob behaviours | M | 6 KB | 0.3 KB | |
| 11 | Ritual: commit, relocation, staggered resend, particles | **L** | 8 KB | 0.5 KB | Highest correctness risk |
| 12 | Firerooms: layer, edit precedence, trials | M | 9 KB | 0.4 KB | Trials reuse boss attack code |
| 13 | Stair and deck layer | M | 4 KB | 0.1 KB | |
| 14 | Wick: attacks, scorer, bells, the Catch | **L** | 14 KB | 0.6 KB | |
| 15 | Titles, Log, chat, names, hints | M | 9 KB | 0.3 KB | ~3 KB is text |
| 16 | Starless nights and ending | S | 2 KB | 0.1 KB | Rain-level event at night; the custom biomes already have precipitation off |
| 17 | Edit-cap reserve: placements stop at 3,840 records so digging still works | S | 1 KB | <0.1 KB | |
| | **Total** | | **~89 KB → ~194 KB** | **~7 KB → ~99 KB** | ~62 KB flash, ~41 KB RAM headroom |

### Build order

1. **Three one-day prototypes first,** on a real 1.21.8 client:
   - *Breath:* does a running jump at gravity 0.012 carry 25 blocks and feel good? If not, cut Ride; the Jump becomes a Hook swing and I've Got You plays from any long fall.
   - *Hook:* does the pull reconcile without rubber-banding? If not, use a short server teleport with particles.
   - *Starless nights:* does rain level hide moon and stars acceptably? If not, hold the clock at dusk colours overnight until the ending.
2. Save v4 and the ritual commit, with power-loss tests.
3. Mob core on the Pico with four clients. Re-estimate from the real linker map.
4. Firerooms, then Wick, then text.

**Cut order if it doesn't fit:** Long Hook, Bolter, Anchor, Soup. Never cut the inhale and exhale, the fire coming in, or catching Wick.

### Soft-lock audit

**The critical path.**

| Step | Why it is always possible |
|---|---|
| Iron pick, Hook | Home always has a starter tree; the seep never runs out; a log works as fuel |
| Reach any island | Each is placed 8–40 blocks from a parent, height difference ≤16, so bridging works |
| Three Voices | Guaranteed blocks, struck by hand. No tool, drop or edit |
| Bell | Copper from the seep; one unit of gold or amethyst, both guaranteed at a keel tip |
| Ritual | The bell is a display, so no placement is needed |
| Enter a fireroom | Generated door and tunnel. No digging, and edits can't block it |
| Light it | Unlimited retries; regen needs nothing |
| Reach Wick | Sneak on the landing. If it is built over, the check uses the top block of that column |
| Finish Wick | Any weapon does damage, bells have no timer, the Catch can't be failed |

**Every sanctuary choice.** A sanctuary changes only the boiler list and the respawn point.

| Sanctuary | Boiler candidates left (3 needed) | Note |
|---|---|---|
| Forest | All 5 | Classic run |
| Ember | Badlands, Crystal, Tree, Ruins | Home burns, seep included. Nothing after the bell needs it |
| Badlands | Ember, Crystal, Tree, Ruins | No wood here. Nothing needs wood, and fungus stems give planks |
| Crystal | Ember, Badlands, Tree, Ruins | Same |
| World Tree | Ember, Badlands, Crystal, Ruins | The giant tree stays up |
| Sky Ruins | Ember, Badlands, Crystal, Tree | The arch stays up. It has no story role |
| Cloud Sea | All 5 | No wood or plants here. Soup comes from elsewhere, or not at all |
| Meadow or Lush | All 5 | Shallow; never a boiler island |
| Cherry, Highlands, Mushroom, Ice Spikes | All 5 | No effect |
| A repeat of any type | 4 or 5 | A boiler belongs to the lowest-index instance of its type; the type is skipped only if that instance is the sanctuary |

**Every seed `init_layout()` can produce.**

| Case | How it works |
|---|---|
| 8 islands | Exactly the seven required types plus one comfort island |
| 9–11 islands | Extras are repeats or optional types. They add sources and never add requirements |
| Meadow / Lush coin flip | Neither is on the critical path |
| Placement succeeds on attempt 0–3 | Parent links guarantee bridgeable gaps and height steps |
| All attempts fail: fallback grid | Same eight types as round islands on a flat grid. Keel tips paint the same way; all five boiler candidates have base depth 36+. In the host test |
| Crescent or thin keel under a fireroom | The layer paints its own shell and takes the shortest of four tunnel directions |
| Poor ore luck | Seep for iron and copper, keel tips for gold and amethyst |

**Everything else.**

A full edit table blocks none of it. A built-over fireroom site is masked until the ending. A full hotbar makes rewards wait, lost story tools are reissued, and a disconnect or power cut keeps inventory and flags. No step needs two players.

---

## 12. Fun check

### The three best moments

1. **The fire coming in.** You ring the seventh stroke. Everything climbing at you stops and turns to look at the bell. Two and a half seconds of nothing, then a column of flame at the edge of the world. Then a closer one. Then the cherry grove next door, where you built the dumb tower, goes red while you watch. You did this.
2. **I've got you.** You have learned that you can jump off the world when something breathes. You do it, grinning, and halfway across the breathing stops. You fall for two full seconds. Then you are thrown back onto solid ground and something that hasn't spoken to anyone in six hundred years says `...sorry. sorry. I've got you.` From that line on, the boss is somebody you know.
3. **Catching Wick.** They are finally asleep, and they roll off the edge of the sky, and there is no prompt, and you already know what to do, because it's what they did for you. You fire the Hook. Then they breathe out, and then there are stars.

### The biggest risk, and the fix

**The middle turning into errands.** So Act II is four islands picked from six, every Voice has an easy and a daring version, and every gap can be crossed three ways. In Act IV the destinations are named and each room plays a different trial that pays off in the boss fight. The playtest rule: if the median time from leaving one coast to the first interesting thing on the next is over 90 seconds, fix the route before adding content.

### Solo and groups

| | Solo | 2–4 friends |
|---|---|---|
| Feel | A letter from a dead cook, and a voice that seems to be talking to you | A road trip that goes badly |
| Crossings | Hook the ledge you fell past | One jumps first. Another waits on the coast with a Hook, "in case" |
| The sanctuary | A private, slightly heavy decision | A political event |
| Firerooms | Fight up the tunnel, then take the trial | One runs the trial, two hold the door, and somebody insists on the coal chute |
| Phase 3 | A slow, lonely walk between bells | Taking turns, and nobody wanting to ring the last one |
| The Catch | Yours | Four Hooks fire at once |

Story progress is per world. A friend who joins in hour three gets the world's Voices, a Hook from the Log, and a place on the deck for the exhale tonight.
