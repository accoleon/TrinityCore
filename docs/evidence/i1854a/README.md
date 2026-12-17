# i1854a: self-bot tank stalls at Den of Nalorakk's first pull

Cause: the client's character came into the world in GM mode (GM.LoginState = 2 restores the last `.gm on`;
the client account is security level 3) and `.bots self on` kept it. `CombatManager::CanBeginCombat`
(src/server/game/Combat/CombatManager.cpp:55) refuses combat with a player in GM mode: Hand of Reckoning
returns SPELL_CAST_OK and Andra's Avenger's Shield / Judgment land (1.2M damage over 190 s), but the Keen-Eyed
Striker never enters combat and regenerates. With nothing fighting the party, TankHoldsSpotLocked never sees
the pull "opened", so the tank chases its victim and ends under the creature's ledge (z 94.6 vs 118.8); the
members refuse to open on a creature not in combat (pull.open_refused); the pack's close-in clock
(UpdatePuller, BotDungeonMgr.cpp "Progress on the pack") counts every health drop as progress, so the 25 s
`never_engaged` give-up never fires and the run stands for minutes (stuck.stuck cohered_idle,
has victim 1, in combat 0).

Proof of the mechanism in this slice (run 1, old binary): `.gm on` typed in the client at t=278 s
(GM.log 21:52:18); every pull.engaged row after it has another member as the victim, never Andra
(before-slice-run1.txt). After the fix, the attach row carries gm_off=true and Bots.log
"self_bot: GM mode turned off" (GM mode had been restored on at login).

Fixes (fbda60cb84):
- BotMgr::EnableSelfBot turns GM mode off on attach (Pool.login.attached gm_off).
- UpdatePuller's close-in clock counts a pack member's health drop as progress only while it is in combat.
- BotGroupStuckMgr waits out a run's bounded healer `ready` hold (RunStatus.Holding) instead of reporting
  cohered_idle; the all-bot baseline (Vorgufen) and every self-bot run here had a stuck row at ~23 s from
  the entry healer hold (Anders enters at 3-5% mana).

Files: before-original.txt (i1777-video stall), before-slice-run1.txt (old binary, GM off: kill 79 s but
stuck rows at 23.9/44.9/98.9 s from healer holds; GM-on observation), after-run.txt (fix: first kill 77.5 s,
chains 12, 52 and 21 gathered, 9 pulls, 44 kills, 0 deaths, 0 stuck rows in 364 s), unit-tests.txt,
timeline.sh (the query that prints the timelines).
