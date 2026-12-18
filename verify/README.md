# BareSkies verification

[Model.lean](Model.lean) proves the following properties with Lean's standard library.

- `VarInt.roundtrip`, `length_size` and `strict_prefix` cover every UInt32 bit pattern, including signed C values reinterpreted as unsigned. The decoder consumes exactly the encoded length. That length matches the size loop and is 1–5 bytes. Any shorter prefix returns status 0.
- `Position.roundtrip` proves the packed value fits 64 bits and recovers signed 26-bit x and z and signed 12-bit y.
- `Packing.section_entry` and `heightmap_entry` prove the long index is in bounds, the word fits 64 bits and shift/mask recovers the input. Entries must fit their width. Sections have 4096 entries at 4–15 bits, heightmaps 256 at 9 bits. Each word starts a fresh group of floor(64 / width) entries, with zero padding.
- `Palette.single`, `indirect` and `direct` prove the three width choices. For 2–256 entries the loop gives ceil(log₂ n), expressed as floor(log₂(n − 1)) + 1, before applying the minimum of 4. The direct width of 15 holds state ID 27945.

[Inventory.lean](Inventory.lean) proves that bounded transfers and sequences of transfers conserve the item count, and that a batch moves completely when there is enough room.
[Smelting.lean](Smelting.lean) models a furnace tick: ore and ingots are conserved, output stays within a stack, cook progress stays under 200, fuel is spent only when something can smelt, and one coal or log smelts exactly eight or two.

These are mathematical models. They use division and remainder for shifts and masks, and radix arithmetic for disjoint fields. There is no formal equivalence proof for the C implementation, memory safety or world generation. The host test compares real C output with Lean fixtures, including private chunk writers via a capture stub. It also checks randomized round trips, deterministic generation and edit handling.

## Run

From the repository root in Bash with elan, a host C compiler, CMake and Ninja on PATH, run

```sh
(cd verify && lake build)
cmake -S . -B build_verify -G Ninja
cmake --build build_verify --target bareskies_tests
ctest --test-dir build_verify --output-on-failure
```

The host tests use the committed fixtures and can run without Lean. After changing the model, regenerate them in Bash with `(cd verify && lake exe vectors > ../tests/vectors.txt)` and review the diff. Records use decimal fields. D stores the direct palette width and maximum state ID for comparison with the generated C header. V stores a UInt32, byte count and bytes. P stores x, y, z and the packed word. L stores width, long index and word for the deterministic sequence in [Vectors.lean](Vectors.lean).
