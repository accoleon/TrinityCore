# Item 1364: Glacial Tomb 1241464 roots a member with no tomb; tombs left after the fight are not attacked

Staging scripts (from i1362): con.sh, parties.sh (four parties c, d, e, g: Protection Warrior tank, Discipline Priest /
Holy Priest / Restoration Shaman / Preservation Evoker healer, 3 Frost Mage), create.sh, level.sh, gear90.sh. Slice
bots.conf: `Bot.AutoLogin.Min = 0`, `Bot.AutoLogin.Max = 20`, `Bot.Dungeon.DungeonId = 3051`,
`Bot.Dungeon.PartiesPerDungeon = 4`, `Bot.Dungeon.QueueWithoutPlayer = 1` (0 + `reload config` ends a round: the
parties leave their instances). Slice worldserver.conf: `Logger.scripts=2,Server` (the script's debug lines).

Reads:
- tomb-apps.py EVENTS SERVER.log [MIN_T]: every 1241464 application per member (start, end, ticks, how it ended,
  seconds held after the party's last kill of a non-tomb creature), the summons that made no tomb, the removals with
  no living tomb.
- tomb-targets.sql: every assist pick of a Glacial Tomb 246591 with its reason (`it holds party member ...` is the
  prison step, which also runs out of combat).
- shelter-seq.sql: each tank's shelter arrive/leave sequence and each party's first Sentinel of Winter 244100 engage.
- acceptance.check: run 2's Server.log (`observe slice-i1364 check`).

Run 1 (binary 0e0fb3b3c151 / f7b15d2b251b: the aura script casting the summon and logging its result, the no-tomb
removal, the bots' prison step): `*-run1.txt`. Run 2 (binary baca6fcf3141: the summon also ignores the caster's aura
state): `*-run2.txt`. Raw windows: RAW-WINDOWS.md.
