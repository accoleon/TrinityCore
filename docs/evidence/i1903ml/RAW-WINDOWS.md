# Raw inputs (outside git, under the runtime root's `evidence/`)

| path | md5 | build | used for |
|---|---|---|---|
| i1903ks/bots-events-run.sqlite.zst | 04295374081771bd236d8ab424d2a555 | e55552ce9ad9 | reference group, The Hoardmonger |
| i1903ky/raw/bots-events.sqlite.zst | af71030a069c573333399d06afb59588 | 821779d9bc43, 0849accb432f | all three bosses |
| i1903kp/bots-events-i1903kp.sqlite.zst | aea8c9a8f747a21b875cdea895b5a7c7 | bc0dd7e8267a and later | The Hoardmonger +24 |
| i1903lc/bots-events.sqlite.zst | 82cd3803e576810faade0016fc84a2e9 | 58ad1129a994, 9f61a4fa551e | Nalorakk |
| i1903lc/server-logs.tar.zst | b58c25fdf6c1de764a1dff0dddce2cc8 | as above | Echo starts of the 78 Furies |
| i1903lg/bots-events-i1903lg.sqlite.zst | 793abd8bb84de4a2002729285a5a5c50 | d6ad1d2580ab | Nalorakk |

`i1903ml/work/bosses.pkl` (from `collect.py`) and `cases.txt` (from `fury_cases.py`) are derived from them and stay there. `collect.py` and `fury_cases.py` read the archives decompressed to the names in their headers (`sl/` the server logs).
