# i1903dq: the Restoration healing gap split into demand and response; Healing Wave on an endangered member (item 1903)

Base: bots 75e66390504. Offline run: no party was staged, nothing here measures the change in play. Reference: 26582959
(Rq8vjW6TXLaMwYPA#1, 0-270 s). Ours: the +24 parties of i1903dn run 3 (9, the newest build with parties: has i1903di and
i1903dk, not i1903dl's Tidal Waves), i1903di run 7 (9), i1903df runs 2 and 3 (18, before i1903di), key start to the first wipe.

Readers (docstrings name the rows): `healsplit.py` (the split), `demandbins.py` (healing at equal damage), `idlegaps.py` (idle
time while a member is hurt), `deathpicks.py` (casts before each death), `percast.py` (healing per cast), `calib.py` (how often
a low projection is borne out), `danger.py` (the new rows' condition replayed). Run: `uv run --with click python3 -B X.py DB:RUN`.
Outputs `{dn,di,df}-*`; `*-census-run.txt`, `*-healer.txt` are `mplus-compare census --window run` / `healer`.

## The split (`*-healsplit.md`)

| | reference | dn | di | df |
|---|---|---|---|---|
| share of combat with a member under 80% | 0.65 | 0.16 | 0.23 | 0.18 |
| health removed from the party, k/s | 573 | 169 | 225 | 177 |
| healer effective healing, k/s of combat | 223 | 86 | 106 | 90 |
| **healing while a member is under 80%, k/s** | **276** | **299** | **291** | **321** |
| healing while nobody is, k/s | 123 | 44 | 52 | 40 |

At equal damage (5 s windows by health removed a second, `*-demandbins.md`), healing k/s:

| removed k/s | reference | dn | di | df | windows ref / dn / di / df |
|---|---|---|---|---|---|
| 200-400 | 122 | 142 | 143 | 156 | 6 / 98 / 60 / 391 |
| 400-600 | 204 | 209 | 226 | 241 | 8 / 30 / 22 / 135 |
| 600-900 | 289 | 336 | 282 | 307 | 13 / 20 / 18 / 111 |
| over 900 | 413 | 347 | 261 | 386 | 11 / 5 / 6 / 35 |

- **(b) demand is about nine tenths of the gap.** dn's own two rates at the reference's hurt share give 0.65 x 299 + 0.35 x 44 =
  210k against its measured 86k and the reference's 223k: 124k of the 137k. The remaining 13k is the time with nobody hurt,
  where our party misses less health too. i1903de's conclusion that the healer limits the gathers is not supported: its 74-79k is
  healing over all combat time, not capacity. Only over 900k/s is ours below the reference, on few windows (5, 6, 35).
- Casts a minute follow from it: dn Healing Wave 3.15 / Chain Heal 4.69 over the window (reference 7.33 / 6.67; df 1.74 /
  1.08), but 10.2 / 13.0 while a member is under 80% (reference 7.1 / 9.4).

**(a) response, dn, share of the 400 s with a member under 80%:** heal cast 0.72, Purify Spirit 0.05, damage 0.01, no cast running
0.21 (reference 0.41). Of the last (`dn-idlegaps.md`): 0.077 gaps under 0.4 s behind a cast (at least partly the reader's fixed 1.35 s
cast length), 0.047 within 0.4 s of the member falling, 0.038 moving, 0.018 unexplained, 0.009 one line-of-sight refusal, 0.005 cancelled casts, 0.005
nobody in a row's band. Mana is not a cause: median 91% at its casts, under 15% at 3% of them.

## What the healer gets wrong: which member, not how much (`*-deathpicks.md`, `*-danger.md`)

- 83 deaths with the healer alive: a Healing Wave on the dying member in the 5 s before in **3** (dn 0/9, di 0/17, df 3/57), Chain Heal
  in 29, Purify Spirit in the last 3.5 s in 19. The projection had the member at 35% or less 2 s ahead in 20.
- Median time from 80% to death 1.5-2.1 s: 43 of 87 deaths take under 2 s, about one reaction and one cast: most of those stay out of reach.
- Healing Wave's hit on its target is 1.2-1.9x Chain Heal's largest hit (medians by band) (`*-percast.md`).
- The projection for a member other than the tank is borne out (40% or less, or dead, within 3 s) at 0.50-0.87 when it reads 0, at
  0.69-0.75 when 0-20 with the member at 80% or less, at 0.38 when 20-35 under 50% health; at 0.20 or less when over 0 with the member
  above 80% (`dn-di-calib.md`). The bands below are those (12 reads each at projection 0 over 50% health: thin).

## Change

`264_restoration.dsl`, in a party, ahead of the dispels, totems, own upkeep and Chain Heal. Endangered = alive, within 40 yd, and
projected 0, or at 80% or less and projected 20 or less, or at 50% or less and projected 35 or less:

1. Purify Spirit when the endangered member carries a magic or curse debuff whose own ticks hurt it;
2. Chain Heal with three or more endangered (unless Nature's Swiftness is up);
3. Healing Wave on the endangered member with the least health (consumes a ready Nature's Swiftness);
4. Riptide, Unleash Life on it while walking.

Any other dispel waits behind these; its order times out after 1.5 s and is asked again 2 s later. New element gate
`dispellable_dot(type)` (`BotRotationMgr.cpp` `HasPeriodicDamageOfType`, `dsl_vocab.py`). The projection code is unchanged.

## Offline checks

- Slice build and boot on d70cfc77d82: `rotation_manager` event `dsl_rotations 53, dsl_rules 2108, refused 0`.
- `dslcheck.py --check-engine`: the declared vocabulary agrees; `compile_dsl.py --verify-migrations`: all 54 rows.
- `tests/run-offline-tests.sh`: 717034 assertions in 333 test cases pass (every rotation file parses with the engine parser). No
  test evaluates `dispellable_dot` on a live aura: only its parse and load are checked.
- Replay (`danger.py`): the condition holds in 65 of 1459 s (dn), 61 of 903 (di), 397 of 6595 (df).

## What the combined party run can check

Staging `../i1903cx/den-key24.stage`, nine parties; before = i1903dn run 3.

| command | metric | before | expected |
|---|---|---|---|
| `danger.py DB:RUN` | episodes with a Healing Wave on the endangered member | 0.09 (di 0.03, df 0.14) | 0.4 or more |
| `danger.py DB:RUN` | Purify Spirit share of the casts in endangered seconds | 0.10 (di 0.12, df 0.12) | 0.05 or less |
| `deathpicks.py DB:RUN` | deaths with a Healing Wave on the dying member in 5 s | 0 of 9 (di 0/17, df 3/57) | a third or more |
| `mplus-compare census --ref 26582959 --window run` | Restoration Healing Wave cpm | 3.15 | 3.4-4.2 (50 casts fell in endangered seconds: 1.1 cpm is the ceiling) |
| same | Chain Heal cpm | 4.69 | 4.3-4.7 |
| `healsplit.py DB:RUN` | healing while a member is under 80%, k/s | 299 | not lower |
| `healsplit.py DB:RUN` | healing over all combat, k/s | 86 | little change; rises with the gather size, not with this change |

The expected column is an estimate from the replay, not a measurement. `mplus-compare healer --window gather:1` finds 0 dn and 2 di
parties: our first gathers hold 4 creatures and the window needs 8 (`--gather-min`), so use `--window run` until they grow.

## Still open

- The healing total closes with larger gathers (reference 17 creatures in its first, ours 4), which is pull planning.
- Over 900k/s removed ours heals 0.63-0.93 of the reference: the band to re-measure once gathers grow.
- A member out of line of sight can be the pick; the core refuses the cast and the walk goes on to the older rows.
