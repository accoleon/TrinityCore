# Raw windows (not in the tree)

Archive root: `stacks/evidence-archive-2026-12-12/docs/evidence/i1776t/`. `bots-events.sqlite` per side is a cut of the
slice's event database: `run`, `bot`, the `event` rows from 10 min before the side's stage to its end, and the side's
`encounter`, `encounter_player`, `encounter_target`, `encounter_death` rows. `Server.log` is the side's whole boot.

| side | binary | window (event clock ms) | path | md5 | encounter -> instance |
|---|---|---|---|---|---|
| after (slice/i1776 + observation) | 5d6552e5d780 | 1797132400833 - 1797132847647 | B-after-obs/bots-events.sqlite | ff7230778500d7d8ab54d222b794a223 | 101->33, 102->31, 103->35, 104->34, 105->32 |
| after | | | B-after-obs/Server.log | 80f7be8ae55f3aef7baff4c661d7be29 | |
| before (i1776-before-obs) | e932a6b8481c | 1797132926131 - 1797133321017 | B-before-obs/bots-events.sqlite | ebf0b585a86e9f2f587767b35ee1d033 | 106->23, 107->21, 108->22, 109->25, 110->24 |
| before | | | B-before-obs/Server.log | f7bf5061790ee6422ed89f1907ae4384 | |

Re-run: `scripts/gap_analysis.py <Server.log> <bots-events.sqlite> --since-ms <start> --until-ms <end>` reproduces
`B-*-obs/gaps.txt` byte for byte from these files; `scripts/gap_detail.py` and `i1748f/scripts/amani_control.py` the
other outputs.
