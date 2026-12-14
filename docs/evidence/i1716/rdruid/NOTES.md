Restoration Druid raw healing against the reference players, raid finder Nek'zali (3470), slice i1716rd.

Before = remeasure 6 (slice i1716m7, same stage files, docs/evidence/i1716/remeasure6/healers-raw.txt and before-remeasure6-abilities.txt).
After 1 = Everbloom + Symbiotic Blooms C++ and raid Swiftmend / Regrowth at 90 percent (bfeae7571a): enc 2 cx-d, 3 cy-e, 4 p-f, 5 q-g (after1/, after1-abilities.txt, closed-kill-lines-after1.txt).
After 2 = final build: + raid Wild Growth at 95 percent, Regrowth filler on the most injured member (99 percent): enc 6 cx-h, 8 cy-i, 7 p-j, 9 q-k (after2/, after2-abilities.txt, closed-kill-lines-after2.txt).
Each wave: four concurrent fresh 25-player rosters (cx.stage, cy.stage, p.stage, q.stage with a unique --suffix per copy), all eight kills 0 deaths.

Raw healing per second ours / reference player (rawheal.py of remeasure6):
| bot (reference)            | before r6 copies       | after 1     | after 2 (final) |
| Baehelk (Qd8 Resto 1)      | 0.60 0.70              | 0.72 0.85   | 0.92 1.04 |
| Kraenell (Qd8 Resto 2)     | 0.82 0.84              | 0.83 1.49   | 1.27 1.32 |
| Breltok (Yr#1 Resto 1)     | 0.77 0.58              | 0.74 0.86   | 0.69 0.80 |
| Bezeik (Yr#1 Resto 2)      | 0.95 0.80              | 0.57 0.76   | 1.01 1.03 |
| median of 8                | 0.71                   | 0.80        | 1.02 |

Reference per-ability raw healing and casts per minute: ref-abilities.txt (refabil.py, Warcraft Logs Healing/Casts tables by actor).
Hero trees: Qd8 Resto 1, Qd8 Resto 2, Yr#1 Resto 2 are Wildstalker (Symbiotic Blooms, Bursting Growth); Yr#1 Resto 1 is Keeper of the Grove
(Dream Bloom 434141, Sylvan Beckoning 1264618, no Symbiotic Blooms). All four take the Everbloom apex (node 110424: 392167, 1244331 x2, 1244470).
Staged talents read from character_trait_entry of Baehelkcxa / Kraenellcxa: Thriving Growth, Bursting Growth, Implant 440118, Green Thumb 1270565,
Rampancy 1270586, Resilient Flourishing, Vigorous Creepers; Kraenell also Twin Sprouts and Root Network.

Review round (Symbiotic Blooms rate, rotation priority, Tranquility):
- ref-blooms.txt (refblooms.py over `wcl-ref events 3470 --ability 439530,48438,8936,81269,740,157982,18562 --json --limit 0`):
  reference blooms per minute (applybuff + applybuffstack) Qd8 Resto 1 (#28) 23.4, Qd8 Resto 2 (#136) 9.4, Yr#1 Resto 2 (#18) 21.1; blooms credited to a heal
  on the same target within 0.15 s: WG 64/2406 = 2.66%, Regrowth 13/645 = 2.02%, Efflorescence 12/418 = 2.87% (pooled), plus one per Wild Growth /
  Swiftmend cast (Implant) and an unattributed rest (25 and 18).
- after2-blooms.txt (accumulator): ours 30.7/31.8, 24.9/23.2, 30.9/34.0 per minute; 0.063-0.095 blooms per heal against 0.035-0.054.
- after3 (measured chance + rotation v3): 21.3/22.0, 8.8/11.5, 13.3/19.6 per minute. Tranquility still ended after one tick: the new aura
  script logged `remove mode 4` (ENEMY_SPELL): the 0-point root absorb broke on the first hit.
- after4 (absorb at 60% health): Tranquility 186-318 hits per cast, but 4-5x the reference's heal per target (no target diminishing).
- final (fb87f46ef6, 157982 square-root diminishing beyond 740 s3 = 5): enc 19 cx-r, 21 p-s, 20 q-t (cy-a did not form: a reused
  12-character name). Server lines in final/server-lines.txt.
