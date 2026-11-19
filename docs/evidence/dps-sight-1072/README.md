# dps-sight-1072 - damage dealers keep line of sight to the party healer in Shadowfang Keep

Slice `slice-i1072`. Party: Halsey (Warrior 73, tank), Korban (Priest 256 Discipline, healer), Waylen
(Mage 64 Frost, ranged), Phillip (Rogue 259 Assassination, melee), all `.character level` 22, `native`,
grouped under Halsey (`setup.sh`). Slice conf: `Bot.Rotation.Debug = 1` (the `Combat.rotation.cast` rows the
heal count reads), `Bot.AutoLogin.Max = 6` (Korban and Waylen stay logged in beside the pool).

Staging (`pull.sh <label> <tx> <ty> <tz> 3 <hx> <hy> <rx> <ry>`, console lines through `con.sh`): Halsey at
the gatehouse (-220, 2135, 81.2), Korban at (-223, 2132), Waylen placed at (-200, 2142), Phillip at
(-218, 2131); health and mana restored; 3 x Frantic Geist 47131 on Halsey; Halsey, Waylen and Phillip
hurt 3%/s for 25 s. The gatehouse is 34 yd from trigger 194 and outside box 2408.

Readers:
- `party_sight.py <bots-events.sqlite> <bot> [--run N] [--since MS --until MS]`: per combat window (the
  `Combat.spacing.party_sight` start..end rows) the in-combat seconds, the seconds with healer_los=0 and their
  share, tank/victim out-of-sight seconds, heals received (the healer's `Combat.rotation.cast what=cast` rows
  on the bot) and the bot's `dps_spot` rows.
- `../healer-idle-1032/busy.py <db> Korban --run N --since --until`: the healer's busy share.

Placements tried (baseline build ef080beeb35c = commit 1, instrumentation only, event run 4):
1. `base-gate-1`: everyone 3 yd round the tank at the gatehouse: Waylen's band went to (-225.7, 2110.6, 76.9)
   and saw Korban's spot; 0.0% for both damage dealers.
2. `base-plat-2`: Waylen placed at (-200, 2142): it pulled the east-room Corpse Eater pack (a contaminated,
   72 s fight; Waylen 50.0%, Phillip 9.8% while chasing a fleeing Corpse Eater).
   `base-east-a`, `base-east-b`: the same placement with that pack dead - clean.

Results (clean pulls, `baseline-sight.txt` / `fix-sight.txt`):

| build | bot | pull | combat s | out of healer sight s | share | heals received |
|---|---|---|---|---|---|---|
| baseline | Waylen (ranged) | base-east-a | 32.4 | 31.4 | 96.9% | 0 |
| baseline | Waylen (ranged) | base-east-b | 30.0 + 2.4 | 28.5 + 2.4 | 95.0% / 100% | 0 |
| fix | Waylen (ranged) | fix-east-b | 32.4 | 0.0 | 0.0% | 2 |
| fix | Waylen (ranged) | fix-east-c | 30.0 + 2.4 | 0.0 | 0.0% | 2 |
| baseline | Phillip (melee) | base-east-a | 32.4 | 0.0 | 0.0% | 2 |
| baseline | Phillip (melee) | base-east-b | 32.4 | 0.0 | 0.0% | 3 |
| fix | Phillip (melee) | fix-east-b | 32.4 | 0.0 | 0.0% | 2 |
| fix | Phillip (melee) | fix-east-c | 32.4 | 0.0 | 0.0% | 1 |

Healer Korban busy share (`baseline-healer-busy.txt` / `fix-healer-busy.txt`): 97.4% (18 heal / 22 damage)
vs 97.5% (19 heal / 22 damage).

The melee loss did not reproduce on the baseline: the spot behind a Frantic Geist the tank holds at the
gatehouse sees Korban's spot in every clean pull, so the fix's melee pick keeps 180 degrees (`dps_spot
posture=melee angle_deg=180 healer_los=1`). The fix's first pull (`fix-east-a`) is contaminated the same way
as `base-plat-2` (the restart respawned the east-room pack).

`spacing-rows.txt`: every `party_sight`, `dps_spot`, `dps_spot_none` and `healer_spot` row of the clean pulls.
The `healer_spot` rows of both builds are identical (x -227.07, y 2127.93, tank_yd 10.02, candidates 12).

## Rows for docs/bot-events.md

| `Combat.spacing.party_sight` | an in-instance damage dealer (not tank, not healer) in combat in a group: its line of sight to the party healer, the tank and its victim, tested every 500 ms with the healer spot's two-way eye-height test (M2 ignored); a row at combat start, on each change and at combat end. `what` (start / change / end), `healer`, `healer_los`, `healer_yd`, `tank`, `tank_los`, `tank_yd`, `victim`, `victim_los`, `victim_yd`, `x`, `y`, `z` |

`Combat.spacing.posture` gains: dps_spot (a damage dealer's spot in an instance with a live party healer, on a
victim another member holds; one row per pick): `posture` (ranged / melee), `reason` (new / victim_changed /
victim_moved / healer_moved / tank_moved / lost_sight), `victim`, `victim_los`, `victim_yd`, `healer`,
`healer_los`, `healer_yd` (to the healer bot's spot when it has one), `tank`, `tank_los`, `kept` (ranged: the
spot it stands on; melee: it already stands in the picked angle), `walk_yd`, `candidates`, `x`, `y`, `z`;
ranged: `frontal`, `pathed`; melee: `angle_deg` (relative to the victim's facing: 180, 135/225, 90/270);
dps_spot_none (no spot sees the healer or the tank; the band / the spot behind runs): `posture`, `reason`,
`victim`, `healer`, `tank`, `candidates`; ranged: `pathed`, `victim_only`.
