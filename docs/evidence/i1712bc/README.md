# Item 1712: Unholy Death Knight per-ability gaps against vNkXcCVTYx2p8BZD#1 (The Twin Fangs 3421, raid finder)

Slice `i1712bc`, base bots f636171dce. Each wave: three concurrent raid finder raids from
`docs/reference/wcl/3421-raid-finder-twin-fangs.stage` (`stage-library compose`, `worldstate 31740 5`), auto strategy,
the 75 bots deleted (`reset.stage`) and re-created fresh before every wave; one Twin Fangs pull per raid, no re-pulls.

| wave | build | pulls | Unholy k/s (vNkX 131.5) | raid k/s / ratio to 3418.1 | kill s | deaths |
|---|---|---|---|---|---|---|
| before | f636171dce (base) | 1 2 3 | 100.1 91.1 90.8 | 3117 0.91, 2823 0.83, 2776 0.81 | 176.0 194.3 197.6 | 0 0 0 |
| after 1 | 1eaee9fedc Blood Beast, Abomination | 4 5 6 | 122.5 101.7 101.9 | 3099 0.91, 3009 0.88, 3210 0.94 | 177.0 182.3 170.9 | 0 0 0 |
| after 2 | 4ee1eb30eb + orders, Ruptured Viscera | 7 8 9 | 112.8 108.7 125.0 | 3247 0.95, 3159 0.92, 2952 0.86 | 168.9 173.6 185.8 | 0 0 0 |
| after 3 | 2dd90b3ed1 + Commander of the Dead | 10 11 12 | 114.2 123.6 108.7 | 3327 0.97, 3100 0.91, 2885 0.84 | 164.9 176.9 190.1 | 0 0 0 |

Retail per ability: `retail-unholy-abilities.txt` (Warcraft Logs DamageDone by ability of actor 12 and of its pets;
`wcl_unholy_abilities.py`, `wcl_unholy_pets.py`). Ours per wave: `unholy-waves.txt` (`unholy_waves.py`), grouped against
retail in `gap-table.txt`. Telemetry per pull: `{before,after,after2,after3}-encN.{txt,json}`. Checks: `fix.check`,
`after1-fix-check.txt`, `after2-fix-check.txt` (line 8 failed: Commander of the Dead not yet built), `after3-fix-check.txt`.

## Causes

The bot has every talent below (`bots knows Liagletox 434260 / 1242608 / 288848 / 390259`); none had a script.
- The Blood is Life 434260: Dark Transformation summons a Blood Beast 434237 (creature 217228, no AI): Corrupted Blood
  434574 every 3 s, the stored damage (its own and Pact of the San'layn 434261's 10% of the owner's Shadow damage) erupts
  for 15% as Blood Eruption 434246 (SimulationCraft midnight blood_beast_pet_t, ap_from_ap 3.0). 0 -> 6.8 k/s (retail 9.1).
- Raise Abomination 1242608: Army of the Dead raises an Abomination 288853 (creature 149555) with Disease Cloud 1244347
  every 2 s (abomination_pet_t, ap_from_ap 2.34). 0 -> 4.2 k/s (retail 4.2).
- Army of the Dead 42650 (Midnight): while its aura is up, a Lesser Ghoul 275430 summon instead makes every army ghoul
  execute Death Order 1294264 (Epidemic Order 1300330 at 3+ enemies at the target); Necromancer's Cunning 288848: an
  expiring Lesser Ghoul explodes in Ruptured Viscera 1247379 (summon_lesser_ghoul_t::execute, lesser_ghoul_pet_t::dismiss).
  Lesser Ghoul 0.8 -> 4.6 k/s (retail 8.4).
- Commander of the Dead 390259: Dark Transformation's buff 390260 gives Magus, Lord of the Dead, Abomination and Lesser
  Ghouls 390264 (+25% damage done). Lord of the Dead 17.2 (after 2) -> 20.1 k/s (retail 22.9).

## Left (retail - after 3, k/s)

Lesser Ghoul 3.8 (no Claw 199373, melee 0.9 vs 2.3, per hit about 0.6 of retail, Death Order 2.0k per hit vs 3.4k);
Dread Plague 2.7; Lord of the Dead 2.8; Vampiric Strike 2.3 (8-15 casts per pull, retail 17); Blood Beast 2.3; Risen Ghoul
1.5 (no Sweeping Claws 91778 / Claw 91776); Virulent Plague 2.4. The rotation casts Festering Strike 6 times per pull
(retail 17) and Scourge Strike 27 (retail 11).
