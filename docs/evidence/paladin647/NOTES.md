# Item 647 - Lead the Charge 469780 (Paladin class talent)

Slice `slice-paladin647`. Andra (guid 4, human Retribution, level 90) already knows 469780 (`IsPlayerSpell(469780)` true), in a party with
Phillip (rogue), Waylen (mage), Fanley (paladin), Elrond (demon hunter, 30 yd away, in the party); Wgmage (mage) in range, not in the party.
Everything is staged at (-11131.5, 552, 51) map 0.

## Change
- `sql/updates/world/master/2026_11_13_04_world_pal_lead_the_charge.sql`: spell_proc 469780 (family 10, mask1 16, rest 0) + spell_script_names.
- `spell_pal_lead_the_charge` (spell_paladin.cpp): candidates = players within eff2 yd (GetPlayerListInGrid), not the paladin, alive,
  same map, IsValidAssistTarget, with a running label-1381 cooldown or a recovering charge in the 11 listed categories (else logged as
  "no movement cooldown"); the paladin's raid first (IsInSameRaidWith), nearest first; first eff0 amount; per target ModifyCoooldowns(label 1381)
  and ModifyChargeRecoveryTime for each category, by eff1 amount. One debug line per proc and per changed cooldown/charge.
- `SpellHistory::GetChargeRecoveryRemaining` and `HasCooldownMatching` (read accessors).

## Finding: which spell procs
The aura (ProcCategoryRecovery 300 ms, and the proc cooldown also starts when a proc check fails) procs first on the race steed spell
(221883 for a human) that spell_pal_divine_steed casts triggered from 190784's OnCast, before 190784's own cast proc. That triggered cast is
NOT blocked by the triggered gate in Aura::GetProcEffectMask, and with 221883 rejected in the script 190784 never proc'd (the cooldown from
the failed check swallowed it). The script therefore accepts 190784 and the race steed spell ids; exactly one proc line per cast, logged with
proc spell 221883. Other spells (Judgment, Flash of Light, Consecration, Blessing of Freedom, Cleanse Toxins, Hand of Reckoning, Hammer of
Justice, Rebuke, ...) produce no line.

## Results
See `lead_the_charge.check` (8 passed). Divine Steed cast from the client (cast-sample): one line, `candidates 0`, all four in-range members
rejected with "no movement cooldown" (correct: nothing was on cooldown).

## Not done (blocker)
The allies' cooldowns could not be started: `.cast target <spell>` (cs_cast.cpp HandleCastTargetCommad) works on a selected *creature* with a
victim only (`getSelectedCreature`), so it cannot make a bot player cast Blink/Sprint. Acceptance A (3000 ms drops), E, F, G with real
cooldowns, and the 12-yd far-member case with cooldown are therefore unverified. `.bots cast` exists but is not in the staging list.
