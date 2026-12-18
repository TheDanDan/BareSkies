# BareSkies

A tiny Minecraft Java server for a Raspberry Pi Pico. Players join a world of floating islands
above a sea of clouds.

Minecraft **1.21.8** (protocol 772) · RP2040 (264 KB SRAM) · inspired by [bareiron](https://github.com/p2r3/bareiron)

## What works

- Full join flow with the vanilla client: status/ping, login, configuration with known packs and a custom dimension, then play
- Floating islands generated on demand from a seed, integer math only. No chunks are stored in RAM.
  Each seed has 13 islands, one per biome. Ridges, terraced mesas, lake plateaus, spire clusters and crescents
  typically span 40 to 90 blocks, with some reaching about 120. Look for amethyst around open grotto entrances.
  The forest at spawn always has an oak and a grotto. Use `/islands` to see each shape, biome and entrance coordinates.
- Vanilla clouds render *below* the islands (custom dimension `cloud_height`): that's the sea of clouds
- Players join in survival. Mine blocks, collect drops, craft in the 2×2 inventory grid or use a crafting table for 3×3 recipes.
- Storage is the hotbar, the offhand and the crafting grid. The main inventory and armor slots are locked
  and show gray glass panes. Clicks behave like vanilla: drag to spread items, double-click to collect,
  shift-click, number keys, the offhand key, Q and Ctrl+Q, and middle-click in creative.
- Falls cost health after three blocks. Falling into the void returns you from the sky above where you fell,
  or above the nearest island, and that fall back does no damage. In survival each void fall costs
  3 health, then 6, then 12, and so on. The streak resets after two minutes without one.
- There is no death screen: you respawn at spawn at once, with full health and your inventory.
- Hunger stays full. Disconnecting clears your inventory. Drops go straight to the hotbar and are lost if it is full.
- Multiplayer: up to 4 players see each other move, plus chat and tab list
- Commands include `/islands`, `/perf`, `/seed`. Teleport and creative commands require a test build.
- Block edits saved to flash (Pico) or `world.bin` (PC), so builds survive power cycles
- Chunk streaming around each player and keep-alive

The Pico release build uses about 95 KiB of flash and 88 KiB of static RAM.
The server sends an 11×11 chunk window. The client can omit the outer ring and
still render four chunks (64 blocks) in each direction, covering the gaps between
linked islands. Streaming shares a 35 ms budget per tick across players, checked
after each chunk. A larger window can take more ticks to finish.
Use `/perf` to check chunk timing and wire size in the current session.

**Back up your world before upgrading.** Save format 3 stores block edits and the
phase of each island. It requires a matching seed and generator version. Older
save formats start with an empty edit table and can be overwritten on the next save.

To reduce flash wear, the server saves after 10 seconds without edits, or after
five minutes of continuous edits. Power loss or stopping the process can lose
changes since the last successful save. Failed saves retry after 10, 20, 40 and
80 seconds. Five consecutive failures make the world read-only until restart.
Inventory stays in memory through death. Items that don't fit in the hotbar
when you close your inventory stay in the 2×2 grid, and they appear in a
crafting table's grid. When a crafting table is too full to return items to the
hotbar, the 2×2 grid cells and the cursor, it reopens so you can make room.
Shift-crafting stops before a batch that doesn't fit, instead of dropping the
rest like vanilla, because the server has no item entities.

To get started, turn an oak, birch, spruce, cherry, dark oak, acacia or jungle log into four planks. Fill the 2×2 grid with planks to make a crafting table. Other recipes include sticks, wooden and stone tools, swords, torches, ladders, chests and furnaces. Chests and furnaces are decorative for now. Tools have no durability cost.

## Running on a Pico

The Pico talks to the PC over USB. `tools/bridge.py` turns that link into a normal TCP server.
It works on a Pico or a Pico W, and Wi-Fi isn't needed.

```sh
pip install pyserial
python tools/flash.py build_pico/bareskies.uf2   # first time: hold BOOTSEL while plugging in
python tools/bridge.py                          # then connect Minecraft 1.21.8 to localhost
```

The bridge and PC server listen on 127.0.0.1 by default. Add `--lan` to either
command to listen on all interfaces. Only use this on a trusted network. Login
is offline and anyone can change game modes. The flasher only touches USB
serial ports with VID 2E8A and PID 000A by default. Its `--any` option allows
other Raspberry Pi product IDs.

To build the firmware you need the pico-sdk (2.1+), the Arm GNU toolchain, CMake and Ninja:

```sh
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S pico -B build_pico -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build_pico
```

## Running on a PC (development)

```sh
cmake -S . -B build_pc -G Ninja && cmake --build build_pc
./build_pc/bareskies  # optional arguments [port] [--lan]
```

## Previewing islands

After the PC build, render the default seed or pass a decimal or hexadecimal seed.
The map reads heights from the same C generator as the server. Numbers match `/island <n>`,
blue marks ponds and pink marks grotto entrances.

```sh
python -m pip install "Pillow>=10.1"
python tools/preview_islands.py -o build_pc/islands.png
python tools/preview_islands.py 37 -o build_pc/seed37.png
```

## Testing

Run `ctest --test-dir build_pc --output-on-failure` for the host suite. It includes
a framed fake transport, simulated Pico flash and USB, PC file replacement and
Python bridge/flasher tests. No board is required. The Pico GCC build emits
`.su` files with per-function stack usage and checks selected handlers for
frames larger than 256 bytes.

`tools/test_bot.js` is an end-to-end test using mineflayer (a 1.21.8 protocol implementation).
It logs in, decodes every chunk, checks the terrain, digs a block and runs commands.
`tools/test_survival.js` checks mining, crafting, drags, double-clicks, placement, damage, the void and respawn.
Both tests switch to creative at the end to put blocks back. Run them on a disposable
world with an explicit test build. Add `-DBARESKIES_TEST_COMMANDS=ON` when configuring
a separate build directory. This enables creative mode, teleportation and load generation.
On the Pico this build uses a separate pair of save slots immediately before the production
slots. Keep the bridge local and reflash the default firmware after testing.

Run `node tools/test_watch.js` against the default build to check command restrictions.
With a test build use `node tools/test_watch.js 127.0.0.1 25565 load` to sample full
ticks, combat, mob AI, Wick and entity sends. The counters measure the server tick
including chunk work and flushing, excluding the transport poll between ticks. Entity
traffic includes framed packets sent during combat, AI and replication, measured per
connection over 20-tick periods. The full-load count requires eight live hostiles.

```sh
cd tools && npm install && node test_bot.js 127.0.0.1 25565
node test_survival.js 127.0.0.1 25565
```

To benchmark generation, run the host benchmark from the repository root. It times column preparation
and section fill separately from the wire size measurement, which uses the production compressor.

```sh
gcc -O2 -Iinclude tests/bench_world.c src/world.c src/edits.c src/mcbuf.c src/deflate.c -o build_pc/bench
./build_pc/bench
```

## Verification

`verify/` is a Lean 4 project. It proves the wire-format math: VarInt round-trip, length and prefix safety, block-position packing, paletted-container and heightmap bit-packing, and palette width selection.
It also generates test vectors, which `tests/test_core.c` checks against the C implementation. That test also fuzzes the encoders and checks that worldgen is deterministic and that the edit table behaves correctly.
See [verify/README.md](verify/README.md).

```sh
cd verify && lake build                  # proofs
ctest --test-dir build_pc                # C tests (vectors, fuzz, worldgen, edits)
```

## Layout

```
src/server.c    protocol state machine, play logic, multiplayer sync
src/inventory.c inventory clicks and crafting recipes
src/survival.c  mining, harvest rules, health and fall damage
src/chunk.c     chunk packet serializer (streams in two passes, so it needs only one 8 KB buffer)
src/world.c     island layout, terrain, trees and decorations, block edits
src/mcbuf.c     wire format (VarInt, big-endian, strings, positions)
src/gen_data.c  generated: registries, tags, block and item ids (tools/gen_data.py)
src/gen_survival.c  generated: mining and item tables
src/net_sock.c  PC transport (TCP sockets)
pico/net_usb.c  Pico transport (USB CDC, multiplexed, framed)
tools/          bridge, flasher, data generator, test bot
```

To regenerate the committed C tables, run `npm install --prefix tools` for minecraft-data,
then `java -DbundlerMainClass=net.minecraft.data.Main -jar server.jar --reports --server`
and `python tools/gen_data.py generated` with the 1.21.8 server.
