# i813-grab-and-go

The grab_and_go target situation on Westfall step_order 65 (cursor index 141 click 204016, 142 collect 58115),
quest 26295 'Propaganda', Moonbrook Thug 42677, three human level-20 bots: Grabpal (Paladin, Retribution),
Grabrog (Rogue, Outlaw), Grabhun (Hunter, Beast Mastery). Events are read from the slice's
`logs/worldserver/bots-events.sqlite` (archived, `RAW-WINDOWS.md`). `boot.check` is the boot acceptance
(`observe slice-i813 check --since-boot boot.check`: 6 passed).

| check | Grabpal | Grabrog | Grabhun |
|---|---|---|---|
| `Combat.target.situation` to=grab_and_go, step 141 (zygor_step 65) | event 5811 | 6943 | 8619 |
| engage on 42677 with candidates.attackers = 0 | 0 | 0 | 0 |
| objective 26295/StorageIndex 2 credited (step 141 then 142 done) | yes | yes | yes |
| Thugs killed in grab_and_go on 141 (incl. the approach while travelling) | 1 (3) | 2 (2) | 2 (4) |
| leaving (after_grab) | 853 + 642, ended fight_back 13.6 s, 51 yd | 2983 + 2094, out_of_combat 3.0 s | 5384 (+186257 earlier run), out_of_combat 0.8 s, stands up |
| break-off (ContentTuning 176) | 2 break-offs, rest + walk back, `step_break_offs` | - | - |
| counterfactual (grab_and_go -> lowest_health_in_reach) | 9 engages on 42677 with attackers = 0 | - | - |

Bot casts are not in `spells.cast` (Spell.cpp logs client-initiated casts only); the class kit's casts are the
rotation's `rotation cast verified: spell N` lines in Bots.log.
