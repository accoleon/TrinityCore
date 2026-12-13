# i1778a: dispel orders on the order board

Arms: before = `i1778a-before-obs` (0c39e9ae4f, events only), after = `slice/i1778a` (da000b336f). Raid finder Nek'zali (3470), 5 pulls per run, one slice rebuilt between arms. Numbers come from `scripts/dispel_pulls.py` over the cut sqlite (see RAW-WINDOWS.md); each `*/pulls.txt` is its output.

| run | Rend apps | removed by dispel | expired | other (mode 2) | landing to removal median / range ms | doubled | tank low median % | deaths | kills |
|---|---|---|---|---|---|---|---|---|---|
| before-obs | 42 | 28 (0.667) | 4 | 10 | 4902 / 1386-12465 | 0 | 80 | 0 | 5/5 |
| before-obs-repeat | 38 | 27 (0.711) | 1 | 10 | 3892 / 607-12483 | 0 | 76 | 0 | 5/5 |
| after | 39 | 33 (0.846) | 0 | 6 | 4323 / 882-14880 | 0 | 76 | 0 | 5/5 |
| after3 | 44 | 35 (0.795) | 0 | 9 | 3699 / 1923-12647 | 0 (the one counted before is the triggered Soul Cleanse) | 80 | 0 | 5/5 |
| reference | 36 | 28 | | | 4200 / 800-14300 | | | | |

Dispel orders (after / after3): issued 33 / 38, landed 28 / 32, refused busy 2 / 3, refused range 1 / 1, cancelled need_gone 2 / 2, reassigned 2 / 4; tier 0 (healer of the bearer's subgroup) 5 / 12, tier 1 (other raid dispeller) 28 / 26. Every order reached an outcome; no application ended with an open order (a multi-effect dispel closes its order with its last effect up to 5 ms after the first removed the aura; the strict count without that allowance is 6 / 10).

## After the two fixes (a81b4174fe)
Fix 1: a dispel cast by a triggered spell (`Spell::IsTriggered()`, e.g. Soul Cleanse 1266617 from Immolation Aura) takes no order record; the `Combat.dispel.cast` row carries `triggered`. Bot rotation casts go through `CastSpell` with no trigger flags. Fix 2: `HasDebuffOfType`, `HasDispellableDebuff` and the `dispellable` element field test the aura application's positive flag, as `Unit::GetDispellableAuraList` does. The enemy purge gate and `is_harmful` are unchanged.

Dispel casts on pull players over 5 pulls (script: before-arm casts carry no `triggered` field, so spell 1266617 is classed triggered):

| run | rotation casts | rotation casts that removed nothing | triggered casts | triggered that removed nothing |
|---|---|---|---|---|
| before-obs | 250 | 222 | 55 | 55 |
| before-obs-repeat | 238 | 211 | 51 | 51 |
| after (before fixes) | 247 | 214 | 51 | 51 |
| after3 (before fixes) | 246 | 211 | 46 | 46 |
| after4 | 28 | 1 | 52 | 52 |
| after5 | 39 | 2 | 53 | 53 |

| run | Rend apps | removed by dispel | expired | other | median / range ms | doubled | tank low median % | deaths | kills | burst hits |
|---|---|---|---|---|---|---|---|---|---|---|
| after4 | 36 | 27 (0.75) | 0 | 9 | 3453 / 1707-13004 | 0 | 69 (60.7 65.7 81.1 82.9 69.1) | 0 | 5/5 | 0 |
| after5 | 37 | 37 (1.0) | 0 | 0 | 3628 / 805-12847 | 0 | 74 (72.5 77.6 73.8 69.7 75.6) | 0 | 5/5 | 3 (one pull) |

Orders: after4 issued 27, landed 24, refused busy 2, refused range 1, reassigned 1, tier 0 10, tier 1 17; after5 issued 40, landed 33, refused busy 7, reassigned 2, tier 0 11, tier 1 29. Every order has an outcome; applications ended with an open order: 0 (strict 4 and 7, all within the multi-effect cast's own milliseconds).

Pooled tank lowest health over 10 pulls: before 77.5 median (62.9-83.7), after fixes 73.2 median (60.7-82.9).

## Events (all `Combat.dispel.*`)
- `applied`: app, target, target_guid, aura, aura_name, caster, caster_entry, dispel_type, duration_ms, applied_ms
- `cast`: app, dispeller, dispeller_guid, spell, target, target_guid, aura, result (removed/resisted/nothing), order_id, since_applied_ms; on nothing also last_end_app, last_end_aura, last_end_why, last_end_ago_ms
- `ended`: app, target, target_guid, aura, why (dispel/expire/death/other), mode, age_ms
