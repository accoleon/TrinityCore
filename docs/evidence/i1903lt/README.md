# i1903lt: the Blood Death Knight and the Holy Paladin of our +20 parties against the logged +24 run

Base 92ac68f0884, with b13560609cd merged. No key was run. Our side of the per-hit comparison is the +20 keys of i1903kt, the log is
nMqTCFLx9XH31vG6#14. The changes were checked on training dummies only.

## Is ours too strong

Mostly the window and the gather. Damage per second in combat, first 170 s of both: Blood 660k in the log against 474k ours, Holy 264k against
210k; Holy with seven or more targets 385k against 385k. The 331k and 109k of the log are averages over the whole run. Single effects were too
strong or too weak all the same; they are the table. Not compared: the first two gathers on their own, and the enemies' damage taken modifiers.

## What was wrong

Dummy columns: non-critical hit on eight dummies, `dummies-before.txt` and `dummies-after.txt` (60 s, two copies each; the after window is before the Holy rows and Divine Revelations).

| ability | log | before | after | cause |
|---|---|---|---|---|
| Sacred Weapon 432616, damage | falls off past 5 targets | 10.7k | 7.9k | no target limit was loaded; heal 441590 and Forge's Reckoning 447258 too |
| Vampiric Strike 433895, targets | 5 | 8 | 5 | took every enemy; now Heart Strike's targets, without Unholy's Cleaving Strikes |
| Vampiric Strike's heal 434422 | 1.08 to 1.6 % of maximum health | 2.25 to 3.4 % (keys) | 1.04 to 1.43 % | Blood read Unholy's 2 % |
| Blood Plague's heal per damage | 2.31 to 3.4 | 3.1 to 7.6 (keys) | 2.43 and 3.24 | a leech's heal took the caster's bonuses a second time (all classes) |
| The Blood is Life 434246 | falls off past 8 | no limit | limit | explosion / its store 1.17 in the log, 1.17 ours (medians) |
| Forge's Reckoning, Sacred Word, Radiant Aura | | factor 2.45 | 2.2 / 2.45 | still fitted: neither DB2 nor SimulationCraft names the term |
| Beacon of Light's copy | 0.105 with Beacon of Faith | none | 0.105 | `spell_proc` 53651 had no phase |
| Beacon of the Savior's copy | 0.25 | 0.30 | 0.25 | took the 20 % bonus for heals from the paladin, which the log does not show |
| heals the beacons copy | cast heals, Sacred Word, Radiant Aura | nearly all | as the log | `IsCopiedByBeacons` |
| Flash of Light 19750 with Infusion, target without a beacon | 202 to 210k (medians) | 160k | 187k | Divine Revelations 387808 effect 1 (20 %) had no handler |
| Hand of Divinity 414273 | two Holy Light | up to seven in 20 s | two | no `spell_proc` row, so no stack was ever taken |
| Retribution's talents on a Holy Paladin | | 2 of 2 fast changes | 0 of 4 looked at | a talent commit that loaded late applied the old specialization's build |

The last row was read in the code; the staged changes back to back (`respec`) were not run on the old build, so they do not prove the cause.

Checked and left alone (within 0.8-1.25): Blood Boil, Heart Strike, Boiling Point, Blood Plague's damage, Death and Decay, Death Strike's heal,
Consecration, the rune weapons' share, Word of Glory 1.05, Holy Light 1.01, Hammer and Anvil 1.07, Holy Shock 1.0, Divine Guidance 0.95, Sacred
Weapon's heal 1.16. Outside: Radiant Aura 1.34 and Sacred Word 1.27, each below 3 % of the healing. Flash of Light was 0.47 in the keys: part was the missing
20 % in the table, part was ours being cast without Infusion of Light, which the logged player never does. Corrupted Blood 434574 is 0.90 with 31 % critical hits in the keys (log 38 %). On dummies most of
its hits come out at 0.7 of the others and never crit; the reason was not found, so its dummy figures are no measure.

Elemental and Subtlety (archives of i1903ku): in the same time window as SimulationCraft Elemental is 0.92 to 1.08 and nothing per hit is above 1.1;
Subtlety is 0.83 to 0.98. The earlier 1.26 set our first 60 s, with Heroism, against a 120 s mean without it. No change.

## Holy Shock

`holy-log-casts.txt` (log) and `holy-rows.txt` (ours) give casts a minute by the lowest member's health. The logged player casts Holy Light, which
gives Infusion of Light with the set's four pieces, then two Flash of Light on its two charges (97 and 197 casts, no plain Flash of Light), and
spends the Holy Power. Holy Shock is what is left. The rows now do that, and Judgment leaves Infusion to Flash of Light while a member is hurt.

Four groups of three Holy Paladins, the one in melee, last window (`three8`), against the log:

| lowest member | Holy Shock | Flash of Light | Holy Light | Shield of the Righteous | Judgment |
|---|---|---|---|---|---|
| 97 and up | 9.2 / 8.5 | 6.1 / 1.8 | 3.1 / 2.6 | 16.9 / 17.1 | 13.8 / 9.1 |
| 90-97 | 12.5 / 6.7 | 4.2 / 5.8 | 4.8 / 4.0 | 21.5 / 14.9 | 8.4 / 9.5 |
| 75-90 | 6.8 / 6.5 | 4.7 / 8.5 | 3.7 / 3.5 | 24.6 / 15.9 | 6.8 / 5.6 |

Below 75 the last window has 12 s, too few to read. The rows were changed four times between windows of this kind (`three4`, `three7`, `three8` are
kept; Divine Revelations was added after them), so the last one is also the one the rows were tuned on; a party in the dungeon has not played them. These groups needed
`Bot.Heal.OpenWorld = 1`, which is back at 0.
