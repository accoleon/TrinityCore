The raw windows for this set are archived outside the tree - the sibling `EVIDENCE.md` carries the conclusion, and each row below cites the archived file by repo-relative path and md5.

| window (as `EVIDENCE.md` names it) | archive path (repo-relative) | md5 | lines | bytes |
|---|---|---|---|---|
| `batch3-terl-arakor-gossip-2153.png` | `stacks/evidence-archive-20261008-treedocs/docs/evidence/334-gossip-content/batch3-terl-arakor-gossip-2153.png` | `851c991eefd4068ee1321bb94264ff09` | - | 1861778 |
| `batch6-control-vendor-264056.png` | `stacks/evidence-archive-20261008-treedocs/docs/evidence/334-gossip-content/batch6-control-vendor-264056.png` | `ec8e723510f8dcf90909c9092ba13da5` | - | 1362761 |
| `batch5-batch4-npctext-12054-ambermill.png` | `stacks/evidence-archive-20261008-treedocs/docs/evidence/334-gossip-content/batch5-batch4-npctext-12054-ambermill.png` | `4782bba918196f899fc0e5480ca1a94c` | - | 1000358 |
| `batch5-control-terl-arakor-2153.png` | `stacks/evidence-archive-20261008-treedocs/docs/evidence/334-gossip-content/batch5-control-terl-arakor-2153.png` | `a88ed53e919dd7480f1824dcaf6eb2d2` | - | 1952543 |
| `batch5-target-illidan-55500.png` | `stacks/evidence-archive-20261008-treedocs/docs/evidence/334-gossip-content/batch5-target-illidan-55500.png` | `955e47a3f0dff39d49184eb4b8eab5b0` | - | 1798006 |

The three `batch5-*` rows were moved out of the tree on 2026-10-08: batch 5's landing (`bd123000b4`)
committed `BATCH5.md` and its windows under a doubled `trinitycore/` prefix
(`trinitycore/docs/evidence/334-gossip-content/` *inside* the tree), where the raw-window guard's
`docs/evidence/` check does not look. `BATCH5.md` now sits at its real path; the windows are archived
here, byte-identical (md5 shown).
