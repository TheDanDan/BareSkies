# BareSkies

A tiny Minecraft Java server for a Raspberry Pi Pico. Players join a world of floating islands
above a sea of clouds.

Minecraft **1.21.8** (protocol 772) · RP2040 (264 KB SRAM) · inspired by [bareiron](https://github.com/p2r3/bareiron)

## What works

- Full join flow with the vanilla client: status/ping, login, configuration with known packs and a custom dimension, then play
- Floating islands generated on demand from a seed, integer math only. No chunks are stored in RAM.
  Island types are meadow, forest, desert, snowy and cherry, with trees, flowers, cacti, ores and amethyst under the islands.
- Vanilla clouds render *below* the islands (custom dimension `cloud_height`): that's the sea of clouds
- Players join in survival. Mine blocks, collect drops, craft in the 2×2 inventory grid or use a crafting table for 3×3 recipes.
- Falls cost health after three blocks. The void kills survival players and returns creative players to spawn.
- Hunger stays full. You keep your inventory through death, but disconnecting clears it. Drops go straight into storage and are lost if it is full.
- Multiplayer: up to 4 players see each other move, plus chat and tab list
- Commands include `/spawn`, `/islands`, `/island <n>`, `/seed`. Anyone can use `/gamemode creative` and `/gamemode survival` for testing.
- Block edits saved to flash (Pico) or `world.bin` (PC), so builds survive power cycles
- Chunk streaming around each player and keep-alive

The Pico release build uses about 82 KiB of flash and 88 KiB of static RAM. A chunk takes about 6 ms to generate and averages about 360 B on the wire after compression (`/perf`).

To get started, turn an oak, birch, spruce or cherry log into four planks. Fill the 2×2 grid with planks to make a crafting table. Other recipes include sticks, wooden and stone tools, swords, torches, ladders, chests and furnaces. Chests and furnaces are decorative for now. Tools have no durability cost.

## Running on a Pico

The Pico talks to the PC over USB. `tools/bridge.py` turns that link into a normal TCP server.
It works on a Pico or a Pico W, and Wi-Fi isn't needed.

```sh
pip install pyserial
python tools/flash.py build_pico/bareskies.uf2   # first time: hold BOOTSEL while plugging in
python tools/bridge.py                          # then connect Minecraft 1.21.8 to localhost
```

To build the firmware you need the pico-sdk (2.1+), the Arm GNU toolchain, CMake and Ninja:

```sh
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S pico -B build_pico -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build_pico
```

## Running on a PC (development)

```sh
cmake -S . -B build_pc -G Ninja && cmake --build build_pc
./build_pc/bareskies
```

## Testing

`tools/test_bot.js` is an end-to-end test using mineflayer (a 1.21.8 protocol implementation).
It logs in, decodes every chunk, checks the terrain, digs a block and runs commands.
Run `tools/test_survival.js` against a fresh PC world to check mining, crafting, placement, damage and respawn. Both tests modify the world.

```sh
cd tools && npm install && node test_bot.js 127.0.0.1 25565
node test_survival.js 127.0.0.1 25565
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
