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

## Rerun on 039cd0d27e (elite exemption, Rogue Vanish)

Binary `TrinityCore rev. 039cd0d27e10` (`worldserver --version` in `wow-slice-i813-worldserver`). Event ids are
from the archived `rerun/bots-events.sqlite` (runs 12-14; `RAW-WINDOWS.md`).

| check | result |
|---|---|
| 1 boot | `boot.check` 6 passed; `rotation refused at load` 0; dslcheck `the declared vocabulary agrees`; native rows with `target_projected_hp_pct` 6; rows with `when leaving and` 92 |
| 2 elite objective (Archduke Calcinder 47462, Classification 1, quest 28062, Searing Gorge step 80 / index 191), Grabpal level 21 solo | situation `to=grab_and_go` step 191 (event 23375); engage on 47462 `objective:true` (23382, 23385); area closed `kills:1` after 39442 ms (23576), bot hp 41%; step 191 `bound step complete`; 28062 rewarded. `leaving (break_off)` for Grabpal 0, `step_break_offs` 0, `Combat.target.leave` 0 |
| 3 non-objective elite (42677 set to Classification 1 in the slice world DB, restored to 0) | `leaving (break_off) step 141: 1 attacker(s), max level diff 0` twice; leave events 25594 (`ended_by out_of_combat`, break_offs 1) and 25658 (`ended_by clear`, break_offs 2); `step 141 (click) fails: broke off 2 time(s) ... a non-objective elite while solo, max level diff 0` (25661) |
| 4 Rogue Vanish (Grabrog level 20, `HasSpell(1856) = 1`) | `leaving (after_grab) step 141: 2 attacker(s), max level diff 0` (console leave); leave event 28746 `ended_by out_of_combat`, 763 ms. **No `spell 1856` line**: Combat dropped 110 ms into the leave (`fight_end result=retreat`, 28741) before any rotation tick; the bot's own retreat had taken it onto the upper floor (retreat lines `old z 43.2, traced z 50.6`) and both Thugs evaded. The retry drew one Thug only (29668) |
| 5 vplan on the slice | 1: `1`; 2: `n=1`; 3: `0`/`0`/`0`; 4: `n=6` |
