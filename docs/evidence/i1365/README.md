# Item 1365: Preservation Evoker healing in the Sentinel of Winter 244100 fight (Den of Nalorakk, map 2825)

Staging scripts (from i1364): con.sh, parties.sh (four parties c, d, e, g: Protection Warrior tank, Discipline Priest /
Holy Priest / Restoration Shaman / Preservation Evoker healer, 3 Frost Mage), create.sh, level.sh, gear90.sh. Slice
bots.conf: `Bot.AutoLogin.Min = 0`, `Bot.AutoLogin.Max = 20`, `Bot.Dungeon.DungeonId = 3051`,
`Bot.Dungeon.PartiesPerDungeon = 4`, `Bot.Dungeon.QueueWithoutPlayer = 1` (set to 1 with `reload config` after gear).

Reads (sqlite3 against the slice's bots-events.sqlite):
- progress.sql (from i1362): per party entry, Hoardmonger 241812 kill, Sentinel 244100 pull and kill, wipes, deaths.
- party-stats.sql (from i1362): deaths, heal_total, top heal spells (run entry to Sentinel kill), sentinel_heal.
- sentinel-fight.sql: per party Sentinel fight length, healer effective healing, healing per second, party damage
  taken, the healer's heal spells and rotation casts in the fight, deaths in it.

Round 1 (binary 910d0eb09942): `*-run1.txt`. Party g killed the Sentinel with no death. Chrono Flames 431443 (the
Chrono Flame 431442 override of Living Flame 361469) had no spell script: its casts dealt no damage and healed nothing.

Round 2 (binary 46a2174bab02, Chrono Flames bound to Living Flame's scripts by
sql/updates/world/master/2026_12_03_01_world_evoker_chrono_flames.sql): the parties re-queued after round 1 and the
restart put them in fresh instances 1-4; the round-2 reads run on a copy of the events DB holding only the events
after the restart (t > 1796288400000): `*-run2.txt`.

Raw windows: RAW-WINDOWS.md.
