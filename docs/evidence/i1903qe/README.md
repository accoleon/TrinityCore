# Den of Nalorakk: creatures that joined a fight unplanned

Offline reading of the sixteen keys of `docs/evidence/i1903po/` (`po`) and of the set before it (`no`). No server run.

- `joins.txt`: every join by cause; `joins-raw.txt`: the reader's output (`readers/joins.py`)
- `stands-beside-waiting.txt`: gather stands within 28 yd of a waiting standing creature (`readers/stands.py`)
- `stand-replay.txt`: the `tank` stands the new rule moves, on spawn places only, without the map (`readers/replay.py`)
- `offline-tests.txt`: the end of the offline test run

The readers take pickles written from the event databases (`RAW-WINDOWS.md`) and expect them under `/tmp/qe`.
