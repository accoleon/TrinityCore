# i1903di raw windows

| file | md5 | what |
|---|---|---|
| `$RUNTIME_ROOT/evidence/i1903di/bots-events-final.sqlite.zst` | eabfb3a442d9bf4409e073f65a4db2e8 | the slice telemetry database, final copy (`VACUUM INTO` after wave 2): run_id 5 = wave 1 (ra-ri, build 2ab67047735), 7 = wave 2 (sa-si, build 20f7e42ef73); runs 3-4 are the build that crashed in BuildTimeline (parties qa-qg, parked, not measured) |

Baseline: i1903de wave A = `$RUNTIME_ROOT/evidence/i1903de/bots-events-final.sqlite.zst` (be831e8b1038fe9ee51e32c2ee698787), run_id 4.
Core dump of the crashed build: `coredumpctl` PID 1910977 (SIGSEGV in `BuildTimeline`; fixed in 2ab67047735), not archived.
