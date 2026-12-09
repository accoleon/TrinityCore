# White swing / Auto Shot per hit: AP/3.5 vs AP/6 vs Warcraft Logs raid finder Ula'tek

Ours: unbuffed non-crit hits (`white-hits.out`, first table: the multiplier from MOD_AUTOATTACK_DAMAGE, physical
percent done and TOTAL_PCT at the bot's lowest in that arm), landed on a Dungeoneer's Training Dummy that keeps
92.0-93.3% of a physical hit after armor (`attack-*.txt`). "pre-armor" = landed / that fraction.
Warcraft Logs: `wcl-ulatek-top-ilvl.tsv` (rankings page 1: unmitigatedAmount = before armor; the boss keeps 0.70-0.78)
and the bots branch `docs/evidence/i1385/run10-hunter/wcl-ulatek-hits.txt` (lower item levels, landed only;
pre-armor estimated as landed / 0.74).

AP is the character attack power with the weapon's (the formula uses it without the weapon's share).

| spec (bot) | ilvl | AP | weapon min-max / speed | ours AP/3.5 min / median (pre-armor) | ours AP/6 min / median (pre-armor) | B/A | Warcraft Logs non-crit (pre-armor) | WCL ilvl |
|---|---|---|---|---|---|---|---|---|
| Marksmanship (Daelin) Auto Shot | 317.8 | 3275 ranged | 321-434 / 3.0 | 27089 / 27723 (29.3k / 30.0k) | 17235 / 17847 (18.7k / 19.3k) | 0.64 | min 15.4-15.8k, avg 16.3-17.7k (est.) | 280-301 |
| | | | | | | | unmit min 15.5-19.8k, median 16.6-21.0k | 327-336 |
| Beast Mastery (Kevyn) Auto Shot | 317.8 | 3275 ranged | 321-434 / 3.0 | 27110 / 32657 (29.3k / 35.3k) | 17265 / 18450 (18.7k / 20.0k) | 0.64 | min 16.5-23.0k (est.) | 288-311 |
| | | | | | | | unmit min 21.3-26.1k, median 28.0-33.2k | 322-336 |
| Arms (Wgwarr) Melee | 295.1 | 3159 | 373-621 / 3.6 | 20269 / 26031 (21.9k / 28.2k) | 12658 / 16719 (13.7k / 18.1k) | 0.62-0.64 | min 16.1k, avg 19.9k (est.) | 286 |
| | | | | | | | unmit min 18.7-21.9k, median 21.5-25.0k | 326-334 |
| Fury (Hrwarr) Melee main hand | 316.3 | 3458 | 203-339 / 2.6 | 5041 / 5684 (5.4k / 6.1k) | 3066 / 3535 (3.3k / 3.8k) | 0.61 | min 3.0k (293), 4.1k (304), 4.7k (323) (est.) | 293-323 |
| Fury (Hrwarr) Melee off hand | 316.3 | 3458 | 230-383 / 3.6 | 3561 / 3876 (3.8k / 4.2k) | 2033 / 2379 (2.2k / 2.6k) | 0.57-0.61 | unmit min 4.1-4.6k, median 10.9-12.7k (mostly enraged) | 330-335 |
| Fury enraged (76856 Unshackled Fury +51%) off hand / main hand | | | | 5621-5908 / 8305-8368 landed | 3147-3548 / 4779-5515 landed | | landed min 2.2k (293), 3.1k (304), 3.5k (323) | |
| Survival (Wghunt) Melee | 317.3 | 3094 | 317-588 / 3.6 | 18911 / 19837 (20.3k / 21.3k) | 12070 / 12922 (13.0k / 13.9k) | 0.64-0.65 | unmit min 19.4-26.9k, median 26.7-36.2k | 326-335 |
| Windwalker (Anders) Melee main hand | 290.5 | 2434-2479 | 146-188 / 2.6 | 9683 / 9939 (10.5k / 10.8k) | 6171 / 6373 (6.7k / 6.9k) | 0.64 | none (rate limited) | - |
| Retribution (Gunnar) | 320.1 | 3341 | 373-621 / 3.6 | Crusading Strikes 408385 replaces the swing: min 7973 | min 8027 (unchanged) | 1.00 | none (rate limited) | - |

Pets (Combat.damage.done, spell 0, any multiplier, landed): Kevyn's Wolf min 2469 -> 1480, Daelin's Wolf 1442 -> 885,
Wghunt's Hound 2742 -> 2201 (Guardian::UpdateDamagePhysical at AP/6).

## Matched item level and primary stat (`wcl-ulatek-ilvl.tsv`, item level 300-324)

Primary stat (Warcraft Logs CombatantInfo strength/agility) against our attack power without the weapon's share
(AP - weapon DPS x 6). Comparison on the minimum non-crit before armor (Warcraft Logs medians carry raid buffs,
Enrage and cooldowns the dummy pass excludes). Weapons from CombatantInfo gear.

| spec | ours: stat-equivalent AP, weapon | ours AP/3.5 min (pre-armor) | ours AP/6 min (pre-armor) | Warcraft Logs unmit min (p10 / median), stat, weapon | AP/6 vs WCL min | AP/3.5 vs WCL min |
|---|---|---|---|---|---|---|
| Marksmanship Auto Shot | 2520, bow | 29.3k | 18.7k | 16.6-22.4k (median 17.2-23.6k), 2321-2639 | -17..+13% | +31..+76% |
| Beast Mastery Auto Shot | 2520, bow | 29.3k | 18.7k | 21.1-24.1k (median 26.3-29.7k), 2370-2749 | -11..-22% | +22..+39% |
| Arms | 2331 (scaled to 2850: AP/6 16.1k, AP/3.5 26.1k) | 21.9k | 13.7k | 17.1-19.9k (median 19.3-22.3k), 2746-2922, 2H | -6..-19% (scaled) | +31..+53% (scaled) |
| Fury, enraged off hand (2H) | 2832, 1H main + 2H off | 6.04k | 3.38k | 3.6-4.3k (p10 5.6-6.5k), 2818-2934, two 2H | -6..-21% | +40..+68% |
| Fury, unenraged off hand | | 3.82k | 2.18k | (same) | -40..-49% | +6..-11% |
| Survival (2H) | 2340, polearm | 20.3k | 13.0k (13.9k at the DB2 274) | 14.9k (Aigara 302, stat 2271, 2H); 18.1k (Цифериус 321, stat 2491, 2H) | -13% / -24% after stat scaling | +36% / +12% |
| Windwalker | 2047, 1H main (AP/6 run: + off hand) | main 10.5k | main 6.7k, off 3.2k, median of both ~5k | dual wield (Balkevar 308): min 4.07k, median 5.2k; 2H staff/polearm: min 13.2-13.7k | in range of the dual-wield player | main hand alone 2x above the dual-wield median |
| Retribution | Crusading Strikes 408385 | 8.5k | 8.6k (not a weapon swing: unchanged) | 9.9-18.9k (408385), 2376-2656 | -13% vs Scimpal 318 | same |

Survival's spec aura 137017 EFFECT_4 (MOD_AUTOATTACK_DAMAGE): the hotfixes database (VerifiedBuild 69497) has 250, the
client DB2 file 274; the bot carries 250.
