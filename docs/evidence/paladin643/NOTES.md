# item 643 - Sanctification 432977 (Paladin Templar): Judgment only, each stack on its own timer

Slice `slice-643`, branch `slice/slice-643`, fix commit 7254bb0b3f (`./stack.sh rev slice-643` -> "runs 7254bb0b3fa1 (its
tree HEAD)"). Andra (guid 4, account 1), native Protection (GetSpecialization()=2), Templar hero tree (48).
Acceptance: `tools/observe/observe slice-643 check docs/evidence/paladin643/paladin643.check` -> **22 passed, 0 failed**.

## Cause (DB2 + source, as in the brief)
432977 eff0 is aura 42 PROC_TRIGGER_SPELL with no trigger spell; SpellAuraOptions 235267 ProcTypeMask2=4, chance 101, no
class mask and no spell_proc row, so it procked on every successful cast and `AuraEffect::HandleProcTriggerSpellAuraProc`
logged `spells.aura.effect.nospell` and did nothing. 433671 (CumulativeAura 20, 10 s, two aura-218 effects on SpellLabel
3086 = Empyrean Hammer) was never applied.

## Fix
- `sql/updates/world/master/2026_11_09_01_world_pal_sanctification.sql` (delete-then-insert): `spell_proc` 432977 family 10,
  SpellFamilyMask0 0x00080000 (set only by the Judgment spells 20271/275773/275779/406957 among the 2204 SpellClassSet=10
  rows), SpellTypeMask 0x7, SpellPhaseMask 1, other columns 0 = DB2 defaults; `spell_script_names` 432977
  `spell_pal_sanctification`, 433671 `spell_pal_sanctification_buff`. The mask alone narrows the proc: no DoCheckProc.
- `src/server/game/Spells/SpellMgr.cpp` (`LoadSpellInfoCorrections`): 433671 gets
  `SPELL_ATTR15_AURA_HAS_SEPARATE_STACK_DURATIONS` (DB2 SpellMisc has no Attributes15 bit for it; no hotfix row either).
  This is the core's own per-stack timer, the smallest mechanism:
  - add / reapply: `Unit::_TryStackingOrRefreshingExistingAura` -> `Aura::ModStackAmount(+1)` adds one drop time
    (now + 10 s) to `m_stackDropTimes`, then `RefreshTimers` sets the aura duration to 10 s = the newest stack's drop time
    (`SetLastStackDuration` re-stamps only the newest entry). Older stacks keep their own drop times.
  - expiry: `Aura::Update` calls `ModStackAmount(-n, AURA_REMOVE_BY_EXPIRE)` for every drop time that has passed; a stack
    decrease never refreshes. The last stack's drop removes the aura (`Remove(AURA_REMOVE_BY_EXPIRE)`), as does the
    duration reaching 0 at the same moment.
  - cap: at 20 stacks `ModStackAmount` keeps 20 and `RemoveStackDropTime(overflow)` drops the OLDEST drop time, so the new
    Judgment's stack replaces the oldest one and still gets its full 10 s.
  - removal by other means (cancel, death, logout) removes the whole aura; a reload gives the saved stacks one drop time.
- `src/server/scripts/Spells/spell_paladin.cpp`, own block after `spell_pal_righteous_verdict`:
  - `spell_pal_sanctification` (AuraScript 432977): OnEffectProc EFFECT_0 / SPELL_AURA_PROC_TRIGGER_SPELL,
    `PreventDefaultAction()`, casts 433671 on the paladin (triggered, triggering aura = 432977 eff0, triggering spell = the
    Judgment), then tells the buff's script a stack was added.
  - `spell_pal_sanctification_buff` (AuraScript 433671): logging only. Keeps each stack's add time; DEBUG on
    `spells.paladin`: `Sanctification 433671 stack add: caster <name> spell <id> stacks <n>`, `... stack expire: caster
    <name> stacks <n> age <ms>` (AfterEffectApply REAPPLY when the count fell; AfterEffectRemove REAL with EXPIRE for the
    last), `... stack replaced at cap: ...` and `... removed: ... mode <m>` (other removals). Its Validate refuses to load
    if the SpellMgr correction is missing.
- Slice `configs/worldserver.conf`: `Logger.spells.aura.effect.nospell=3,Server` added (spells.paladin and spells.cast were
  already there). Not a `Bot.*` key; the live conf is untouched.

## Staging (GM setup + client, no GM auras)
- Sanctification: Andra's Protection loadout (config 1789947025) had Endless Wrath 432615 (entry 117820) on choice node
  95185; switched in the client: `C_Traits.SetSelection(c,95185,117819)` + `C_ClassTalents.CommitConfig(c)` -> read back
  `IsPlayerSpell(432977)=true, IsPlayerSpell(432615)=false, activeEntry 117819`.
- Judgment 275779 and Shield of the Righteous 53600 placed on bar slots 7/8 from the client (`C_Spell.PickupSpell` +
  `PlaceAction`), read back `GetActionInfo(7)=275779, (8)=53600`.
- Dungeoneer's Training Dummy 87318: `.gm on`, `.npc add 87318`, `.gm off` in Stormwind Trade District (creature guid
  99275116 at -8833.07 622.778 93.93); Andra `.go xyz -8838.07 622.78` (server ground z 93.636, orientation 0, facing it),
  `/target`; read back `UnitName('target')="Dungeoneer's Training Dummy"`, `IsSpellInRange(275779)=true`.
  An earlier spawn in Eversong Woods (guid 99275115) was abandoned: `.go xyz ... 0` there dropped Andra out of the
  Midnight terrain and she fell through the world; `.tele name Andra Stormwind` + `.revive Andra` from the console.
- All casts through `tools/client-testing/cast-sampler.py` (scripts `window.sh`, `others.sh`, `sotr.sh`, `cap.sh`).
  `.cheat cooldown on` / `.cheat casttime on` only for the cap step.

## Results
1. **Window** (`window.sh`, no cheats, Judgment has 2 charges / 4.56 s): sampler `3 landed`, then the server read right
   after the third Judgment: `433671 stackCount 3 remainTime 8652 maxDuration 10000`, and
   ```
   DEBUGSanctification 433671 stack add: caster Andra spell 275779 stacks 1
   DEBUGSanctification 433671 stack add: caster Andra spell 275779 stacks 2
   DEBUGSanctification 433671 stack add: caster Andra spell 275779 stacks 3
   DEBUGSanctification 433671 stack expire: caster Andra stacks 2 age 10005
   DEBUGSanctification 433671 stack expire: caster Andra stacks 1 age 10008
   DEBUGSanctification 433671 stack expire: caster Andra stacks 0 age 9998
   ```
   Over the whole boot: 36 stack adds, 36 expires, every age in 9993..10010 ms.
2. **Only Judgment** (`others.sh`, `sotr.sh`): after each cast the boot's `stack add` / Judgment GO counts were
   Avenger's Shield 3/3, Divine Toll 3/3, Judgment 4/4, Hammer of Light 4/4, Judgment x2 6/6, Blessed Hammer x2 7/7,
   Judgment 8/8, Shield of the Righteous 8/8. Boot total: GO 53600 x1, 31935 x1, 427453 x1, 375576 x1, 204019 x2, no
   stack add for any; `stack add ... spell [0-9]+` = `stack add ... spell 275779` = Judgment GO = 36.
   (Two presses in `others.sh` never reached the server: the third Judgment found no charge after a 1.6 s gap and SotR
   lacked Holy Power, which decays out of combat; `sotr.sh` redid them.)
3. **No empty proc**: `Spell 432977 [EffectIndex: 0] does not have triggered spell` = 0 this boot, with the logger on
   (4109 such lines for other spells, e.g. 406101 Faith's Armor - not this item).
4. **Cap - not proven.** With both cheats, the client still keeps its own ~1 s global cooldown: a press 0.05 s, 0.25 s
   or 0.8 s after the previous Judgment never reached the server (cast 2 missed each time); at a 1.0 s gap 21 of 21
   Judgments landed (~1.3 s apart), and the count plateaued: highest `stack add` stacks **9**, server read afterwards
   `433671 stackCount 8 remainTime 8835`. No line ever shows stacks above 20, but the client cannot reach 20 inside 10 s,
   so the 20-stack cap (oldest replaced, `stack replaced at cap` line) is not exercised. The plateau itself shows each
   stack falling off on its own timer under continuous Judgments.

## Left
- The 20-stack cap needs a faster cast source than the client (cap path is the core's `ModStackAmount` overflow branch).
- Empyrean Hammer damage scaling by 433671 (SpellLabel 3086 modifier) is not part of this item and was not measured.
- 406101 Faith's Armor logs `does not have triggered spell` on this boot (seen, not investigated).
