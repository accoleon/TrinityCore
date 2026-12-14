# item 1814 raw windows

Archived under `stacks/evidence-archive-2026-12-14/docs/evidence/i1814/` (root repo), md5:

```
7bc439be1941ad08470e303ab1368e38  bots-events.sqlite
b0fd9dd2851e1c51b3eb4066c45ec83d  nekzali-engaged-by.log
cbe178394788834d269efacdc6d7e7f7  Server.log
50f1da681837948360afe0f6a658a410  Server.log.2026-12-14_17-26-57
b03360b2d90f83882692f1d10c0c8bc1  Server.log.2026-12-14_17-31-14
3c3aeb61ffb5f2ca2486d5198348e892  Server.log.2026-12-14_17-31-52
9fc2ed6f45b775740bfb1671463e7c36  Server.log.2026-12-14_18-00-52
f20d98ae840617643803c75e285196ee  Server.log.2026-12-14_18-10-50
30c5aa072d096cba8d77b20f0bd6a1ed  Server.log.2026-12-14_18-29-07
04b536d57fc9a5e57496fb549ca7613e  Server.log.2026-12-14_18-37-11
```

- `bots-events.sqlite`: the slice's event log (all waves); `packs.py` and `stockade.py` read it.
- `Server.log*`: one file per worldserver boot. Boot of 17:31:52 UTC (09:31:52 PST) = before wave and Stockade before
  (bots tip sources); 18:00:52 = after-1; 18:10:50 = after-2 and Stockade after; 18:29:07 = after-3; the current
  `Server.log` = after-4.
- `nekzali-engaged-by.log`: the after-4 boot's `engaged by` lines.
