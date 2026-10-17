# Item 471 P1 - Recuperate rung (slice-recuperate471)
Raw logs: stacks/evidence-archive-2026-10-16/Bots-A471.log, Bots-B471.log (RAW-WINDOWS.md there).

## Done
- `resting` gate: BotRotationMgr.cpp (G_Resting enum, GATES[], evaluator) -> `BotQuestMgr::IsResting` (rest gate ran in the last 750 ms).
- Removed the `diag(4, "out of combat (every step requires it)")` line (grep count 0).
- Rest-end INFO line: `BotQuestMgr::CheckRestEnd` (called at the top of `UpdateBot`), State.Rest* fields; opened at the rest gate (~BotQuestMgr.cpp "resting before opening the fight").
- Migration `2026_10_16_04_characters_bot_rotation_shared_recovery.sql` = rows471.sql verbatim (94 rows). check: verdict ok. DB after B: 91 ladders contain `cast 1231411 self`.
- dslcheck --check-engine against the slice engine: "the declared vocabulary agrees" (no `declared only`; the tool prints no literal "0 disagreement(s)" line).
- Ladder diff vs slice DB (94 rows): 91 differ only by the include block; 3 unchanged (0_any rows, 100012). ONE extra: native 1468 preservation also changes two rungs (Echo / Emerald Blossom gain `power(19) >= 2/3`, item 515 content already in the held worktree's DSL, not in the slice DB). Verbatim file applied, so it ships with this landing.
- knows(1231411) is TRUE: casts verified in window B (`rotation cast verified: spell 1231411 landed on 'Marvin' ... aura applied`), no character_spell row. One cast REFUSED: `unmapped result (26) from Spell::CheckCast` (ladder line 17), left for P2.

## A/B (Marvin warrior L19 + Rilly mage L18, Blasted Lands guide, steps 115/96, same start; ~12 min each; Rayna/Derek first tried: no rests)
| | A rests | A rest ms | B rests | B rest ms |
|---|---|---|---|---|
| Marvin | 6 | 3012,3765,3268,3284,7081,4015 (median 3.5 s) | 2 | 3273, 2012 |
| Rilly | 0 | - | 0 | - |
Deaths Marvin A 6 / B 2; Rilly 0/0 (Rilly is `[stuck]` at step 96 in both windows: never fights).
- Every rest ended `end combat` (a mob arrives during the hold) except one in B (`health reached the line`); `recuperate yes` = 0 in both windows, because the rests are 2-7 s and the cast came after / in other situations. B casts: 5 log lines for 1231411 (4 verified, 1 refused). Not classified mounted/unmounted: no mounted state is logged at the cast; counts of inside/outside rest not measured (time).
- Acceptance NOT met: B median ratio not computable for Rilly; Marvin B 2 rests; no `recuperate yes`; no cast line for Rilly.

## Left
- A mage that actually fights (Rilly is stuck; pick another pair or fix the stuck step), longer windows, log mounted+resting on the cast, classify casts, ladder line 17 refusal (result 26), Rest ends mostly by combat so Recuperate (10 s) rarely completes in a rest.
- Marvin's first A health was 415 (snapshot mid-fight), not full.
