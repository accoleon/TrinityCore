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
