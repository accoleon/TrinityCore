# Raw windows (archived, not in the tree)

Archive root: `stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run12/`

| file | md5 | what |
|---|---|---|
| bots-events.run12.sqlite | b34011e0a14ba971920d33eec69b922e | every boot of slice i1385o (run table 1-15): run 3 = the Bot.Rotation.Debug trace boot (Efflorescence rule trace, Combat.rotation.trace rows); run 12 = attempt 1 (7e990d45b249: Altar 259 s, Ula'tek 288 s kills, encounters 7-8); run 13 = attempt 2 cut short (Efflorescence following a moving target every 3 s); run 15 = attempt 3 (462a8154b4f6 + the Lifebloom rotation row: Altar 255 s, Ula'tek 318.5 s kills, encounters 10-11) |
| bots-events.run12.sqlite-wal | 2505522cc15ebbd32731b85acaeb54bd | its write-ahead log at copy time |
| Server.attempt3.log | ce58cc6d685f25f4652c0ad4b5579f90 | attempt 3 boot Server.log (binary 462a8154b4f6) |

Staging deviations from run 11:
- This clone's pool created the paladin, hunter and rogue at guids 91-93 as Geros, Bruce, Marlon (run 11: Benes, Shal, Raiford):
  every run 11 staging file is copied here with those three names replaced (staging.sql, restage.sql, level-spec.lines,
  gear-*.lines).
- The finder seated different healers than run 11: Sarsam (Restoration druid), Agdem and Argyll (Restoration shaman),
  Fanley (Holy paladin), Jayson (Mistweaver); Zenet waited in a healer seat at the hold.
- Questing bots were stopped by the pool after the level change (`bots resume` + `bots login`: resume.out, login.out).
- Attempt 3: the bots had been saved inside map 3004 when attempt 2's boot stopped, and the new finder group's teleport
  was denied (SMSG_LFG_TELEPORT_DENIED reason 6, 51 lines); they were moved out with `bots teleport <name> Dornogal`
  (teleport-out.attempt3.out) before restage.sql and the attempt 3 boot.
- Each attempt boot was preceded by restage.sql with the worldserver stopped (restage.attempt*.out).
