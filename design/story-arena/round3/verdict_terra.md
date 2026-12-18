# Round 3 verdict — Terra

Scores use weights 3, 3, 2, 2, 2, 2, 1, 1 in rubric order. Estimates and promised tests are design proposals, not measured results.

## P_A — The Relief Watch

| Criterion | Score | Reason |
|---|---:|---|
| Fun | 8 | Hook, temporary Skyline and boiler rehearsals give traversal and fights varied choices. |
| Progression | 8 | Six island verbs and three charms make discoveries useful, though the mandatory circuit is long. |
| Story | 9 | Wick's held breath, the cook's log and the final exhale form a coherent emotional arc grounded in existing bright nights. |
| Pacing | 7 | The 3:30 plan includes cut levers, but six required islands and three hidden boilers are unvalidated. |
| Boss & mobs | 8 | Boiler tests teach readable boss counters; the ten-bell finale risks repetition and the paired co-op timing risks exclusion. |
| Constraints | 5 | Flag-generated arena and saved inventory address major risks, but Skyline, night lighting, persistence and the many systems have optimistic unmeasured budgets. |
| Guidance | 8 | Seed-aware Log, island naming and audible boiler heartbeats create a layered route without cave markers. |
| Co-op | 8 | Catch, complementary charms and watching the Caulker provide distinct group roles; involuntary pulls can also grief. |

**Weighted total: 122/160.**

**Deal-breakers:** The proposed dark, shadowed nights and torches that change lighting conflict with the brief's always-fully-lit blocks and bright nights unless the owner explicitly changes that rule. The boiler locations and sanctuary ore availability are asserted, not guaranteed by the described generator; an unlucky layout or exhausted sanctuary can block progress. No other hard-constraint violation is established, but the extra systems and save costs need measurement.

**Best ideas:** Wick's relief and the long-awaited exhale; boilers rehearsing boss attacks; the staged seven-stroke ritual with enemies turning to the bell.

**Biggest weaknesses:** An unusually large implementation surface and optimistic cost estimates; required hidden boilers and ore recovery lack hard generation guarantees; phase-three paired bells and a ten-stroke sequence can punish small or uneven groups.

**Next workshop revisions:**
1. Keep bright block lighting at the ending; convey evening through sky, sound and colour.
2. Guarantee reachable boiler caverns and a bounded search route in every seed and sanctuary choice; test fallback layouts.
3. Guarantee renewable post-ritual iron, copper, fuel and healing, including exhausted sanctuary deposits.
4. Specify crash-safe inventory, chest, reward and phase persistence with actual storage and RAM accounting.
5. Shorten or adapt the lullaby and let one player complete every co-op attempt without synchronized inputs.
6. Prototype and budget Skyline collision, expiry and edit overlay, plus dark-sky presentation and chunk streaming on Pico; cut secondary systems if needed.
7. Reconcile boss checkpoint claims with unsaved HP and define retries and interruptions precisely.

**Steal:** B's protected persistent arch/keystone and explicit edit-budget reserve, where applicable; C's consent-based Catch.

**Owner pitch:** You explore an archipelago held up by a weary guardian's unbroken breath. A bell turns the other islands to fire, and you descend into their keels to relight three boilers, each teaching a move you'll need against the guardian. At the end you cross a cloud deck, ring a lullaby and finally hear the breath released.

## P_B — A Bell for Evening

| Criterion | Score | Reason |
|---|---:|---|
| Fun | 8 | Early tether, shelf routes and combat interrupts give each crossing meaningful choices. |
| Progression | 8 | Four signature verbs and distinct-island quartz gates use a compact iron-tier ladder with preserved post-ritual ores. |
| Story | 8 | The pocket book, kettle and final exhale give Vess and the Bellwrights a memorable human scale. |
| Pacing | 7 | Its 3:35 budget allows a retry, but four stops and two shelf searches remain playtest assumptions. |
| Boss & mobs | 8 | Lift can be ridden, Ring has two safe sides, and a forgiving three-stroke lullaby rewards learned play. |
| Constraints | 7 | Five story bytes, reserved edits and a bounded snapshot are concrete; preserving the arch and ores requires generator changes and 233 KiB is an estimate. |
| Guidance | 8 | Seed-aware book leads, surface-only chart and reachable seams make next actions discoverable without hidden cave markers. |
| Co-op | 7 | Parallel routes, shared milestones and watching the Rootwatch work well, although boss coordination is mostly optional. |

**Weighted total: 123/160.**

**Deal-breakers:** None established if the specified generator changes, save capacity and protected keystone are implemented. The existing generator does not preserve the turned arch or ordinary ores on its own, so those are release-critical requirements, not current behavior. The 32 KiB snapshot and its flash-wear assumptions require measurement.

**Best ideas:** A tether available before the first crossing; a lullaby with repeatable safe windows; preserving the arch and mineral veins explicitly through the phase change.

**Biggest weaknesses:** Mandatory island visits can still feel like a checklist; the post-ritual loop is two similar quartz extractions; flash/storage and player identity limits are plausible plans rather than proven capacity.

**Next workshop revisions:**
1. Give each quartz draft a distinct route or interaction while retaining any-two-islands flexibility.
2. Specify deterministic shelf placement and fallback reachability for every eligible island and sanctuary.
3. Validate persistent arch geometry and ore veins in both chunk generation and point queries, including mined edits.
4. Measure worst-case snapshot size, flash wear, save recovery and four-client resend on hardware.
5. Specify resource sufficiency after players exhaust pre-ritual veins, including renewable recovery for a lost bell or tether.
6. Playtest tether landing reconciliation, boss windows and first-time coast-to-coast pacing; tune from observed failures.
7. Clarify whether the shared map needs an item per player and how inventory-full issuance works.

**Steal:** A's boiler-based boss rehearsals and staggered horizon transformation; C's opt-in teammate Catch.

**Owner pitch:** Build your way from the bright Forest to a chain of distinctive islands, then use an early tether to reach shelves and undersides. Ring a bell on the shore you want to keep and watch the rest of the archipelago change. Open two warm drafts, return to the stone arch and calm the wind guardian with a final three-stroke lullaby.

## P_C — The Last Bell of the Held Sky

| Criterion | Score | Reason |
|---|---:|---|
| Fun | 6 | The tether and windup interrupt are satisfying foundations, but the changed-island objective repeats an ordinary kill. |
| Progression | 6 | Alternative Light and Root roles are flexible, but offerings occupy slots and post-ritual resource recovery is unresolved. |
| Story | 6 | The protective Guardian and held breath fit the world, though three short lines and a generic field book leave less personality. |
| Pacing | 6 | A clear 3:30 outline exists, but the two kill gates and return trip lack enough varied activity to substantiate it. |
| Boss & mobs | 7 | Clear Gust, Dive and Inhale counters and retries are good, though the final encounter lacks a distinctive resolution mechanic. |
| Constraints | 4 | Four story bytes and bounded mobs are economical, but the required arch disappears on most refuge choices and the ore plan assumes resources that disappear. |
| Guidance | 6 | Role descriptions and status hints communicate goals, but give little seed-specific route guidance. |
| Co-op | 6 | Consent-based Catch and shared progress help, while most other cooperation is generic splitting or baiting. |

**Weighted total: 94/160.**

**Deal-breakers:** The required Sky Ruins arch stops generating when Ruins is not the refuge, so the summon can soft-lock. Normal iron, coal and diamonds disappear from turned islands, contradicting the optional diamond search and potentially blocking recrafting after the original supply is exhausted. No explicit rule corrects either issue.

**Best ideas:** Alternative role types with deterministic seed fallback; a consent-based tether rescue; a compact shared progress mask with no physical kill keys.

**Biggest weaknesses:** The arch and ore soft-locks; repetitive post-ritual kills with little island-specific expression; offerings and ceremony ownership are underspecified for multiple players.

**Next workshop revisions:**
1. Preserve the arch and its functional keystone across both phases or generate an independent summon arena.
2. Guarantee accessible or renewable iron, coal and replacement bell materials after the ritual, and correct the diamond claim.
3. Replace the two identical kill gates with two distinct island activities that still accept any changed islands.
4. Define offering registration, reserved slots, disconnects and consumption for solo and multiple contributors.
5. Give the boss a distinctive final action tied to the bell and the Guardian's release.
6. Add seed-aware next-shore hints and test traversal across fallback layouts.
7. Measure the save journal, peak streaming memory and firmware size, including inventory and chest payloads.

**Steal:** A's boss-attack rehearsals and emotionally specific cook's log; B's persistent protected keystone and critical edit reserve.

**Owner pitch:** Gather light, roots and memories from the islands and choose one refuge before ringing a bell that changes the rest of the sky. Return to two transformed islands to fight their new inhabitants, then face the wind guardian at the ruins. Your tether opens cliff routes and can pull a willing friend back toward safety.

## Ranking

1. **P_B — A Bell for Evening** (123)
2. **P_A — The Relief Watch** (122)
3. **P_C — The Last Bell of the Held Sky** (94)

P_B wins narrowly because it combines a strong emotional ending and an early movement toy with the clearest practical treatment of the arch, phase-specific resources, edits and persistent saves. Its boss turns the same bell used in the ritual into a forgiving final action. P_A has the more powerful dramatic set-pieces and richer activity design, but its larger scope, unproven boiler and recovery guarantees, and proposed dark block lighting need more work before it is equally credible under the brief. Both deserve consideration for the owner's two selections.
