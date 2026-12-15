# Item 1712: Feral Druid on The Twin Fangs (3421, raid finder) against vNkXcCVTYx2p8BZD#1

Slice `i1712av`, base bots 60d30bb53d. Each wave: `wave.stage` = `stage-library compose` of
`docs/reference/wcl/3421-raid-finder-twin-fangs.stage` three times (three concurrent raids, one Feral each, `worldstate 31740 5`),
logged out with `park.stage` before each restart (0 staged bots online after each restart).

| wave | build | pulls |
|---|---|---|
| before | 60d30bb53d (base) | 1 2 3 |
| after1 | 2e52efec6e Aggravate Wounds, Twin Claw | 4 5 6 |
| after2 | 2ef162321a + melee cleave spot skips harmful liquid | 7 8 9 |
| after3 | 946aacc829 + Predator haste bonus | 10 11 12 |
| after4 | f632d8824e + Tiger's Fury bleed snapshot | 13 14 15 |
| after5 | 2c7a9e1b3c + Overflowing Power | 16 17 18 |

The world migration is `2026_12_15_16_world_feral_aggravate_wounds_twin_claw.sql` (renamed from `_15` after the bots tip took
`2026_12_15_15`; re-applied by the updater, `updates` row RELEASED).

Files: `pulls.txt` (`pulls.py`: kill time, raid k/s vs vNkX, deaths, Feral k/s and active %), `feral-abilities.txt`
(`feral_abilities.py`: per ability k/s, hits/min, mean hit, casts/min, before / after2 / after5 beside `retail-feral.txt`),
`feral-holds.txt` (`feral_idle.py`, `feral_holds.py`: the Feral's time off the global cooldown per pull and by the first
position event, Energy refusal or other inside each gap), `feral_timeline.py` (one Feral's events in one pull), telemetry
`<wave>-enc<N>.txt|json` (`telemetry encounter N --ref`), `acceptance.check` + `acceptance-result.txt`, `RAW-WINDOWS.md`.

## Causes and fixes

- Aggravate Wounds 441829 (dummy aura, no script): Dreadful Wound 441812 lasted its base 6 s. `spell_dru_aggravate_wounds`
  extends the caster's Dreadful Wounds by 0.6 s per Energy attack cast, up to 8 s. Dreadful Wound ticks per Ravage hit
  2.3-2.6 -> 3.4-4.2 (retail 4.7).
- Twin Claw 1271635 (dummy, no script): `spell_dru_twin_claw`, 16 % on a single target melee ability, Twin Claw 1271636
  (damage + 3 Energy).
- Predator 449864 effect 0 stayed 0: `spell_dru_predator_haste_damage` sets it to 40 % of haste each second (5.6 % at 14 % haste);
  Swipe mean hit 18.3k -> 22.0-23.2k (retail 23.0k).
- Tiger's Fury bonus applied per tick: `spell_dru_tigers_fury_bleed_snapshot` keeps the bonus a bleed was applied under for
  its full duration (SimulationCraft `snapshot_tigers_fury`).
- Overflowing Power 405189 (Berserk) not done: combo points past the cap in Berserk now stack it (builders, 343216, Primal Fury
  16953) and the next finisher restores them. 11-12 stacks per pull; finishers 12.4-14.6/min -> 15.4-17.2/min (retail 16.4).
- Active time: the melee cleave spot between the twins (`BotAI::UpdateEncounterCleaveSpot`) chose spots in the venom
  (liquid 1294, spell 1315732); the liquid step-out walked the bot off, the next pick walked it back: 262-339 melee step-outs
  per pull -> 13-38, the Feral's step-out share of the pull 8.1 % -> 2.3 %.

## Open

- Unseen Predator 1263657/1263658/1263660 (Unseen Attacks, Stalking Predator, Unseen Predator's Craving 1263939, retail
  84.5 % uptime): not done; the craving's per-combo-point percent is 0 in the client data (effect 0 of 1263658) and no
  source read gives it. Bleed and finisher mean hits stay 10-15 % under retail (Rip 22.9k vs 26.8k).
- Melee mean hit 15.7k vs retail 10.9k (over).
- Energy refusals 9-13 % of the pull; Caustic Deluge `cleave_hold` and front-arc escapes 1-4 % each.
