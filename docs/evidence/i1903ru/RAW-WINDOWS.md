# Raw windows of i1903ru

No raw window is in this set. The readers read, under `/home/accoleon/wowmidnight-runtime/evidence/`:

| file | md5 |
|---|---|
| i1903rg/bots-events.sqlite.zst (unpacked: fc53dcc74355ed585428ec02907dc38b, its path in `EVENTS`) | ffc1495d414ba2848d81dd0b4a5a2245 |
| i1903ru/gathers-blows.pkl (each gather's creatures, blows on the tank, auras and stand, of the logs and of the event database) | 202eecb6fea1824602a4b884ba6102fe |
| i1903rp/log-*.pkl, i1903rp/gathers.pkl | in `../i1903rp/RAW-WINDOWS.md` |

`readers/way.py`, `drawlen.py` and `replay-share.py` run in the work directory of `../i1903rm/readers` (its `slim.pkl`, `ends.pkl`, `replay.pkl`);
`norm.py` and `refs_lib.py` are those of `../i1903rp/readers`. `tables/<reader>.txt` is each reader's output, `tables/offline-tests.txt` the end of
`tests/run-offline-tests.sh` in a fresh work directory, `tables/tidy.txt` the end of `tools/tidy/tidy gate --base 1048093d28e`.
