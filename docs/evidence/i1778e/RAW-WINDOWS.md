# Raw windows (archived outside the tree)

Archive root: `stacks/evidence-archive-2026-12-13/docs/evidence/i1778e/`

| file | md5 | what |
|---|---|---|
| base/Server-wave1.log | 4013164cbd38446aa10c2f283f6a6337 | worldserver log of base wave 1 (bots 3747106a46), ma-me pulls |
| after/Server-wave2.log | 1d878160ff72d80a34f4df97062c2162 | worldserver log of after wave 2 (43906ef1da), na-ne pulls |
| base/Server-wave3.log | cea25da61ac393ee8adccccf2730549e | worldserver log of base wave 3 (3747106a46), oa-oe pulls |
| after/Server-wave4.log | d5bc8dd1c2396a9741bf34458b9215ea | worldserver log of after wave 4 (43906ef1da), pa-pe pulls |
| events.sqlite | 6b30a3026c98c716fdfea346f3134b5c | the slice's whole bots-events.sqlite (40 encounters of the 4 waves, all events), 1797207196078-1797212xxx ms |

`i1778b-cd/scripts/cd_pulls.py events.sqlite <label> --since-ms 0 --suffixes ma,mb,mc,md,me,oa,ob,oc,od,oe` re-derives
`base/pulls.txt` (after: `na..ne,pa..pe`); `i1778d/spent.py events.sqlite --since-ms 0 --suffixes ...` the spent_off_plan split.
