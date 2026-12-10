# Run 47: each walking Restless Amani takes the dealers nearest it (Nek'zali the Soulcoiler, raid finder wing 3316)

Slice `slice-i1385-r47`, based on `bots` (d36b45e830). One pull: roster `wing1-xk.stage` (run 41's `wing1-tier.stage`
under the suffix `xk`; `stage-library check`: the one `role` finding every finder roster has), staged after the last
restart, logged in fresh, finder-formed, fresh instance. Binary 684988ea3c.

## Change
- Cherry-pick of the stand walk fix from the run 44 branch (`StandWalkDest`, the `CircleDetour` 0.25 yd graze) without
  run 44's aim-ahead and early-end code (`VictimAhead`, the `reachesVictim` early end) and without its evidence files.
- `BotAI::EncounterSpreadPick`:
  - each walking add, the first expected at the boss's home first, takes the dealers nearest it (as many as its barrier
    needs, as before), not the dealers in guid order;
  - a dealer left over takes the nearest add within its casting reach plus 12 yd, else an add that gets home within
    10 s, else the boss;
  - the 5 s hold keeps the held add while it is within reach plus 12 yd or the dealer's stand walk to it is under way
    (it was kept only inside casting reach, so a dealer walking to its add was moved to another add every second);
  - a `target spread` event row (how, victim_yd, take_yd) at each new pick.

## Result (encounter 1 against run 43 encounter 3)

| | run 43 | run 47 |
|---|---|---|
| kill | 317.7 s | 298.3 s |
| out-of-range refusals on Restless Amani (11 ranged dealers) | 385 | 211 |
| all out-of-range refusals | 537 | 391 |
| Elemental active% | 68.6 | 78.9 |
| Devastation active% | 70.6 | 79.5 |
| Affliction active% | 72.3 / 72.3 | 79.9 (Joelxk) / 58.2 (Yvesxk) |
| Beast Mastery active% | 60.4 | 61.8 |
| Restless Amani at the well (`pull_notes.py`) | 0 | 0 |
| Amani to Amani assist swaps (all roles) | 225 | 134 |
| stand walks to an Amani ended / ended over 3 yd short / median victim_yd at the end | 207 / 166 / 63.6 | 32 / 20 / 41.1 |

`--wcl` answered HTTP 429 (Warcraft Logs rate limit) on two tries several minutes apart; the plain report is
`pull-encounter-1.noref.txt` (active% is the same column as run 43's report).

Spread picks (`target spread` rows): 51 shares (median 49.8 yd from the add, 19 beyond reach plus the walk: an add
that rises with no dealer near still takes its nearest ones), 55 leftovers to an add in reach (median 39.1 yd), 4
urgent.

## Not met: Yvesxk (Affliction) 58.2%
Yvesxk stood at (181.25, 4.49), 25 yd from the well, from 79.8 s to 135 s without moving while
`UpdateEncounterRoleStand` re-logged its ranged arc slot (rank 0, spot (196.2, 26.1), 26.3 yd away) every 5 s: on the boss,
then from 96.9 s on the Echo of Jawae 44.3 yd away (41 out-of-range refusals on the Echo in the stall, 27.6 s with no cast from 94.9 s). The bot
had stepped there out of Anguished Echoes (1294846) at 75.8 s. Its casts at 94.05 and 94.86 s were interrupted by the
core (`cancelled_by_core`, the stand's `EncounterMoveTo` interrupt), so the move was issued and the bot did not walk.
`stand-stalls.txt` lists every such stall: run 43 has the same one (Gregorypu, 40 s); it is in the ranged arc stand
path (`UpdateEncounterRoleStand` -> `EncounterMoveTo`), which this change does not touch.

## Files
| file | what |
|---|---|
| `wing1-xk.stage` | the roster |
| `pull-encounter-1.noref.txt` / `.json` | the encounter report (no Warcraft Logs reference) |
| `casting-loss-encounter-1.txt` | run 43's `casting_loss.py` over the 11 ranged dealers |
| `pull-notes-1.txt` | run 32's `pull_notes.py` (stages, Amani at the well, cooldowns) |
| `amani-refusals-walks.txt` (`amani_refusals.py`, `amani_walks.py`) | refusals per target, Amani swaps and stand walks, run 47 and run 43 |
| `stand-stalls.txt` (`stand_stalls.py`) | ranged arc stands that did not move the bot, run 47 and run 43 |
