# i1903ag: Warding Incense (Den of Nalorakk) - retail mechanism, implementation, bot use (item 1903)

Base: bots 4640dc8aab9. Staging: `docs/evidence/i1903ab/den-key2.stage` (+2), copies `b` and `c` (copy `a`, the unsuffixed party, ran on
the first build and found the two defects fixed in 862b4ad8e54). No GM command after the stage.

## Retail mechanism (sources)

- Warding Incense 257419 is clicked: Burn Incense 1271538 (DB2: 4 s cast, range Three Yards, dummy effect on the target unit,
  interrupt flags 63). Warcraft Logs Rq8vjW6TXLaMwYPA#1 (`wcl-ref events 12825 --difficulty m+ --ability 1271545,1271538,1271548`):
  27.0 s `begincast Druid-Feral#2 -> Environment 1271538`, 31.0 s `cast ... Warding Incense` and `applybuff` 1271545 from the
  Feral Druid on all five; 516.2 s `begincast Shaman-Restoration#3 1271538`, 520.2 s the Druid's five buffs removed and the
  Shaman's five applied (a refresh 115 s before the first ran out); 1120.2 s all removed (600 s). Two uses, two spawns.
- Who: PlayerCondition 149611, "Requires at least 25 skill in Midnight Alchemy or Druid Bear Form." (SkillID1 2906 Midnight
  Alchemy MinSkill1 25, AuraSpellID1 5487 Bear Form). Method guide: "druids in bear form or players with 25 skill in Midnight
  Alchemy can interact with them to grant their group a 5% versatility buff for 10mins"
  (research findings `$RUNTIME_ROOT/research/20261220T065724Z-world-of-warcraft-midnight-den-of-nalora/findings.md`).
- Buff: 1271545 effect 0 aura 471 (Versatility) 5, targets 22/30 (caster source, area ally) radius 50000, duration 600 s;
  SpellMisc Attributes[3] 0x40180000 includes ALLOW_AURA_WHILE_DEAD (kept through death).
- 1271548 Burn Incense (instant, area entry 6 yd dummy) has no event in the reference; not used.
- Not known (no sniff): whether a spawn can be burned twice. Implemented as one use per spawn (proposed): the reference uses
  each spawn once and a second burn only refreshes.

## Implementation (slice branch)

- `sql/updates/world/master/2026_12_19_16_world_den_of_nalorakk_warding_incense.sql`: npcflag spellclick, `npc_spellclick_spells`
  (257419, 1271538, cast_flags 1), spellclick conditions aura 5487 OR skill 2906 >= 25 (PlayerCondition 149611 itself is not
  used: under the core's logic it negates both slots and passed a Monk in copy a), implicit-target condition players only on
  1271545, `spell_script_names`.
- `den_of_nalorakk.cpp` `spell_den_of_nalorakk_burn_incense`: the dummy hit removes the incense's spellclick flag and the caster
  casts 1271545 (triggered).
- Guide verb `boon` (root main, `root-main-guide-boon.patch`): `boon BOSS creature|gameobject ENTRY aura SPELL [refresh S]
  [form SPELL]` -> `bot_dungeon_boon`; Den guide lines: the first incense in The Hoardmonger's step, the second in Sentinel of
  Winter's step with `refresh 600` (used right after The Hoardmonger). Compiled into
  `sql/updates/characters/master/2026_12_19_01_characters_bot_dungeon_guides_boon.sql`. Compiler tests 109 passed.
- `BotDungeonMgr::BoonEval` / `BoonAct` (BotDungeonMgrMoveGate.cpp), wired in the puller before the gate and before the
  route's next pull; loader in `LoadDungeonGates`; statement `CHAR_SEL_BOT_DUNGEON_BOONS`.

## Check

| copy | key start -> Bear Form -> click -> burn | burner | all five 1271545 | aura vers |
|---|---|---|---|---|
| a (first build) | Monk passed PlayerCondition 149611, click refused (3 yd reach vs 10 yd use range) 5x; spawn 11000454 given up `stalled` while the route pulled | - | no | - |
| b (862b4ad8e54) | pick at start; form + click at +286.9 s (route pulled first) | Tuflashorb | yes | Monk 8, Shaman 8, Druid 11, Warrior 8, Rogue 11 (each includes Warding Incense 5) |
| c (40673a52cef, boon before route pull) | form +45.1 s, click +45.6 s, burn +49.6 s (reference: begincast 27.0 s, applied 31.0 s) | Tuflashorc | yes | Monk 8, Shaman 8, Druid 17 (Bear Form), Warrior 8, Rogue 11 |

Files: `incense.check` (4/4 PASS, `incense-check-b.txt`), `boon-events-a-b.tsv`, `boon-events-c.tsv`, `burn-lines-b.txt`,
`burn-lines-c.txt`, `bots-stats-after-incense.txt` (copy b), `bots-stats-copy-c.txt`.

Not run: the second incense after The Hoardmonger (`refresh 600` line) - the runs stopped at the first incense per the task.
