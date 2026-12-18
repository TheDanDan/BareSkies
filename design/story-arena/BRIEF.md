# BareSkies story & progression arena: shared brief

You are a game designer in a design arena. Several designers (different AI models) get this same
brief and compete. Judges will then take the best elements from all entries, so bold, specific,
memorable ideas win; vague ones lose. Read the whole brief before you write.

Source: the owner's handoff doc "BareSkies: story, lore and game loop handoff" (2026-12-16),
plus the repo at the current working directory (read `README.md`, `src/world.c`, `src/inventory.c`,
`tools/gen_data.py` if you want detail). **Do not edit any code.** Design only.

## The game
BareSkies is a small floating-island survival game: a Minecraft Java 1.21.8 server written in C that
runs on a Raspberry Pi Pico (RP2040). Players join with an **unmodified vanilla client**.

## Goal of the design
A story and progression that makes a full playthrough **3–4 hours** for a first-time player
(solo or 2–4 friends), and that is genuinely **fun**: earned exploration, satisfying tool upgrades,
memorable set-pieces, hard-but-fair fights, a clear ending.

## Hard constraints
- **Vanilla client only.** Everything uses vanilla blocks, items, mobs (models), particles, sounds,
  chat, titles, action bar, boss bars, signs, books, maps, item names/lore via components.
  Custom biomes with custom sky/fog/water/grass colours are allowed (sent by the server).
- **Tiny hardware.** 264 KB RAM, 2 MB flash, no FPU. Budget ≤256 KB flash / ≤140 KB static RAM;
  today ~105 KB flash, ~92 KB RAM. Prefer rules and small tables over big content or per-entity state.
  Few mobs alive at once (think ≤ 8–16 entities total). Call out the cost of any heavy idea.
- **Small content set**: target roughly 30–50 blocks, ~50–70 items, 15–30 recipes total.
- **World from a seed.** Terrain is regenerated from a random seed; only player edits are stored
  (≤4,096 block changes). **Story state must be a few bytes of flags per world.** No stored structures
  beyond what the generator makes deterministically from the seed.
- **Multiplayer**, up to ~4 players.

## World
- 8–11 floating islands (picked from 13 types, types may repeat) within ~240 blocks of spawn over an
  endless void; gaps 8–40 blocks between neighbouring coasts. Every island is visible from at least
  one other island. Inspiration: Skypiea (One Piece) and the Aether mod.
- Home island = Forest, always island 0 at the centre. No player blocks at spawn.
- Islands are deep: tall undersides (keels) with varied strata, hanging spires/roots, hidden natural
  caves found only by digging (no surface markers). Smooth surfaces with hills, mesas, ridges,
  small features (boulders, bushes, fallen logs, stone circles).
- Landmarks: World Tree island has one giant ancient tree; Sky Ruins has one stone arch.
- Day/night exists but nights stay bright (blocks always fully lit); mobs should still come out at night.

| Island type | Look | Features | Keel depth | Signature resource (only here) |
|---|---|---|---|---|
| Forest (home) | grass, podzol, moss | oak, birch | 32–58 | Lapis ore |
| Sky Meadow | grass, sandy beaches, lakes | palms | 17–34 | Sponge |
| Cloud Sea | snow + white wool "solid cloud" | cloud puffs | 14–32 | Pearlescent froglight |
| Ember Isle | blackstone, basalt, volcanic | tall mesas | 58–108 | Magma block |
| Cherry Grove | grass, moss, pink petals | cherry trees | 20–34 | Spore blossom |
| Sunlit Highlands | calcite, open upland | sparse oaks, stone circles | 36–54 | Ochre froglight |
| World Tree | podzol, rooted dirt | one giant tree | 65–108 | Flowering azalea leaves |
| Sky Ruins | moss, mossy cobble | pillars, one arch | 36–64 | Lodestone |
| Badlands | red sand, terracotta | mesas, spires | 52–96 | Gold ore |
| Crystal Grove | calcite, bluets | crystal trees, sea lanterns, amethyst | 52–101 | Amethyst cluster |
| Mushroom Fields | mycelium, podzol | giant mushrooms | 38–51 | Shroomlight |
| Lush Caves | moss, rooted dirt, water | oaks, azalea, cave vines | 39–71 | Cave vines (glow berries) |
| Ice Spikes | snow, packed ice | ice spikes | 41–61 | Blue ice |

Signatures are not yet obtainable as items; you may propose different signatures or how they drop.
Note: since a world picks only 8–11 of 13 types, **your progression must work no matter which
types a seed picks** (e.g. resources grouped into roles/tiers that several island types can fill,
or a guarantee rule for the generator — say which).

## Built today
Survival mining with tool tiers (wood/stone tools; ores: coal, copper, iron, gold, diamond exist across
islands), ~60 items, 2×2 and 3×3 crafting (planks, sticks, table, wood/stone tools, furnace, torch,
chest, ladder), full vanilla inventory clicks, health, fall and void damage, auto-respawn.

## Player rules already in the game (build on these, don't replace)
- Survival default. **Inventory = hotbar only (9 slots)** + offhand + crafting grid. Chests planned at 9 slots.
- Void fall: you return high above your island and fall back with no fall damage; lose 3 HP, then 6, 12…
  doubling within a streak, streak resets after 2 min. Inventory kept.
- Fall damage gentle: gravity 0.07, first 5 blocks free, then 0.75/block.
- Death: auto-respawn at home with inventory. Hunger currently stays full. No tool durability yet.
- Bright nights.

## Ritual & world phases (owner decisions)
- The Nether is NOT a separate dimension or a themed island. A thematic **ritual** performed on one island
  keeps that island exactly as it is (with builds), and **every other island regenerates as a Nether-themed
  version of itself** (crimson / warped / soul-sand surfaces, fungus trees). Per-island phase byte already exists.
- The ritual must feel like a ritual, not a menu option. The End may follow as a third phase (open).
- Open: theme, ingredients, place, action, what players see/hear, reversibility, what happens to edits on
  other islands, what the Nether phase opens up, what leads to the End/boss.
- Technical: change is server-side, atomic, saved, moves players on other islands to safety, resends terrain.

## Mobs & Sky Guardian boss (planned, not built)
- Few enemy types but hard ones; "a mob that is very smart and has unique attack patterns."
- Spawn gradient: more/harder lower down (under islands, in caves) and at night.
- Vanilla mob models only.
- **Sky Guardian** boss: vanilla model (Wither, Ender Dragon, Breeze, Wither Skeleton suggested; Breeze
  recommended for sky theme). Hard but beatable, telegraphed distinct attack patterns, AI = designed attacks +
  a tiny weighted decision scorer (~40 numbers) tuned in a PC sim.

## Owner preferences
- Natural over artificial: no visible patterns, no markers pointing at hidden things; caves are discovered by digging.
- Explore to progress: each island must matter; players need several islands.
- Small and complete beats big: few mechanics, each meaningful.
- Forgiving on accidents (void falls, deaths) but with a cost.
- Thematic events. Everything cheap in code, memory and bandwidth.
- Owner floated "some sort of quest with a map" for guidance.
- Open owner questions you should take a position on: End as third phase or boss arena? Ritual reversible?
  Progress shared per world or per player?

## What to deliver (one Markdown file)
1. **Title & logline** (one sentence pitch).
2. **Premise & lore**: why the islands float, who/what the Sky Guardian is, what the ritual means, tone.
   Keep lore deliverable through vanilla means (books, signs, chat lines, item lore, titles).
3. **Act structure with a time budget** adding up to 3–4 hours (e.g. Act 1 0:00–0:45 …). For each act:
   player goal, islands visited, what is learned, the emotional beat, the set-piece.
4. **Progression chart**: island role → signature resource → item/recipe it unlocks → gate it opens →
   ritual → Nether phase → End/boss. Include the **tool/gear ladder** (what tiers exist, what each unlocks,
   e.g. "grapple", "cloud boots", bridging tools) and how it works under the 9-slot hotbar.
   Make it robust to seeds missing some island types.
5. **Recipes list**: every new recipe (aim ≤ 15 new), with inputs.
6. **Ritual design**: ingredients, place, action, effect (particles, sounds, titles, sky colour), what happens
   to other islands and their edits, reversibility.
7. **Core gameplay systems / moment-to-moment fun**: traversal (bridging, getting across gaps),
   exploration rewards, risk/reward of keels and caves, combat. What makes each 10-minute slice fun?
8. **Mobs** by island/phase (vanilla models, 3–6 types) with behaviours, and the **boss fight**: arena,
   summoning, 2–3 phases, telegraphs, counters, what the 9-slot hotbar loadout looks like, reward/ending.
9. **Guidance without markers**: how players know where to go next (maps, books, landmarks, chat, sounds).
10. **Story state bits**: the exact flags the world must save (aim ≤ 16 bytes).
11. **New server rules list**, each with a rough cost (S/M/L in code and RAM).
12. **Fun check**: the 3 best moments of a playthrough, the biggest risk of boredom/frustration and your fix,
    and how a 2–4 player group plays it differently from a solo player.

Length: thorough but tight — aim for 2,500–4,500 words. Concrete names, numbers, and recipes beat adjectives.
Write it as your final file at the path given in your task, then reply with just the file path and a
3-line summary.
