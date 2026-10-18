# item 663 - Divine Resonance (386730) only from Divine Toll

Fix: `sql/updates/world/master/2026_10_17_08_world_pal_divine_resonance.sql` - `spell_proc` row 386732 (the hidden proc aura of
talent 386738): family 10, **SpellFamilyMask2 0x10000000** (DB2 `SpellClassMask3` = array index 2; wowdb2 names the array
Mask1..4 = SpellFamilyMask0..3), SpellPhaseMask 2 (hit), rest 0 = DB2 defaults (3000 ms ProcCategoryRecovery -> one proc per
Divine Toll). No C++. Applied through the real updater (`updates` row read back), no startup warning for 386732.
Trap: SpellFamilyMask3 0x10000000 (tried first by mistake) matches nothing - Divine Toll then never procs either.

## Staging notes (what cost time)
- Andra in this slice template is Holy (primarySpecialization 65), a *client* spec switch (`C_SpecializationInfo.SetSpecialization`)
  did nothing. `bots login Andra` + `bots spec Andra protection` (+ `bots goal Andra none`) works; the Prot loadout 1789947025 has 386738.
- Aura reader: `bots cast Andra 99999999` (unknown id, result 128) prints Andra's owned auras. Do NOT read with a paladin spell
  (`bots cast Andra 465` itself procs 386732 on the unfixed build). `bots cast <bot> <spell> self 100` stages (resets ALL cooldowns), and the
  Prot rotation then fires Divine Toll by itself, polluting a per-cast poll - cast without the stage args.
- Divine Toll is TARGET_UNIT_TARGET_ENEMY: `bots cast` (player targets only) cannot cast it; the bot rotation does (golem fight:
  `bots summon Andra 36 1 0.1`, `bots goal Andra leveling`).

## Evidence (temporary instrumentation: TC_LOG_ERROR in AuraEffect::HandleProcTriggerSpellAuraProc for 386732, reverted before commit)
`dbg-events.txt` = event spell of every 386732 proc. Fixed build: every event is `375576` (family 10, flags 8000000 4000 10000002 0,
10x 7 events across 2 probes + fights incl. Judgment 275779, Blessed Hammer 204019, SotR 53600, Avenger's Shield 31935, Consecration
26573, Devotion Aura 465, Freedom 1044, WoG 85673 casts). Counterfactual (row deleted + `reload spell_proc` = DB2 default): events
26573, 31935, 378412, 81297 (Consecration/AS/...) also proc it and `bots cast Andra 99999999` reads 386730 present even right after the control cast.
Fixed no-stage probe (`probe.sh`): 204019/465/26573/1044/85673 -> `before=absent after=absent` (3 runs, 1 outlier when Divine Toll was fired by the rotation);
golem fights (rotation casts SotR 53600, AS 31935, Judgment 275779 x2): 386730 absent in a 22-25 s poll both times.
Acceptance `paladin663.check`: 4 passed. `wow-sql-migration check --json`: no blockers.

## Left / not proven
- Divine Toll applying 386730 on the clean (uninstrumented) binary was shown only through the instrumented run (event 375576 -> aura present) -
  a client cast of Divine Toll on a training dummy showed no 386730 under the *wrong* mask only. No 386731 pulse log line was captured
  (no log site for the periodic trigger; the human verifies by watching the buff pulse).
- Retail comparison belongs to the human (vplan step 3).
