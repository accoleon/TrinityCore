# Run 51: Nek'zali raid finder, runs 45-49 combined, two pulls (slice slice-i1385-r51, `bots` 38487ec28a)

Measurement only, no code change. Rosters: run 49's `wing1-mw.stage` under the suffixes `va` (pull 1) and `vb` (pull 2).
`bots.conf`: `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3316"`, `Bot.Debug.SpellHits = 1`.

| | pull 1 (`va`) | pull 2 (`vb`) |
|---|---|---|
| encounter / instance | 1 / 1 | 3 / 2 |
| binary | 38487ec28a | 38487ec28a |
| kill | 335.7 s | 246.0 s |
| deaths (raid) | 4 (Gregory, Benes, Anders, Halsey; Latent Cultist 3, 1284109 1) | 0 |
| raid dps | 1,098,786 | 1,390,486 |
| Restless Amani at the well | 0 | 0 |
| Amani damage share ranged / melee / pet / tank / healer (retail 46.2 / 24.3 / 13.1 / 5.4 / 2.8) | 45.6 / 21.4 / 30.3 / 2.2 / 0.4 | 71.3 / 13.1 / 7.0 / 4.2 / 4.4 |
| Amani crowd control | Chains of Ice 3, Curse 12, Roots 20, Hammer of Justice 1, Hamstring 3, Storm Bolt 5 | Curse 11, Roots 16 |

Acceptance (kill <= 235 s, no wipe): neither pull is under 235 s; no wipe in either.

Encounter 2 (`extra-va-run48binary-encounter-2.txt`, `extra-pull-notes-encounter-2.txt`): the `va` roster again, kill 277.9 s,
on binary 6b619e7a90 (run 48's stand fix). A `./dev-loop.sh --stack slice-i1385-r51 --force` with nothing to build deployed the
shared builder's artifact (run 48's tip) instead of the slice's; the slice's binary was restored from `deploy/worldserver.prev`
(`docker cp`) before pull 2. Encounter 2 is not one of the two pulls. A restart does not seat a new roster: the `va` roster
(lower guids) re-queued first and the `vb` bots were `surplus party_full`; `release-va.stage` (goal none, staged right after the
restart, outside the instance) freed the seats.

## Slow rules (Hamstring, Concussive Shot, Slow, Frost Shock, Disable, Chains of Ice)
`bots-knows.txt` (`.bots knows`, `BotRotationMgr` `knows` = `Player::HasSpell`):
| rule | spec (staged bot) | knows | casts at Amani | reason |
|---|---|---|---|---|
| Hamstring 1715 | Arms Wgwarr, Fury Hrwarr | 1 | pull 1: 3 (Hrwarr 2, Wgwarr 1); pull 2: 0 | known; fired when the warriors fought a walking add. Pull 2: warriors' Amani share 1.2% each, no walking add taken. Curse of Exhaustion/Roots on the add (12/20 casts pull 1) is the other possible hold, not isolated per add |
| Concussive Shot 5116 | BM Kevyn, Survival Wghunt, MM Gregory | 0 | 0 | not learned: `TraitDefinition` 105618/131297/131563 (a talent), not in the staged build |
| Slow 31589 | Arcane Wgmage | 0 | 0 | not learned: `TraitDefinition` 85157 (talent) |
| Frost Shock 196840 | Elemental Argyll | 0 | 0 | not learned: `TraitDefinition` 106961/131870/132120 (talent) |
| Disable 116095 | Windwalker Anders | 0 | 0 | not learned: `TraitDefinition` 106497/129777 (talent) |
| Chains of Ice 45524 | Unholy Morgren (no Frost death knight staged) | 1 | pull 1: 3; pull 2: 0 | known; fired in pull 1. Pull 2: Morgren's Amani share 0.4%, no walking add taken |

## Files
`wing1-va.stage`, `wing1-vb.stage`, `release-va.stage`; `pull-encounter-1/2.txt|json` (reports with the Warcraft Logs reference, pull 2 is
encounter 3); `spec-table.txt` (`spec_table.py`); `pull-notes-1/2.txt`, `casting-loss-encounter-1/2.txt`, `amani-share-encounter-1/2.txt`;
`bots-knows.txt`; RAW-WINDOWS.md.
