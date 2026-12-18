# Ordinary mobs

Run `sh tools/mob_training/reproduce.sh` with Git Bash, tar, sed and GCC
(Windows w64devkit GCC 16.2.0 here). The script exports the pinned training
commit to a temporary directory, applies tune.patch there, trains four linear
scorers for 100 generations from the design initialization (ES seed 777),
evaluates and installs the namespaced inference code and only the four ordinary
weight arrays. No branch checkout or merge is involved. Floating-point
contraction is off for host repeatability. The firmware scorer uses int8
weights, int32 sums and 162 MACs per decision. The four tables use 648 B.

[Held-out results](results.md) use the original simulator's bots, arena,
weapons, movement, random seeds, four mixes, scoring and evaluation protocol.
With the old trained policy, doubling HP, three tokens, 4-block Shove (already
present) and 8 HP Gore alone produced 0 intermediate deaths in 400 group
fights. Melee enemies now advance at 0.22 blocks/tick during their tells,
so a stationary player at sword reach can no longer ignore them. Adjustments
also include earlier attack triggers, reduced player push against Deckhand
and Bolter, faster charge and bolts, higher Lunge, Charge, Volley and Puff
damage and shorter vent and charge cooldown. The patch gives exact values.
No wind-up was shortened. Five projectile slots are shared across Stokers.

The final mixed groups killed 44.8% of intermediates, 58.8% of novices and
34.6% of experts. The expert rate exceeds the simulator's original 10–25%
aspiration. Intermediate solo mortality was 0–1%. Two clean builds reproduced
the table. The figures describe the training simulator, not a board or client
playtest. Firmware uses fixed-point geometry, the real edited terrain and
combat API, staggered decisions and island-specific spawning.

## Firmware verification

The CTest `mobs` target checks the actual engine with test doubles for other
streams. It compares generated column probes with single-block queries, runs
exploit and timing cases and exercises eight mixed slots and four connections
for 20,000 host ticks. The mean on this Windows host was 2.8 microseconds per
tick with mock combat. Hardware acceptance at 200 MHz requires the integrator
to time the combined code with real combat rays, overlays and networking.

For an instrumented development build, after login at the default landing,
call `mob_wave(ENT_DECKHAND,0,c)` repeatedly with a valid connection index
until `mob_slot(false)==0`, up to 32 tries as in the host test. Use multiple
survival players after teleport grace expires to engage all eight. This path
checks terrain, skips unsafe positions and never replaces the pot or Wick.
No development command is installed. Story can also place guards directly
through `entity_spawn`. The engine adopts each new ID on the next mob tick.

The requested melee drops use a stick for Deckhand and Caulker, coal for
Bolter and Stoker. A full inventory loses the drop. Unsupported victims,
despawns and environmental kills award nothing. The first Deckhand has the
design's introductory two-block shove. Later shoves use four. The scorer
uses the island lobes as an edge estimate, swing and damage timestamps as
proxies for the simulator's counted-hit and immunity features, and one
80-tick Puff history per current target, reset on a target change.

For the protocol check, use Git Bash with the same compiler environment as
the PC build and Mineflayer installed in the indicated module directory.

```sh
source /c/Users/Danny/pico-tools/env.sh
export PATH=$T/w64devkit/bin:$HOME/.elan/bin:$PATH
gcc -O2 -DPLATFORM_PC -Iinclude tests/mob_wire_server.c \
  src/{main,chunk,world,mcbuf,gen_data,persist,edits,deflate,game,inventory,survival,gen_survival,net_sock}.c \
  -lws2_32 -o build_pc/mob_wire.exe
root=$PWD
(
  cd "$(mktemp -d)" || exit 1
  "$root/build_pc/mob_wire.exe" 28761 >server.log 2>&1 &
  pid=$!
  trap 'kill "$pid"' EXIT
  NODE_PATH="$TEMP/work/client/node_modules" node "$root/tools/test_mobs.js" 28761
)
```
