# item 635 - Prot paladin Templar: Divine Hammer / Hammer of Light refresh loop + missing Divine Toll swap

Slice `slice-paladin635`, branch `slice/slice-paladin635`. Andra (guid 4, acct 1), native Protection, Templar (hero 48),
Divine Hammer 432929 + Light's Guidance 427445 already talented in the "Protection" loadout (config 1789947025).
Acceptance: `tools/observe/observe slice-paladin635 check docs/evidence/paladin635/paladin635.check` -> **11 passed, 0 failed**.

## Cause (confirmed in the slice)
- DB2 `SpellAuraOptions` 432929 / 427445 = ProcChance 101, ProcTypeMask2 4 (PROC_FLAG_2_CAST_SUCCESSFUL), no class
  mask, no `spell_proc` row -> `SpellMgr::LoadSpellProcs` (SpellMgr.cpp ~1880) builds a default entry with an empty
  SpellFamilyMask, so **every** non-triggered player cast (Judgment, Blessed Hammer, ...) re-procs 198034 (8 s) and
  Light's Guidance. (Triggered casts, e.g. the hammers' 198137 ticks, do NOT proc: SpellAuras.cpp ~1849.)
- 427445 eff0 is aura 4 DUMMY with EffectTriggerSpell 427441; `AuraEffect::HandleProcTriggerSpellAuraProc` handles DUMMY
  like PROC_TRIGGER_SPELL (SpellAuraEffects.cpp ~1492), so it applied **427441** = the Retribution override (aura 332,
  class mask3 0x10 -> Wake of Ashes), never matching Divine Toll. The Prot variant **1246643** (aura 332,
  MiscValue 375576 -> 427453, 20 s, 1 charge) is triggered by nothing in DB2.

## Fix
- `sql/updates/world/master/2026_10_17_01_world_pal_templar_procs.sql` (delete-then-insert):
  - `spell_proc` 432929: family 10, SpellFamilyMask2 0x10000000. Among the 2204 SpellClassSet=10 rows, bit 28 of mask3
    is set only by 304971/375576 (Divine Toll), 386731/387896 (Divine Resonance auras) and 314590/314594 (NPC) - none a
    player cast besides Divine Toll. SpellPhaseMask 1 (cast), other columns 0 = DB2 defaults.
  - `spell_proc` 427445: same + 0x10 (Wake of Ashes 255937's bit) so the Ret path can reach the script.
  - `spell_proc` 427441 + 1246643: SpellFamilyMask0 0x20000000 - set **only** by 427453 Hammer of Light -> their 1 charge
    (DB2 ProcCharges) drops on the Hammer of Light cast only (before: any cast would eat it).
  - `spell_script_names` 427445 spell_pal_lights_guidance, 427453 spell_pal_hammer_of_light.
- `src/server/scripts/Spells/spell_paladin.cpp`:
  - `spell_pal_lights_guidance` (AuraScript): CheckProc = Divine Toll 375576 for Protection
    (`GetPrimarySpecialization()`), Wake of Ashes 255937 otherwise; HandleProc prevents the default 427441 and casts
    1246643 (Prot) / 427441 (Ret). **Ret path untested** (no Ret character staged).
  - `spell_pal_hammer_of_light` (SpellScript, no behaviour change): AfterHit TC_LOG_DEBUG on logger `spells.paladin`
    with the hit damage, because the Midnight client returns target health / combat log as `<secret>` in combat.
    The slice conf has `Logger.spells.paladin=2,Server` (slice-only, not a Bot.* key; live needs it only to see the line).
- 432929 needs no script: the row alone stops the refresh. 427453 needed no gameplay script (3 Holy Power cost, damage,
  charge consumption all work).

## Probe (docs/evidence/paladin635/probe.sh, w.sh)
In combat the client returns **every** aura as none/secret (even Devotion Aura 465; `GetAuraDataByIndex` errors
"Auras cannot be accessed when secret"), so aura remaining is read server-side (`console saveall` +
`characters.character_aura.remainTime`) and echoed through one `.wth eval` per checkpoint together with the client's
`C_Spell.GetOverrideSpell(375576)` -> Server.log `WTH reply ... ok=1`. Divine Toll / Hammer of Light are cast from
action slot 1 (key `1`, `GetActionInfo(1)` = spell 375576), Judgment/Blessed Hammer via `/cast`. Dummy: 87318 (`.npc add`
with .gm on, then .gm off; 2 spawned near Andra, persistent in the slice DB).

## Before / after (remaining seconds; server character_aura)
| run | point | 198034 Divine Hammer | 1246643 HoL (Prot) | 427441 HoL (Ret) | override 375576 |
|---|---|---|---|---|---|
| pre (unfixed build) | t-0 | 6.2 | none | 18.2 | 375576 |
| pre | t+3 | 7.9 | none | 19.9 | 375576 |
| pre | t+10 (after Judgment/BH) | **7.4** | none | **19.8** | 375576 |
| pre | t+21 | **6.9** | none | **18.9** | 375576 |
| fixA | t+3 | 6.7 | 18.7 | none | **427453** |
| fixA | t+10 (after Judgment, BH, Judgment) | **none** | 8.3 | none | 427453 |
| fixA | t+21 | none | **none** | none | **375576** |
| fixB | t+3 | 6.8 | 18.8 | none | 427453 |
| fixB | before_hol | none | 8.3 | none | 427453 |
| fixB | after_hol (slot 1 = Hammer of Light) | none | **none** | none | **375576** |
| fixB | t+21 | none | none | none | 375576 |
| negative control (Divine Toll on cd; Judgment+BH only) | t+3/10/21 | none | none | none | 375576 |

Counterfactual lines (unfixed build, Server.log of the first boot - Server.log empties on restart, so they are kept here):
```
WTH reply ... ok=1 json={"results":["pre t+10 aura198034=7.4 aura1246643=none aura427441=19.8 override375576=375576"]}
WTH reply ... ok=1 json={"results":["pre t+21 aura198034=6.9 aura1246643=none aura427441=18.9 override375576=375576"]}
```
Hammer of Light damage (fixed build): `Hammer of Light 427453 hit: caster Andra target Dungeoneer's Training Dummy (entry 87318)
damage 24854` and `... damage 24918`; Holy Power 5 -> 2 on the cast (3 HP cost, DB2 SpellPower 307350 Prot).
DB2 eff0 SCHOOL_DAMAGE BonusCoefficientFromAP 10.4516 (~2380 AP) - plausibly DB2-shaped, AP not read back.
A second line `target Andra (entry 0) damage 0` is the caster-target eff1 (TRIGGER_SPELL 1217116 Empyrean Hammer) - not audited.

## Traps hit
- Andra came up **Holy** (primarySpecialization 65): `.kick Andra` + `UPDATE characters SET primarySpecialization=66`
  + re-enter (item 630 trap). After that the **client** still reports `PlayerUtil.GetCurrentSpecID()=65` /
  `GetSpecialization()=1` and shows the Holy action bar (slot 1 is still Divine Toll), while the server is 66 (the proc
  picked 1246643). Not investigated - a client-side spec display mismatch, separate from this item.
- A "What's New" dialog opens at each login and swallows typed chat; close it (click 639,535) before typing.
- `/cast Divine Toll` read right after the cast once showed override 375576 with the dialog open; the slot-1 key path
  showed 427453 consistently.

## Audit - paladin tree 790 (class + Protection nodes + Templar subtree 48): ProcTypeMask2&4, no class mask
(`python3 -I docs/evidence/paladin635/audit.py dev-tools/wowdb2 data/dbc/enUS <spell_proc ids>`, after this fix; no fixes
made here - each **no** row procs on every successful cast unless a script narrows it)

| spell | name | where | ProcTypeMask1/2 | chance | charges | aura effects (aura->trigger) | spell_proc row |
|---|---|---|---|---|---|---|---|
| 392928 | Tirion's Devotion | Protection | 21520/4 | 100 | 0 | 0:4->0 | **no** |
| 427445 | Light's Guidance | Templar | 0/4 | 101 | 0 | 0:4->427441 | yes |
| 431533 | Shake the Heavens | Templar | 0/4 | 100 | 0 | 0:42->0 | **no** |
| 431687 | Higher Calling | Templar | 0/4 | 100 | 0 | 0:42->0 | **no** |
| 431730 | Sacrosanct Crusade | Templar | 0/4 | 100 | 0 | 0:4->0, 1:4->0, 2:4->0, 3:4->0, 4:4->0, 5:4->0 | **no** |
| 432626 | Undisputed Ruling | Templar | 0/4 | 100 | 0 | 0:42->432629 | **no** |
| 432929 | Divine Hammer | Templar | 0/4 | 101 | 0 | 0:42->198034, 1:4->0, 2:4->0, 3:4->0 | yes |
| 432977 | Sanctification | Templar | 0/4 | 101 | 0 | 0:42->0 | **no** |
| 469304 | Steed of Liberty | class | 0/4 | 100 | 0 | 0:4->0 | yes |
| 469780 | Lead the Charge | class | 0/4 | 101 | 0 | 0:4->0, 1:4->0, 2:4->0, 3:129->0 | **no** |
| 1267203 | Glory of the Vanguard | Protection | 0/4 | 101 | 0 | 0:4->0, 1:4->0 | **no** |

125 tree spells scanned (17 Templar), 11 any-cast procs without a class mask listed

Likely real defects (for the main session to mint): **432626 Undisputed Ruling** (aura 42 -> 432629, seen live in
Andra's aura list at 4.5 s remaining after Judgment casts - should be Hammer of Light only), **431533 Shake the Heavens**,
**431687 Higher Calling**, **432977 Sanctification**, **431730 Sacrosanct Crusade** (Templar, all keyed off Hammer of
Light / Empyrean Hammer on retail), **1267203 Glory of the Vanguard**, **392928 Tirion's Devotion**, **469780 Lead the
Charge** (dummy auras: harmless unless a script consumes the proc - check scripts first). 469304 Steed of Liberty already has a row.

## Left
- Ret path of spell_pal_lights_guidance (Wake of Ashes -> 427441) untested.
- Empyrean Hammer 1217116 and the Templar rows above: separate items.
- Client spec-display mismatch (client 65 vs server 66) after the primarySpecialization fix.
