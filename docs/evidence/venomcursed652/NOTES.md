# item 652 - Venomcursed item procs (slice-venom652, Andra = native paladin 90, Holy)

Test character: the slice's copy of Andra (guid 4, class 2, level 90), wearing Chausses of Unbound Rancor
(271878, bonus `13708`, ilvl 219) and Aqirbane Reliquary (268265, bonus `13987 13668`, ilvl 219), plus the
Holy 12.1 tier set. Casts: `/cast [@player] Flash of Light` (19750) every ~7 s from the client, `.cheat power on`.

## Root cause

root cause: the equip auras (1307906/1317036/1317582, and the siblings 1307923/1307928) have
SPELL_ATTR0_PASSIVE + SPELL_ATTR3_CAN_PROC_FROM_PROCS (wowdb2 `Attributes1=64`, `Attributes4=67108864`; the
wowdb2 `AttributesN` columns are Attr(N-1)), so `Aura::GetProcEffectMask` (SpellAuras.cpp:1849) lets **triggered**
spells through. Every passive the core casts on the player at login/equip/refresh is a triggered
DEAL_HELPFUL_SPELL (typeMask 0x4000) event: the Holy tier set 2pc/4pc (1296656/1296657), the equip auras
themselves (1307906 cast -> attempt on 1317582), Ward of the Uncoiled (1305773, triggered by the passive
1305830), 1292291, 1291885, 448088, 372773. The first of those attempts always succeeds because
`Aura::CalcPPMProcChance` (SpellAuras.cpp:2034) starts from `m_lastProcSuccessTime = now - 120 s`
(SpellAuras.cpp:484): bad-luck factor `1 + (120/30 - 1.5) * 3 = 8.5` x 2 PPM x 10 s / 60 -> clamped 100 %.
So a player who does nothing gets both buffs on every login/equip/passive refresh, and the buffs themselves
(triggered, not passive) are further proc events for the sibling item. No `spell_proc` row exists for any of
these ids (world `spell_proc` empty for them); the proc entry is the DB2-generated one (PPM 125, chance 101,
mask 0x15510). The 0 amounts are the second, independent defect: effect 0 of 1307906 is SPELL_AURA_DUMMY with
TriggerSpell, dispatched to `HandleProcTriggerSpellAuraProc` (SpellAuraEffects.cpp:1493 -> :6362), which casts
the buff with `CastSpellExtraArgs(this)` and no value: the buff's DB2 base points are 0.

Pre-fix diagnostic (temporary `DIAG652` log in `HandleProcTriggerSpellAuraProc` + `GetProcEffectMask`, removed
before the commit), one login, idle:
```
INFO DIAG652 proc aura 1317582 eff 0 procSpell 1296656 triggered 1 typeMask 0x4000 spellType 0x4 phase 0x2 hit 0x1 actor Andra target Andra
INFO DIAG652 proc aura 1307906 eff 0 procSpell 1296657 triggered 1 typeMask 0x4000 spellType 0x4 phase 0x2 hit 0x1 actor Andra target Andra
INFO DIAG652 attempt aura 1317582 procSpell 1296656 chance 100.0 success true
INFO DIAG652 attempt aura 1317582 procSpell 1307906 chance 0.0 success false
INFO DIAG652 attempt aura 1307906 procSpell 1296657 chance 100.0 success true
INFO DIAG652 attempt aura 1307906 procSpell 1305830 chance 0.0 success false
INFO DIAG652 attempt aura 1307906 procSpell 1305773 chance 0.0 success false
```
(18 attempts per login, 9 per aura, every one a passive or passive-triggered spell, none a player action.)

## Mechanism

mechanism: AuraScripts on the equip spells (`spell_item_venomcursed_single_stat` for 1307906/1317036/1307923/
1307928, `spell_item_venomcursed_ascendance` for 1317582; `src/server/scripts/Spells/spell_item.cpp`, bound by
`sql/updates/world/master/2026_10_17_07_world_venomcursed_item_procs.sql`). Why a script and not a core rule:
the census below shows no core-wide discriminator that is both necessary and safe (see `verdict:`), and both
defects are specific to this family (passive + CAN_PROC_FROM_PROCS + PPM, effect 1 = the loss). The script:
- `DoCheckProc`: reject a proc spell that is passive, or triggered with no triggering aura, or triggered by a
  passive aura (covers set bonuses, talent passives, the equip auras, and the sibling Venomcursed buffs, which
  are triggered by the passive equip aura). A rejected event is not a proc attempt, so it does not consume the
  PPM time either. Player casts and spells triggered by a non-passive buff still proc (CAN_PROC_FROM_PROCS kept
  for those).
- `OnEffectProc` effect 0: `PreventDefaultAction`, cast the effect's TriggerSpell with
  `SPELLVALUE_BASE_POINT0 = eff0 amount` (gain) and `SPELLVALUE_BASE_POINT1 = eff1 amount` (loss, negative);
  the amounts are the equip aura's own `CalculateAmount` (ScalingClass -7 at the cast item level).
- Ascendance: buff effects 0-3 = crit / haste / mastery / versatility; one random effect gets the gain, the other
  three get the loss, as the buff tooltip (`$?$W1>0[Critical Strike increased by $w1 ...]?$W2>0[...]`) expects.
- `OnEffectProc` effect 1 (DUMMY, no trigger): `PreventDefaultAction` (otherwise the core logs
  "does not have triggered spell" per proc).
No core file changed, so no other DUMMY+TriggerSpell proc changes behaviour (the diff is spell_item.cpp + one
migration + this evidence dir).

## Counts (acceptance)

counterfactual idle 60s applications: 2 (per login: 1307910 + 1317581, both from passive casts 1296657/1296656; measured on two pre-fix logins, 4 in total; no further application in 90 s idle afterwards)
- below the brief's ">= 3": in the slice the idle source is one guaranteed proc per item per passive
  (re)application (login, equip, set refresh), not a timed loop; the live "almost continuously" is the same
  root cause repeated by every passive re-application plus the sibling-buff chain. Not reproduced as a loop here.
fixed idle 60s applications: 0
fixed casting applications: 15 over 20 casts (legs 1307910: 10, neck 1317581: 5; ~150 s; per-attempt chance logged 26.5 % at ~7 s spacing = ~2.1-2.3 PPM, plus the first-attempt 100 %; the pre-final build run gave 16 over 22 casts)
1307910 amounts: crit +193, haste -32, mastery -32, vers -32
- server: `character_aura_effect` 1307910 eff0 amount 193 / eff1 -32 (eff1 is one MOD_RATING over haste+mastery+vers, misc 1913520128)
- client tooltip (RAW-WINDOWS.md): "Critical Strike increased by 193. Haste, Mastery, and Versatility decreased by 32."
1317581 amounts: chosen stat +161, the other three -27 (e.g. vers +161, crit/haste/mastery -27: character_aura_effect eff0 -27, eff1 -27, eff2 -27, eff3 161)
neck tooltip (DB2 Spell 1317582, $s1/$s2 at ilvl 219 = 161/27): "Your spells and abilities have a chance to increase a random secondary stat by $s1 but reduce your other secondary stats by $s2 for $1317581d."
unequipped applications: 0 (20 casts after `.additem 271878 -1` / `.additem 268265 -1`)

Final-build log lines (`Logger.spells.aura.effect=2,Server` in the slice's conf only):
```
DEBUGVenomcursed: aura 1307906 proc from spell 19750 -> 1307910 gain 193 loss -32
DEBUGVenomcursed: aura 1317582 proc from spell 19750 -> 1317581 gain 161 on effect 3 loss -27
DEBUGVenomcursed: aura 1317582 proc from spell 19750 -> 1317581 gain 161 on effect 0 loss -27
```
`tools/observe/observe slice-venom652 check docs/evidence/venomcursed652/acceptance.check` -> 6 passed, 0 failed.

## dummy pattern:

Core, end to end:
- SPELL_AURA_DUMMY (4) is a proc aura: `isTriggerAura[SPELL_AURA_DUMMY] = true` (SpellMgr.cpp:1733), so a DB2
  proc entry is generated for it, and `AuraEffect::HandleProc` sends DUMMY and PROC_TRIGGER_SPELL to the same
  `HandleProcTriggerSpellAuraProc` (SpellAuraEffects.cpp:1493). With a TriggerSpell the trigger is cast with
  `CastSpellExtraArgs(this)` and **no** value; without one it logs a WARN and does nothing.
- The DUMMY effect's amount is computed like any aura (`AuraEffect::CalculateAmount`, SpellAuraEffects.cpp:797,
  `CalcValue(..., castItemId, castItemLevel)`), so ScalingClass -7 / Coefficient on a DUMMY effect does produce
  the item-level number (193 here) - it just sits on the aura, unused.
- `CastSpellExtraArgs(AuraEffect const*)` (SpellDefines.h:527) only sets TRIGGERED_FULL_MASK and
  `TriggeringAura`; `TriggeringAura` is read in exactly one place (Object.cpp:2265, to carry the cast item) and
  passed to `Spell::prepare` as the triggering aura. Nothing carries a triggering aura's amounts into the
  triggered spell. The only generic "value feeds the trigger" paths are `SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE`
  (`HandleProcTriggerSpellWithValueAuraProc`, BASE_POINT0 = this effect's amount) and the effects
  `SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE` / `TRIGGER_MISSILE_SPELL_WITH_VALUE` (SpellEffects.cpp:713, :779: every
  effect of the triggered spell gets the same value). SPELL_EFFECT_DUMMY (3, `Spell::EffectDummy`,
  SpellEffects.cpp:577) only handles pet auras and otherwise defers to scripts.
- Upstream scripts: 184 AuraScripts in `src/server/scripts/Spells/*.cpp` register `OnEffectProc` on
  SPELL_AURA_DUMMY (regex count); 10 upstream ones (11 with this item's) cast with a base point taken from an
  aura effect amount, e.g. `spell_item_frozen_shadoweave` (spell_item.cpp:1141), `spell_item_necrotic_touch`
  (:1504), `spell_item_swift_hand_justice_dummy` (:2275), `spell_item_shiver_venom_weapon_proc` (:4696),
  `spell_pri_atonement` (spell_priest.cpp:555), `spell_dk_permafrost` (spell_dk.cpp:1091). Each computes its own
  value (a percentage of damage/heal, a single BP0) - none is "copy the sibling DUMMY amounts 1:1".
- DB2 census (`dummy_pattern.py`, output `dummy_pattern.tsv`, client data 12.1.0): 1261 spells have an
  apply-aura DUMMY effect with a TriggerSpell; of those, the ones whose trigger has stat/rating auras
  (MOD_STAT/MOD_RATING/AP/SP/armor/vers/resist) that are all 0 base points and 0 coefficient:

dummy-trigger spells: 32 (items 10, other 22)

  - 5 of the item ones come through ItemBonus type 23 (all three Venomcursed bonus spells + Harsh Tutelage x2).
  - 15 have no valued effect on the source at all (Writ/Devotion enchants 396768..396848, Spore Tender, Rite of
    the Hash'ey x4, Infinite Fury, Relentless Inquisitor): the amount comes from elsewhere (scaling tables /
    scripts), so "copy the DUMMY amount" has nothing to copy.
  - Chaos Bane x5 (355829, 359396..359437): 5 effects, 1 valued, scripted upstream-style behaviour (stacks).
  - Sub-pattern "ScalingClass -7 on >= 2 valued effects": 6 rows (5 items) = Venomcursed x4 + Shadowguard's
    Twisted Harvester 1244007 (3 valued effects -> 1 stat effect: a 1:1 mapping is wrong for it).
  - The exact Venomcursed shape (2 effects, both -7, eff0 TriggerSpell, PPM 125, CAN_PROC_FROM_PROCS, trigger
    with 2 rating effects) matches only 1307906, 1317036, 1307923, 1307928. The neck 1317582 is not even in the
    set (its effect 0 is PROC_TRIGGER_SPELL, and its 4-effect buff needs the random split).
  - Existing `spell_script_names` on the 32: none before this item (the two rows now present are this item's).

verdict: script-only - no discriminator covers more than the Venomcursed family without being wrong or
unproven for a member (Iron Fists 272804 / Scent of Blood 277679 map 1 valued effect to 1 stat effect but their
tooltips were not checked, Harsh Tutelage mixes -9/-1 scaling, Shadowguard's has 3 sources for 1 target, 15 have
nothing to copy). The sub-pattern discriminator that
is exact - `ScalingClass -7` on effects 0 and 1, effect-count 2 -> 2, PPM proc options - selects only the four
Venomcursed single-stat spells, so they share one script instead of a core rule.

Follow-up proposal (not done here): Iron Fists 272804, Scent of Blood 277679, Shadowguard's Twisted Harvester 1244007 -> 1246543 and Astalor's Anguish
Agitator 1272690 -> 1272698 / Harsh Tutelage 358569/358571 look like the same "amount lives on the item aura"
defect and each needs its own small script after reading its tooltip.

## Not done / left

- The idle loop as a timed repetition (>= 3 in 60 s) was not reproduced in the slice: only 1 per item per
  passive (re)application. The fix removes every source seen (passive and passive-triggered spells).
- 1307923/1307928 (Mastery/Haste variants) and 1317036 are bound to the same script but were not equipped in
  game (no item on Andra); the code path is the 1307906 one.
- The live check is the vplan (human: Andra's own client).
