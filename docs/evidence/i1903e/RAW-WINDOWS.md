# i1903e raw windows

Archived under `$RUNTIME_ROOT/evidence/i1903e/` (not in the tree):

| file | what | md5 |
|---|---|---|
| bots-events-i1903e.sqlite.zst | telemetry database, final copy (run 4 = round 1 copies a/b/c, run 6 = round 2 copies d/e/f, run 8 = round 3 copies d/e/f; this is the final copy, cut at run 8) | f4828483e99e8079f1aeeebbd168b7a5 |
| Server-round1.log.zst | Server.log of the round 1 boot (8adec576c39; instances i1-i3) | bc5715f90f3f31ee85caecb182077506 |
| Server-round2.log.zst | Server.log of the round 2 boot (5d02ccd1fd1; instances i4-i6, then the wiped parties' own re-pulls) | 6535399c7c7c0054415f82b1a9e36e3e |
| Bots-round1-round2.log.zst | Bots.log (both rounds, the `Bot cover:` lines) | aa0f09681d5fcd2642f61b2aac0736f3 |
| Server-round3.log.zst | Server.log of the round 3 boot (d16914d3b79; instances i4-i6) | 9e8353a490ce6f254cc211f9f1a71216 |
| Bots-round3.log.zst | Bots.log of round 3 | ecf9a3a5f641d323c44afa0d208628e7 |

`work/` holds the scratch compiler copy (patched tools/dungeon-guide and dungeon_guides) the diffs here came from.
