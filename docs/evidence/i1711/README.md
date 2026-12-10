# Sszorak (DungeonEncounter 3420), raid finder wing 3318: the raid reaches and kills Sszorak; the kill is outside the reference band

Slice `i1711`, branch `slice/i1711`. Config: `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3318"` (`"3317"` for the
wing 3317 run), `Bot.Raid.PartiesPerWing = 3`, `Bot.Debug.SpellHits = 1`, `Bot.Debug.CombatMetrics = 1`. Every roster is
`docs/evidence/i1385/run59-gear/wing1-sj.stage` under a fresh suffix (`wing-all-<s>.stage`, three raids of 25), with the
previous roster's `release-*.stage` staged first after each restart.

Reference: one retail raid finder kill, `docs/reference/venomous-abyss-wcl/3420-sszorak.txt` in the root repo (Warcraft
Logs tCNKL8W2hpzHYmRF fight 1): 138.3 s, Dig In at 125.0 s, raid damage done 3.10 M/s, taken 733 k/s, 4 deaths. Band:
a kill from 138.3 s to 172.9 s.

## Result

| roster | build | Sszorak pulls (kill time, deaths) |
|---|---|---|
| n (run 2) | nav link chain | 251.1 s, 250.8 s; 0 deaths (`run2-pull-3420-e24/e25`) |
| k, first lap (fresh) | 8e86df09c6 (chain + stall probe) | 254.8 s, 253.0 s, 256.9 s; 0 deaths, no wipe (`run4-pull-3420-e32/e33/e34`) |
| k, second lap (the raid finder queued the same raids again) | 8e86df09c6 | 262.5 s, 253.7 s, 266.1 s; 0 deaths |
| j (fresh) | 3c743f253f (+ Raging Crosswinds on ten players) | 263.0 s, 277.0 s, 253.8 s; 0 deaths, no wipe (`run5-pull-3420-e50/e51/e52`, `run5-acceptance.txt`) |

Every raid of every roster since the chain build reaches Sszorak organically from the zone-in (finder-formed, fresh
instance). No kill is inside the 138.3-172.9 s band: the raids kill at the raid finder median pace (the earlier target
was 259 s), about 1.83 times the reference kill.

Wing 3317 on the chain build (`wing3317-closes.txt`, `encounters.txt` rows 41-46): three finder-formed raids kill
Entombed Sentinels (215.9, 243.1, 268.4 s) and Vashnik the Malignant (209.1, 189.8, 220.8 s), 0 deaths.

## Reach: the nav link chain

`BotDungeonMgr::PlanNavChain` floods the navmesh islands joined by the map's nav links and returns the shortest chain of
links from the bot's island to the target's island; `TryNavLinkApproach` and `TryNavLinkCross` follow that chain instead
of one mouth picked by straight-line gain, and the route walk (`AdvanceRoute`, the `boss_left` walk) uses it. From
Mor'zahi's Tomb the chain is the west bridge (link 16), the venom hall, the Sszorak causeway (link 17); the east bridge
(link 15) into the floorless entrance corridor is never chosen. Follow-ups on the same branch: a chase ends a held chain
approach; a chain approach re-plans when its time runs out; the stall probe aims at the spawn-anchored guide step; a fall
probe over a floor seam in the venom hall stands (`run3-link17-stalled-pingpong.txt`).

The entrance corridor (x 362-376, y 74-146, z 516-519) has navmesh polygons and no collision floor (`leader-falls.txt`,
`leader-va-chokepoint-367-74.txt`): a map-data question, the class of closed item 1598. The bots no longer walk it.

## Why the kill is outside the band (`run4-vs-reference.txt`, `wcl/sszorak_vs_reference.py`)

- Sszorak's health is the retail value: 429.3 M dealt in both the reference and every bot pull.
- Raid damage done: 1.67-1.70 M/s against 3.10 M/s. The kill time is health over raid damage, so the gap is all damage
  done.
- Same item level: reference median 327 (`players` of the cached fight), bots 326-331.
- Not uptime: every damage dealer lands damage at least every 2.5 s through the pull (gaps over 2.5 s total 0-17 s per
  damage dealer; only healers idle). The reference players are active 97-99%.
- Not a boss-wide modifier: the bot/reference ratio differs per spec (Shaman-Elemental 1.31, Mage-Arcane 1.04,
  Warlock-Affliction 0.62, Warrior-Arms 0.42, Paladin-Retribution 0.40, Hunter-Marksmanship 0.39, Mage-Frost 0.44,
  Evoker-Devastation 0.21); physical and magic specs both fall short. Against the Warcraft Logs raid finder medians the
  same bots are at 0.9-2.1 (`vs_ref` in the pull reports).
- Dig In (1286033) is aura 87, +30% damage taken, cast at 125 s as in the reference.

So the band needs about 1.5-1.8 times the bots' per-spec damage at the same gear: spec damage, item 1716.

## Mechanics against the reference

Damage taken per second by ability, bot mean of pulls 32-34 against the reference (pulls 50-52 with ten Crosswinds bearers: `run5-vs-reference.txt`):

| spell | ability | bots k/s | reference k/s |
|---|---|---|---|
| 1285965 | Ula'tek's Presence (environment, every player) | 0 | 230.0 |
| 1285998 | Mutilated Gash | 33.8 | 225.7 |
| 1306120 | Venomous Surge (detonation) | 114.4 | 36.5 |
| 1287205 | Viscous Cyst | 0 | 75.0 |
| 1287083 | Tempest | 4.3 | 37.6 |
| 1 | Sszorak melee | 0.3 | 36.1 |
| 1285999 | Mutilate | 8.4 | 35.7 |
| 1285616 | Raging Crosswinds (blast) | 8.6 | 19.8 |
| 1312219 | Raging Crosswinds (tick) | 2.2 | 7.3 |
| 1312156 | Venomous Surge (tick) | 7.2 | 6.4 |
| 1277101 | Ravage | 4.5 | 5.8 |

- Ula'tek's Presence and Viscous Cyst are not scripted: they hit every reference player (about 1.4 M and 0.5 M each).
- Mutilate (1277031) is a 70° cone of 30 yd (SpellRadius 10, ConeDegrees 70) at the tank, repeated by 1277027's dummy
  (base points 3 in raid finder); it struck about 17 players per cast in the reference and put Mutilated Gash on them.
  The script uses one 120° cone of 15 yd, and the bots stand out of it: one victim.
- Venomous Surge detonations hit 54 times per cast as in the reference (50), but for 125 k a hit against 50 k.
- Sszorak's melee lands about 3 k a hit (reference about 170 k): every Venomous Abyss boss has `DamageModifier` 1 in
  `creature_template_difficulty`.
- Raging Crosswinds: the reference marks ten players (five 1285425, five 1285453) at 49.5 s and 108.2 s; the script
  marked four. Fixed on this branch (3c743f253f): pulls 50-52 mark ten at 57.5, 116.2 and 207.6 s, and the tick
  damage meets the reference (6.2 against 7.3 k/s); the blast is higher (30.3 against 19.8 k/s) because the bearers
  stand within 8 yd of two to four others. The script excludes only Sszorak's victim, so the off-tank can carry the
  winds (Halseyja at 116.2 s, Halseyjb at 57.4 s, Halseyjc at 207.6 s); the reference marks no tank.
- Deaths: 0 in every bot pull; 4 in the reference.

None of these lengthens the kill; with them the raid takes more damage, not less.

## Ravage tank swap and bearers (pulls 32-34, `Server.log` of the 8e86df09c6 boot)

Ravage (1277101) victims in order:
- instance 27: Halseyka 21.6, Elrondka 68.0, Halseyka 80.3, Elrondka 159.5, Halseyka 171.6, Elrondka 218.3, Halseyka 230.8 (the 9.3 s Ravage struck no player);
- instance 28: Halseykb 9.7, Elrondkb 21.7, Halseykb 68.0, Elrondkb 80.5, Halseykb 159.5, Elrondkb 172.1, Halseykb 219.0, Elrondkb 231.0;
- instance 29: Elrondkc 9.3, Halseykc 21.6, Elrondkc 67.9, Halseykc 80.3, Elrondkc and Halseykc 159.6, Halseykc 172.0, Elrondkc 218.1, Halseykc 230.6.

The tanks alternate every Ravage, as the reference does (Blood death knight, Guardian druid, Blood, Guardian); one cast
in instance 29 struck both tanks.

Raging Crosswinds blast, players within 8 yd of each bearer (the bearer included): instance 27: 1, 1, 2, 1 / 3, 3, 3, 4 /
3, 1, 2, 1; instance 28: 1, 1, 3, 3 / 2, 2, 1, 1 / 1, 1, 1, 1; instance 29: 3, 3, 1, 3 / 2, 1, 2, 2 / 1, 1, 1, 1.

Pulls 50-52 (`run5-ravage-crosswinds.txt`): the Ravage tanks alternate in instance 30 (the 9.1 s cast struck both);
in instances 31 and 32 the same tank takes the Ravage before and after Dig In (78 s apart, past the 25 s Ravage
vulnerability), and the 9 s cast in instance 32 struck no player.

## Framework defect seen

`./stack.sh stage` sent within about a minute of a boot reports `the worldserver did not start 'bots stage ...'`, and
the worldserver then aborts: `terminate called after throwing an instance of 'boost::wrapexcept<boost::system::system_error>'
what(): send: Broken pipe [system:32]`, `Caught signal 6` (the reply is written to the console socket the client has
closed). Staging after the `ready...` line and a further minute works.

## Files

`run4-pull-3420-e32/e33/e34.{txt,json}` (`telemetry encounter --wcl`), `run4-vs-reference.txt`, `run2-pull-3420-e24/e25`,
`run1-pull-3420-e18/19/20`, `wcl/` (scripts; `sszorak_vs_reference.py` reads only the stored reference file),
`encounters.txt`, `wing3317-closes.txt`, `acceptance.check`, `setup.check`, the roster files, the run 1 trace files
(`guide-steps-explorers-sszorak.txt`, `route-boss-left-sszorak.txt`, `navlink-approach-refusals-tomb*.txt`,
`leader-falls.txt`, `leader-va-chokepoint-367-74.txt`, `nav-links-3004.txt`, `gameobjects-3004.txt`,
`nav-approach-experiments.patch`), `RAW-WINDOWS.md`.
