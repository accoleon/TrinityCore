# Talents, hero talents and passives of the five specializations: measured, and corrected where wrong

Base slice/i1903jf 6a784fae588. The specializations and talents are those of the +24 reference `Rq8vjW6TXLaMwYPA#1`.
The full table is `table.md` (tooltip with client data values, SimulationCraft midnight, our code, expected and measured, result);
its hand-entered measurements are `proof.json`.

| spec | entries | proven right | proven wrong and corrected | cannot act here | unproven |
|---|---|---|---|---|---|
| Feral | 65 | 54 | 2 | 9 | 0 |
| Brewmaster | 60 | 52 | 1 | 7 | 0 |
| Restoration | 58 | 52 | 0 | 5 | 1 |
| Arms | 46 | 40 | 3 | 2 | 1 |
| Outlaw | 66 | 61 | 0 | 5 | 0 |

The entries are the rows i1903el marked "not visible in logs", the dummies, and the rows i1903el, dp, dr, ds and ei changed. Two
more corrections are not talent rows: armor and line spells. Master of Warfare is counted in Arms.

"proven" means one of: the talent was unlearned on the bot and the number it names moved by the tooltip's amount (probe); a pair of bots
with and without it fought the same dummies; a stored party run or the log shows the amount. A probe row proves the modifier, not that a
bot uses it well. A fight row marked "gone" proves that the effect comes from the talent; its size is given where it was read.

## How it was measured

- Probe: `talent-probe.diff.txt` (test code, not part of the branch's source) unlearns each talent and passive of a bot, writes every
  changed stat and spell number, and learns it again. `probe_check.py` compares the change with the client data.
- Fights: 12 parties of 5 bots on dummies, the talents of `batches.json` and `batches-open.json` switched off on a quarter of the
  parties each (`ab_start.py`, `ab_compare.py`, `fight_table.py` -> `fight-table.txt`; `open-counts.txt`, `power-table.txt`,
  `health-table.txt`, `enemy-auras-*.txt`). Undercity Practice Dummy 5652 has the dungeon creatures' armor 1470; dummies of 377 armor
  hid the armor error. 5652 takes no bleeds: Dreadful Wound was read on Cleave Training Dummies 225982.
- Party run 10 (archive of i1903jf) where a dummy cannot show the effect: Touch of Death, Zen State, Fluid Form.

## Corrections (each its own commit)

| what | before | after | file |
|---|---|---|---|
| Armor of creatures: the item level curve (global curve 18) raised the armor constant for creatures too | creature armor 1470 left 80.6% of a player's physical hit | 70.0%; the log shows 73.5% = 70% x 1.05 Mystic Touch, for item level 335 to 344 | `Unit.cpp` CalcArmorReducedDamage |
| Spells striking a line were not area spells for the reduced damage beyond N enemies, the cap at 20 and avoidance | Dreadnaught 315961 at 6 to 8 enemies 1.55 x the reference | 1.27 x | `SpellInfo.cpp`, `Spell.cpp` |
| Master of Warfare 1269314 rolled on every spell of its family | upgrades also from Heroic Strike, Bladestorm and both Execute spells | 321 upgrades: Mortal Strike 41, Slam 2, Execute 162, Overpower 116, nothing else; 4.7 rolls an upgrade | `spell_warrior.cpp` |
| Stance Mastery 1280961: the stances' extra effects needed no talent | Battle Stance critical strike damage 3 without it | 0 without, 3 with | `spell_warrior.cpp`, SQL 2026_12_22_07 |
| Barbaric Training 383082 took another specialization's amount too | Whirlwind x1.21 | x1.10 | `spell_warrior.cpp`, SQL 2026_12_22_08 |
| Exacerbating Wounds 1271839, the same | Dreadful Wound x1.242 | x1.080 | `spell_druid.cpp`, SQL 08 |
| Strike for the Heart 441845, the same | also Mangle and Thrash in a Feral druid's hands, +10 critical strike chance | Feral's spells only, +5 | `spell_druid.cpp`, SQL 08 |
| High Tolerance 196737: Purifying Brew at Elevated Stagger 1260619 | no refund | next charge 13495 -> 11495 ms | `spell_monk.cpp`, `StaggerRules.h`, offline test |
| Improved Execute 316405 refunded for every enemy struck | with Sweeping Strikes 8.0 of 40 Rage (25 of 35 uses) | 4.0 of 40 Rage (33 of 33 uses), 10% at other costs | `spell_warrior.cpp` |

## Master of Warfare: the chance

`master-of-warfare-exact.txt`, `master-of-warfare-fit.txt`, `heroic-strike-source.txt`. The client data holds only a proc chance of 101 and
100 ms; there is no scaling. Logged players leave no upgrade unused: 164 upgrades, 163 spent. The +24 log's roll numbers fit our growing
chance (step 5.57%, 20% on average) at a step of 5.48% when Mortal Strike, Overpower and Execute roll. SimulationCraft uses a flat 15%.
So the chance was right and the list of rolling spells was wrong. Pressed Heroic Strikes a use were 0.179 in party run 9 against 0.080
(+24) and 0.072 (pool); **no party run has been played on the corrected list, so the new rate a use is not measured.** Heroic Strikes that come
with a Cleave (Fervor of Battle) are a second source in the logs and were already about equal.

## Hits against the +24 player at equal enemies

`hits-by-targets.txt` (party run 9, before), `hits-by-targets-after.txt` (dummy window, after). The multiplier that was too large is the
item level armor curve, x1.152 on every physical hit; Dreadnaught also lacked its reduction.

| ours / +24 | before | after |
|---|---|---|
| Arms swing | 1.11 | 1.00 |
| Execute | 1.11 | 1.02 |
| Slam | 1.12 | 1.04 |
| Overpower | 1.21 to 1.26 | 1.06 to 1.13 |
| Cleave | 1.10 to 1.31 | 0.97 to 1.18 |
| Mortal Strike, 1 enemy / 2 to 3 | 1.14 / 0.96 | 0.93 / 0.76 |
| Dreadnaught, 6 to 8 enemies | 1.55 | 1.27 |
| Feral swing | 1.09 | 0.92 |
| Feral Swipe, 6 to 8 enemies | 1.50 | 1.35 (0.85 of the pool) |

The before and after columns come from different fights (a party run, dummies) and are scaled by attack power only, not by Versatility.

Outlaw reads low in that table (swing 0.77), which is an artefact: it mixes main and off hand and ignores Versatility. Over agility and
Versatility, before armor (`outlaw-own-hits.txt`, `outlaw-by-date.txt`: 29 ranked runs from 2026-11-10 to 2026-12-19):

| | +24 | 29 logs, group medians | ours, after |
|---|---|---|---|
| main hand swing | 4.31 | 3.90 to 4.20 | 4.20 |
| Main Gauche | 7.99 | 4.58 to 7.79 | 7.14 |
| Sinister Strike | 4.79 | 3.94 to 4.51 | 3.89 |

There was no tuning of Outlaw in that time: the logs show no step, and SimulationCraft's extracts of builds 12.1.5.70961 and 12.1.7.71586
hold the 51% and 415% our data has.

## Changes every player sees

- Physical damage of all players to creatures falls by 13% at item level 339 (less at lower item level). Player against player is unchanged.
- Line spells of every class: the reduction beyond N enemies applies where the client data has it, at most 20 enemies' worth of
  damage, and area avoidance.
- Warriors: the four Arms changes above; Berserker Stance's attack speed (Fury) also needs Stance Mastery. Druids: Exacerbating Wounds and Strike for the
  Heart by specialization. Brewmasters: High Tolerance's refund.

## `talent-audit`: flags that are false

`audit-flags.txt` lists all 125 flags of the five specializations with this set's result. 92 name an entry of the table: those marked proven or
corrected are false flags, those marked "cannot act" are true but without consequence here. The reasons:
- a label or class mask that names a triggered spell or a buff which the tool does not count as the player's (Smoke, Surprising Strikes, Nimble
  Flurry, Deluge, White Water, Exacerbating Wounds);
- a dummy that another spell's script reads (Blackout Combo through 228563, Spirit of the Ox, Bring Me Another, Spouting Spirits, Enhanced
  Imbues, Aggravate Wounds).

33 flags are not in the table: 20 are the covenant markers 321076 to 321079, and 13 are class passives: Feline Grace 125972 (falling), Travel
Form 159456 and Flight Form 276029 (travel out of combat), Entangling Roots 343238 (nobody casts it), Swipe 213764 (the button that picks the
form's spell), Monk Energy Driver 107500, Monk 130610, Rogue 137034 (no amount), Roll Speed Controls 157361 (numbers for the client's
movement), Touch of Death Notification Driver 121128 (the core marks the enemy itself: 195 casts in party run 10), Victory Rush 319158 (not
in the build), Druid 137009 (aura type 320) and Warrior 137047 (twelve dummies without a text; effect 2 holds 3 and its meaning is unknown).

## Open

- Aura type 320, amount 100 and misc 640, on Shaman 462106 and Warrior 462116 (and nine other class passives): no name in the core, no tooltip, no use
  in SimulationCraft. Unproven.
- The start of Elevated Stagger 1260619 is not in the client data. Ours is a rule fitted to one logged Brewmaster (`elevated-stagger-ref.txt`): a hit that leaves the pool
  at 1.3 times its average of 5 s. Share of brews with it 0.70 against 0.71 in the log, 73% of the single brews agree. On dummies 94% of
  brews had it, so on steady damage it may be up too often.
- Hits that still differ from the +24 player: Dreadnaught 1.07 to 1.27, Overpower 1.06 to 1.13, Mortal Strike on 2 to 3 enemies 0.76, Swipe 1.35
  (10 to 109 reference hits a row).
- Defensive Stance's part of Stance Mastery is judged by code: the Arms bot does not enter the stance on dummies.
- Bot behavior: Incarnation 102543's Prowl in combat ends a Feral's dummy fight with `goal none`; it was switched off in the windows.
- Rotation rows: none larger than one line was found.
