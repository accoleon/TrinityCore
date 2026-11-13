# heal-predict-995 - predicted enemy casts in the healer projection

Slice `slice-i995`. Checks: `predict-on.check` (key on, 10/10 PASS) and `predict-off.check`
(`Bot.Heal.IncomingPredict = 0` after a restart, 8/8 PASS). Raw windows: `RAW-WINDOWS.md`.
`root-repo.patch` is the DSL source and vocabulary change behind the compiled rotation migration
`2026_11_13_03_characters_bot_rotation_discipline_incoming.sql` (the root `bot_rotations_dsl/` and
`tools/rotation-dsl/` are outside the slice).

## 1. Shadowfang Keep (map 33), Discipline Priest party (`sfk-bots.log`)

Korban (Priest 256, level 22), Rayna (Warrior 73), Waylen (Mage), `.bots place` at the Shadowy
Attendants 371067/371070; the pull also brought Frantic Geists 47131 and Corpse Eaters 47134.

- Prediction lines: 79 `enemy timer:` lines for 12739 / 91064, e.g. line 2956
  `enemy timer: 'Shadowy Attendant' (entry 47231) update_ic event 1 spell 12739 - cast in 0.0 s, lands in 3.0 s; victim -> 'Korban' 33.3% learned`.
- Heal line with the predicted term, then the shield, then the hit (lines 3832, 3859, 3862):
  `heals 'Korban' with rotation spell 17 (band 85%; 'Korban' at 95%, projected 84%: net 0.0%/s (0 hits ...), loss 10.8% = max(rate 0.0%/s x 2.5 s = 0.0%, due 10.8%), ..., predicted 2% spell 91064 from 'Frantic Geist' (update_ic) on 'Korban' in 3.1 s, hit in 3.1 s learned + 2% spell 91064 ... in 1.7 s ...)`
  -> `spellhit: Frantic Geist guid 105 spell 91064 -> Korban amount 0 absorbed 169`
  -> `spellhit: Frantic Geist guid 92 spell 91064 -> Korban amount 0 absorbed 188`.
  The whole 10.8% loss is predicted casts (rate 0, no cast bar, no swing).
- 12739 heal line (line 2966): `... predicted 17% spell 12739 from 'Shadowy Attendant' (update_ic) on 'Korban' in 0.0 s, hit in 3.0 s learned halved ...`.
- Learned 12739: `bot_enemy_spell_damage` 47231/12739/difficulty 1 = 1913.67 over 3 hits; the
  measured `spellhit` amounts + absorbed: 1793, 557 + 1674, 1717 (mean 1913.67; 1.00).

## 2. Grimlok 4854, HEALTH_PCT 11892 (`grimlok-bots.log`)

Fallback staging: the Uldaman pull at (56.7, 455.3, -41) brought Grimlok's whole room and the party
died, so Grimlok was summoned with `.bots enemycast Rayna 4854 0` in Westfall (its SmartAI runs) and
set to 51.05% with the new staging verb `.bots enemyhp Rayna 4854 51.05` (the console's `.damage`).
- `enemy timer: 'Grimlok' (entry 4854) health_pct event 4 spell 11892 (health 51%, band <= 50%, drain 0.0%/s) - cast in 1.0 s, lands in 4.0 s; random hostile -> split over 3: 'Korban' 0.0%, 'Waylen' 0.0%, 'Rayna' 0.0%`
- 13 lines later the cast it predicted: `interrupt-kick: victim 4854/2341 cast 4583 spell 11892 bot 'Rayna' rank 255 remaining 1496 claim claimed`.
  Shrink has no damage effect, so the split amount is 0%.

## 3. Item 766 cases (Jayson Mistweaver 270, Phillip, Halsey; Westfall)

| case | key on | item 766 |
|---|---|---|
| A | `heals 'Phillip' with rotation spell 116670 (band 80%; 'Phillip' at 68%, projected 58%: net -8.0%/s (2 hits, 8.0% taken, ...), loss 10.0% = max(rate 4.0%/s x 2.5 s = 10.0%, due 0.0%) ...)` + `heal predict: 'Phillip' (68% now, projected 58%) over 'Halsey' (63% now, projected 63%)` | same pick (projected 48%) |
| B | `heals 'Phillip' ... at 63%, projected 60%: ... incoming 3% spell 13322 from 'Rogue Wizard' in 2.4 s halved)` before `spellhit: Rogue Wizard ... 13322 -> Phillip amount 121` | `incoming 5%` |
| C | `'Phillip' at 70%, projected 64%: net -2.8%/s (2 hits, 9.8% taken ...), loss 6.5% = max(rate 1.3%/s x 2.5 s = 3.2%, due 6.5%), ..., incoming swing 6% (1.25 swings)`; measured 9.8 / 2 = 4.9% per 2.0 s swing x 2.5 s = 6.1%; 6.5 / 6.1 = 1.06 | 14.5% vs 7.4% |
| D | not reproduced: Life Cocoon 116849 was not cast during the 8%/s descent with the key on **or off** (`cases-off-bots.log`); see the report | `at 46%, projected 31%` |

## 4. `Bot.Heal.IncomingPredict = 0` (`cases-off-bots.log`, `predict-off.check`)

`heals 'Phillip' with rotation spell 116670 (band 80%; 'Phillip' at 72%, projected 62%: net -4.0%/s (1 hits, 4.0% taken, 0.0% healed in 1.0 s))`
and `... incoming 6% spell 13322 from 'Rogue Wizard' in 1.5 s)`: item 766's terms, no `loss`,
no `predicted`, 0 `enemy timer:` lines.
