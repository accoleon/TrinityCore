# Guardians, critical share and Server.log lines of the full keys

Base d9854a8bfc4. "Before" is the eight full keys of `docs/evidence/i1903mj`; "log" is the Warcraft Logs reference fight and the
other stored logs; "after" is `tables/dummies.txt`: staged bots (`dummies.stage`) at Cleave Training Dummies 225982, not a key.
Dummies block some hits and mitigate less than the dungeon's creatures, so "after" is compared with the log's unmitigated amount.

## Corrections checked at the dummies

| what | cause | before | after | log |
|---|---|---|---|---|
| Primal Earth Elemental 61056 melee, noncritical | `Guardian::InitStatsForLevel` (Pet.cpp) default case: creature level damage | 7616 mitigated | 927 at 4784 spell power | 512 mitigated, about 731 unmitigated at about 3900 |
| Blood Beast 217228 melee | the same | 6249 mitigated | 3307 to 3586 | 2585 mitigated, 3653 unmitigated |
| Blood Beast Corrupted Blood 434574 | the same (its attack power) | 23424 | 32046 to 35217 | 27649 (17.5k to 28.5k over the logs) |
| Rune Weapon 27893 melee | `Creature::CanMelee` refuses an invisible model | none | 1064 to 1208, every 1.94 to 1.97 s | 1000 to 1379, every 1.96 to 2.83 s |
| Rune Weapon critical strikes | the copy carried the owner's roll without the flag (spell_dk.cpp) | none flagged | 27 to 51 % by ability | flagged |
| Rune Weapon Vampiric Strike 433895 | one target only | 1 target | 8 of 8 dummies | up to 9 |
| Risen Ghoul 26125 Claw 91776 | no script cast it | none | 1148 to 1294, every 2.2 s | 1182 to 1285 |
| Blood Beasts per Dancing Rune Weapon | summoned from the parry buff 81256 | more than 1 | bound to cast 49028 | 1 |

Corrupted Blood is above every stored log (1.16 to 1.27 times the reference). The factor 3.0 of `BLOOD_BEAST_ATTACK_POWER` fits the
melee; the attack power at the dummies was not compared with the logged Death Knight's, so the next keys decide this one.
`VAMPIRIC_STRIKE_WEAPON_EXTRA_TARGETS`, the three attack and spell power shares and the swing times come from logs, not from DB2.

## Corrections read in the code only

The dummies do not exercise these three; no run has shown them working.

* Beacon of Light "Possible infinite proc loop" (52 lines): `IsCopiedByBeacons` (spell_paladin.cpp) let beacon transfer 53652 be copied again.
* `spell_rog_airborne_irritant` (15 lines): `GetHitUnit` in `OnEffectHit`; now `OnEffectHitTarget`.
* "Invalid map" (25 lines): `Player::_LoadBGData` loaded the 16-bit 65535 where the guards test `MAPID_INVALID`.

## Critical share

Character sheets, Tendril 1310414 stacks on bosses and the uptimes of 1307910, 1317581 and the Rites equal the logs. The gap is not closed.

* Avenging Wrath 31884 works: Consecration 81297 crits 50 % with it and 31 % without (`tables/dummies.txt`); in the keys 38 to 51 % against 32 %.
  An earlier reading that it adds nothing was wrong. The Holy Paladin uses it 0.17 to 0.25 times a minute in the four keys read, the three
  logs 0.51 to 0.64 (`readers/avenging_wrath_ours.py`, `avenging_wrath_log.py`). `65_holy.dsl:87` holds it on `boss_reserve` and `burst_waits`;
  those four paladins have only 15 reserve rows, so which of the two holds it is not known. Not changed.
* Elemental Blast Critical Strike 118522 reads 7.5 on the bot; the logs' hits gain 9.4 points with other buffs not separated.
* Heroism covers 7 to 13 % of our hits, 21 to 33 % of the logs'.

## Open

* Unit cases `tests/game/GuardianStatRules.cpp` and the `WithoutCrit` case were not built; `readers/rules-standalone.cpp` checks the same formulas (10 of 10).
* Forge's Reckoning 447258: 43 a minute, log 22.9. Not investigated.
* Unholy's permanent ghoul is a `Pet` and does not take the owner's haste each second. Gnaw 91800 is not cast (about 25 damage).
* Blood Plague ticks after the weapon left are dealt by the Death Knight's 55078, not the weapon's.
