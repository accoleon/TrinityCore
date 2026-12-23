# Raw windows

| file | md5 |
|---|---|
| `/home/accoleon/wowmidnight-runtime/evidence/i1903po/work/po.sqlite` (run_id 2: the recorded keys, build a97ff1897f8) | 9e959ca6b6889584cf56b8bf73db11f5 |
| `/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite` (run_id 3: the recorded keys, build 7008eb31f2d) | 192970a772335af76edf16cf09e53202 |

`readers/load.py` writes the pickle the other readers take first, from the two archives and the cached Warcraft Logs pages of mplus-ref runs 26968381 and 22980036; it, `blastpick.py` and
`absorbed.py` run under `uv run --no-project --with click --with rich --with zstandard python`. PKLDIR_PO and PKLDIR_NO are the per-key event pickles of `mj.py` in `docs/evidence/i1903po/readers` (branch slice/i1903po).
`tables/<name>.txt` is the output of `readers/<name>.py`; damage is net of absorbs on both sides.
