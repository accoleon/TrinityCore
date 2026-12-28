# Raw files
| what | path | md5 |
|---|---|---|
| the changed guide | $RUNTIME_ROOT/evidence/i1903rtb/den-of-nalorakk.guide | b9daa97246d90a51b5647e3c2c128a35 |
| its difference from the root repo's file | $RUNTIME_ROOT/evidence/i1903rtb/guide.diff | f643ee3f41843a3017aefafb5db1ee4e |
| the set read | $RUNTIME_ROOT/evidence/i1903zar-set22/bots-events.sqlite.zst | 1f0a0829ecc5dec9460948c4e3cbf625 |

`python3 phases.py DB [route]` and `python3 pass.py DB` print the phase and passage rows of a decompressed set. changed-ways.txt is
`dev-tools/nav-links/bin/nav-links --routes changed-ways.jsonl --report --mmaps data/mmaps` counted by verdict.
