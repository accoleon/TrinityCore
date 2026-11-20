# Raw windows, item 1078 stand rule (slice-i1078d)

Archive: stacks/evidence-archive-2026-11-19/docs/evidence/i1078d/ (md5)

    64d057d1d308736d04efa29e203418db  bots-events-i1078d.sqlite
    862cff126b12976fc7a523cb6710b08c  Server.log
    075b2d8a940be75b10d79ae4f8145605  Bots.log
    94ff63ac6f85503610b76ad61f2357b8  Bots.log.2026-11-20_04-15-31
    e1d1c48553cf09d94860b8a71dfb9e30  Bots.log.2026-11-20_04-16-24

Event store run_id 3 (build 3a5397f22866), sqlite3 .backup at 04:45:46 UTC. 35 fresh Human bots
(guid order 5x [warrior, priest, mage, rogue, hunter] at level 20, then 2x the same at level 15),
Protection / Holy / Frost / Outlaw / Beast Mastery. Conf: MaxPackSize 0, PullMaxEngaged 1,
GuideStepMaxDistanceYards 2200, WalkClearRange 30. First map 33 Group.run.enter 04:15:31 UTC;
the window is 04:15:31-04:45:46 UTC. Shadowfang Keep parties 1-5 (map 33); Stockade parties 6-7
(map 34, the target parties); parties 8-D are the Stockade bots re-queued after their runs ended
(QueueWithoutPlayer stayed 1), not part of the figures.

Outputs (python3 -I / sqlite3 -readonly against the archived store):
- fight2.out - fight2.py <db> 3
- near.out - near.py <db> 3 spawns.tsv 12
- classify.out - classify.py <db> 3 33 spawns.tsv
- pulls-map33.out, pulls-map34.out - pulls.sql (sel = (3, 33) / (3, 34)); medians-map33/34.out - medians.py on them
- spots-map33.out - spots.sql (sel = (3, 33)): picks per class, by reason, the non-sight/range read, bosses
- spots-comparison-i1078-fix-run2.out - spots.sql on stacks/evidence-archive-2026-11-19/docs/evidence/i1078-fix/
  bots-events-i1078-fix.sqlite run_id 2 (the comparison point)
