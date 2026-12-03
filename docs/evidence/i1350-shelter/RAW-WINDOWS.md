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

Run 3 (P parties, guids 181-195; `./stack.sh party` P set, saveall, restart; finder parties Pa/Pb/Pc):
- 83ce88b6a9b92e3c3d34b2bff7dd7eb7  Server-run3a.log - binary 63c9bf4af1 (no step-out), from the entrance; instances
  1/2/3 = Pa/Pb/Pc. Every Squall pull gave up (`pull gave_up reason disengaged`), so no Squall died
  (winds-run3a.txt, shelter-rows-run3a.tsv, tombs-run3a.txt).
- 919eed0a5e372b08ae1c0973cfc46023  Server-run3b.log - binary 04bcd1be93 (walk time at least the base run speed, the pull's
  idle clock paused while the party shelters), the boot after that fix: the same bots back in their instances, the
  guides restarted at The Hoardmonger and the trash respawned; instances 1/2/3 = Pc/Pb/Pa. All three Squalls died.
  Instance 2's cycles 1-6 are the restart's leftover (Pb logged in inside Enduring Winter, then wiped); its first
  wind after walking back in is cycle 7 (winds-run3b.txt, shelter-rows-run3b.tsv, tombs-run3b.txt, acceptance-run3b.txt).
- d06b77f3fb3dc94642432a9d0a5944c8  bots-events-run3.sqlite - both halves (3a rows before t 1796266100000, 3b after).
