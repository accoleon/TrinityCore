Baseline (unpatched 6e7d52f50d): three restarts of the 25-member raid in map 3004 gave one instance each (1, 5, 3; 25 characters); the split of i1741 qj was not reproduced.
Found: after a restart the group's raid difficulty loads as 14 (Player::CheckLoadedRaidDifficultyID drops the raid finder 17), so the group's wing is not a raid finder run at login.
Patched: LoadFromDB restores the wing's difficulty and logs one "Login:" line per member; restart1 and restart2 = instance 2, 25 of 25 (restartN-*.txt).
