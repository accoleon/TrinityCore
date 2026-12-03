# Raw windows for docs/evidence/i1350-shelter (item 1350)
Archive: stacks/evidence-archive-2026-12-02/docs/evidence/i1350-shelter/

Run 1 (binary 7433be160c, before the step-out, walk-gather and fighting-member fixes): three finder parties
(Party-0-1/2/3, instances 1/2/3) from the entrance through The Hoardmonger into Enduring Winter.
- ed6fd81eccafe32a9a21e6dc8f650c43  bots-events-run1.sqlite
- a13981672364046672d03c15790e63fd  Server-run1.log
- 1afa7798ee72302f854c8c5d1066d34c  Server-run1-restart.log

- Server-run1.log: the Harsh Winds lines (begin/end with the per-player exposed/eligible account, gains/loses with position);
  winds-run1.txt is winds.py over it.
- bots-events-run1.sqlite: the Dungeon.shelter.* rows (shelter-rows-run1.tsv: phase seek/calm, target leave_area/none, hold, leave).
- Server-run1-restart.log: the boot after the walk-gather fix, the bots back in their instances mid-run (not a clean run; not evidence).

Run 2 (fresh bots per sub-run; the earlier ones parked by the roster, `./stack.sh party` + a restart, since connected
finder members hold the `Bot.Dungeon.PartiesPerDungeon` quota):
- ee228f0fae353139877c5283ff037506  Server-run2a.log  - binary eaccfe066e, parties Ma/Mb/Mc (instances 1/2/3); first check failed
  (winds-run2a.txt, shelter-rows-run2a.tsv)
- 3b3cbc1afbfe5c9778c96b6067e2d180  Server-run2b.log  - binary 9562bf5128 (out-of-area hold), parties Nc/Na/Nb (instances 1/2/3)
  (winds-run2b.txt, shelter-rows-run2b.tsv, acceptance-run2b.txt)
- c466cc55939375c07a782d95897f316f  bots-events-run2.sqlite - both sub-runs (Ma.. guids 121-135, Na.. guids 151-165)
