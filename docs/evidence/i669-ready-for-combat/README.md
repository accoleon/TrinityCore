# Item 669 run 2 - ready_for_combat (engine side)

`acceptance.check` is the acceptance table (`observe slice-i669 check --since-boot`). The engine half
loads and agrees with the DSL tooling (migration applied, 94 rows with a `ready` value, 0 refused,
check-engine agrees); the staged rests (brief steps 1-3) did not open: the warrior's guide step 115
is a `travelling` situation whose block rests only with an objective inside 30 yd, the boar fight
turns into the pack retreat (its own recover-to-80 hold), and no mana-class bot could be brought
online (the pool logged the extra logins out). Raw windows: `RAW-WINDOWS.md`.
