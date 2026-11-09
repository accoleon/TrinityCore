# Item 978 - core raid finder (slice-i978)

Raid finder wing: Arcing Aqueducts, LFGDungeons 2847 (map 1530, DifficultyID 17, 2/5/18, ContentTuning 3450
MinLevel 30). 1290 (ContentTuning 949, MinLevel 255) and 1925 (ContentTuning 618, level 45 only) cannot be
joined at 90.

Run on the reviewed tip dc08d97abc (binary banner `TrinityCore rev. dc08d97abc93`). A config reload rolls
the log files, so the boot's load lines are in `Server.log.2026-11-09_17-45-35` / `DBErrors.log.2026-11-09_17-45-35`.

- `load.check` / `load.check.out.txt`: the binary banner, `Loaded 389 lfg dungeon templates`, no
  `Failed to load dungeon` line for 2847 or 2361 (680 such lines for other dungeons, which proves the file is
  read), and the `updates` row of `2026_11_09_02_world_raid_finder_wing_entrances.sql`. 6/6 PASS.
- **5-player counterfactual**, Ruby Life Pools 2361 (map 2521, Normal, 1/1/3): five level-70 bots, Halsey
  (warrior), Kevyn (hunter), Phillip (rogue), Korban (priest), Waylen (mage), `Bot.Dungeon.DungeonId = 2361`,
  `PartySize = 0`, `QueueWithoutPlayer = 1`.
  `counterfactual.check` / `.out.txt` 6/6 PASS: one `5 members, raid no` line, no `6 members` line, 5
  teleports into map 2521, the `groups` row without the raid bit 2 (groupType 12), 5 `group_member` rows.
  `dungeon-status-counterfactual.txt`: seats Tank / Healer / Dps x3. `counterfactual-group-rows.txt`: the
  rows. `group_member.roles` reads 0: `Group::SetLfgRoles` sets the role in memory only, so the seats are
  read from `.bots dungeon status`.
- **Raid re-check**, 2847: 25 level-90 Alliance bots (not the counterfactual's five), `DungeonId = 2847`,
  `PartySize = 0`. `raid.check` / `raid.check.out.txt` 7/7 PASS. `dungeon-status-raid.txt`: 2 Tank /
  5 Healer / 18 Dps. `made-lines.txt`: the `lfg.group.made` line and the template load line.
- `raid-faction-split.txt`: the first 25-bot set held one Horde bot (Scchgoywrfp, Nightborne); with
  `AllowTwoSide.Interaction.Group = 0` it queued alone (`1/25`) and the Alliance queue held `24/25`, so no
  raid formed. Swapping it for an Alliance bot (Aran) formed the raid (`25 players from 25 entries matched`).
  A staging error, not a code defect.
- `template-rejects.txt`: the only `lfg_dungeon_template` rows the load rejects (dungeons 18 and 165,
  "coordinates for wrong dungeon"; both pre-date this item).
- `counterfactual-locks.txt`: why no Midnight 5-player dungeon is used (Den of Nalorakk 3051-3055 are locked at
  level 90 by a MapDifficulty condition whose world-state expression evaluates false).
