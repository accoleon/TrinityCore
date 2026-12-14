# Item 1716: Elemental shaman against its reference players (raid finder Nek'zali, YrXcwT3CxzbGtPQg#1)

Slice i1716el. Every wave is two concurrent raid finder Nek'zali raids of the YrXcwT3CxzbGtPQg#1 roster (the remeasure3
`d` block under a fresh suffix per wave), with `Bot.Stage.SkipFinderItemLevel = 1` in the slice's bots.conf.

| wave | build | stage | encounters | files |
|---|---|---|---|---|
| before | bots fa344a48d4 (unchanged) | remeasure3.stage lines 1-3 + 1163-2342 (p, q) | 2, 3 | before-enc{2,3}-ref-players.{txt,json} |
| after 1 | f3eff6a569 (moving rules; Purging Flames proc check on 470057) | rs.stage (r, s) | 6, 7 | after-enc{6,7}-ref-players.{txt,json} |
| after 2 | 1d2947e016 (proc check on 470057 or 1259101) | tu.stage (t, u) | 8, 9 | after2-enc{8,9}-ref-players.{txt,json} |
| after 3 | 39268ddcc7 (Voltaic Blaze grants Purging Flames) | vw.stage (v, w) | 10, 11 | after3-enc{10,11}-ref-players.{txt,json} |

`summarize.py` prints each Elemental bot against its reference player per kill (summary.txt). `kills.check` is the
in-band kill check of the current server run (156.1-195.2 s).

The telemetry `--players` row "Lava Burst" sums every reference ability named Lava Burst: the reference stores 51505
(the player's, 37 / 35 casts) and 447419 (the ancestors', carrying the same cast count again), so `ref_casts` reads
74 / 70 against Warcraft Logs' 37 / 35 casts (`wcl-ref casts 3470 --difficulty raid-finder --ref YrXcwT3CxzbGtPQg#1
--ability 51505`). Our bots cast 39-48 Lava Bursts per kill: Lava Burst casts are not low.

Kills (all in band 156.1-195.2 s, 0 deaths): before 185.7 / 180.5 s; after 1 189.9 / 180.6 s; after 2 176.8 / 184.1 s;
after 3 173.3 / 166.4 s.

Each bot's damage per second against its reference player (summary.txt): before 0.81-0.88 (median 0.85); after, 12
bot-kills, median 0.86, worst 0.71; waves 1 and 2 each have bots under 0.80, wave 3 is 0.81-1.00. The moving rules
show no measurable gain: the spread between copies of one build (0.71-0.87 in wave 2) is wider than any change.

Where the time goes (bots-events.sqlite of the slice, Combat.metrics.idle_gap and Combat.target.threat_hold): the
Elemental bots are active 132-152 s of a 166-190 s kill against the reference's 153-155 s of 156 s. Stretches of 1 s or
more without a cast sum to 19-39 s per kill (Balance 10-15 s, Shadow 11-14 s); 9-30 s of it while the bot walks (ranged
stand moves of 200-450 yd per kill, the same for every ranged spec) with no instant to cast: these bots have no Frost
Shock (`bots knows <bot> 196840` = 0), Elemental Blast has a cast time, and Flame Shock has a 6 s cooldown. A 6 s threat
hold on an add (Echo of Jawae, Restless Amani) costs about 6 s per kill in some copies.

Lava Burst per hit on Nek'zali: ours 90-107 k (crit every hit), the reference's 100-125 k outside Ascendance, while our
Lightning Bolt (1.06) and Elemental Blast (1.06-1.20) per cast match or beat the reference: a Lava Burst damage
multiplier about 15 % short is the open lead (`bots dmgmods <bot> 285452` lists the modifiers our bot has).
Lava Burst overloads: ours 0.87-1.0 per Lava Burst, the reference's 1.41 (55 for 39, most inside its two Ascendances).

Purging Flames 1259491: 59-64 applications per minute before (every harmful spell), none in waves 1 and 2 (the proc
checks never matched: Voltaic Blaze raises no proc), 2.9-4.5 per minute in wave 3 against the reference's 4.2, all from
Voltaic Blaze 470057. It changes no damage here: the buff's Lava Burst at every Flame Shocked target is not implemented.
