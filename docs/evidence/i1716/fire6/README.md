# Item 1716: Fire mage Fire Blast against spells in flight (Nek'zali the Soulcoiler 3470, raid finder)

Slice i1716fl, built from bots ac31d43277 (the Fevered Incantation fix of slice/i1716fp is not in it). Reference
Warcraft Logs YrXcwT3CxzbGtPQg fight 1, Mage-Fire 1: 73.2 k/s, kill band 156.1-195.2 s, Hot Streak! 58 = Fire Blast 29 +
Pyroblast 26 + Fireball 3, 49 Pyroblast crits of 67 casts, Combustion 25.0 % (three windows of 13.0 s).

## The gate

`in_flight(<spell id>, ...)` (BotRotationMgr.cpp `GATES[]` row and the `G_InFlight` case beside `G_Charges`): the bot's own
casts of the listed ids (up to eight) whose Spell is in `SPELL_STATE_LAUNCHED` with a travel time (`GetDelayMoment() > 0`)
on the caster's event queue (`m_Events.GetEvents()`, `Spell::ExtractSpellFromEvent`). A launched missile keeps its
SpellEvent there until `handle_delayed` processes the last target and calls `finish()`, so the count drops when the spell
lands. Declared in `contrib/bots/rotation-dsl/dsl_vocab.py`, described in `contrib/bots/rotation-dsl/README.md`.

## The rotation (63_fire.dsl)

- wave 1 (migration 2026_12_13_14): SimulationCraft's condition as written, Fire Blast only when
  `in_flight + Heating Up == 1`. The engine starts no rule while the bot casts, so between casts the bot's own last
  Fireball is always in flight: outside Combustion Fire Blast fell to 22 / 39 casts (reference 48).
- wave 2 (2026_12_13_15): inside Combustion or Hyperthermia Fire Blast fires while `in_flight + Heating Up <= 1`, and with
  two or more the bot holds (`noop`) until the travelling crit lands; outside them Fire Blast fires on Heating Up with
  nothing in flight or with two charges banked.
- waves 3 and 4 (2026_12_13_16): as wave 2, and Combustion waits for `boss_fight` inside an instance (Arcane Surge's
  rule). In waves 1-2 the bot cast Combustion on the trash 14 s before the pull (`wave2/combustion-windows.txt`, casts at
  -82, -14, 46, 106 s), so the boss fight got its first Combustion at 46-57 s against the reference's 7.4 s.

## Per kill

Wasted Pyroblast crits = Pyroblast crits (hits x crit %) - Pyroblast-sourced Heating Up - Pyroblast-sourced Hot Streak!
(each crit makes Heating Up, Hot Streak! or nothing when Hot Streak! is already up). Earlier on slice/i1716fp: about 6.

| wave | kill | s | Fire ratio | Pyroblast hits / per cast / crit % | Fire Blast | Hot Streak! FB / Pyro / Fireball | wasted crits | Combustion up % |
|---|---|---|---|---|---|---|---|---|
| 1 | e1 (w) | 175.6 | 0.650 | 45 / 80307 / 64.4 | 22 | 9 / 15 / 12 | ~6 | 20.0 |
| 1 | e2 (x) | 171.4 | 0.847 | 58 / 85526 / 69.0 | 39 | 23 / 17 / 11 | ~4 | 17.4 |
| 2 | e3 (n) | 166.7 | 0.719 | 51 / 70043 / 60.8 | 43 | 25 / 17 / 5 | ~1 | 16.3 |
| 2 | e4 (m) | 168.3 | 0.698 | 55 / 65053 / 54.5 | 45 | 26 / 17 / 3 | ~2 | 16.2 |
| 3 | e5 (k) | 171.1 | 0.803 | 53 / 58465 / 56.6 | 49 | 33 / 11 / 5 | ~8 | 22.8 |
| 3 | e6 (l) | 153.8 below band | 0.895 | 64 / 85200 / 73.4 | 46 | 19 / 27 / 3 | ~5 | 27.3 |
| 4 | e7 (h) | 182.6 | 0.865 | 52 / 91378 / 65.4 | 52 | 26 / 19 / 2 | ~2 | 22.9 |
| 4 | e8 (g) | 174.9 | 0.770 | 59 / 75819 / 61.0 | 49 | 30 / 16 / 2 | ~7 | 21.7 |
| 4 | e9 (i) | 181.0 | 0.897 | 54 / 93650 / 63.0 | 49 | 32 / 14 / 4 | ~0 | 19.9 |
| 4 | e10 (j) | 156.2 | 0.849 | 65 / 82939 / 75.4 | 41 | 26 / 17 / 3 | ~11 | 23.1 |

Final build (waves 3-4), in-band kills: median 0.849, worst 0.770 (e8). Bots tip before this change
(`raidbuffs/summary.txt` on bots, kills u-x): 0.73-0.94, median about 0.83. Pyroblast-sourced Hot Streak! stays 11-19
against 26 in every kill.

## Combustion length

Combustion uptime over its in-fight windows is about 13 s each (wave 2 e3: 27.2 s over the windows at 46.2 and 106.2 s
plus 0.2 s at the kill), the reference's 13.0 s: the shorter per-application length in earlier runs is the averaged
pre-pull window cut at the pull (`pull=1` source). The bot has Fired Up 1257343 and 1257348 (`bots knows`), and 8-12
Pyroblasts per window give 3.4-4.0 expected Fired Up gains with the per-gain chance table in spell_mage.cpp.

## Files

- `fire6.check` - kills and no wipe since boot, the three migrations applied (`observe i1716fl check --since-boot`);
  `wave*/check.txt` its output per wave (wave 1-3 ran the first version, which counted exactly 2 kills).
- `wave*/after-eN-ref-players.txt`, `.json` - `telemetry i1716fl encounter N --ref YrXcwT3CxzbGtPQg#1 --players --stage <roster>`.
- `wave*/combustion-windows.txt` - `scripts/combustion_windows.py` (casts inside each Combustion, cast time = verifier
  row t - read_ms); wave 4's opening windows are Flamestrike (Venomfang Juggernaut adds within 8 yards).
- `wx.stage` (waves 1), `mn.stage` (2), `kl.stage` (3), `ghij.stage` (4, four raids) - the raidbuffs wx roster renamed.
