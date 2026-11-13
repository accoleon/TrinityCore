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

# Run 2

Changes: the `party_members` element field `incoming_pct(ms)` (`lead_absorb|lead_external|lead_heal`
accepted), the Discipline rows rewritten on it, a Power Word: Radiance pre-apply row, the creature damage-window
prune, `enemy timer:` lines at DEBUG (now carrying the absolute amounts), a `incoming_pct: new largest` DEBUG line.
The root copy's `dsl_vocab.py` / `dslcheck.py` (`--check-engine`: vocabulary agrees) and the Discipline DSL are in
`root-repo.patch`; migration `2026_11_13_03` was recompiled from them in place. Rows (rotation line numbers in the
`rotation cast spell` lines): 62 = 1a Pain Suppression `first(party_members, incoming_pct(lead_external) >= 40)`,
66 = 1b low-HP Pain Suppression (hold kept), 69 = 1c Power Word: Shield
`first(party_members, incoming_pct(lead_absorb) >= 15 and not has_aura(17))`, 72 = 1d Radiance
`count(party_members, incoming_pct(lead_heal) >= 10) >= 3`, 74 = the band-85 shield. The DSL target form is
`cast N first(set, ...)` (no `at`). `has_aura(17)` is the element aura test. The log carries timestamps in this run
(`Appender.Bots` flag 19 in the slice's worldserver.conf); times are UTC. Raw windows: `RAW-WINDOWS.md`.

- **A (PASS).** Korban's shield on the tank at 94% (above the band-85 row), from row 69, before the Shadow Bolts:
  `19:34:09 heals 'Rayna' with rotation spell 17 (band 100%; 'Rayna' at 94%, projected 54% ... incoming 10% spell 12739 from 'Shadowy Attendant' in 1.3 s learned halved + 10% spell 12739 ...)`,
  `19:34:09 rotation cast spell 17 on 'Rayna' (rotation line 69)`, then
  `19:34:11 spellhit: Shadowy Attendant guid 178 spell 12739 -> Rayna amount 2859` (run2-boot-1933-sfk-A-pass-bots.log).
  Waylen was set to 60% in the same second (`.bots set Waylen hp 60` after the `.bots place`); the line
  names the member by the row, not the lowest one. An earlier pull (19:31:47, boot 1925) shows the same row on Rayna at 88%.
- **B (PASS, Pain Suppression row 1a).** Three extra Shadowy Attendants (`.bots enemycast Rayna 47231 0` x3) on top of the pull:
  `19:31:51 heals 'Rayna' with rotation spell 33206 (band 100%; 'Rayna' at 20%, projected 0% ... incoming 9% ... + predicted 9% spell 12739 from 'Shadowy Attendant' (update_ic) on 'Rayna' in 0.8 s, hit in 3.8 s learned halved ...`
  `19:31:51 rotation cast spell 33206 on 'Rayna' (rotation line 62)` (run2-boot-1925-sfk-B-pass-bots.log).
  Without the extra casters the largest `incoming_pct(lead_external)` is 39% (two Shadow Bolts of 19.8% each on 10792 HP;
  `new largest 39% on 'Rayna' within 4000 ms`), so the 40% row stays unfired and the low-HP row 66 casts. Radiance row 72 never
  fired: the other members' share of a pull (Frantic Geist claws, ~3%) stays under 10% each; the largest `lead_heal` (2000 ms)
  value seen was 81% on one member.
- **C (PASS, 1.01).** Learned 12739 / 47231 at `19:18:40`: `[damage 2137; store avg 2137 over 16 hits; SpellInfo estimate ...]`. The 34
  hits after that line (amount + absorbed, `spellhit:` lines of the four run 2 logs; `run2-oracle.py`) have mean 2112.0:
  learned / later mean = 1.012. The SpellInfo estimate (store skipped; 104 timer lines, 2269-2657) has mean 2469.3 =
  1.17 x the measured mean 2112.0. Both inside 35%.
- **D (PASS).** Item 997 case C: `19:16:22 heals 'Phillip' with rotation spell 115151 (band 95%; 'Phillip' at 70%, projected 67%: net -0.2%/s (1 hits, 6.0% taken, 5.0% healed in 4.5 s), loss 6.5% = max(rate 1.3%/s x 2.5 s = 3.3%, due 6.5%), ..., incoming swing 6% (1.25 swings))`;
  measured swing 6.0% per 2.0 s x 2.5 s = 7.5%; 6.5 / 7.5 = 0.87 (one observed hit).
  766 case A: `19:15:23 heals 'Phillip' with rotation spell 116670 (band 80%; 'Phillip' at 73%, projected 53% ...)` + `heal predict: 'Phillip' (73% now, projected 53%) over 'Halsey' (61% now, projected 61%)`.
  766 case B: `19:15:55 ... predicted 3% spell 13322 from 'Rogue Wizard' (update_ic) on 'Phillip' in 0.0 s, hit in 3.0 s learned halved` before `19:15:59 spellhit: Rogue Wizard guid 4699 spell 13322 -> Phillip amount 118`.
  766 case D, staged: `character_spell_charges` held category 2198 (Life Cocoon) ending 1794597449 (19:17:29 UTC); Phillip set to 50, `.bots hurt Phillip 8 10` at 19:17:40:
  `19:17:51 heals 'Phillip' with rotation spell 116849 (band 35%; 'Phillip' at 42%, projected 32%: net -8.0%/s (2 hits ...), loss 10.0% ...)` + `rotation cast spell 116849 on 'Phillip' (rotation line 66)`.
  (The first, unstaged, window of case A also cast it: `19:15:29 ... 'Phillip' at 46%, projected 26%`.)
- **E (PASS).** `Bot.Heal.IncomingPredict = 0`, `predict-off.check` 8/8 (`run2-predict-off.check.out`); the first attempt failed check 6 only
  because Phillip kicked the Rogue Wizard before Jayson's heal line changed (the heal line prints once per decision change); the
  re-stage (Halsey 55, then Phillip 63 + `.bots enemycast Phillip 474 13322`) printed
  `heals 'Phillip' with rotation spell 116670 (band 80%; 'Phillip' at 68%, projected 75%: net 5.0%/s (0 hits, 0.0% taken, 5.0% healed in 1.0 s), incoming 6% spell 13322 from 'Rogue Wizard' in 2.5 s)`.
- **F (report only).** Korban, Shadowfang Keep pulls, event windows `Combat.rotation.engage` to `fight_end` (bots-events.sqlite `t`, ms) merged when closer
  than 1.5 s, against `rotation cast spell` lines (Bots.log timestamps are whole seconds): 21 windows, 263.4 s in combat, 87 rotation casts
  against 175.6 GCD slots (263.4 / 1.5) = 50%; longest gap between two casts 11 s; the pull kills the healer in most
  windows (`fight_end result=died`), so the gaps include casts cut by interrupts and the dead time. `run2-idle.py` is the reader.
- **G (PASS).** `predict-on.check` 11/11 (`run2-predict-on.check.out`); `wow-sql-migration check --tree ... --stack slice-i995` verdict ok.
- **Prune.** `19:26:09 DEBUG heal prediction: pruned 5 damage window(s) idle for over 5000 ms, 4 kept` (every 10 s).
- **tsan.** `tools/tsan/tsan gate --rev 889c161bb58a --seconds 420 --bots 8` (the last source commit; later commits are evidence only):
  `tsan: 260 report(s), 10 distinct: 0 in the bot framework, 0 suppressed, 10 upstream only` (`run2-tsan-gate.out` in the archive).

# Run 3 (rebased onto bots 59a8fa07f8, events)

The Bots.log heal/enemy-timer text is gone; the rows are `bots-events.sqlite` events (read with
`tools/telemetry/telemetry <slice> timeline <bot>` or `sqlite3 -readonly`). `Combat.heal.cast` gained `loss_pct`,
`rate_loss_pct`, `damage_rate_pct_per_sec`, `look_ahead_s`, `due_pct`, `heal_rate_pct_per_sec`, `predicted`;
`Combat.heal.enemy_timer` (Bot.Rotation.Debug), `Debug.heal.incoming_largest` / `prune` / `learned_flush`,
`Debug.startup.heal_incoming` / `heal_learned_load` are new; `SCHEMA_VERSION` 4. `predict-events.sh on|off <sqlite>`
is the event half of `predict-on.check` / `predict-off.check`. Rows for `docs/bot-events.md`: `root-docs.patch`.
(a) the Rayna pre-shield: `Combat.heal.cast` id 6459, spell 17, `now_pct` 87.1, `band_pct` 100, `incoming` with two
12739 casts, followed by two 12739 `spellhit` rows (6496, 6497) on Rayna 2 s later.
