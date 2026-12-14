Item 1716 Devourer, third round against Zalam (raid finder Nek'zali 3470, reference Qd8PDF6ZC7MtLWXG#22, 192.0 s,
Zalam 288.7 k/s). Slice i1716dr3 on acdff589aa (the bots tip with rounds 1 and 2). Staging: ../devourer-dr/zalam.stage,
one copy per `--suffix`; Bot.Stage.SkipFinderItemLevel = 1; Logger.spells.dmgcalc=1,Server in the slice's
worldserver.conf (the DmgDone / DmgTaken lines). Scripts: ../devourer-dr/scripts/compare.py.

Builds and copies:
- before: acdff589aa, ba = encounter 1 (181.7 s), bb = encounter 2 (184.5 s).
- after1: 23e679058a (Hungering Slash -> Reaper's Toll at form entry), ca/cb/cc = encounters 3-5.
- after2: f62601d438 (+ out-of-form Voidblade kept for the entry), da/db/dc = encounters 6-8.
- final: e9d567962c (+ the entry row does not press the held Hungering Slash), ea/eb/ec = 9-11, fa/fb/fc = 12-14.

Lead 3, Reaper's Toll count (Zalam 18 casts from 15 charge grants):
- wcl-ref events --ability 1245523,1239525,1217607: at every form entry (15.7, 87.5, 161.2 s) the log has, at the same
  timestamp, removebuff 1239525 Hungering Slash (applied by the entry Voidblade at 14.1 / 87.0 / 159.6) and applybuff
  1245523 Reaper's Toll, then a Reaper's Toll cast 3.7-4.2 s later. 15 grants from Pierce the Veil / Predator's Wake
  + 3 form-entry conversions = 18.
- DB2 has no spell effect that triggers 1245523 (SpellEffect EffectTriggerSpell=1245523: 0 rows); the conversion is
  scripted: spell_dh_void_metamorphosis_buff::HandleApply removes 1239525 and casts 1245523 when the form begins.
- Ours before: Reaper's Toll 1245523 sources were only spell:1245483 (Pierce the Veil) and spell:1259431 (Predator's Wake).
- after1 converted 1 of 12 entries (Server.log "enters Void Metamorphosis with Hungering Slash"): the generic Voidblade
  row (step 6) spent the charge out of the form (timeline enc 4: Voidblade 2.5 s, form ~12.5 s), so at the entry
  Voidblade was recharging and the slash had expired; Zalam casts Voidblade only at the three entries.
- after2 (step 6 only in the form) converted 3 of 15: the entry row pressed the button again within 5 yd, which is then
  Hungering Slash 1239123 (encounter_aura 1239123: 2-3 casts per pull), spending 1239525 before the form.
- final (entry row only while 1239525 is down): 1245523 sources spell:1217607 = 2, 3, 2 in encounters 9-11, grants
  12-15 per pull (Zalam 18); Reaper's Toll casts 10-13 (Zalam 18).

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

Lead 1, per hit (dmgcalc DmgDone / DmgTaken lines, final copies; retail per-event amounts from wcl-ref events):
- Non-crit per hit on Nek'zali, ours (DmgDone post x mean DmgTaken takenMod) against the reference's non-crit cluster:
  Consume 473662 65.5k x 1.0 vs 59.6-87.0k (mean ~75k) = 0.9; Devour 1217610 71.6k x 1.16 = 83k vs 73-137k = 0.8;
  Void Ray in the form 1214595 8.9k x 1.16 = 10.3k vs 12.2-14.0k = 0.75; The Hunt 1246169 in the form 104-145k x
  1.0-1.24 vs 161-274k = 0.7.
- Crit: the reference's crit share is 11/24 Consume, 10/23 Devour, 6/21 Void Ray sample, 6/19 Hungering Slash, 4/9 The
  Hunt; ours 30-47% on Consume/Devour, 28% Void Ray. Crit/non-crit amount ratio in the reference: Void Ray 2.54, Consume
  ~2.45, Devour ~2.5, The Hunt ~2.9, Hungering Slash ~3.9. `bots dmgmods Zalamba 1214595`: Calamitous 1242495
  CritDamageAndHealing +40% on Void Ray; spell crit 26.35% out of combat (rating 833 = gear 681 + Flask 152, 46 per %).
- Devourer's Bite 1241532 (12%, 4 max, 10 s): ours on the boss mean takenMod 1.12-1.19 for in-form spells (max 1.24, 2
  stacks). SimulationCraft midnight (research 20261214T150352Z, WebFetch extraction, not verbatim) triggers it on
  voidblade_damage_t and the_hunt_damage_t impact (primary target), as ours does (spell_proc 1240201 masks match
  1245414, 1246169); the stacks follow the Voidblade/The Hunt hit count (ours 9 + 5-6, Zalam 11 + 9).
- No modifier found missing in this round; the open lead is the build: the DB2 coefficients (The Hunt 1246169 6.6, Reap
  6.0156, Cull 7.736; hotfixes.spell_effect has only Void Ray 1214595 0.2835) may predate the reference log's build.

Result (compare.py total of the listed abilities, k/s; Zalam 277.0 listed / 288.7 total; telemetry dps column; ratio of
288.7):

| build | copy | enc | kill s | deaths | k/s (telemetry) | ratio | Reaper's Toll casts | 1245523 from the form |
|---|---|---|---|---|---|---|---|---|
| before acdff589aa | ba | 1 | 181.7 | 0 | 191.7 | 0.66 | 10 | 0 |
| before acdff589aa | bb | 2 | 184.5 | 0 | 203.0 | 0.70 | 11 | 0 |
| after1 23e679058a | ca | 3 | 216.4 | 1 | 183.6 | 0.64 | 11 | 0 |
| after1 23e679058a | cb | 4 | 190.4 | 0 | 198.1 | 0.69 | 9 | 0 |
| after1 23e679058a | cc | 5 | 200.9 | 1 | 181.6 | 0.63 | 10 | 1 |
| after2 f62601d438 | da | 6 | 198.0 | 0 | 162.3 | 0.56 | 10 | 0 |
| after2 f62601d438 | db | 7 | 194.6 | 0 | 174.1 | 0.60 | 11 | 1 |
| after2 f62601d438 | dc | 8 | 189.6 | 0 | 177.3 | 0.61 | 10 | 1 |
| final e9d567962c | eb | 9 | 192.4 | 0 | 192.5 | 0.67 | 13 | 2 |
| final e9d567962c | ea | 10 | 182.9 | 0 | 186.4 | 0.65 | 12 | 3 |
| final e9d567962c | ec | 11 | 188.7 | 0 | 164.3 | 0.57 | 10 | 2 |
| final e9d567962c | fa | 12 | 192.6 | 0 | 171.5 | 0.59 | 13 | 2 |
| final e9d567962c | fb | 13 | 194.2 | 0 | 190.2 | 0.66 | 15 | 3 |
| final e9d567962c | fc | 14 | 183.0 | 0 | 208.8 | 0.72 | 10 | 3 |

Pooled: before (2 copies) median 197.4 k/s (0.68), worst 191.7 (0.66); final build (6 copies) median 188.3 k/s (0.65),
worst 164.3 (0.57); round 2's final build median 183.0 (0.63). The change in total is inside the copy-to-copy spread.
Reaper's Toll grants per pull 12-17 on the final build (before 11), casts 10-15 (median 12.5; Zalam 18). In-band,
25-player, 0-death kills on the final build: encounters 9 (192.4 s), 12 (192.6 s), 13 (194.2 s) (final-check.txt).
Zalam-level parity is not reached: the total is 0.57-0.72 of Zalam.
