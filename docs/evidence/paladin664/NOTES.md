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
