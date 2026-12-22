# Raw windows

| file | md5 | holds |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903hu/waves.sqlite.zst` | 9c78306853248bb665db21358358cd4a | telemetry of the slice: run_id 4, build 7819d01fa919, parties ua-uf (wave 1, bound 11); run_id 5, same build, parties va-vf (wave 2, bound 17) |

Wave 2's characters took the deleted guids of wave 1's, and the `bot` table holds the later names: run 4 reads there as `va`-`vf`
(`whole.py DB 4 u` prints the wave's own letters). `wave1.txt` was written before that.
