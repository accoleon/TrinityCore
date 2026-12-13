# Raw windows (archived outside the tree)

Archive root: `stacks/evidence-archive-2026-12-13/docs/evidence/i1778d/`

| file | md5 | what |
|---|---|---|
| base/Server-wave1.log | 25a432a71b203a1185770a8e7e7ae38c | worldserver log of base wave 1 (rev af16c36455), ya-ye pulls |
| after/Server-wave2.log | 0192f9d646c7fb1e38b551ff09e95072 | worldserver log of after wave 2 (rev 7167ee1e45 = 11961cbb3f + evidence), za-ze pulls |
| base/Server-wave3.log | d7193f9ffd8ce4991b50a6f0fbca7bc8 | worldserver log of base wave 3 (rev af16c36455), ja-je pulls |
| after/Server-wave4.log | 84b418062a47bbe2b2bf48bd191c11ba | worldserver log of after wave 4 (rev 7167ee1e45), ka-ke pulls |
| events-cut.sqlite | aafbcf91f8cfa2f5c056868c41516101 | the 40 encounters of the 4 waves (encounter, encounter_player, encounter_death) and their Combat.heal window/cooldown_used/tank_low/raid_low/to_tank/raid_damage and Group.controller order/cooldown_plan/external_plan events, 1797201317272-1797206036872 ms |

`i1778b-cd/scripts/cd_pulls.py events-cut.sqlite <label> --since-ms 0 --suffixes ya,yb,yc,yd,ye,ja,jb,jc,jd,je` re-derives
`base/pulls.txt` (after: `za..ze,ka..ke`); `spent.py events-cut.sqlite --since-ms 0 --suffixes ...` the spent_off_plan split.
