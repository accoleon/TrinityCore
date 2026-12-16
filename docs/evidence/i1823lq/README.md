# i1823lq: melee chase spots in harmful liquid (Pit of Fangs route)

Tree: slice/i1823br merged (the causeway), then the fix. Stage `docs/reference/wcl/3470-raid-finder-nekzali.stage`,
two 25-player raid finder raids per wave (suffixes a/b, c/d, g/h, i/j), each from the wing's first step.
Window per raid: Nek'zali's death to The Twin Fangs pull. `liquid_chase_check.py <bots-events.sqlite> <instance>`.

| set | instance | Hazard.liquid rows | step_outs in combat | after a chase posture row | worst melee gap | Twin Fangs kill |
|---|---|---|---|---|---|---|
| before (i1823br run 4) | 11 | 111 | 47 | 41 | 6.4 s | interrupted |
| before (i1823br run 4) | 12 | 64 | 29 | 27 | 4.2 s | interrupted (i1823br's one route kill: 205.9 s) |
| run 1 (bbda2654) | 1 | 2 | 1 | 0 | 0.0 s | 210.0 s |
| run 1 | 2 | 28 | 2 | 0 | 0.0 s | 200.1 s |
| run 2 (20961abd) | 3 | 5 | 2 | 0 | 6.4 s | 212.7 s |
| run 2 | 4 | 44 | 1 | 0 | 3.6 s | 188.2 s |
| run 3 (7dab2cdd) | 11 | 6 | 3 | 2 | 5.5 s | 208.7 s |
| run 3 | 12 | 0 | 0 | 0 | 4.0 s | 208.8 s |
| run 4 (c084c5a7) | 5 | 2 | 1 | 0 | 0.0 s | 208.6 s |
| run 4 | 6 | 0 | 0 | 0 | 4.0 s | 209.3 s |

Run 1 instance 2 and run 2 instance 4 out-of-combat rows: follow-stop points in the venom at the platform edge
(fixed in run 3: `StopFails` "liquid"). Run 3 instance 12: 1075 dry_melee target switches, one per tick (fixed in run 4:
the 5 s give-back window). Melee damage-dealer dps in The Twin Fangs: before 1.09M, after 1.01-1.21M.
