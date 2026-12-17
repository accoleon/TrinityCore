# Raid members behind the lead: ledges, drop links and the gather hold (raid finder wing 1)

Stage: `docs/reference/wcl/3470-raid-finder-nekzali.stage`, five fresh copies per wave (`stage-library suffix`, one
composed file per wave), each raid walking its guide from Nek'zali the Soulcoiler to The Twin Fangs.
`route_metrics.py <bots-events.sqlite> <suffixes>` reads each raid from the slice's event log: Nek'zali's `pull kill`
to the first `pull engaged` of Vexhul/Ithraz, the lead's `lead regroup` holds, members more than 60 yd from the lead for
more than 15 s (last known position, 1 s grid), and `navlink approach` rows ending `in_mouth` / `navlink cross` refused.

- `baseline-abcde-route.txt` (87d383cb4e, raids a-e; c was stopped by the first rebuild): b held its walk 28.5 s for
  Brebroularxb and Tharmaxb, 76 s at (379, 35, 530): the Writhing Behemoth's knockback (1299461) threw them from
  (350, 28, 517) onto a closed navmesh island (steer `floor_exit` refused, `closed_island`); the follow's stall teleport
  came at 162 s (`baseline-b-unstick-rows.txt`, hold_ms 32507), after its 30 s out-of-combat window.
- `walkcheck-soulcoil-drops.txt`: every Soulcoil Well outer-ledge drop link judged from its own near mouth as a jump
  (what TryNavLinkCross asked of a `drop` hop) is `knee_hit` (the knee ray hits the lip within 0.5 yd); as a deliberate
  drop it is `ok`. So every drop crossing was refused and the follow's approach walked on to the next mouth: the
  `refused reason follow` / `approach in_mouth` loop.
- `fix1-fghij-partial-route.txt` (3a1788090d: stranded stall, gather-hold recovery; stopped by the second rebuild
  before the twins): the knockback ledge members are teleported 7.5 s after their fight (`stalled`, `stranded` true).
- `fix2-klmno-route.txt`, `fix2-klmno-unstick-rows.txt` (6ee3c090bc, the final binary): five raids to the twins.

| raid | build | Nek'zali death to twins | longest regroup hold | > 60 yd for > 15 s | in_mouth / refused |
|---|---|---|---|---|---|
| a | 87d383cb4e | 469.8 s | 6.1 s | 0 | 0 / 0 |
| b | 87d383cb4e | 487.8 s | 28.5 s | 2 (76 s) | 0 / 0 |
| d | 87d383cb4e | 473.5 s | 1.2 s | 0 | 0 / 0 |
| e | 87d383cb4e | 460.0 s | 1.5 s | 0 | 0 / 0 |
| k | 6ee3c090bc | 483.2 s | 6.0 s | 0 | 0 / 0 |
| l | 6ee3c090bc | 482.4 s | 6.0 s | 0 | 0 / 0 |
| m | 6ee3c090bc | 478.4 s | 0.1 s | 0 | 0 / 0 |
| n | 6ee3c090bc | 471.2 s | 6.1 s | 0 | 0 / 0 |
| o | 6ee3c090bc | 467.3 s | 3.5 s | 0 | 0 / 0 |

No raid of the 15 left a member on the Soulcoil ledges after Nek'zali: no dungeon `navlink` row in any, so the drop
crossing itself is shown by the walkcheck reads, not by an organic crossing.
