# Item 1712: Arms and Retribution on The Twin Fangs (3421, raid finder) against vNkXcCVTYx2p8BZD#1

Slice `i1712k`, base bots 1ee5b6ac78 (i1712j landed: entrance quests, ranged-only far priority adds). Three concurrent raids per
wave from `before-wave.stage` (vNkX twice + YrXcwT3CxzbGtPQg#6, `finder 3316` + `cleared 3470`); `arms-wave.stage` and
`after-wave.stage` are the same file with other name suffixes (`mkwave`: the composed file's second copy already ends in `a`,
so `--suffix` collides). Each wave's bots were logged out (`park-*.stage`) before the next restart.

| wave | build | pulls |
|---|---|---|
| before | 1ee5b6ac78 | 1 2 3 |
| arms | Unhinged, Deep Wounds rolling, Anger Management on Avatar, Concussive Slam once per Slam | 4 5 6 |
| after | fd54cc5b36 (arms + Tempest of the Lightbringer + Divine Storm on two enemies; a dead Deep Wounds mastery script that added 0 %, removed before the Nek'zali wave) | 7 8 9 |
| Nek'zali | fd54cc5b36 + the dead script removed | 10 11 |

`pulls.txt` (`pulls.py`): kill time, raid k/s, ratio to vNkX 3418 k/s, Arms and Retribution k/s per pull.
`arms-abilities.txt`, `ret-abilities.txt` (`spec_abilities.py <sqlite> <spec> side=encs...`): per ability, per player of the
spec pooled per wave: k/s, hits/min, per hit, crit %, casts/min. Telemetry per pull: `before-enc*.txt/json`,
`arms-enc*.txt/json`, `after-enc*.txt/json`, `*-players.txt` (`--ref --players`), `nekzali-enc*.txt/json`.

## Arms (reference Warrior-Arms 1: 295 k/s over 158 s)

| ability | retail (Warrior-Arms#7) | ours before | ours after | cause / fix |
|---|---|---|---|---|
| Mortal Strike 12294 | 44 casts (16.5/min), 20 of them one per two Bladestorm strikes at ~1 s intervals (casts at 20.9-25.4 s, 62.6-68.3 s, 96.4-103.0 s, 136.1-143.7 s); 64 hits, 115 k/hit | 9.7 casts/min, 19.0 hits/min, 77 k | 22.7 hits/min (39 Unhinged casts over 9 Bladestorms), 77 k | Unhinged 386628 had no script: `spell_warr_bladestorm_strike_unhinged` (50622) counts each strike in the channel's `spell_warr_bladestorm_unhinged` and casts a triggered Mortal Strike every effect 0 (2) strikes |
| Concussive Slam 1300660 | 27 hits for 28 Slam/Heroic Strike casts (1.0 per cast) | 35.3 hits/min, 9.4 k/s | 17.1 hits/min, 4.7 k/s | the 12.1 2pc fired on every Heroic Strike hit, the Sweeping Strikes copy included: now on the explicit target only |
| Avatar 107574 | 3 casts in 160 s (2.6, 59.3, 122.0 s) | 3 per pull (90 s) | 5-6 per pull | Anger Management's Arms list was Colossus Smash, Warbreaker, Bladestorm, Ravager; the spell text is "Avatar and Colossus Smash" (Fury: Avatar and Recklessness) |
| Deep Wounds 262115 | 283 ticks, 11.5 k/tick | 59 ticks/min, 4.1 k | 67.5 ticks/min, 4.4 k | "remaining damage will be added to the new Deep Wounds": SPELL_ATTR10_ROLLING_PERIODIC set (debug: estimate 1722 -> 2915 on a refresh); our uptime is still half of retail's |
| Bladestorm 446035 | 4 casts, ~40 s apart, 20 hits/cast | 3 per pull (90 s), 14.3 hits/min | unchanged 3 per pull | not fixed: Unrelenting Onslaught's cooldown cut does not show (see Next) |
| Execute, Overpower, Heroic Strike, Slayer's Strike, Reap the Storm | per hit 116 / 115 / 138 / 98 / 83 k | 96 / 83 / 94 / 69 / 66 k | 106 / 88 / 98 / 79 / 66 k | a uniform ~0.8 per-hit factor remains: not the mastery (Master of Arms 1258398 is up at 25.9 % and covers these class masks) |

Arms pooled per player: before 175.5 k/s, arms wave 168.1, after 183.6 (vNkX rosters 189.5/182.6 -> 197.6/209.1).

## Retribution (reference Paladin-Retribution 1/2: 277/218 k/s)

| ability | retail (#5 / #6) | ours before | ours after | cause / fix |
|---|---|---|---|---|
| Divine Storm 53385 | 22.1 / 18.7 casts/min, 2.37 / 1.72 hits/cast, 45 / 43 k/hit | 2.9 casts/min, 40 k | 15.2 casts/min, 2.1 hits/cast, 32.8 k | rotation: Divine Storm with two enemies within 8 yd (SimulationCraft `ds_castable`), not while Divine Arbiter waits for a Verdict or Empyrean Legacy is up |
| Tempest of the Lightbringer 224239 | one per Divine Storm hit, 7.7 / 7.3 k | absent | 26.9 hits/min, 5.9 k | talent had no script: `spell_pal_divine_storm` casts 224239 at each hit in front within effect 0 yd, at effect 1 % (`spell_pal_tempest_of_the_lightbringer_wave`) |
| Final Verdict 383328 | 8.6 / 9.4 casts/min, 91 / 101 k | 20.0/min, 61 k | 6.5/min, 68 k | per hit 0.68 of retail |
| Divine Arbiter 1306923 | 29 / 33 hits, 139 k | 5.8 hits/min, 103 k | 5.0/min, 107 k | not fixed |
| Dawnlight 431380 | 141 / 126 ticks, 30 / 32 k | 21.1/min, 22 k | 23.1/min, 22 k | not fixed |

Retribution pooled per player: before 130.6 k/s, after 131.4. Divine Storm + Tempest + Final Verdict went 25.2 -> 27.4 k/s;
Divine Arbiter fell 10.0 -> 8.9. Divine Storm and Final Verdict both deal ~0.7 of retail per hit while Judgment, Blade of
Justice, Crusading Strikes and Hammer of Wrath match retail: a Holy Power spender multiplier is missing (see Next).

## Nek'zali regression (fd54cc5b36, `nekzali-wave.stage`, reference YrXcwT3CxzbGtPQg#1 2042.5 k/s)

| enc | kill s | raid k/s | ratio | deaths |
|---|---|---|---|---|
| 10 | 139.9 | 2207.4 | 1.08 | 0 |
| 11 | 139.5 | 2214.5 | 1.08 | 0 |

i1712j's two pulls on the same file: 142.0 / 139.2 s, 1.06 / 1.09.

## Acceptance

`final.check` (`observe i1712k check`): the migrations' `updates` rows, the script rows, no Deep Wounds mastery row, two kills.
