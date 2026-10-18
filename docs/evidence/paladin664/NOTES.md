# item 664 - Grand Crusader (85043) never procs

## Fix (run 1, 2026-10-18, killed at 50 min; committed afterwards by the orchestrator)
Three defects, each enough to stop every proc:
1. `spell_pal_grand_crusader` had the legacy `// -85043` rank comment and no `spell_script_names` row -> never bound.
2. It hooked `EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL`; 12.x 85043 eff0 is APPLY_AURA / DUMMY, amount 15 = the chance.
3. No `spell_proc` row: a TAKEN proc defaults to HitMask NORMAL|CRITICAL, so dodge/parry/miss never qualified.

Changes: `src/server/scripts/Spells/spell_paladin.cpp` - `TryGrandCrusaderProc` (roll amount%, reset 31935, cast 85416
triggered on self, log `GrandCrusader roll: <name> source <src> chance <n> result proc|none` per roll and
`GrandCrusader proc: ...` per proc); the aura script now hooks SPELL_AURA_DUMMY ("avoid"); new
`spell_pal_grand_crusader_cast` (AfterCast, once per cast) on 204019 Blessed Hammer and 35395 Crusader Strike;
`spell_pal_hammer_of_the_righteous` gets the same AfterCast roll. SQL `2026_10_17_10_world_pal_grand_crusader.sql`:
spell_script_names 85043/204019/35395 + spell_proc 85043 HitMask 0x34 (MISS|DODGE|PARRY), Chance 0, Cooldown 0
(-> the DB2 ProcCategoryRecovery 1 s, `SpellMgr.cpp:1625`). Re-homed from `_08` (collided with bots' lights_deliverance).

## Run 1 evidence is NOT acceptance
Counts seen in Server.log of the last boot (fixed build): blessed hammer 16 proc / 100 rolls, avoid 12 / 72,
crusader strike 3 / 15, hammer of the righteous 0 rolls. They were produced the wrong way and are rejected:
- Andra in this slice's DB template (2026-10-14) did not know Blessed Hammer 204019 or Grand Crusader 85043 (her
  live talents were picked later). The run INSERTed them into `character_spell` while she was online; the next
  save dropped them, so 80 client `/cast Blessed Hammer` lines (output to /dev/null) never cast. Unnoticed 7 min.
- It then put Andra under bot control (`bots strategy Andra voidspark`) with the spells re-INSERTed offline and
  sampled with sleep windows. Not the native client path the brief named; no counterfactual was taken;
  85416 consumption was never checked.
- Do NOT copy paladin636's staging recipe (`UPDATE characters SET primarySpecialization`, `INSERT character_spell`,
  `bots login/strategy`): it is the same mistake (item 698).

## Run 2 (acceptance on the committed fix, native staging)
Stack `paladin664b` from slice/slice-paladin664 **merged with bots tip db5434eebb** (the template DB lacked
`bot_travel_inn`, created by a newer bots migration, so the shared local_sql_fixes file crash-looped the worldserver on the bare branch).
Staging (all in the client, no `characters` write, no .learn/.aura/.cast, Andra not a bot):
- `.wth eval Andra return GetSpecialization()...` -> `[1,false,false,false,90]` (Holy). `C_SpecializationInfo.SetSpecialization(2)` -> `[true]`;
  8 s later `[2,true,true,false]` = Protection, 204019 + 85043 known (the spec's saved loadout restored them).
- Action bar: PickupSpell/PlaceAction slot1 Avenger's Shield 31935, slot2 Blessed Hammer 204019 (read back `GetActionInfo`), keys "1"/"2".
- GM setup only: `.cheat god on`, `.npc add 31146` (Raider's Training Dummy), `.npc add 5355` x3 (Firewing Defender; level not near 90).
- Per-cast landing check: a `UNIT_SPELLCAST_SUCCEEDED` counter installed via `.wth eval` (client cooldown/charge/aura reads are
  `<secret>`/tainted in 12.x, so the 85416 glow and AS cooldown cannot be read client-side).
Counterfactual (same build, rows deleted from world DB, worldserver restarted, `COUNT=0` rows read back):
  20 iterations (.cooldown, key AS, key Blessed Hammer): counter `31935=20,204019=20`; `observe logs --since-boot --grep GrandCrusader --match count` -> `0`.
  A ~75 s window with 3 mobs in combat also 0 lines. Rows restored by re-running the SQL file, restart, read back (3 script rows, HitMask 52).
Fixed build, since boot of the restored server:
  Hammer path: 60 iterations, counter `31935=60,204019=60`; roll lines 60, proc lines 7 (acceptance run total 63 rolls / 8 procs).
  85416 consumed: after a proc line, saveall -> `character_aura` (read-only) `85416` present; key Avenger's Shield, saveall -> `n85416 0`.
  HotR: node 81469 entry 102431 (definition 107436) chosen with `C_Traits.SetSelection` + `CommitConfig` -> `[true,false,true,102431]` (53595 known, 204019 not);
  20 iterations: roll lines 20, proc lines 5. Crusader Strike: not sampled (both talents mutually exclusive; code path only).
  Avoid path: only 2 roll lines (`source avoid ... result none`), 0 procs: the level-low mobs rarely attacked/avoided (rolls stopped in the last minutes).
  Row 7 of acceptance.check (avoid procs > 0) FAILS: NOT proven. Next run: spawn real level-~90 melee mobs (query creature_template_difficulty ContentTuning), 3-minute window.
Acceptance: `observe paladin664b check docs/evidence/paladin664/acceptance.check --since-boot` -> 8 PASS, 1 FAIL (avoid proc).
Trap found: after a world restart the slice client is disconnected and `enter-world` fails at the empty password screen; `client.sh close` + `launch` + `enter-world` re-logs.

## Run 3 (avoid path only)
Stack released + `up`; `./dev-loop.sh --stack paladin664b --force` first (up refused: running db5434eebb vs tree f657dd1e0e); rev ok f657dd1e0e.
Client `close`+`launch`+`enter-world` -> Andra online, primarySpecialization 66 (Protection, read-only), so no respec.
GM setup only (`avoid-setup.test`): `.cheat god on`, `.npc add 248684` x3 (creature guids 99275075-77, map 530; ContentTuning 5071 read back
from creature_template_difficulty). Mob level was NOT read back individually (only the tuning id). The mobs aggroed on their own; no pulling or hammer casts.
Window ~6 min: avoid roll lines 33, proc lines 7 (7/33 = 21%, within 5-30%).
`observe check avoid.check --since-boot` -> 4 PASS, 0 FAIL (first run 21 rolls FAIL; re-run after more swings 33).
85416 after an avoid proc: not read (saveall + character_aura returned no row at that moment; proc may have been consumed/expired). Not proven.
No code/SQL change. Hammer/HotR paths were proven in run 2.
