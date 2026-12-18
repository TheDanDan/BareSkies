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
