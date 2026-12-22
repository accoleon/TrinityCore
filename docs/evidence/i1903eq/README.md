# i1903eq: what the Brewmaster heals itself for, against three +24 Brewmasters (item 1903)

Offline run: no party was staged. The changes are checked by build, boot, unit tests and by replaying archived hits; no effect in a fight
is measured. Reference: Rq8vjW6TXLaMwYPA#1. Second and third Brewmaster: vR8tTGzc4XkYZJBN#5, GTX9FJpVA7yBbQYc#4 (all +24, this dungeon).
Ours: archives i1903df, i1903dg, i1903dj, recorded before i1903ei's Stagger and level rules.

## Result

The two gaps in the task are not weaker heals. Celestial Fortune and Vital Flame heal for more per damage taken than the reference's
before overhealing (`raw`), and 65-72% of it lands on a tank at full health against 24-38%. i1903ei's Stagger share alone closes both in the
replay. Four mechanics were wrong and are fixed: Leech, Vital Flame's sources, Oxen Fortitude, Touch of Death's Stagger.

## Per spell, per 100 of the hits before absorbs (`mech.txt`, `ours.txt`)

| spell | effective, three references | ours df / dg / dj | raw, three references | ours raw, dj | overheal % ref / dj |
|---|---|---|---|---|---|
| Celestial Fortune 216521 | 7.6 / 6.9 / 6.3 | 6.3 / 4.5 / 4.3 | 11.8 / 10.8 / 10.1 | 14.8 | 36 / 71 |
| Vital Flame 1263408 | 7.3 / 7.7 / 7.3 | 5.1 / 5.6 / 5.1 | 9.9 / 10.1 / 10.8 | 14.8 | 26 / 65 |
| Gai Plin's Imperial Brew 383701 | 5.9 / 6.1 / 6.8 | 5.3 / 5.2 / 5.0 | 8.2 / 8.3 / 8.7 | 9.6 | 29 / 48 |
| Leech 143924 | 3.3 / 3.3 / 2.0 | 4.8 / 4.5 / 4.1 | 3.8 / 3.7 / 2.3 | 8.0 | 14 / 49 |
| Gift of the Ox 124507, 178173 | 3.1 / 3.0 / 2.9 | 2.6 / 2.9 / 2.6 | 3.7 / 3.5 / 3.5 | 2.7 | 15 / 3 |
| Refreshing Drink 1265145 | 1.6 / 1.7 / 2.2 | 1.1 / 0.9 / 1.2 | 1.9 / 2.0 / 2.6 | 3.3 | 16 / 65 |
| Celestial Infusion 1241059, absorb | 4.3 / 4.7 / 5.6 | 5.4 in dj (`../i1903ei/tank-cover.txt`) | | | |
| Elixir of Determination 455179, absorb | 2.6 / 2.3 / 1.7 | 0.8 / 1.2 / 1.0 | | | |
| Harmonic Surge, Chi Burst, potion, Expel Harm, runes | under 0.4 each | under 0.4 each | | | |

Rates a minute, amounts and critical hits are in the two files; the references' minutes are the whole run, ours only minutes under attack.

## Causes

| spell | verdict | why |
|---|---|---|
| Celestial Fortune | right, no change | chance: 42.1 / 38.9 / 35.2% of heals at 1154 / 955 / 884 Critical Strike, 70% of the heal, never after Leech. Ours 36.5-37.7% with the archives' gear, 70%, never after Leech. i1903ei's sheet (1154) should raise it to about 42% |
| Vital Flame | sources wrong, **fixed** | 0.520 of each Fire or Nature hit of the monk's spells, on over 98% of them, in all three logs. Items and runes (1310088, 1286970, 1287663) and Purified Spirit 450820 heal nothing there; ours healed from them. On trash ours read 0.487 of the logged damage: the creature level scaling i1903ei removed |
| Leech | wrong, **fixed** | see below |
| Gai Plin's Imperial Brew | right, no change | 25% of the cleared Stagger on both sides. 366k against 145k a brew is the pool's size: per 100 damage taken ours is not lower |
| Oxen Fortitude 1242197 | missing, **added** | heals Niuzao for 4.00 times the Gai Plin heal, so for all of the cleared Stagger, on all 169 brews of the three logs (`oxen.txt`). An exact reading, not a fit |
| Touch of Death 325095 | missing, **added, not as the tooltip says** | see below |
| Gift of the Ox | no change | amount and critical hits agree; the archives predate Spirit of the Ox (i1903ds), which gives the reference about 7 of its 31 spheres a minute |
| Elixir of Determination | no change | its amount is a share of the purified Stagger and it needs health under 40% |
| Refreshing Drink | no change | same tick; overheal |

**Leech** (`leech.txt`): retail heals once every 1.20-1.23 s, only when the player is hurt, for its percent of what the player did since the
pulse before; at full health that part is lost. It counts damage and healing on others *with* overhealing, and not the player's heals on
itself. In windows with no event near either edge this explains 374 of 379 pulses of the Restoration Shaman and 267 of 278 of the Feral Druid.
For the Brewmasters it explains 172 of 337, 192 of 382 and 192 of 373 (their hits are too dense for clean edges); counting own heals explains
at most 15 of them. Ours healed on every hit, and from own heals. The Arms Warrior's and Outlaw Rogue's percent is not their rating alone, so they
were not testable. The change reaches **every class**. The 1.2 s period is read from the logs; the client data has none.

**Touch of Death** (`tod.txt`): the tooltip says 200% of the damage leaves the pool. In all 23 readable casts that dealt damage the pool was
empty afterwards, also where 200% was far less (4.21M removed at 0.60M damage, 3.79M at 0.51M), and the two that dealt none removed nothing.
The code empties the pool. **This differs from the tooltip, from SimulationCraft and from the instruction this run was given.**
To use 200% instead, change `BrewmasterHealRules::PoolAfterTouchOfDeath`.

## Celestial Infusion at The Hoardmonger (`ci.txt`, `brews.txt`)

3.3 a minute in dj against 2.3 / 2.4 / 2.5 in the three logs. The rules agree: with two charges, 72 s each, our Brew cooldown reductions
pay for every logged cast of all three players (none unpaid; one charge leaves 30-38 unpaid). Ours is higher because the attempts are short: 1.6
minutes on average, each starting with banked charges, and 81 of 114 casts fall in the first minute. The extra Keg Smashes (14.7 against 10.4 a
minute, i1903ek removes their cause) add about 0.2 a minute. Black Ox Brew reads 0 for ours only because `cast_verified` does not record it.
Whether long attempts come down to 2.3-2.5 a minute is for the party run to show. No rotation row was changed.

## Replay (`replay.txt`)

49 tanks, each hit, heal, brew and Stagger tick on a simulated health bar; the recorded rules give back the logged heals within 1.1 of 25.5.

| effective per 100 | logged | i1903ei's Stagger | with this branch | reference |
|---|---|---|---|---|
| Celestial Fortune | 5.3 | 7.3 | 8.1 | 7.6 |
| Vital Flame | 5.3 | 7.6 | 7.6 | 7.3 |
| Gai Plin's Imperial Brew | 5.3 | 6.5 | 6.4 | 5.9 |
| Leech | 4.5 | 5.7 | 5.1 | 3.3 |
| Gift of the Ox | 2.7 | 2.8 | 2.8 | 3.1 |
| all own heals | 25.5 | 32.3 | 32.6 | 29.7 |

- This branch adds almost nothing to the total: the gain is i1903ei's. It moves Leech and Celestial Fortune towards retail's rules.
- The Celestial Fortune step from 7.3 to 8.1 is the 1154 Critical Strike of the +24 stage, not code.
- Leech stays high because our tank deals more damage per damage taken.
- With 15% less tank damage (fewer Keg Smashes after i1903ek) Vital Flame is 6.9, Leech 4.6, all own heals 31.7 (`replay-damage-085.txt`).
- **The simulated tank reaches 0 health 322 times instead of 121** with the higher damage of i1903ei's share, and is put back at half health each
  time, which also raises the effective heals. The healer's reaction is not modelled, so this is no death forecast, but own healing
  at the reference's share does not make up for the added damage.
- i1903ek's Niuzao at a boss is not in the replay: 40% less Stagger damage for 25 s, and more Leech through Oxen Fortitude.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903eq --force` | builds, boots, running revision 9634c0816ac; only test tags and this directory changed after it |
| `tests/run-offline-tests.sh /build/offline-tests` | 717097 assertions in 346 cases pass, 3 new (`unit-tests.txt`) |
| `wow-sql-migration check` | ok, 0 pending; this branch adds no SQL |
| `DBErrors.log` against i1903ei's boot | no new line; 53 refused `Validate()` as before (`dberrors-diff.txt`) |
| rotation `.dsl` | unchanged, so `compile_dsl.py --check` was not needed |
| the changed mechanics in a fight | **not run** |

## What a combined party run can check

`ours.py DIR` on the new archive (its `for db in` list names the files) gives the first four.

- Leech 143924: at most 50 events a minute per player (1410 before), overheal well under the 49% before (retail 10-14%).
- Vital Flame answers no 1310088, 1286970, 1287663 or 450820; its ratio is 0.52 on trash too.
- Celestial Fortune after 40-44% of heals; overheal of Celestial Fortune and Vital Flame under 50%.
- Effective per 100: Celestial Fortune and Vital Flame 6.5-8.5 each.
- 1242197 in `Combat.heal.done` for every Purifying Brew with Niuzao up, 4.0 times the 383701 beside it.
- `Combat.damage.stagger_cleared` with spell 325095 and `pool_after` 0 at each damaging Touch of Death.
- `spells.monk` at DEBUG logs both as "Oxen Fortitude 1242197" and "Touch of Death 325095".

Merging: `spell_monk_stagger::Absorb` is untouched (i1903el removes a block there). i1903ek and i1903el also edit `Unit.cpp` and `spell_monk.cpp`.

Scripts take a directory with the files of `RAW-WINDOWS.md`, unpacked; `fetch.py` rebuilds the Warcraft Logs ones from the response cache.
