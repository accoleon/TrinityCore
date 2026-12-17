# Raw windows (not in the tree)

Archive root: `stacks/evidence-archive-2026-12-17/docs/evidence/i1777l/` (the main checkout).

| window | file | md5 |
|---|---|---|
| both waves' structured events; wave 1 (6acdd1a4fc build, instances 1 and 2) from 1797521960556, wave 2 (d35573526d build, instances 1 and 2 after the restart) from 1797523630000 | `bots-events.sqlite` | c9bd9bb092470057c4c36d5eccc0960b |
| wave 1 boot (revision 16dfc397de2c+, the chain code before its commit 6acdd1a4fc) | `Server-wave1.log` | d96284cfb5fe3e15428d569f574b0547 |
| wave 2 boot (d35573526d) | `Server-wave2.log` | 6a69e75641343f420e1ba84ad1ca3812 |
| the slice's bots.conf of the runs | `bots.conf` | 14f164606360e85528f59a1059d9a778 |

Before: i1777k's archive (`stacks/evidence-archive-2026-12-17/docs/evidence/i1777k/bots-events.sqlite`, md5
a605c6f270ee2f02d04d34f54fa28ddc, from 1797518619180). `chain_from_packs.py` reads that window.
