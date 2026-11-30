# i1297 raw windows

- `stacks/evidence-archive-2026-11-30/docs/evidence/i1297/bots-events.sqlite` md5 `a242ef478d04c76250d7f3c59a114228`
  (slice i1297 event store, `.backup` copy). Runs and builds: run 3 `741eba3300f8`, run 5 `d7e64301e775`,
  run 6 `b8cd922dccf5` (the branch's fix as committed).
- Each `.txt` is `sqlite3 -header <store> ".param set :t0 T0" ".param set :t1 T1" ".read i1297_acceptance.sql"` on that copy:
  - `i1297_staged_runs3-5.txt`: T0 1796073503145 .. T1 1796073903026 - GM-staged hall pulls (two parties teleported to
    (-150, 2165, 94)) and the pocket test (Fanley teleported to the floor at (-140.81, 2157.89, 94.04), then into the
    pocket at (-132.4, 2152.6, 92.1) at t 1796073777897; run 5).
  - `i1297_run5_finder_parties.txt`: T0 1796073903026 .. T1 1796074455695 - run 5's next finder parties, before the
    ledge-drop step rule required a landing under the walk's floor (courtyard stairs at (-234, 2170) refused as drops).
  - `i1297_organic_run6.txt`: T0 1796074490887 .. T1 1796075833723 - run 6, finder parties 3 and 4 in fresh instances,
    no GM move of any of their bots.
