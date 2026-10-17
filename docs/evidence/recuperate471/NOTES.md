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

## Run 3 (staged) - PARTIAL: tooling done, rest-gate staging NOT achieved
Raw: stacks/evidence-archive-2026-10-17/docs/evidence/recuperate471/Bots-run3.log (md5 a3827f72..., RAW-WINDOWS.md row).
Done:
- `git rebase bots` ok (`merge-base --is-ancestor bots HEAD` -> 0). Migration renamed (own commit) to `2026_10_17_01_characters_bot_rotation_shared_recovery.sql`; `wow-sql-migration check` -> verdict ok (warns orphan: the slice DB had the old _05 name applied; harmless).
- `.bots summon <bot> <entry> [hpPct=50] [dmgMult] [passive]` (BotCommands.cpp `HandleBotsSummonCommand`, `SummonWatch`; RBAC 1022 `RBAC_PERM_COMMAND_BOTS_SUMMON`; auth migration `2026_10_17_01_auth_bots_summon_command.sql`, applied: rbac_permissions 1022 present). Despawn is a 250 ms event on the bot's m_Events; reasons hp|timeout|died|killed. Summon HP x20 so the bot cannot kill it. Lines go to **Bots.log** (logger `bots`), not Server.log. `passive` = pacified (REACT_PASSIVE) copy 8 yd away, 120 s.
- Cast log now prints `result success` for SPELL_CAST_OK (was SPELL_CAST_OK; brief/vplan grep "result success").
Measured (Bots.log of the last boot): `summon despawned: hp .* reason hp` = 4 (Etash 24-48 %, Ashmane Boar 5992, dmgMult 4); recuperate cast lines 2, both `result success, mounted 0, resting 0` (Denastrian hp 75 and 26, Etash earlier hp 51); `rest ended` 0; `unmapped result (26)` 0; Server.log ASSERT/Crash 0.
Why the staging failed (the finding):
- The rest gate (`resting before opening the fight`, BotQuestMgr.cpp ~9283-9310) only opens in EngageObjectiveCreature: the bot must be out of combat, hp < EngageHealthPct (80) AND have picked a *current-step objective creature*. A hurt bot on a route does NOT rest; it walks on / fights other mobs. Summoning a hostile boar only hurts it. So "hurt + empty spot" never produces `rest ended` / `resting 1`.
- Marvin (26) was in Ohn'ahran step 265 (`use`), Rilly stuck at step 96; neither is on a kill step. Switched to Etash (priest L23, Blasted Lands step 45 -> 49, quest 25706) and Denastrian (warrior L14, Jade Forest step 140, quest 29943). Etash: kill steps with objective entries 41422/41423/41404 (quest_objectives); `passive` copy of 41422 / 41404 summoned after each despawn: bot did not rest (step had moved on to 49 / other mobs in combat). Denastrian: teleport to the quest POI (z 0) -> boar evaded, hp 100 % timeout x3.
- No `resting before` DiagStep line exists in Bots.log or Server.log (diag level), so the gate cannot be read directly; only `rest ended` (INFO) proves it.
Left (P1 acceptance still open): drive the gate deterministically. Options: (a) a `.bots` verb/test hook that sets State.Rest* / forces the engage gate for the bot's current step target; (b) stage next to a *live spawn of the bot's current step objective*, read from `bot_guide_step` + `character_bot_route` right before each fight (the step changes after every kill), summon boar, wait for despawn, and let the real spawn be the target (no passive copy); (c) or lower nothing - just wait organically on the live vplan (rest-end + `recuperate yes` >= 1). Controls (a)(b)(c) not run.

## Run 4 (daring bypass)
BotQuestMgr.cpp EngageObjectiveCreature: daring's RecoverLine is used only when `!bot->HasSpell(1231411)`
(const BOT_SPELL_RECUPERATE_KNOWN); otherwise the fixed Bot.Questing.EngageHealthPct. New state.RestLineDaring
(BotQuestMgr.h) feeds `, line src {fixed|daring}` appended to the `rest ended:` line (CheckRestEnd).
Smoke only: build + boot clean, no ASSERT/Crash. Gate proof is live vplan step 6.

## Run 5 (rest before walk-in) - slice-restgate471
Code (BotQuestMgr.cpp/.h only): rest gate moved before the `BOT_APPROACH_RANGE` branch in `EngageObjectiveCreature` (stops movement,
clears HasMoveTarget/ApproachTarget while holding); `rest ended:` gains `exit`, `aura end`, `rest id n/seg`, `opened by`;
both `attacking` lines gain `, bot hp N%`. Exit labels set in UpdateBot early returns (assist hold/travel/hazard/casting/step action) and approach.
Found while staging: the early `UNIT_STATE_CASTING` return in UpdateBot precedes the engage call, so the Recuperate cast itself
made the gate stale after 750 ms (first staged rest: `end gate released ... exit casting, aura end up`). Fix: that return refreshes
`RestHeldMs` while the rest is active and hp < line.
Staging: only Trailbot (warrior 40, Feralas step 10 kill Northspring Harpy 5362) was on a kill step; the `bot_guide_step` join returns duplicate
rows per step_order (several sources), so the query's first hit was NOT the real step - read Bots.log `step N (kill)` instead. Bot first
had to walk the guide's talk/objective steps (steps 4-9) before reaching step 10.
Results (see run5-staged-excerpt.txt): far rests (103 yd, 121 yd away) both `end health reached the line`, `exit -`, rest id n/1, recuperate success resting 1.
No true <20 yd "near" fight, no second bot, and the 90 s control was not clean (bot kept fighting harpies and hurt itself: 3 rest/recuperate lines) - left.
The one `gate released` in the log is the pre-fix (exit casting) rest. `opened by` on a combat end not observed.

## Run 6 (no code change)
- Only two bots on the slice, both warriors (Trailbot 40 Feralas, Furybot 43 Storm Peaks step 559 "not a kill objective"): **no second class staged**; second-class proof is still open.
- Control (Trailbot, teleport -3112 2770 75, no summon): teleport -> next `attacking` showed `bot hp 100%`, no `rest ended:` between them. The bot was mid-fight (87%) when the teleport hit, so the window is not perfectly clean; unstaged organic rests at the spawn also appeared (rest id 1/1, 2/1, `health reached the line`, then attacking at 100%).
- Near: teleport -3100 2770 75 (~8 yd from harpy spawn 370104 at -3107.3 2774.7) + boar summon: `rest ended: 13060 ms, health 44% -> 83% (line 80%), recuperate yes, end health reached the line, exit -, aura end up, rest id 3/1, opened by -` then `attacking ... bot hp 100%`. The exact target guid's distance was not logged (spawn distance used).
- Counts (Trailbot, Bots.log + rotated): health-reached-line 6, aura end moved 0, gate released 1 (the pre-fix run 5 rest, exit casting), ASSERT|Crash 0, no `end combat` rest occurred.
- Defect seen (not fixed): while resting at 44-48% the Recuperate cast returned `SPELL_FAILED_CASTER_AURASTATE` ~35 times (each tick) before one `success`; the rest still completed. Likely the spell needs an aura state (out-of-combat) the bot lacks right after the boar fight; worth a gate/backoff.

## Run 7 (lockout migration + 2nd class, no C++)
- `bots` is an ancestor of HEAD (no rebase). New migration `2026_10_17_02_characters_bot_rotation_recuperate_lockout.sql` = byte copy of build/rotation/bot_rotation_strategies.sql (48fe5d6 DSL `not has_aura(1231411)`); applied at boot, native spec 71 ladder LOCATE = 1; `check` ok. src diff vs bots: BotQuestMgr.cpp/.h only.
- Staged: Trailbot (warrior 40) near rest 45% -> 86%, 7290 ms, recuperate success resting 1, then attacking at 100%. Morlune (priest 48, Hyjal... Felpaw Wolf step 12) teleport + boar: 53% -> 81%, 5787 ms, `end health reached the line`, attacking at 100%.
- CASTER_AURASTATE: 0 in whole Bots.log (was ~35 per rest). `end gate released`: 0. ASSERT|Crash: 0.
- Staging lessons: pool cap (Bot.AutoLogin.Max=2) refills instantly and kicks a `.bots login` bot ("online beyond Max"): park the online bots then login in the same breath; several non-warriors (Hadrian, Morlune, Tesla) sit on elite step 199 / non-kill steps and die - wait for `walking to '` on a plain creature. Stage only after that line.
- Count scope: `grep -c CASTER_AURASTATE` over all rotated Bots.log files = 160, but all of it sits in files rotated before this run's boot (run 6 Furybot/Trailbot, 15:38-15:49 PDT); the run 7 logs (Bots.log + the 15:21/15:33 ones around the migration boot) have 0.
- Not done: Morlune rest was only ~1 staged rest (no separate control); a second Trailbot control not repeated.
