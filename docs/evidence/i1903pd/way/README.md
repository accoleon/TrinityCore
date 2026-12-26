# The way from The Hoardmonger to the Sentinel of Winter, routes 23320902 and 23351536 at +20
This directory is the set of slice i1903pd made from bf0ae8e0f0ee; the files one level up belong to an older set of the same name.
Played build: 3f64bfee41e6, ten keys, one wave. The branch's tip differs from it: the wipe part of `WholeInFight` is taken back (not played).

| cause | proof | state |
|---|---|---|
| the Sentinel's guide step given up while the party walked a passage | i1903ox oc: passage 61.43 s, idle 61.44 s, bound 60 s; then 703 s of standing | fixed; passages of 60.0 and 61.4 s in the wave, no step given up |
| the dead wait 90 s for a fight 248 yd from the revival point | i1903on abb, 909 to 999 s | changed; the case did not occur in the wave |
| the party held at the regroup point for 205 s of a fight | i1903on abb, 1060 to 1265 s | change taken back: 2 of 5 parties walked back into the pack that wiped them |
| a passage's wait for the calm keeps a fixed 10 s | i1903ox oc missed the calm by 1.1 s, 44 s lost | changed to the shelter's distance; no gain in the wave: the party gathers for 2 to 3 s and the calm is too short by then |

Tables: `keys`, `split-before`, `split-after` (every second of a key by section, logs beside ours), `deaths`, `resumes`, `passages`, `passage-steps`,
`given-up`, `hoardmonger-waves`, `hoardmonger-size`, `throws` (i1903os), `unit-tests` (the tip), `play`. Readers in `readers/`; they read `/tmp/pd/<set>/ev.sqlite`.
