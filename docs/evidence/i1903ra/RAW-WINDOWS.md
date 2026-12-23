# Raw windows

No raw window of this set. The readers read event databases recorded by other sets:

| set | database | md5 of the unpacked file |
|---|---|---|
| `qr` (run_id 2) | `$RUNTIME_ROOT/evidence/i1903qr/bots-events.sqlite.zst` | `d308311e15e7e81ae3e77ca247d115a5` |
| `qf` (run_id 2) | `$RUNTIME_ROOT/evidence/i1903qf/` | `8b8dcd27557dd5b65a6a0a1d691a9295` |
| `po` (run_id 2, build a97ff1897), Loa Speaker Nanea only | not archived by this set | `9e959ca6b6889584cf56b8bf73db11f5` |
| `no` (run_id 3, build 7008eb31f), Loa Speaker Nanea only | not archived by this set | `192970a772335af76edf16cf09e53202` |

The pickles come from `docs/evidence/i1903qr/readers/` (branch slice/i1903qr).

| table | reader |
|---|---|
| `tables/sentinel-kicks.txt`, `tables/shroud-interrupts.txt` | `k1.py`, `k3.py`: interrupts and Winter's Shroud hits per Sentinel pull |
| `tables/throw-to-swing.txt`, `tables/charge-refusals.txt` | `n3.py`, `wd.py`: Nalorakk's throws and Charge |
| `tables/run-back-struck.txt`, `tables/rides-ended.txt` | `st.py`, `rd.py` |
| `tables/nanea-floors.txt`, `tables/nanea-po-ad.txt`, `tables/nanea-pull.txt` | `flo.py`, `flz.py`, `ne.py` |
| `tables/nalorakk-door.txt`, `tables/door-qf-aa-pack.txt` | `door.py`, `sp.py` |
| `tables/heal-stand.txt`, `tables/walk-into-ground.txt` | `hs2.py`, `osc.py` |
| `tables/offline-tests.txt`, `tables/tidy.txt` | the offline suite, `tools/tidy/tidy gate` |
