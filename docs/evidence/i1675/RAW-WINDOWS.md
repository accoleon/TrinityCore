# Raw windows of item 1675 (a bot's talent build applies before it is taken into a fight; slice slice-i1675)

The raw logs stay out of the tree. Each file below is in `stacks/evidence-archive-2026-12-09/docs/evidence/i1675/`.

| file | md5 | lines | bytes | what |
|---|---|---|---|---|
| Bots.log.2026-12-10_00-02-27 | 1e0fbbaf1db234605b35c51337f88c10 | 60 | 12509 | binary 0f4f21fe3f8c (bots tip, no change): dummy-a-baseline.stage (suffix ua) |
| Bots.log.2026-12-10_00-05-07 | 09d357cd71581e99d66ba5978f7d5719 | 66 | 13638 | binary f4149cfcde (HasPendingChange + engage `talent_pending` only, no gate): dummy-a-before.stage (ub) |
| Bots.log.2026-12-10_00-07-17 | 00baf5437742e2dbca272029cd11a149 | 101 | 21142 | binary f1aec98484 (the fix): dummy-a-after.stage (uc) |
| Bots.log.2026-12-10_00-12-35 | 5690f8409b00300b49354fab3a00cd49 | 575 | 132800 | binary f1aec98484+ built from f4149cfcde's src (no gate): c-place/c-spec wa and wd, wing1-va.stage raid finder wing 3316 |
| Bots.log.after-fix-current | da2eaace4ec2602b8d99559ef6256782 | 387 | 86305 | binary f1aec98484 (the fix): c-place/c-spec we, wing1-vb.stage raid finder wing 3316 |
| Server.log.after-fix-current | cb57fa3e2503611b70f841993522288b | 62077 | 8884001 | the same boot's server log |
| bots-events.sqlite | 3e5004baa15f7d9a2164cfdf62e93203 | 43553 | 27471872 | every boot's bot events (`sqlite3 .backup`; Combat.spec.talent / talent_hold, Combat.rotation.engage, Debug.test.target, Group.finder rows); order.py reads it |

`order.py <bots-events.sqlite> '<name regex>'` prints the `*-order.txt` tables.
