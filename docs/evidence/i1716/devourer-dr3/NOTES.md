Item 1716 Devourer, third round against Zalam (raid finder Nek'zali 3470, reference Qd8PDF6ZC7MtLWXG#22, 192.0 s,
Zalam 288.7 k/s). Slice i1716dr3 on acdff589aa (the bots tip with rounds 1 and 2). Staging: ../devourer-dr/zalam.stage,
one copy per `--suffix`; Bot.Stage.SkipFinderItemLevel = 1; Logger.spells.dmgcalc=1,Server in the slice's
worldserver.conf (the DmgDone / DmgTaken lines). Scripts: ../devourer-dr/scripts/compare.py.

Builds and copies:
- before: acdff589aa, ba = encounter 1 (181.7 s), bb = encounter 2 (184.5 s).
- after: 23e679058a (Hungering Slash -> Reaper's Toll at form entry), ca/cb/cc (after-*.txt).

Lead 3, Reaper's Toll count (Zalam 18 casts from 15 charge grants):
- wcl-ref events --ability 1245523,1239525,1217607: at every form entry (15.7, 87.5, 161.2 s) the log has, at the same
  timestamp, removebuff 1239525 Hungering Slash (applied by the entry Voidblade at 14.1 / 87.0 / 159.6) and applybuff
  1245523 Reaper's Toll, then a Reaper's Toll cast 3.7-4.2 s later. 15 grants from Pierce the Veil / Predator's Wake
  + 3 form-entry conversions = 18.
- DB2 has no spell effect that triggers 1245523 (SpellEffect EffectTriggerSpell=1245523: 0 rows); the conversion is
  scripted: spell_dh_void_metamorphosis_buff::HandleApply removes 1239525 and casts 1245523 when the form begins.
- Ours before: Reaper's Toll 1245523 sources were only spell:1245483 (Pierce the Veil) and spell:1259431 (Predator's Wake).

Lead 2, SpellProcsPerMinute.Flags 1 on Twisted Horror's Tendril (137: BaseProcRate 20, Flags 1):
- No primary source gives Flags a meaning (research run 20261214T144244Z: wowdev.wiki lists the field without values;
  TrinityCore master and SimulationCraft's dbc_extract3 generator read only BaseProcRate and the SpellProcsPerMinuteMod
  rows; SimulationCraft's RPPM_HASTE comes from a mod row of Type 1, and 137's only mod row 394 is Type 4 with Coeff 0).
  85 SpellProcsPerMinute rows carry Flags 1 (e.g. 102, 125, 444, 137). Not implemented.
- The reference does not point at haste either: Devastating Power 1310414 applications per player (applybuff +
  applybuffstack) are 116 (Devourer, haste rating 1161), 118 (Beast Mastery #296, haste 357), 105, 100, 97. Splitting
  the 3-stack first-strike clusters (3+ applications within 0.7 s; 1310446) out: 4-9 clusters per player and a base
  25.6-29.4 per minute for every player regardless of haste rating. Ours (encounter_aura sources, round 2 encounter 7):
  1310404 procs 61 in 187.6 s = 19.6/min (the BLP simulation of a 20 RPPM aura gives 22.4/min), 1310446 3 clusters
  (Devourer) and 5-6 (Hunter, Death Knight).
- Zalam's Devastating Power rate is higher in the form (42.2/min over 116.6 s) than out (27.1/min over 75.4 s).

Lead 4, The Hunt at the pull: the reference starts on the boss (first event 0.0 s Consume on Nek'zali; The Hunt cast
15.4 s at the first entry). The log does not show the trash before the pull, so it cannot show whether Zalam held The
Hunt there; no guide read in this round. No rule added.
