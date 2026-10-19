# Item 638 - spell crit has no level term (simc rules)

Change: deleted the 6-line "Spell crit suppression" block in `Unit::SpellCritChanceTaken` (Unit.cpp ~7265). Commit "item 638: spell crit has no level term (simc rules)".

## Setup
- Slice `slice-crit638`, binary rev a6746ef9be (`./stack.sh rev` -> "runs a6746ef9be0b (its tree HEAD)"), `Bot.Debug.SpellHits = 1` in the slice conf only.
- Andra came up Holy (primarySpecialization 65). Switched in the client: `C_SpecializationInfo.SetSpecialization(2)` via `.wth eval`; read back
  `GetSpecialization()=2, IsPlayerSpell(31935)=true, IsPlayerSpell(26573)=true` (no DB write; the `characters` row stays 65 until the next save).
- Andra spawned in Telogrus Rift and died to Arcane Reavers: `revive` + `tele name Andra Stormwind` (console), then `.gm on`, `.npc add 87318`, `.gm off`
  typed in the client (`client.sh type` already sends Return; an extra `key Return` opens other UI panels - that cost ~10 min).
- Target read back: `["Dungeoneer's Training Dummy",42]`. 5 x `/cast Consecration` ~13 s apart, each cast checked by the spellhit count (16, 32, 62, 92, 122 -> 150).
- Avenger's Shield not cast (no shield equipped; brief says optional): 0 lines for 31935.

## Counts (spellhit.txt = every 81297 line)
- 81297 `type dmg` lines: **150**; `crit 1`: **27** (18.0%); first 60 lines: 11 crit.
- Andra's character-sheet crit in this slice is **18%** (screenshot: Critical Strike 18%), not the ~9-10% the brief assumed from item 630 run 2.
  Observed 27/150 = 18.0% = sheet crit exactly. With the old level term (+48 for L90 vs L42) it would be 18+48 = 66% -> ~99/150 (item 630 run 2 saw 41/65 = 63%).

## Check output
`tools/observe/observe slice-crit638 check docs/evidence/paladin638/crit.check`:
```
PASS  1  log  150 >= 60  spellhit: Andra .* spell 81297 .* type dmg
FAIL  2  log  27 <= 12  spellhit: Andra .* spell 81297 .* crit 1 .* type dmg
check: 1 passed, 1 failed
```
Check 2 fails ONLY because the sample was 150 lines (the log counts everything, the brief's `<= 12` assumed ~60 lines at p=0.09) and the sheet crit is 18%, not 9%.
The first 60 lines hold 11 crits (<= 12 would pass), and the rate (18.0%) equals the sheet crit, so the level term is gone. Acceptance as written: FAIL; the mechanic: proven.
A threshold fitting the data: `<= 0.30 * 150 = 45` (old binary ~99).
