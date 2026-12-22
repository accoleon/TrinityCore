# Raw windows

| file | md5 | holds |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903hr/waves.sqlite.zst` | 41fe4b41810e0815a4342766db55e161 | telemetry of the slice: run_id 6, build a380815698d6, parties ra rb (wave 1); run_id 7, build 6e8fd8afe055, parties sa sb (wave 2) |
| `$RUNTIME_ROOT/evidence/i1903hr/wave3.sqlite.zst` | 08967c00f2ff8956c557c1dab259098d | run_id 9 only, build 72c694970cba, parties ta tb tc td (wave 3) |

Reader: `wave.py DB RUN` on the unpacked file (`wave1.txt`, `wave2.txt`, `wave3.txt`); `gate.py DB RUN` (`wave3-gate.txt`).
Wave 2's characters took the deleted guids of wave 1's, and the `bot` table holds the later names: run 6 reads there as `sa`, `sb`.
