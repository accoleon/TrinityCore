# Raw windows of item 1748 (slice i1748h)

The raw files stay in the evidence archive; this set holds the measured extracts.

| run | file | md5 |
|---|---|---|
| A (before, 8cd21631c089) | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/A/Server.log` | 95d5c8be28fef9123aa2e1d52cdead49 |
| A | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/A/bots-events.sqlite` | a38b27b2d5551c051a03e120776d022b |
| A | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/A/five-raids-a.stage.out` | b2aca68d391009de31ef314344b62793 |
| B (loop fix, cf35fb5fd5) | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/B/Server.log` | 94d8f5f8741fef56e8123de0b128aaa8 |
| B (loop fix, cf35fb5fd5) | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/B/bots-events.sqlite` | 123bb12fc9612eb042e84265ebb7eaf4 |
| B (loop fix, cf35fb5fd5) | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/B/five-raids-b.stage.out` | b6ddf75450b0f1d5e80c753b89b749f3 |
| C (instant entry, ba285a23d0) | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/C/bots-events.sqlite` | 05ed67d9d705ccf3b9276021df1d94cc |
| C (instant entry, ba285a23d0) | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/C/five-raids-finder-c.stage.out` | 0e9b1471a9ecc227f4921825fa1e788a |
| C (instant entry, ba285a23d0) | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/C/refuse-roles.stage.out` | 22d71f1eee8463b88bbee21179e63325 |
| C (instant entry, ba285a23d0) | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/C/refuse-size.stage.out` | 077b7e5391e490c06685b1bdf30d849c |
| C (instant entry, ba285a23d0) | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/C/Server.log` | 526f1149e6ee0b782ee45add289ceef3 |
| D (option off, ba285a23d0) | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/D/Server.log` | 083db1cc646bd45bf6964f7cd40e1b49 |
| D | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/D/bots-events.sqlite` | 5dfdd79705ce7260c5be4a38ddf7d897 |
| D | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/D/five-raids-d.stage.out` | 60e3cfe9b9ff909acae13782f804e35e |

The slice ran with `Logger.lfg.data=1` (trace) for the per-proposal LFG state lines; it also logs every
`LFGMgr::GetRoles` call (`TRACEPlayer: <guid>, Role: <n>`), which filled each Server.log to 9-22 GB. Each run's
Server.log without those lines (`grep -v -E '^TRACEPlayer: Player-[0-9A-F-]+, Role: [0-9]+$'`, gzip):

| run | file | md5 | lines removed |
|---|---|---|---|
| A | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/A/Server.no-getroles-trace.log.gz` | 0908c13f03f498f26efe0023b9e19604 | 258872820 |
| B | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/B/Server.no-getroles-trace.log.gz` | e13263bf6daa9416e511df2e8274921c | 224029171 |
| C | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/C/Server.no-getroles-trace.log.gz` | cc6e5e38fc71bdeb167292f935f7d35f | 213981800 |
| D | `stacks/evidence-archive-2026-12-12/docs/evidence/i1748h/D/Server.no-getroles-trace.log.gz` | 08e43a552ca049d7966aff5f749b1ac6 | 492073575 |

The C and D Server.log are one boot (C copied at C's end, D at D's end).
