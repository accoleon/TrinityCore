# Item 1063: a launched flight leg ends when its target is no longer wanted

Binary f22a728300ed (slice-i1063). Bot Halsey (guid 9, level 14), Westfall (5-70) guide. Times UTC.
Staging: `.bots guide stage Halsey <order> Leveling Guides\Classic (1-70)\Eastern Kingdoms\Westfall (5-70)`,
`.bots place Halsey 0 <x> <y> <z>`, the second stage 4-14 s after the place (the leg in the air).

## A - stage while in the air (pass)
- A1: stage 62, place (-11045, 622, 36.9); leg 3287 launched 06:46:38.127 to (-10951.7, 1572.8). Stage 53 at
  06:46:40.492 (3291); the cursor skipped to step 124 (zygor 58, Scout Galiaan, (-10504.6, 1043.0); 693 yd from T1).
  3293 06:46:40.639 `result=cancelled why=stage` at z 87.2, 50.2 yd above the floor, spline_stopped=true, the same tick
  as the step open (3294). 3298 a fresh leg launched from the air (z 87.2) to T2; 3336 landed (from_target_yd 0),
  3338 trip arrived, 3339 Guide.step.done step 124.
- A2 (flight from the air): stage 77, place Sentinel Hill; leg 3525 to the lighthouse (-11397.8, 1949.0); stage 62 at
  06:48:00 (3537); 3538 cancelled why=stage 74 yd up; 3543 launched from the air to (-10951.7, 1572.8); 3545 landed;
  3681 arrived, 3682 step 135 done. One no_progress_5s (3576, d2 14 yd, on the ground at Moonbrook: walk_reject head_hit
  on the building), not a flight away.
- A3 (walk from the air): same staging, the second stage at 14 s; 3971 cancelled why=stage at z 108.5, 63.8 yd above
  the floor; step 145 (zygor 67, Captain Alpert, (-10895.6, 1543.2), 645 yd from T1) is 89 yd away: the trip's walk
  hop (3976, bot_z 108.5) falls first - 3978 `Travel.steer.fall why=hover drop 63.75` (BotSteer's hover rule, FLYING
  cleared by the cancel) - lands at z 44.8 (4011), walks d2 88.8 -> 19.3 (4034), 4040 arrived, 4041 step done.
- No hop_failed for Halsey in the whole run.

## B - death mid-leg (not run)
`.die` is a client-session command (Console::No, needs the GM's selected unit); slice-i1063 has no client. One
`.bots enemycast Halsey 42677 5 1` (Death Touch) attempt returned SpellCastResult 214 (SPELL_FAILED_CUSTOM_ERROR); the bot
did not die. The death call (BotAI::TrackCombat, before the event-log gate) is unexercised.

## C - regression (pass)
- Unstaged legs still launch and land at their target: 20 `landed` rows this boot (e.g. 2129 -> 2293, 2303 -> 2321,
  4369 -> 4376, 4059 -> 4068).
- Same target point: stage 77 (talk Captain Grayson, (-11397.3, 1949.2)), place Sentinel Hill, leg 4894 launched; stage
  89 (talk Captain Grayson at the same point) at 06:53:09.308 while at z 101.7 (4902); step open 4903; no cancelled row;
  4989 landed at the target (from_target_yd 0), 4991 arrived, 4992 step 221 done.
- 5251: a routed fly hop toward Stormwind ((-9815.3, 853.7), the trip to step 225 at (-8375.8, 231.1)) cancelled by a stage
  to the lighthouse step, then 5256 launched from the air to the lighthouse.
