# When the Blood, Holy, Subtlety, Arms, Elemental party spends its offensive cooldowns

Logs: nMqTCFLx9XH31vG6#14 (+24, 1822 s) and the seven other cached +24 fights with a member of the same specializations. Ours: the parties of this group in the
archives of i1903ks (run_id 4) and i1903ky (run_id 3), +24 and +20; their builds are older than this branch. No party ran on the corrections.

- `log-uses.txt`: each cooldown of the logged group: second, wave and seconds after its first hit, creatures alive, seconds it stood ready.
- `table-24.txt`, `table-20.txt`: uses per 10 minutes in combat, creatures, seconds after the wave, seconds of fight left, seconds held; log, other logs, ours.
- `creatures-at-use.txt`: creatures at a use against those of an average combat second.
- `replay.txt`: `readers/replay.cpp` runs `BotLustSchedule.cpp` over the recorded fights. "When ready" has no hold, "before" the earlier rule behind a stand
  gate, "after" this branch. Worth is n^0.6 summed over the 20 s after a use. It shows the second a cooldown is ordered on, not a damage gained: the fights do
  not change with the order, and the stand is read from the recorded first hits.
- `unit-tests.txt`; `readers/`: `logcds.py`, `ourcds.py` make the tables' input, `policy.py` is the rule with the real time of the next stand.

A creature counts as alive from its first to its last hit, a wave is first hits less than 8 s apart.
Work files: `/home/accoleon/wowmidnight-runtime/evidence/i1903mh/work/` (`log.json`, `ours.json`, `feed.txt`, build logs).
