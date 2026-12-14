Item 1716, Devourer round 4 against the representative raid finder Nek'zali (3470) player aZvACfgMB32thFwY#7, actor 197
(190.8 k/s, item level 327, Void-Scarred, 173.2 s kill). Slice i1716dr4: before build cb36ed4458 (bots tip), final build
40f4985bc9. bots.conf: Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1. Staging: cx.stage / cy.stage (from
slice/i1716dvr, the Qd8PDF6ZC7MtLWXG#22 roster with the player on the Devourer seat), one copy per `--suffix`
(cx-d/f/h/j, cy-e/g/i/k for the final build). Stored reference: nekzali-the-soulcoiler-aZvACfgMB32thFwY-7.{json,txt,stage}.
Telemetry per copy: before-encN-*.txt / after-encN-*.txt = `telemetry i1716dr4 encounter N --ref <json> --players --stage <copy>.stage`.
wcl-ref events on the slice-stored reference: scripts/wcl-ref-slice-store.py (wcl-ref with REF_DIR pointed at a copy named
3470-raid-finder-nekzali-the-soulcoiler-aZvACfgMB32thFwY-7.json).

Gap causes:
- Reap per cast (reap-souls.txt). Souls per Reap: reference 4.5 mean (0-9; 9 with Moment of Craving), ours 4.6 (0-11).
  Non-crit Reap = base x (1 + 0.08 x souls) (Soulshaper 1238739 EffectBasePoints 8): reference base ~105k (2 souls 122k,
  5 souls 140k, 9 souls 184k), ours ~100k (1 soul 110k, 3 129.6k, 7 162k). Crit x2.8 both (Calamitous 1242495 +40% crit
  damage; `bots dmgmods Zalamcx 1225823`: CritDamageAndHealing pct 1.4); reference crits 2.7-2.9x the non-crit line.
  The per-cast gap is the crit share: reference 8 of 20 Reap hits; ours 31 of 101 (encounter_spell crits/hits, 7 pulls).
  Over Consume + Devour + Cull + Reap the reference crits 24 of 79 (30%), ours ~30%: no missing crit source, the
  reference's Reap share is a high draw. Reap count follows the time out of the form (reference 21 in ~92 s out of the
  form over 2 windows; ours 15-19 in ~80 s over 3 windows).
- The Hunt. The reference casts it 16.8 s into the pull and enters the form at 17.1 s (wcl-ref events 1246167,1217607),
  and once more at 146.1 s, 2.3 s after the form ended on a Collapsing Star (143.8) whose Predator's Wake reset was not
  spent. Ours before: the form on the trash, Predator's Wake 25.6 s before the pull (shared category 2427, 90 s), so no
  The Hunt at the first entry (encounter 1: The Hunt only at 156.9 s). Fix: the entry rows and the form wait for
  `boss_fight` inside an instance; the final build casts The Hunt at 11-17 s in every copy (after-encounters 4-7 timeline).
  The second cast is not reached: ours spends every reset on an in-form Predator's Wake (encounter 4: Collapsing Star
  155.1 > Predator's Wake 155.1); casts Hunt + Predator's Wake per pull equal the reference's (7).
- Void Metamorphosis stall. Before copy cx (encounter 1) stood 15 s (95.7-112.5 s) in the form at 87-95 yd from an Echo
  of Jawae: melee posture (`melee_while_aura`), one chase leg (Travel.steer.leg caller chase, 97.3 s) and no movement
  until the form ended and the ranged stand walked it in. slice i1716dvr shows the same 9.9-10.3 s gap at 93-99 s in its
  copies. BotSteer::SteerBeyondHorizon hands a target beyond STEER_HORIZON_YD (80) to BotSteer::MoveTo, whose same-target
  branch keeps the steering state while the target stays within 30 yd; why the leg never ran is not traced. Fix:
  StrategyRangedPosture answers melee for `melee_while_aura` only while the victim is within 40 yd. Final build: no gap
  over 7.5 s; the 4.5-7.5 s gaps left at 67-97 s are ranged stand walks between Echoes of Jawae on opposite sides of the
  room (encounter 7: Echo at 74-90 yd, ranged_stand moves).
- Collapsing Star 4-6 against 6 and Cull 13-17 against 18 follow the form windows; Collapsing Star per cast 0.8-1.0.

Result (Devourer k/s, `telemetry --players` damage column; ratio of 190.8):
| build | copy | enc | kill s | deaths | k/s | ratio | Hunt casts | Collapsing Star | Cull | Reap |
| before cb36ed4458 | cx | 1 | 179.5 | 0 | 135.1 | 0.71 | 1 | 4 | 12 | 17 |
| before cb36ed4458 | cy | 2 | 177.6 | 0 | 146.5 | 0.77 | 0 | 5 | 16 | 17 |
| final 40f4985bc9 | cx-d | 4 | 169.4 | 0 | 155.2 | 0.81 | 1 | 6 | 13 | 17 |
| final 40f4985bc9 | cy-e | 5 | 170.5 | 0 | 153.8 | 0.81 | 1 | 5 | 15 | 17 |
| final 40f4985bc9 | cx-f | 6 | 179.4 | 0 | 156.3 | 0.82 | 1 | 6 | 17 | 16 |
| final 40f4985bc9 | cy-g | 7 | 181.5 | 0 | 136.2 | 0.71 | 1 | 5 | 14 | 18 |
| final 40f4985bc9 | cx-h | 11 | 174.2 | 2 (Horbroumcxh, Flodimcxh) | 153.7 | 0.81 | 1 | 6 | 14 | 19 |
| final 40f4985bc9 | cy-i | 12 | 173.8 | 0 | 151.0 | 0.79 | 1 | 5 | 15 | 17 |
| final 40f4985bc9 | cy-k | 13 | 162.6 | 0 | 142.4 | 0.75 | 1 | 4 | 15 | 15 |
| final 40f4985bc9 | cx-j | 14 | 182.8 | 0 | 144.9 | 0.76 | 0 | 5 | 13 | 18 |
Pooled final build (8 copies): median 152.4 k/s (0.80), worst 136.2 (0.71); 4 of 8 at 0.8 or above. Before (2 copies)
0.71 / 0.77; slice i1716dvr on 1d49969899 measured 0.78-0.86 (median 0.795) on the same rosters. The change is inside
the copy-to-copy spread; the target (every copy 0.8-1.25) is not met.
Encounter 3 is the before cx roster re-entering its instance after the restart (The Twin Fangs, interrupted; not used).
