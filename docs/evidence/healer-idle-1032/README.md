# healer-idle-1032 - Discipline healer idle time in Shadowfang Keep combat

Slice `slice-i1032`. Party: Halsey (Warrior 73, tank), Korban (Priest 256 Discipline, healer), Waylen (Mage 64),
all `.character level` 22, strategy `native`, grouped with `.bots invite <bot> Halsey`. Pull (`/tmp` script,
per pull): `revive Halsey`; `.bots place` Halsey/Korban/Waylen at (-213.2, 2102.5, 77.0) / (-210, 2098, 77) /
(-215, 2097, 77) map 33; `.bots set Korban power 0 100000`; `.bots set Halsey hp 100`; 3 x
`.bots enemycast Halsey 47131 0` (Frantic Geist, 30 s despawn); `.bots hurt Halsey 3 25`.
Reader: `busy.py <bots-events.sqlite> Korban --run N` (needs `Bot.Rotation.Debug = 1` and the
`Combat.rotation.idle` event of commit c13c149958).

- `baseline-busy.txt` (run 2, the bots tip + the idle event only): 4 windows, 122.4 s alive, 9.0% busy,
  0 heals, 109.1 s of idle on SPELL_FAILED_LINE_OF_SIGHT (the band stand at 24.7 yd, z 73.8, below the stair).
- `after-run3-diningpull-busy.txt`: a real Ghostly Cook / Haunted Servitor / Shadowy Attendant pull (an
  aborted staging spot at (-217.6, 2287.2, 76.9)); the party died; 66.9% busy, idle SPELL_FAILED_MOVING.
- `after-run4-busy.txt` (line-of-sight fix): window 1 70% busy over 20.4 s, 24 Mind Blast casts cancelled
  by movement (`cast_cancelled` moving); windows 2-4 end after 1.4 s: the band chase walks Korban into
  areatrigger 2408 (the box below the entrance) and she leaves the instance (`navlink areatrigger` enter 2408,
  `executor map_change` 33 -> 0).
- `after-run5-busy.txt` (+ no band re-issue during a cast): the same port-out in both pulls.

## Run 2 - the tank-anchored healer spot (commit 93177e22aa)

Staging: `pull.sh <healer> <label> <tx> <ty> <tz>` (console lines through `con.sh`): tank Halsey at the
gatehouse between the entrance hall and the courtyard, (-220, 2135, 81.2) (Disc) / (-221, 2126, 80) (Holy),
45+ yd from trigger 194 and 36+ yd outside box 2408; healer and Waylen 3 yd behind; 3 x Frantic Geist
47131 `.bots enemycast Halsey 47131 0`; `.bots hurt Halsey 3 25`; health and mana restored every pull.
Holy Paladin: Amelia, `.character level` 22, `.bots spec Amelia 65`, invited while on map 0.

- `r2-baseline-busy.txt` (binary 8f9ac82591, the run-1 build, event run 6): gatehouse 94% busy (8 heal /
  12 damage), entrance (-213.2, 2102.5, 77.0) 35% busy with 19.8 s on SPELL_FAILED_LINE_OF_SIGHT. The
  gatehouse spot did not reproduce the line-of-sight loss on the run-1 build.
- `r2-after-disc-busy.txt` (binary 93177e22aa, run 7, Korban): gatehouse 97% / 97%, entrance 88% (2.4 s
  SPELL_FAILED_LINE_OF_SIGHT at the despawn); no port-out, no areatrigger map change.
- `r2-after-holy-busy.txt` (run 7, Amelia): 85% / 88%, no gap longer than a GCD: 27 `no_rule_matched`
  (standing, not moving) idle events - Holy Shock and Judgment on cooldown, the tank above the Flash of
  Light band, Crusader Strike out of melee reach; the Holy rotation has no ranged filler.
- `r2-after-holy-contaminated-busy.txt`: the first Holy pull, joined by a courtyard Corpse Eater / Frantic
  Geist pack still in combat from an earlier wipe; Amelia died (not a staged window).
- `r2-healer-spot-events.txt`: every `Combat.spacing.posture what=healer_spot|healer_spot_none` row of run 7.
