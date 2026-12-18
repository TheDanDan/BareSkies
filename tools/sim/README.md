# tools/sim: BareSkies mob and boss AI simulator and trainer (host only)

A deterministic 20 TPS simulator of the Relief Watch encounters (v3: the arena-chosen Wick kit, 8 moves over 3 phases, tracking wind charges, armored Keel Ram and Skyfall), plus scripted player bots, an ES trainer for the int8 AI tables, an evaluation report and an automated cheese suite. It is not part of the Pico build. The inference code (`src/ai.c`, `out/ai_weights.h`) is integer-only and firmware-portable.

Results: **RESULTS.md**. Play the boss yourself: **open `play/wick.html` in a browser**.

## Build
```sh
export PATH=/c/Users/Danny/pico-tools/w64devkit/bin:$PATH   # or any gcc with pthreads
sh build.sh            # -> out/bs
```

## Commands (`./out/bs ...`)
| command | what it does |
|---|---|
| `init scorer\|mlp wick\|mobs out.pol` | write the design-doc initial weights |
| `train-wick gens w.pol [resume]` / `train-mobs gens m.pol [resume]` | OpenAI-ES on int8 weights, resumable (checkpoint every 10 gens plus `.curve.csv`) |
| `eval-wick w.pol n` | quick win rates (novice/intermediate/expert, solo) |
| `report wick.pol mobs.pol n` | full Markdown tables (1–4 players, attack mix, mob scenarios) |
| `movetest` / `gusttest` | per-move dodge checks / wind-charge burst checks for the bots |
| `cheese wick.pol mobs.pol n` | exploit suite, every rule on and off, PASS/FAIL |
| `tune` | knob grid search |
| `export wick.pol mobs.pol out/ai_weights.h` | C tables plus inline inference for the firmware |

Knobs and rules are overridden with `BS_CFG="key=value,..."` (e.g. `wk_hp_base=2300,p3_tell=80,edit_lock=0`; the defaults are the final v3 values). `BS_THREADS` sets the thread count.

## Reproduce the final results
```sh
sh reproduce.sh
```

## Layout
`src/` simulator (`sim.c`), arena geometry (`arena.c`), bots (`bots.c`), trainer and reports (`train.c`), integer inference (`ai.c`), design constants (`mob_tune.h`). `work/` trained policies and curves. `play/` browser playtest. `old/` v1 code (superseded). `STATUS.md` resume notes.
