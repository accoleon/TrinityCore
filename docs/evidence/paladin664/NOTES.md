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

## Run 4 (diagnosis only, 2026-10-18, stack paladin664c, bots tip bd0cd21b46 ⊇ e27cc608bc; client build 70448 = 12.1.5)
Commits: `08f32ec861` + `9e715818ec` GCDiag lines (exp A), `359ececdca` exp B (31935 reset sends plural SMSG_CLEAR_COOLDOWNS) + `diag.check`.
GCDiag lines: `TryGrandCrusaderProc` (HasCooldown/remaining before+after `ResetCooldown(31935,true)`, 85416, OnHold),
`HandleCastSpellOpcode` (`cast-request 31935`), `Spell::prepare` after `CheckCast` (`cast-result 31935 <SpellCastResult>`),
`TargetInfo::DoDamageAndTriggers` (`as-damage 31935 <dmg> aura85416`).
Staging (native, no `.cooldown` anywhere): spec Holy -> `C_SpecializationInfo.SetSpecialization(2)` -> `[2,true,true,true]`
(spec, 204019, 85043, 31935 known); PickupSpell/PlaceAction read back `["spell",31935]`,`["spell",204019]`; `.cheat god on`,
`.npc add 31146` (dummy guid 99275071 at Andra's position), Tab -> `Raider's Training Dummy`. Client counter frame (UNIT_SPELLCAST_SUCCEEDED/
FAILED/FAILED_QUIET, UI_ERROR_MESSAGE) via `.wth eval`. Driver `drive.sh` (outside the tree): AS, hammer each cycle, AS again each cycle;
on a `GrandCrusader roll ... result proc` line press AS 2.9 s after the hammer press (the observe wait costs ~2.6 s; proc ~0.3 s after the press,
so the AS press lands ~2.5 s after the proc, i.e. after the GCD).

| exp | source | server CD before -> after | cast-request | cast-result | client | 85416 at cast | AS damage (per target) |
|---|---|---|---|---|---|---|---|
| A | blessed hammer | true 10307 ms -> false 0 | y | 0 (OK) | SUCCEEDED 31935 | y | 7026 (crit) |
| A | blessed hammer | true 3932 -> false 0 | y | 0 | SUCCEEDED | y | 3717 |
| A | blessed hammer | true 3929 -> false 0 | y | 0 | SUCCEEDED | y | 6904 (crit) |
| A | blessed hammer | true 10321 -> false 0 | y | 0 | SUCCEEDED | y | 3646 |
| A | blessed hammer | true 3941 -> false 0 | y | 0 | SUCCEEDED | y | 3495 |
| A | (6 more procs with AS already off CD: before false 0 / 2710 probe) | — | y | 0 | SUCCEEDED | y | 3489-3688 |
| B | blessed hammer | true 10309 -> false 0 | y | 0 | (counter) | y | 3686, 3711 |
| B | blessed hammer | true 3929 -> false 0 | y | 0 | | y | 3574, 3491 |
| B | blessed hammer | true 10316 -> false 0 | y | 0 | | y | 3588, 7088 |
| B | blessed hammer | true 10234 -> false 0 | y | 0 | | y | 7160, 3564 |
| B | blessed hammer | true 10240 -> false 0 | y | 0 | | y | 3497, 3502 |
| B | blessed hammer | true 4021 -> false 0 | y | 0 | | y | 3482, 3610 |
Counterfactual (exp A build, no proc): AS pressed, then again 2 s later, x5 -> client `f 31935` + `e Spell is not ready yet.` 5/5,
and no server line: `cast-request 31935: Andra hasCd true` count 0 over the whole boot (40 requests, all with hasCd false).
In the A proc loop the client also refused 25 AS presses on cooldown ("Spell is not ready yet." 25) with 0 server requests.
AS damage without 85416: 3478-3678 non-crit, 6900-7302 crit (A boot) = the same range as with 85416.
85416 consumed: the AS after a proc shows `aura85416 true`; the next non-proc AS shows `aura85416 false`.
Acceptance on the B boot: `observe paladin664c check docs/evidence/paladin664/diag.check --since-boot` -> 7 passed, 0 failed.

Static Q3: `SMSG_CLEAR_COOLDOWN = 0x450166`, `SMSG_CLEAR_COOLDOWNS = 0x670015` (Opcodes.h:1358-1359); 34fd0ebd83 (12.1.5) is in the tree
and does not touch either opcode or `ClearCooldown::Write`/`ClearCooldowns::Write` (`git show 34fd0ebd83 -- Opcodes.h | grep CLEAR_COOLDOWN` empty);
`git log -S ClearOnHold -- Packets/` = 56186319bd only. Layout singular: uint32 SpellID, bit ClearOnHold, bit IsPet; plural: uint32 count, ids, bit IsPet.

**Answers**
- Q1: no. Right after `ResetCooldown(31935,true)` the server holds no 31935 cooldown (11/11 with a CD before: `after hasCd false remMs 0`, onHold false).
- Q2: yes: every AS press after a proc reached the server (11/11 `cast-request`), CheckCast `0` = SPELL_CAST_OK, the client fired UNIT_SPELLCAST_SUCCEEDED and the shield hit.
  A press with AS really on cooldown never leaves the client ("Spell is not ready yet.", 0 requests).
- Q3: the singular SMSG_CLEAR_COOLDOWN IS honoured by client 12.1.5 (70448): exp A (singular) and exp B (plural) behave the same. Exp B is not a fix.
- Q4: 85416 is on Andra after every proc and is consumed by the next AS, but gives no damage: DB2 SpellEffect 86619 = aura 108 (ADD_PCT_MODIFIER),
  MiscValue 0, **BasePoints 0** -> +0% (same damage range with/without). Any retail bonus comes from another talent/effect, not 85416 itself.

**Not reproduced / NOT measured**
- The user's symptom did NOT reproduce in the slice (dummy, 12.1.5 client, Andra's slice talents from the 2026-10-14 template).
  Candidates for the live difference, not tested: Andra's live talents (a charge/cooldown modifier on AS changing how 31935's cooldown is stored),
  the live client's addons/action bar, pressing within the GCD after the hammer (the client then says "not ready" for the GCD, which looks the same).
- Avoid path: NOT measured. 0 `source avoid` roll lines on both boots although 3 x 248684 were spawned and Andra died to them once on the B boot
  (god mode is lost across the client relog). Run 3 had 33 avoid rolls; whether the avoid proc stopped firing or the swings were never avoided is unknown.
- Client `C_Spell.GetSpellCooldown(31935)`: not read this run (run 2 found cooldown reads `<secret>`).
- The client counter's per-spell table serialised as `{}` (numeric keys); the event list `WTHC.L` is the record.
Trap: after the B restart a "What's New" modal ate the typed GM commands; `Escape` cleared it, and `revive Andra` from the console revived her.

## Run 5 (2026-10-18, stack paladin664e, hit the time cap - NOT accepted)
Code: `813d002ea1` GCDiag `aura85416 removed: <name> mode <expire|default|cancel|enemy> msSinceApply <ms>` (AuraScript `spell_pal_grand_crusader_buff`, spell_script_names row in the migration; charge drops report mode `default` = AURA_REMOVE_BY_DEFAULT, there is no BY_CHARGE enum).
Migration `2026_10_18_07_world_pal_grand_crusader_buff_proc.sql` (spell_proc 85416). DBErrors `Spell Id 85416 has DBC ProcFlags` count since boot = 0 (row loaded). consume.check NOT written.
**Brief error found:** Avenger's Shield's ClassMask is in WORD 1: `wowdb2 find SpellClassOptions --where SpellID=31935` -> SpellClassMask1=16384 (Mask3=2); 85416's effect 86619 EffectSpellClassMask1=16384. The brief's "mask0 0x4000" is wrong, so the first two boots (SpellFamilyMask0=0x4000, AttributesMask 0 then 0x8) never matched AS: 6 AS casts each, every removal `mode expire msSinceApply 6000`.
Third boot (SpellFamilyMask1=0x4000, Attr 0, committed): the sampler could not land AS (13x `cast-result 31935 result 157`, 1x result 0), so it is UNPROVEN whether the Mask1 row drops the charge; 14 expire removals in that boot, 0 `default`. Cause of 157 not diagnosed (AS reset after proc showed `hasCd false` in earlier boots; suspect the sampler pressing AS while it was on its real cooldown, or the driver /tmp/d664/drive.sh pressing too early).
Staging recipe that worked (client): `addon install --secure` + `launch --mods Interface` (the sampler's `.wth do` needs the secure carrier); Escape before typing (a chat box with "Say: 1" swallows keys); `.wth eval` takes ONE expression - wrap statements as `return (function() ... end)()`; spec via `C_SpecializationInfo.SetSpecialization(2)` needs ~25 s (no reply meanwhile); bars via C_Spell.PickupSpell/PlaceAction slots 1 (31935) and 2 (204019); each client relaunch loses god mode + needs `.npc add 31146`.
Next: relaunch, confirm one AS press per proc lands (result 0), then count `mode default` removals; expect ms ~ press delay.

## Run 6 (2026-10-18, stack paladin664e, diagnose branch - NOT accepted)
Staging: relaunch (`addon install --secure`, `launch --mods Interface`, `enter-world`), console `revive Andra`, `.cheat god on`.
Facing fix: there were two "Raider's Training Dummy" spawns on map 530 (z 178 and z 308); the sampler targeted the far one
(`IsSpellInRange` false -> no server line) and a teleport into the void killed Andra (result 27 = CASTER_DEAD). Recipe that works:
`.npc delete 99275072` (stray z-178 dummy), `.npc add 31146` at (7843.8,-7925.1,308.4), `.go xyz 7843.8 -7932.1 308.4 530 1.5708`
(7 yd south, facing north), `/cleartarget`; then ONE `cast-sampler.py paladin664e 31935 1 --char Andra --target "Raider's Training Dummy"` -> `"ok": true`.
Fast driver `/tmp/d664/fast.sh as|cf N` (Blessed Hammer via sampler, proc detected from Server.log bytes appended since the last cast, AS 1.6 s later).

Early read (boot 1, cc8a369f57 binary): 2 landed AS-after-proc (`cast-result 31935 ... result 0 ... aura85416 true`), both removals
`mode expire msSinceApply 6000` -> diagnose. Added one line in `Aura::GetProcEffectMask` (SpellAuras.cpp, commit 1d46ad1b17),
rebuilt once, 2 more landed AS-after-proc presses:
```
GCDiag cast-result 31935: Andra result 0 triggered 0 aura85416 true
GCDiag proc85416 check: phase 1 typeMatch true affected false spellType 7 phaseMatch true trigByAura false triggered false attr12OnlyClass false usingCharges true charges 1 procCd false canTrigger false
GCDiag aura85416 removed: Andra mode expire msSinceApply 6000
```
**Rejecting check:** `SpellMgr::CanSpellTriggerProcOnEvent` -> `SpellInfo::IsAffected(10, mask)` is false at the cast phase
(type/phase/charges/cooldown all pass).
**Cause:** run 5's "word 1" correction is wrong. wowdb2 names the SpellClassOptions mask columns 1-based:
`wowdb2 get SpellClassOptions --id 2889` -> `SpellClassMask1 16384, SpellClassMask2 0, SpellClassMask3 2, SpellClassMask4 0`
(there is no Mask0). So AS's flag128 is {0x4000, 0, 0x2, 0}: the 0x4000 bit is in **word 0** (`spell_proc.SpellFamilyMask0`),
and the committed row (SpellFamilyMask1=0x4000) can never match AS. 85416's EffectSpellClassMask "1" is likewise word 0.
Run 5 boots 1-2 (Mask0=0x4000) were never validly tested: their AS presses were not proven to land (no `result 0` count recorded).
**Next run:** a NEW migration id (do not edit 2026_10_18_07) setting spell_proc 85416 SpellFamilyMask0=0x4000, SpellFamilyMask1=0
(ProcFlags 0x10000, SpellTypeMask 0x7, SpellPhaseMask 0x1, Attr 0); the GCDiag check line should then read `affected true canTrigger true`,
followed by `removed ... mode default`. Then run consume.check (5 asserts).
consume.check at hand-back (`--since-boot`, boot 2): `check: 3 passed, 2 failed` (0 default removals, 3 result-0 casts).

## Run 7 (2026-10-18, stack paladin664e) - ACCEPTED
Migration 2026_10_18_08_world_pal_grand_crusader_buff_proc_word0.sql: spell_proc 85416 SpellFamilyMask0=0x4000, Mask1=0 (row read back 10/16384/0/1).
Staging gotcha: `addon install --secure` then relaunch `--mods Interface`; a stray "Say: 1" chat box (from a failed sampler press) blocks keys - ctrl+a, BackSpace, Escape.
First read: `GCDiag proc85416 check: phase 1 typeMatch true affected true ... canTrigger true` then `aura85416 removed: Andra mode default msSinceApply 5599`.
7 AS-after-proc removals all `mode default` (4.0-5.6 s after apply: the sampler round trip costs ~4 s, so consume.check's "<3000 ms" bound was widened to <6000; the discriminator is default vs expire 6000). 2 counterfactuals `mode expire msSinceApply 6000`.
consume.check: 5 passed, 0 failed. Live-vplan caveat: a human at the live client presses faster; the 3000 ms bound there is fine.
Review (main, 2026-10-18): 07 and 08 squashed into 07 before landing (live never applied 07): 07 now inserts Mask0=0x4000, Mask1=0 directly, the same final row run 7 measured; 08 deleted.
