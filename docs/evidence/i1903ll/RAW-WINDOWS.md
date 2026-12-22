# Raw windows

No new archive. Read, in `$RUNTIME_ROOT/evidence/`:

| archive | runs read | md5 |
|---|---|---|
| `i1903kp/bots-events-i1903kp.sqlite.zst` | 3 (base, parties ta to th), 5, 6, 7 | aea8c9a8f747a21b875cdea895b5a7c7 |
| `i1903jx/bots-events-party-run-12.sqlite.zst` | 3 | 5f4ffe3ed54b9c0f7790a3c7d4e6ac6e |
| `i1903ks/bots-events-run.sqlite.zst` | 4 (+24 parties) | 04295374081771bd236d8ab424d2a555 |

`logs.py` and `draws.py` read the Warcraft Logs response cache through the `mplus-refs-den` worktree's `mplus-compare`, with `uv run --with click`.
