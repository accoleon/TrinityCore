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
469780 has SPELL_ATTR3_CAN_PROC_FROM_PROCS, so the triggered-proc gate does not apply to it. The race steed spell (221883 for a human) that
spell_pal_divine_steed casts triggered from 190784's OnCast procs first, and ProcCategoryRecovery 300 ms covers the same Divine Steed's own 190784
event. The script accepts 190784 and the race steed ids; one proc line per cast, logged with proc spell 221883. Other spells give no line.
(A script that rejected 221883 produced no line at all for that cast; why 190784's own event gave none was not traced further.)

## Core bug found and fixed
`SpellHistory::ModifyCoooldowns` did not advance its iterator after `ModifySpellCooldown` unless the entry was erased, so it re-applied the
modifier to the same entry until the cooldown ended (Sprint 38978 -> 0 in 13 lines instead of -3000 ms once). Fixed in SpellHistory.h (step past a
modified entry). Its other callers (SpellEffects.cpp 6293/6312) get the same fix.

## Staging (final run)
Andra (human Retribution, level 90, knows 469780) at (-11131.5, 552, 51) map 0. Bots cast their own abilities with `.bots cast <bot> <spell> self`
(result 0): Wgmage Blink 1953 (category 1446), Phillip Sprint 2983, Kevyn Aspect of the Cheetah 186257. Divine Steed 190784 from the client
(`cast-sample`, bar slot 1). Fanley, Elrond and Waylen answered `.bots cast` with result 88 (not castable) and Korban's Angelic Feather 121536
(result 0) left no cooldown the script counts, so they were ready/rejected.

## Results (log lines in lead_the_charge_lines.txt, `lead_the_charge.check` 14 passed)
- A (first proc of the archived boot): `candidates 3 [Kevyn(5.8yd,group) Phillip(9.2yd,group) Wgmage(3.6yd,non-group) ] ... chosen 3`:
  Kevyn Aspect of the Cheetah 186257 84342 -> 81343 ms, Phillip Sprint 2983 111277 -> 108278 ms, Wgmage Blink charge category 1446
  recovery 7733 -> 4733 ms (-3000 each, +-1 ms read timing). Elrond (party, 30 yd) is not listed.
- G: Fanley (party, 4.0 yd, nothing on cooldown) rejected `no movement cooldown`; Phillip (9.2 yd, Sprint on cooldown) chosen.
- E: `candidates 3 [Kevyn(5.8yd,group) Phillip(9.2yd,group) Wgmage(3.6yd,non-group)]`: the non-group Wgmage, the closest, is ordered last.
  Only 3 valid candidates were reachable, so the cut at 4 was not exercised.
- F: not in a group: `candidates 3 [Wgmage(3.6yd,non-group) Kevyn(5.8yd,non-group) Phillip(9.2yd,non-group)]` nearest first, all three chosen with -3000 ms.
- B: 12 non-Divine-Steed casts (Judgment x2, Flash of Light x3, Consecration x2, Blessing of Freedom, Cleanse Toxins, Hand of Reckoning,
  Hammer of Justice, Rebuke), zero proc lines.
- C: run speed 7.49 (1.07 x base), 469780 is a passive with no listable aura; the +3% is not separated from other speed bonuses.
- D: no `nospell` or DBErrors line for 469780.
