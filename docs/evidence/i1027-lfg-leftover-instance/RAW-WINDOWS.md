# i1027 raw windows

Raw files live in the evidence archive, not in the tree:
`stacks/evidence-archive-2026-11-16/docs/evidence/i1027-lfg-leftover-instance/`

| file | md5 | what |
|---|---|---|
| baseline-Server.log | 40ad8d27913c410125770b3991ee70c9 | unfixed `bots` tip 5295e340ae: Phillip (non-leader) in leftover instance 1, Party-0-000000000001 led by Fanley |
| fixed-leader-Server.log | f265b0a98fc85e2651d3319dd226ec21 | fix 6f6dc58ed1: Phillip leader and leftover holder, instance 2 owned by Group::Create |
| fixed-nonleader-Server.log | 25c03de581e40b4dd2138118c7614e9c | fix 6f6dc58ed1: Halsey (non-leader) in leftover instance 2, group Party-0-000000000002 led by Yves, all in fresh instance 3 |
| bots-events-final.sqlite | 4d74e5eb32b78ab9c89d05b66db45389 | the slice's bot event store (all three windows; map_change rows are the MAP CHANGE events) |

Curated extracts in this set: `baseline-events.txt`, `fixed-leader-*.txt`, `fixed-nonleader-*.txt`;
acceptance: `non-leader.check` (`tools/observe/observe i1027 check`).
