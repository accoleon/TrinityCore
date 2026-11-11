# Item 767 - melee DPS behind the target, the tank keeps its attackers in front

Slice `slice-i767`. Party: Postank (protection warrior 73), Posheal (holy priest 257), Posrogue (outlaw rogue 260),
Posmage (frost mage 64), Poshunt (beast mastery hunter 253), level 20, all-bot Dungeon Finder queue into the
Stormwind Stockade (LFG dungeon 12, map 34). Raw windows: `RAW-WINDOWS.md`. Round driver: `round.sh`.
Config keys for `configs/bots.d/bots.conf`: `bots.conf.keys`.

## Staging used on the slice (differs from vplan rev 1)

- vplan step 27 `.bots dungeon fill Postank` does not seat anything: a bot is "a synthetic stand-in ... without
  applying the fill" and the reply ends `why: not waiting in the finder`. The slice used the brief's route:
  `./stack.sh party` + `Bot.Dungeon.QueueWithoutPlayer = 1` + `Bot.Dungeon.DungeonId = 12` (slice conf), which
  seated tank/healer/3 damage in guid order and reached `in dungeon 5`.
- vplan steps 22-26 `.bots spec` answer `Bot '<n>' is in combat; retry out of combat.` while the fresh bots fight
  where they were created; they were retried out of combat (all five then answered `specialization: <name>`).
- `Bot.Dungeon.Goal.Enabled = 0` (slice conf) held the party at the entrance; with it on, the run pulls the first
  room and wipes (`wipe 1`, `wipe 2` lines).
- The summon-on-healer geometry needs the `.bots place` step: tank and healer stand on one spot with one facing
  (`.bots position`: both (66.8, 0.8) orientation 6.27), so golem B spawns where golem A did, in front. Placing the
  healer 8 yd behind the tank (59.7, 0.9) put B 3 yd behind it.
- In every round the ranged band (20-25 yd behind golem A, which faces the tank) carried Poshunt onto the Petty
  Criminal spawn at (93.2, -0.1), so the first room joined each fight within ~10 s. The tank's step and the
  0-of-M reading below come from those fights.

## Results

| | keys on (boot period + rounds 1, 3) | keys off (round 2 period) |
|---|---|---|
| `takes the spot behind` (observable 1) | 29 (boot period), 5 in round 3's file | 0 |
| `steps back from` (observable 3) | 20 (boot period), 3 in round 3's file | 0 |
| Posrogue posture lines >= 90 deg | 34 of 64 | 6 of 14 |

- Rogue on golem A, round 1: `20:42:25 ... Bot 'Posrogue' takes the spot behind 'Harvest Golem' (entry 36): its victim
  is 'Postank'`, then `20:42:26 ... is in melee range of 'Harvest Golem' (entry 36): 0.0 yd ..., 180 deg off its
  facing`; geometry line: bot (70.79, 0.75), golem (70.65, 0.75) facing 3.13. Recomputed: bearing golem->rogue 0.00,
  minus 3.13 = 3.15 rad = 180 deg.
- Tank, round 3: `20:54:06 ... Bot 'Postank' steps back from 'Riverpaw Poacher' (entry 46250): 7 of 7 attackers
  outside its front arc, 3.0 yd`, then `20:54:08 ... 0 deg off its facing, 0 of 11 attackers behind`; the geometry
  line lists all 11 attackers `in reach, in front`, tank (103.49, -0.70) facing 5.40. Independent reading
  `20:54:09 Bot 'Postank' is online at (103.5, -0.7, -25.6) map 34, orientation 5.40.` Recomputed for Rowdy
  Troublemaker 21 at (102.03, -2.56): bearing 4.05 rad, minus 5.40 = -77 deg, inside the +-90 deg front arc.
- Keys off does not keep the rogue under 90 deg: a mob chasing the tank turns its back to whoever follows it
  (round 2: 98 and 176 deg on golem A with no `takes the spot` line).

## Check

`tools/observe/observe slice-i767 check --since-boot docs/evidence/767/keys-on.check` (run after the keys-on
`reload config`; `--since-boot` reads from the last config-reload roll): 4 passed, 0 failed.
