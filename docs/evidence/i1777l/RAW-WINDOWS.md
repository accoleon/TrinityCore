# Raw windows (not in the tree)

Archive root: `stacks/evidence-archive-2026-12-17/docs/evidence/i1777l/` (the main checkout).

Round 2 (the round 1 files listed below were no longer in the archive when round 2 wrote its own):

| window | file | md5 |
|---|---|---|
| all four round 2 waves' structured events (since 1797525522595: stop, trail 1797526919957, before 1797528270385, focus 1797529874966) | `r2-bots-events.sqlite` | 07f0edf080a7ac23026a16cf2f1714a3 |
| stop wave boot (ea45e87d7e73) | `r2-Server-stop.log` | d1a86132fbb8ae4b6cfeade4da340f2c |
| trail wave boot (e7c9906ce360: f35cd56002's code) | `r2-Server-trail.log` | cf8d9a177526e08f6d2daf4ee7a12722 |
| before wave boot (bots c7d9681f0cc1) | `r2-Server-before.log` | a1e941a507a0fb1a8fcebfa7a49cfffc |
| focus wave boot (64d5a6671af5) | `r2-Server-focus.log` | 4068bad0e201c6c383198fc27c86d4a9 |
| the slice's bots.conf of the runs | `r2-bots.conf` | 14f164606360e85528f59a1059d9a778 |

Round 1:

| window | file | md5 |
|---|---|---|
| both waves' structured events; wave 1 (6acdd1a4fc build, instances 1 and 2) from 1797521960556, wave 2 (d35573526d build, instances 1 and 2 after the restart) from 1797523630000 | `bots-events.sqlite` | c9bd9bb092470057c4c36d5eccc0960b |
| wave 1 boot (revision 16dfc397de2c+, the chain code before its commit 6acdd1a4fc) | `Server-wave1.log` | d96284cfb5fe3e15428d569f574b0547 |
| wave 2 boot (d35573526d) | `Server-wave2.log` | 6a69e75641343f420e1ba84ad1ca3812 |
| the slice's bots.conf of the runs | `bots.conf` | 14f164606360e85528f59a1059d9a778 |

Before of round 1: i1777k's archive (`stacks/evidence-archive-2026-12-17/docs/evidence/i1777k/bots-events.sqlite`, md5
a605c6f270ee2f02d04d34f54fa28ddc, from 1797518619180). `chain_from_packs.py` reads that window.
