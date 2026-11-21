# i1143 raw windows

Archived under `stacks/evidence-archive-2026-11-20/docs/evidence/i1143/` (slice-i1143; log files keep their roll names - a
rolled file holds the lines written before the time in its name, UTC):

| file | md5 |
|---|---|
| bots-events.sqlite | 3dee5215367da23e5984dfe863c6345d |
| Bots.log.2026-11-20_23-40-18 | 4b38734c6a833012214448d2d4118a41 |
| Bots.log.2026-11-20_23-45-17 | bc162e6eeee6d8719b2f05b32a2cc5f7 |
| Bots.log.2026-11-20_23-55-07 | 4469d935afb9fe1358a40a1c8e1e4162 |
| Bots.log.2026-11-20_23-58-35 | 0d11b7718410e61a2330a8857074cbe3 |
| Bots.log.2026-11-21_00-09-25 | 1a3832b1926d2d00aafe18efc040ffd9 |
| Bots.log.2026-11-21_00-14-49 | 67152076f8b43b8911a2a413f3040521 |
| Server.log.2026-11-20_23-36-40 | 01b922ff16c88862207d31bac83c8c52 |
| Server.log.2026-11-20_23-40-18 | 3f6feb1c784d1321efa26ce83fa9630f |
| Server.log.2026-11-20_23-45-17 | caa5b57a2ebe871fbc910eb8566b0c66 |
| Server.log.2026-11-20_23-55-07 | aa3b872254e9beb5d8f3f37b2f0c1285 |
| Server.log.2026-11-20_23-59-15 | 07356068128340c848d94007050dee90 |
| Server.log.2026-11-21_00-09-25 | 2ea4188b485ec06be4b81aae987a9993 |
| Server.log.2026-11-21_00-14-49 | b501ba9a57cd1abaafdd3240f682f95a |

`bots-events.sqlite` is an `sqlite3 .backup` of the slice store holding three runs:

- `run_id = 3` - binary 969f964ec50c (scripts with an extra 7268 wave on aura apply: 6 waves a channel). Five all-bot
  Stockade parties (finder dungeon 12, map 34) entered at t = 1795218317269; runs ended at 570-584 s by
  `.bots teleport <bot> Stormwind` for all 25 members. `analysis-run3.txt`. Windows: Bots.log.2026-11-20_23-55-07,
  Server.log.2026-11-20_23-55-07 (and the boot files 23-40-18 / 23-45-17).
- `run_id = 5` - binary 142f1fc8fcd7 (one wave per tick). Same five parties, entry t = 1795219155213, ended at 595-609 s
  the same way. `analysis.txt`. Windows: Bots.log.2026-11-21_00-09-25, Server.log.2026-11-21_00-09-25 (410
  `Spell 79684 [EffectIndex: 0] does not have triggered spell`, 0 for 5143), boot Server.log.2026-11-20_23-59-15.
- `run_id = 6` - binary 1f23d240f9c7 (Clearcasting prevents the default dummy proc). Same parties, entry
  t = 1795219867765, about 4 minutes, ended the same way. `analysis-run6.txt`. Window Server.log.2026-11-21_00-14-49
  (0 for 79684 and 5143, 3109 other `does not have triggered spell` lines).
- `run_id = 4` is the debug build of the wave count (Bots.log.2026-11-20_23-58-35 `i1143-wave:` lines), cut short.

Roster: bots created in the slice by `.bots create` (Ybmta-e Human Monk, Yrsha-e Draenei Shaman, Ymaga-l/n-p Human Mage;
Ymagm was refused by character creation), `.bots goal <bot> none`, `character level <bot> 22`, `.bots spec` 268 / 264 / 62,
`./stack.sh party` with the 25; slice conf Bot.AutoLogin.Min = 0, Max = 25, Bot.Dungeon.DungeonId = 12,
PartiesPerDungeon = 5, QueueWithoutPlayer = 1 + `reload config` per queue, Bot.Debug.CombatMetrics = 1,
Bot.Debug.SpellHits = 1; worldserver.conf Logger.spells.aura.effect.nospell=4,Server. Gear: the finder's role gear.
`python3 -I analyze.py <bots-events.sqlite> <run_id>` produces the analysis files; `acceptance.out` holds the warning
counts on the archived Server.log windows and the `observe check acceptance.check` table.
