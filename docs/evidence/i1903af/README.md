# i1903af: the +24 wipe on route pull 1 (party f of i1903ab), offline (item 1903)

Base slice/i1903ab 5df5319baac. No staged fight: traced from i1903ab's archived run (`RAW-WINDOWS.md`), fixed, built, one boot
(`boot.check`, 8/8 PASS).

## 1. Why the Keen-Eyed Strikers joined: Purified Spirit 450820 hit every enemy within 40 yd (`striker-aggro.txt`)

- The Strikers 11000511, 11000523 (241816, at (4259, -4965)) and 11000596 (245752, on the perch at z 118.8) are not in any
  route pull before The Hoardmonger; the route logged `route_skip` for all three at 22:16:22. The reference never fought them
  early either: its four Strikers of 96-106 s are 11000514, 11000533, 11000500, 11000545 (`ref-units.jsonl` of i1903d, first
  positions = those spawns); its first pull is the Gatherers, those Strikers, a Tender and a Spirit of Hunger dragged south
  to about (4300, -5035).
- No member came within 26 yd (2D) of the 241816 pair or 34.5 yd (3D) of 245752 before 22:17:20.7 (aggro radius 15 yd at equal
  level, `Creature::GetAttackDistance`); no bot cast or swing touched them. All three engaged in the same tick, 58 s into the
  pull, `victim Viadokf`.
- Cause: at 22:17:20.7 Aspect of Harmony 450711 ended and `ExpelPurifiedSpirit` (spell_monk.cpp) cast 450820 on the one living
  Gatherer. 450820 is TARGET_DEST_CASTER + TARGET_UNIT_DEST_AREA_ENEMY, radius index 23 (40 yd): the cast ignores its
  unit target and applies the DoT to every enemy within 40 yd of the monk. Its first tick (2 s period) at 22:17:22.69 hit a
  Timid Treehopper critter, both idle 241816, the Gatherer and the idle 245752 for 145,075 each (Server.log: base 135,998
  on five victims). Each expel cast per enemy also lands on all N enemies, so the expelled pool is dealt N times: the
  Purified Spirit 3.23 per-hit ratio of i1903ab.
- Fix: `ApplyResidualPeriodic` names its target in the cast's custom argument; `spell_monk_residual_single_target` (450820,
  OnObjectAreaTargetSelect EFFECT_0 TARGET_UNIT_DEST_AREA_ENEMY) keeps only that unit. `ExpelPurifiedSpirit` still picks the
  enemies in combat within 40 yd and splits the pool among them.

## 2. Razor Dive 1238439: per stack it matches the reference; the excess is double stacks

- Ours per tick `original` (after the victim's versatility, before the attacker multiplier `damage_mult` 0.869 applied after
  absorbs): one stack 244,511-263,162 -> 212,580-228,795 dealt; reference one stack unmitigated median 270,667, taken+absorbed
  median 234,640. Per stack ours is 0.91-0.98 of the reference. Fortified 1.20, the key multiplier and DamageModifier hold.
- The 1.3x mean is the two-stack ticks (CumulativeAura 5): ours 4 of 18 ticks at 483-508k (Kukokarnf 2 stacks 1 s after
  the first, from the same Striker 9E; Tuflashorf 3 s after, from 245752 0066); reference 3 of 199 ticks (2 applydebuffstack of
  18 applications). Open: why one Striker re-applies within 1-3 s while its SmartAI row repeats every 20-23 s
  (smart_scripts 241816/245752 id 0; no jump_charge_params row 1426, so EffectJumpCharge returns and no arrival cast repeats it;
  EffectTriggerSpell fires once, delay 350 ms). Needs a creature-side cast log line for 1238440 in a run.

## 3. Keen-Eyed Striker melee: at the reference per swing

Reference taken+absorbed on the Brewmaster (first 130 s, `wcl-ref events --ability 1`): Striker median 551,565 (n 43),
Gatherer 564,744 (n 74); unmitigated 1,030,994 / 1,029,796. Ours on Viadokf: Striker `original` median 675,270 (n 9) x 0.869 =
587k (1.06x), Gatherer 711,982 (n 11) x 0.869 = 619k (1.10x); the 6-10% is our tank's versatility (683 rating against the
reference's 1,486, i1903ab). DamageModifier 2.69 on 241816/245752 and 2.67 on 241813 (Mythic Keystone row) needs no change.

## 4. Restoration (Kukokarnf), 62 s from the pull to her death, against the reference's 20-82 s

| spell | ours | reference |
|---|---|---|
| Chain Heal 1064 | 0 | 12 |
| Healing Wave 77472 / Healing Surge 8004 | 3 + 3 | 11 |
| Riptide 61295 | 10 verified | 9 |
| Healing Stream / Stormstream | 2 | 4 + 1 |
| Surging Totem 444995 | 0 (2 `no observable effect` in the run) | 2 |
| Unleash Life, Healing Tide, Spiritwalker's Grace | 0 | 2, 1, 1 |
| damage: Chain Lightning, Lightning Bolt, Flame Shock, Lava Burst | 8, 5, 5, 3 | 1, 0, 0, 0 |

The rotation cast damage whenever nobody was under 70% and Chain Heal only at 3 members under 90%. Change
(`264_restoration.dsl`, in a party of under 10): Chain Heal at 2 members at 90% or less, Healing Wave/Surge from 90%, damage
rows only while no member is at 90% or less. Raid rows are unchanged. Open: the party Surging Totem row (`cast 444995 self`)
produced no verified cast; Unleash Life 73685 has no row.

## 5. Brewmaster (Viadokf), pull to death (73 s) against the reference's 20-97 s

Purifying Brew 10 / 17, Celestial Infusion 3 / 5, Black Ox Brew 2 / 2, Invoke Niuzao 1 / 1, Fortifying Brew 1 / 1 (ours
`cast_unverified`, controller order `missed no_outcome`). Damage taken per swing is at the reference (section 3); the tank
died third, after the healer.

## Checks

- `boot.check`: 8/8 PASS on 4989ed5fb9e (migration 2026_12_19_16 applied, script row, no script error, regenerated rotation
  migration's hash applied, the spec 264 row carries the new conditions).
- `compile_dsl.py --verify-migrations`: the generated migration carries all 54 rows.
- `wow-sql-migration check`: ok.

## Next

A +24 party f run from `docs/evidence/i1903ab/den-key24.stage`: route pull 1 without the Strikers (no `pull add` of
11000511/11000523/11000596), Purified Spirit ticks only on engaged enemies, healer casts against section 4.
