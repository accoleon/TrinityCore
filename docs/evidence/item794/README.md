# item 794 - Westfall step 38 (quest 26228 Livin' the Life) + relog retry stop

Slice slice-i794. Staging (GM console): `.bots quest Gerrick remove 26228`, `.bots quest Gerrick add 26228`
(gives item 57761), `.bots guide stage Gerrick 16` (index 37; Zygor step 16 = rows 37 objective + 38 use).

Data (slice world DB + client DB2): quest 26228 has no quest_objectives (Flags 0x2 completion event). Item
57761 -> ItemEffect 12172 -> spell 79262 Summon Lou's House (RequiresSpellFocus 1672 = gameobject 203957 at
(-9848.6, 1390.5, 38.1); effect 0 summons vehicle 42500 with SummonProperties 2977, effect 1 script
spell_westfall_summon_lous_house). 42500 SmartAI list 4250000 (65.7 s) pings Glubtok/Figure; Figure list
4251501 casts 79275 (effect 16 QUEST_COMPLETE 26228 on its master). The server side is complete.

- `counterfactual-relog-stop.txt` - binary 7793cb34fc (quest 26228 skips DoScriptedEvent/UseSceneItem, the
  path live's e117a6073b runs): step 38 fails `objective_no_credit`, relogs once (retry resumed_at 37,
  fail_step 38), fails again with framework_attempts 2 then=stop, bot_stopped row, no further login.
- `acceptance-a.txt` + `acceptance.check` - binary a97a30f71d: Gerrick opens step 38 on the hill above the
  cave, walks to the spell focus, uses 57761, the vehicle scene ends (vehicle_exit), quest 26228 status 1.
- `RAW-WINDOWS.md` - the archived Bots.log windows (counterfactual; the 756a6c804a hilltop stall).
