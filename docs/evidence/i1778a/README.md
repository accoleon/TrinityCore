# i1778a: dispel orders on the order board

Arms: before = `i1778a-before-obs` (0c39e9ae4f, events only), after = `slice/i1778a` (da000b336f). Raid finder Nek'zali (3470), 5 pulls per run, one slice rebuilt between arms. Numbers come from `scripts/dispel_pulls.py` over the cut sqlite (see RAW-WINDOWS.md); each `*/pulls.txt` is its output.

| run | Rend apps | removed by dispel | expired | other (mode 2) | landing to removal median / range ms | doubled | tank low median % | deaths | kills |
|---|---|---|---|---|---|---|---|---|---|
| before-obs | 42 | 28 (0.667) | 4 | 10 | 4902 / 1386-12465 | 0 | 80 | 0 | 5/5 |
| before-obs-repeat | 38 | 27 (0.711) | 1 | 10 | 3892 / 607-12483 | 0 | 76 | 0 | 5/5 |
| after | 39 | 33 (0.846) | 0 | 6 | 4323 / 882-14880 | 0 | 76 | 0 | 5/5 |
| after3 | 44 | 35 (0.795) | 0 | 9 | 3699 / 1923-12647 | 1 | 80 | 0 | 5/5 |
| reference | 36 | 28 | | | 4200 / 800-14300 | | | | |

before-obs-run1 is an obs build with a per-effect application-id defect; only its pull results are usable.

Dispel orders (after / after3): issued 33 / 38, landed 28 / 32, refused busy 2 / 3, refused range 1 / 1, cancelled need_gone 2 / 2, reassigned 2 / 4; tier 0 (healer of the bearer's subgroup) 5 / 12, tier 1 (other raid dispeller) 28 / 26. Every order reached an outcome; no application ended with an open order (a multi-effect dispel closes its order with its last effect up to 5 ms after the first removed the aura; the strict count without that allowance is 6 / 10).

Doubled in after3: one late "nothing" cast (Zalamwd, 1266617 on itself, 512 ms after another bot's own-record Nature's Cure removed the aura). It is an old-walk cast without an order, not a second order on a landed application.

## Finding left open
About 265 of the ~290 dispel casts per 5 pulls, in every run, find nothing: the old walk (`HasDebuffOfType`) tests the spell's flag, while `Unit::GetDispellableAuraList` tests the application's, so it casts at harmless debuffs (e.g. Fury of Elune 202770). The planner's needs use the application flag; the own-walk is unchanged.

## Events (all `Combat.dispel.*`)
- `applied`: app, target, target_guid, aura, aura_name, caster, caster_entry, dispel_type, duration_ms, applied_ms
- `cast`: app, dispeller, dispeller_guid, spell, target, target_guid, aura, result (removed/resisted/nothing), order_id, since_applied_ms; on nothing also last_end_app, last_end_aura, last_end_why, last_end_ago_ms
- `ended`: app, target, target_guid, aura, why (dispel/expire/death/other), mode, age_ms
