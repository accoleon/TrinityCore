# Item 455 - entrance-only map entrances (no more walk-in teleports in Eastern Kingdoms)

## Conclusion

The 55 fork `areatrigger_teleport` rows `'<Instance> - Entrance (world_safe_locs N)'` borrowed client
AreaTrigger ids whose `ContinentID` is 0 (Eastern Kingdoms), so the CMSG_AREA_TRIGGER handler
teleported anyone who walked into them. They now live in the fork table `areatrigger_map_entrance`
(`PortLocID` only; the map is the location's own map, so no AreaTrigger id at all), loaded into
`ObjectMgr::_mapEntranceStore` and read only as the fallback of `GetMapEntranceTrigger`.
`HandleAreaTriggerOpcode` reads `_areaTriggerStore` (`GetAreaTrigger`), which no longer holds them.

Migration `2026_10_12_06_world_areatrigger_map_entrance.sql` (world) creates the table, copies the 55
rows, deletes them from `areatrigger_teleport`.

## Recipe (slices `entrance455` = code, `entrance455c` = same branch + headless client)

1. `./dev-loop.sh --stack entrance455` - boot, migration applied:
   - `>> Applying update "2026_10_12_06_world_areatrigger_map_entrance.sql" '98075A4'...`
   - `>> Loaded 324 area trigger teleport definitions in 0 ms`
   - `>> Loaded 55 map entrance definitions in 0 ms`
   - `updates`: `2026_10_12_06_world_areatrigger_map_entrance.sql 98075A401C5F3207DA153C0B516DE3E4F789F6F8 RELEASED 2026-10-12 20:42:20`
2. DB: `teleport_entrance_rows 0 | map_entrance_rows 55 | teleport_rows 324`.
3. DBErrors.log per boot (`grep -c`): `areatrigger_map_entrance 0`, `areatrigger_teleport 0`,
   `Area Trigger (ID` 1 (upstream row 5447 -> missing Port Loc 3906, pre-existing, not ours),
   `cant find areatrigger for map 2481;|2549;|1493;` = 0/0/0, total `cant find areatrigger` 698
   (other maps, pre-existing: none of them is one of the 55).
   **Negative control** (3 entrance rows 200071/20153/5105 removed, restart):
   `map 2481 15`, `map 2549 12`, `map 1493 5`, total 730 (= 698 + 15 + 12 + 5 = the LFGDungeons rows
   of those maps). Restored, restart: back to 0/0/0, total 698. So LFG resolves those maps through the
   new store and only through it.
4. Real client (Chana, GM account, `.go xyz` onto each trigger centre from Trade District), opcode log
   `Appender.Opcode` + `Logger.network.opcode=1,Opcode` in the slice conf:
   - **A-run (repro)**: temp row `areatrigger_teleport (107, 5105)` + `.reload areatrigger_teleport`,
     `.gm on`, `.go xyz -8667.56 623.56 85.41 0`:
     `C->S ... [CMSG_AREA_TRIGGER 0x3D0089]` -> `S->C [SMSG_TRANSFER_PENDING]` -> `S->C [SMSG_NEW_WORLD]`;
     `pinfo Chana` -> `Map: Vault of the Wardens`. (Without GM the same packet produced
     `SMSG_TRANSFER_ABORTED` - an access refusal, i.e. the teleport branch was taken.)
   - **B-run (fix)**: temp rows deleted + reload (0 entrance rows in `areatrigger_teleport`), `.gm on`:
     ```
     == AreaTrigger 107 at (-8667.56,623.56,85.41) map 0
     │ Map: Eastern Kingdoms, Zone: Stormwind City, Area: The Canals
           1 C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_AREA_TRIGGER 0x3D0089 (3997833)]
     == AreaTrigger 2746 at (-8821.36,633.30,94.08) map 0
     │ Map: Eastern Kingdoms, Zone: Stormwind City, Area: Trade District
           2 C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_AREA_TRIGGER 0x3D0089 (3997833)]
     == AreaTrigger 2786 at (-9050.87,445.46,93.06) map 0
     │ Map: Eastern Kingdoms, Zone: Stormwind City, Area: Valley of Heroes
           1 C->S: [Player: Chana Player-1-00000001, Account: 1] [CMSG_AREA_TRIGGER 0x3D0089 (3997833)]
     ```
     The client sends the trigger, no TRANSFER/NEW_WORLD follows, the player stays on map 0.
5. `.go instance sepulcher` (client chat) -> `pinfo Chana`: `Map: Sepulcher of the First Ones`
   (the screenshot shows the arrival at the Sepulcher entrance platform; the command tries
   `GetGoBackTrigger` first and falls back to `GetMapEntranceTrigger`, whose only source for 2481 is
   now `areatrigger_map_entrance` 200071). Maps 2549 and 1493 have no `instance_template` row, so
   `.go instance` cannot name them (pre-existing); their resolution is proven by step 3 instead.
