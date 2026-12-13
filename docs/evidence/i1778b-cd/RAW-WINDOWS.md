# Raw windows (archived outside the tree)

Archive root: `stacks/evidence-archive-2026-12-13/docs/evidence/i1778b-cd/`

| file | md5 | what |
|---|---|---|
| baseline/Server.log | b59acaff001574d110fcb10b4b0da9dc | worldserver log of the baseline boot (rev eb2a7eec36), qa-qe pulls |
| baseline/bots-events-cut.sqlite | 061306bf3ccae7e9075cb5db5df37f9d | Combat/Group events 1797156141479-1797157602488 ms ±5 s, encounter rows |
| after/Server.log | 8c2fa92b92be383d3624f58d40bbb1d8 | worldserver log of the after boot (rev 12e622ff99), sa-se pulls |
| after/bots-events-cut.sqlite | 403f36c30d2be67414362f26f73ce807 | Combat/Group events 1797157805491-1797159024759 ms ±5 s, encounter rows |

`scripts/cd_pulls.py <cut.sqlite> <label> --since-ms S --until-ms E --suffixes ...` re-derives `<run>/pulls.txt`.
