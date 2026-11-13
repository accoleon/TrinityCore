# i998-r2 raw windows

Bots.log windows of slice-i998 (Stormwind Stockade, dungeon 12, map 34), archived under
`stacks/evidence-archive-2026-11-13/docs/evidence/i998-r2/`. Times are UTC.

| file | md5 | binary | window | tanks |
|---|---|---|---|---|
| Bots.run0-stale-two-tank-party.log | 5b25f5c8243f5502cc1d957a8b9f02de | f8deae6f65 | 18:31-18:40 | Halsey, Elrond (a leftover four-member group with two tank seats; not counted) |
| Bots.run1-warrior-no-taunt.log | 018f84bb52fe4fdfc32dd928d94248f1 | 64503ee0b1 | 18:41-18:55 | Halsey (derived `taunt` still resolved to 0) |
| Bots.run2-warrior-taunt.log | 43d47d10739a7d2fad233ebe65a7c998 | f279b02229 | 18:55-19:02 | Halsey (taunt fixed) |
| Bots.run3-5-boot-1902.log | 5e2a769216de7620e15073795b54a149 | 676a97be20 | 19:02-19:31 | Halsey (19:03-19:08), Scdhbjkyufj (19:17-19:25), Elrond (solo 19:07-19:25, party 19:25-19:31) |
| Bots.run6-dh-boot-1935.log | f5db31cbd6c609becdf4589ea22aa924 | 225df9bf47 | 19:35-19:41 | Elrond |

Reads over these files: `oscillation.txt` (the item's oscillation read) and `tank-read.txt`
(`tank_read.py`: casts by spell, refusals, taunts with the read that follows each one, and every
oscillation-read mismatch attributed to its cast-time line). `acceptance.check` passes 9/9 on the
19:02 and 19:35 boots.
