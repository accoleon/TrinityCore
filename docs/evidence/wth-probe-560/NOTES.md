secure: yes  (via LOOSE file override in `--mods Interface`; the fileId;path mapping route did NOT load in Interface mode and did not apply in Full mode)

## File
- Blizzard_SharedXMLBase/Flags.lua (in the TOC, loads at login), FileDataID 5705353 (wow-listfile 202610152328: `5705353;interface/addons/blizzard_sharedxmlbase/flags.lua`)
- Original: Gethe/wow-ui-source tag 12.1.5 (commit 18c6d677b605b312f3d813d498404631fb941977), client is 12.1.5.70391 (NOT 12.1.0; tag 12.1.0 was fetched first and discarded). Probe block = `probe.lua` appended after the original.

## What loaded and what did not (launcher.log, slice client-state)
1. `--mods Interface` + `_retail_/mappings/wth-probe.txt` (`5705353;Interface/AddOns/Blizzard_SharedXMLBase/Flags.lua`) + `_retail_/files/Interface/AddOns/...`: launcher prints `Modding Mode: Interface` and NO `Loading file mappings` line; probe global absent. Same with mappings/files at client root and with lowercase listfile path.
2. `--mods Full` with duplicate files for one id: `Skipping overlapping file '5705353 - ...'` (my own duplicate copies; trap: one file per id).
3. `--mods Full`, one clean file: `Loading file mappings from 'Z:\game\_retail_\files': - wth-probe.txt ... Loaded 1 file mappings.` but WTH_SECURE_PROBE still absent (replacement of an existing CASC interface file not applied).
4. `--mods Interface` + loose file `_retail_/Interface/AddOns/Blizzard_SharedXMLBase/Flags.lua` (the dir had no Blizzard addons beforehand): LOADED. Interface mode = loose Blizzard-addon override, not the mappings list.

## Run 2 values (dump-run2-loose-interface.json)
- loaded=true, secureAtLoad (issecure() at file load) = true
- in handler: issecure()=true (PLAYER_ENTERING_WORLD and +6s timer)
- TargetUnit("player") pcall ok=true, UnitIsUnit("target","player") = true (actually worked); control addon: UnitIsUnit = false (blocked)
- secret values (issecretvalue==true: UnitHealth(player), UnitPower(player), UnitHealth(target), UnitHealthMax(target), UnitGetTotalAbsorbs(player)): v+0, v>0, v==1 all succeeded, no error
- ADDON_ACTION_FORBIDDEN seen 4x, culprit addon "WowTestHarness" (the control), none attributed to the replaced file
## Control (WowTestHarness Modules/Probe.lua, `addon-control-Probe.lua`; same calls)
- issecure()=false; TargetUnit blocked (ADDON_ACTION_FORBIDDEN, func "UNKNOWN()", targetIsPlayer=false); secret arithmetic/compare errors: "attempt to perform arithmetic on upvalue 'v' (a secret number value, while execution tainted by 'WowTestHarness')"
- Run 1 (no mods): probe global absent; control identical.
Not tested: in combat (combat=false in all runs; secrecy was already present out of combat).
