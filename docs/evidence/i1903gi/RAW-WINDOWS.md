# Raw windows

| what | path | md5 |
|---|---|---|
| party run 1 (run_id 50, build 1f42f23b4155, 6 parties at +20 and 6 at +24) | `/home/accoleon/wowmidnight-runtime/evidence/i1903ea/bots-events-final.sqlite.zst` | 3fadc3f99196c9e05df034530b6bca6c |
| held out: i1903dd run 5 (18 parties at +24, an older build) | `/home/accoleon/wowmidnight-runtime/evidence/i1903dd/bots-events-final.sqlite.zst` | 94ccc2f456850f23b9c026b0d0a95bf1 |

`load.py` reads the unpacked databases and writes the per-party files under `/tmp/gi/` that the other scripts read.
