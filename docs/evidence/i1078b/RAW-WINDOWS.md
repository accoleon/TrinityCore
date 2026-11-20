# Raw windows (archived outside the tree)

Archive: stacks/evidence-archive-2026-11-19/docs/evidence/i1078b/

- bots-events-i1078b.sqlite - md5 00684d78a9138ffc5a53648b9646829b - the slice's event store (sqlite3 .backup at
  01:46 UTC). Table `run` (one row per worldserver boot):
  - run_id 1 = first boot of `stack.sh new` (conf not staged yet): excluded.
  - run_id 2 = baseline, 2 parties (30-bot guid-order pool), banner 6d7add13dda6, 23:52:14-00:17:34 UTC.
    Conf: QueueWithoutPlayer 1, DungeonId 8, PartiesPerDungeon 5, GuideStepMaxDistanceYards 1, MaxPackSize 5,
    PullMaxEngaged 3. Outputs: baseline2p-*.out.
  - run_id 3 = fix v1 of this slice (14762268306c), 2 parties resumed by the seat restore at the restart,
    00:17:55-00:34:15 UTC, MaxPackSize 0, PullMaxEngaged 1. Outputs: fix2p-*.out.
  - run_id 4 = baseline, 27-bot staged roster (`stack.sh party`), banner 6d7add13dda6, 00:41:19-01:05:58 UTC,
    4 parties (the fifth queued T/H/3D but the finder never proposed it). Outputs: baseline-*.out.
  - run_id 5 = fix (52333a6c417c), same roster, 01:09:09-01:34:07 UTC: parties 3, 4 (5 members), 5 (4 members),
    6 (1 member) and 7 (2 members), all entering at the entrance. MaxPackSize 0, PullMaxEngaged 1. `reload config`
    at 01:34:07 switched the queue to the Stockade (DungeonId 12, PartiesPerDungeon 1, GuideStepMaxDistanceYards
    2200): no Stockade party formed (map 34 has no run rows). Outputs: fix-*.out.
- Server.log*.log.gz / Bots.log*.log.gz - each boot's rolled logs (md5 in the list below).

md5 of every archived file:
```
6f85e6027284c79c590425228d75cc00  Bots.log.2026-11-19_23-52-04.log.gz
d07bcb20bcc4cd9722b9d1e708f61644  Bots.log.2026-11-20_00-17-45.log.gz
d4435cb1507b9c1549f336a554122e73  Bots.log.2026-11-20_00-34-15.log.gz
614cfa9c925c3c427cbf8c0585c222ba  Bots.log.2026-11-20_00-36-35.log.gz
9ebb669c517dc554cf51322ba303536b  Bots.log.2026-11-20_00-37-52.log.gz
09f223050ca845e383656dc2a7719902  Bots.log.2026-11-20_00-41-08.log.gz
23f455f8e918c0411dc42b223d76946f  Bots.log.2026-11-20_01-05-59.log.gz
e23fadb9ff6fd088eecea8cc76acc52d  Bots.log.2026-11-20_01-08-59.log.gz
74349b1ccb436d05818c4184df5ea316  Bots.log.2026-11-20_01-34-08.log.gz
e251be607098c77f9be138f9f59afe82  Bots.log.gz
5183ef30be77312658262f2f99bde83f  Server.log.2026-11-19_23-52-04.log.gz
a48a341434452e425f24409b66768909  Server.log.2026-11-20_00-17-45.log.gz
5fd92d4696e5f0bdc11f3bfb204902f5  Server.log.2026-11-20_00-34-15.log.gz
1809c483835da8c9b867a9fe59221aba  Server.log.2026-11-20_00-36-35.log.gz
0d96c69810319153a725e5185476a50a  Server.log.2026-11-20_00-37-52.log.gz
c5234f759fe8019a1da8ab46e29e54cb  Server.log.2026-11-20_00-41-08.log.gz
e72037462c4c27aabf8a0b277c94c710  Server.log.2026-11-20_01-05-59.log.gz
6e364eda9645b8c651c921b1292071e9  Server.log.2026-11-20_01-08-59.log.gz
ce360d14fab99772627690dfbf6fe531  Server.log.2026-11-20_01-34-08.log.gz
1f8e74c93698851b0ee605eb3ae8f780  Server.log.gz
00684d78a9138ffc5a53648b9646829b  bots-events-i1078b.sqlite
```

Queries (run on the archived file):
- pulls.sql: `sqlite3 -readonly <file> -cmd "CREATE TEMP TABLE sel(run_id INTEGER, map INTEGER); INSERT INTO sel VALUES (<run>, 33);" < pulls.sql`
  (per pull, per party, pooled, deaths, wipes, the acceptance medians, and the fight-size distribution section).
- classify.py `<file> <run> 33 spawns.tsv`: extra-kill causes, cause b by one assistance hop (spawns.sql exports spawns.tsv).
- switch.py `<file> <run> 33`: cause 1, the tank on an idle pull target while creatures hit it.
