# Item 1716: Fire mage per-cast gap, Fevered Incantation streak (Nek'zali the Soulcoiler 3470, raid finder)

Slice i1716fp, build 8074072cd3 (bots ac31d43277 + the Fevered Incantation fix). Two concurrent raids from
`wx.stage` (the raidbuffs w/x roster with the flask give lines), one boot.

- `after-e1-ref-players.txt`, `after-e2-ref-players.txt` (and `.json`): `telemetry i1716fp encounter N --ref
  YrXcwT3CxzbGtPQg#1 --players --stage wx.stage`. Kills 176.0 s and 156.8 s (band 156.1-195.2 s).
- `fire4.check`: both kills in band, no wipe (`observe i1716fp check --since-boot`).
- `ref-fevered-incantation-events.txt`: `wcl-ref events 3470 --difficulty raid-finder --ref YrXcwT3CxzbGtPQg#1
  --ability 383811,419800` - the reference's stacks build to 4 and refresh across the Intensifying Flame 419800 hits
  of every Ignite tick; only a mage spell's non-crit removes them.

Fire bot (Mage-Fire 1), ours / reference:

| | before p | before q | after x (raidbuffs) | after e1 (w) | after e2 (x) | reference |
|---|---|---|---|---|---|---|
| ratio (dps) | 0.76 | 0.76 | 0.87 | 0.78 | 0.82 | 1 |
| Fevered Incantation 383811 uptime % | 41.7 | 46.1 | 52.9 | 50.0 | 55.1 | 64.0 |
| Fired Up 1257350 uptime % | 42.9 | 41.8 | 51.3 | 46.0 | 36.0 | 62.6 |
| Pyroblast casts / per cast | 58 / 69259 | 64 / 74149 | 66 / 87941 | 59 / 82888 | 62 / 78919 | 67 / 93105 |
| Pyroblast crit % | | | 69.7 | 64.4 | 67.2 | 70.0 |
| Hot Streak! 48108 per min | | | 19.3 | 16.7 | 19.1 | 22.3 |
| Combustion 190319 uptime % | | | 23.1 | 18.2 | 18.1 | 25.0 (13.0 s each) |

Hot Streak! economy (sources of each gain; reference from its damage and aura events, crits from amount /
unmitigatedAmount > 1.5): reference 58 Hot Streak! = Fire Blast 29 + Pyroblast 26 + Fireball 3, Heating Up 62 =
Pyroblast 28 + Fire Blast 18 + Fireball 16, 49 Pyroblast crits. Ours e1: Hot Streak! Fire Blast 28 + Pyroblast 16 +
Fireball 3; Heating Up Fire Blast 20 + Fireball 17 + Pyroblast 16; Pyroblast crits 38 (59 x 64.4%), about 6 of them
landing on a Hot Streak! already up (wasted). The gap is the Pyroblast-sourced Hot Streak! (16-18 vs 26).
