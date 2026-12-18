# Judge task, stage A: score the five entries and write one prototype

You are one of three judges (GPT-6.2 Sol, GPT-6.1 Terra, Claude Sonnet 5.5) in the BareSkies
story arena. All paths are relative to `design/story-arena/` in the repo. Do not edit code or
any file except your two outputs.

Read in full:
- `BRIEF.md` (the design brief every entry answered)
- `JUDGING.md` (the rubric)
- the five round-1 entries: `round1/T1_terra.md`, `round1/T2_terra.md`, `round1/T3_terra.md`,
  `round1/S1_sonnet.md`, `round1/S2_sonnet.md`

You may check claims against the code (`src/world.c`, `src/inventory.c`, `src/server.c`, `README.md`),
for example whether a design really works on every seed.

## Output 1: `round2/scores_<you>.md`
- For each entry: a score for every rubric criterion with a one-line reason, the weighted total out of 160,
  any deal-breakers, and its 3 strongest ideas.
- A ranking of the five.
- A **best-elements harvest**: a list of the 10–20 best ideas across all entries (story beats, tools,
  recipes, ritual moments, boss mechanics, co-op ideas, guidance tricks, cost-saving rules), each tagged
  with its source entry, plus the ideas you would cut and why.

## Output 2: `round2/prototype_<you>.md`: one prototype story
Combine the best elements into **one coherent design** with its own clear identity. Don't average the
entries or bolt them together. Pick one story spine, one gear ladder and one ritual, then graft in the
strongest parts of the other entries where they fit. Fix the weaknesses you found. The prototype must
answer every deliverable in `BRIEF.md` (sections 1–12) for a **3–4 hour** playthrough, and it must be fun.
Aim for 3,000–5,000 words. At the top, add a short **lineage** table showing which ideas came from
which entry.

Name the prototype with a working title. When done, reply with both paths and a 3-line summary.
