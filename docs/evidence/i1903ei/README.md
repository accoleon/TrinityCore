# i1903ei: the Brewmaster's damage taken and the five sheets against the +24 reference (item 1903)

Offline run: no party was staged. The changes are checked by build, boot, unit tests and by replaying archived hits; no effect in a
fight is measured. Reference: Rq8vjW6TXLaMwYPA#1 (+24, 1646 s). Ours: archives i1903df, i1903dg, i1903dj.

## Stagger, median share of a hit (`stagger-table.txt`)

| kind of hit | reference | ours before | ours after (replayed) |
|---|---|---|---|
| melee | 74.9 | 76.0 | 69.6 |
| physical, reduced by armor | 73.0 | 76.0 | 70.3 |
| physical, ignores armor (bellows) | 43.7 | 79.5 | 40.6 |
| Feast of Misery 1238725 | 43.4 | 88.1 | 40.4 |
| other magic | 43.0 | 44.2 | 40.7 |

Rule: rating = agility x 113% x 3.43 (Shuffle) x 1.10 (High Tolerance) x (1 + 0.80 x missing health); share = rating / (rating + K),
K = 3430 x 1.321 = 4531; a hit armor does not reduce takes 58% of it. The rows after are 2-5 points under the reference because the
replay uses 2420 agility against 2520 and our tank is hit at higher health.
The 1.321 is the Mythic+ season's modifier, so the share is higher outside a keystone season's content tuning.
Not implemented and not needed for this talent build: Ox Stance, Determination 322960, Mantra of Tenacity 451029.
Unchanged because they match: tick 0.5 s of 1/20 of the pool, Purifying Brew leaves 0.40, Quick Sip leaves 0.92, Niuzao 40% of ticks.

## Damage taken by the tank, M per active minute

| | direct | stagger ticks | sum |
|---|---|---|---|
| reference | 9.26 | 7.15 | 16.41 |
| ours before, median of 72 tanks | 2.62 | 2.11 | 4.82 |
| ours after (replayed) | 3.89 | 1.79 | 5.57 |

The replay includes the level fix and leaves the pulls and miss chance as they were. The reference tank is swung at every 0.34 s on
average, ours every 0.76 s: the remaining distance is mostly the size of the pulls, not the rule.

Covered per 100 of hits before absorbs (`tank-cover.txt`), reference / i1903dj: Celestial Fortune 7.6 / 4.3, Vital Flame 7.3 / 5.1,
Imperial Brew 5.9 / 5.0, Celestial Infusion 4.3 / 5.4, Leech 3.3 / 4.1, Gift of the Ox 3.0 / 2.6, Elixir of Determination 2.6 / not among
our 16 largest, Healing Wave 2.0 / 0.6. The new shares pass about 7 more of each 100 as direct damage on armor-reduced hits, 40 to 48 more on
bellows and Feast of Misery. The self heals that fall short are Celestial Fortune and Vital Flame, together about 5.5 per 100.

## Creature miss chance (`creature-miss.txt`, `avoidance.txt`)

| creature | retail | ours before | ours after (rule) |
|---|---|---|---|
| at the player's level (Gatherer, Frostfang, Mauler, Striker) | 2.9-3.1% | 5.1% | 3% |
| one level above (Grizzled Warbringer, Spirit of Hunger) | 1.5%, 0.9% | -, 4.8% | 1.5% |
| two above (The Hoardmonger) | 0 of 4646 | 0 of 1295 | 0 |

Physical abilities that can miss follow the same rule (Shoot 1246847 2.85%, 1311572 2.26%). A creature has no dual wield penalty.
Sentinel of Winter 244100 never misses on retail (0 of 3011) but has LevelScalingDelta 0 in our database, so it will miss 3%.

Brewmaster, of all swings, reference / ours (dg): dodge 53.9 / 65.8, parry 2.6 / 1.6, miss 2.6 / 5.1, hit 40.8 / 27.6. Dodge at equal
Elusive Brawler stacks agrees: about 30% without a stack, 75-77% with one. Ours has a stack more often because fewer swings come
between two Blackout Kicks. No script or stat was changed for it.

## Sheets

Converted (set) pieces keep the two secondary stats of the item they were made from; the log does not carry them. One stat pair per
piece reproduces the logged sheet of four players within 11 rating and the Outlaw's within 20 (`converted-stats.txt`). Many choices of
pieces fit equally, so the pairs are a fit, not a reading. `den-key24.stage` carries them as `crafted_stats`.

The sheet is the logged one at the key start less the potion. Versatility read from hits during the fight is higher (lowest reading:
Arms about 270, Restoration 924, Feral 432 without any potion, against 119, 785, 164 here), so it carries temporary gains and is not used.

The rest of the Versatility gap is Liquid Luster 1295132 (363-425) drunk 2-3 s before the key start by the Brewmaster, Restoration and
Arms players. It lasts 30 s; our party does not do this.

Weapon enchants: Thalassian Phoenix Oil 243734 (8052: 16 Critical Strike and Haste) for Feral, Arms and both Outlaw weapons, Refulgent
Whetstone 237371 (7905: attack power) for the Brewmaster. The shaman's rotation already imbues its weapon and shield. The logged
Brewmaster has no augment rune, so the stage gives it none.

Open: 318 Critical Strike on the Outlaw's logged sheet that no logged aura or item explains; primary stats with every buff are
46-79 under the reference (Restoration 48 over).

Not exercised: the stage file was not loaded by a server, and no bot has used an oil or worn a converted piece yet.

## What a combined party run can check

- Stagger share: melee 69-75%, bellows, Feast of Misery and magic 40-45%.
- `damage_mult` 1.0 on trash hits of a level 90 player (0.869 before).
- Trash misses about 3%, The Hoardmonger 0.
- Pull sheets, secondary ratings without potion (crit / haste / mastery / versatility): Brewmaster 1154 / 215 / 818 / 1123, Feral
  788 / 917 / 1481 / 164, Restoration 1154 / 621 / 634 / 785, Arms 1115 / 1167 / 830 / 119, Outlaw 1041 / 958 / 514 / 747, each within 20.
- Pull sheets are read before temporary Versatility gains, or they will read higher.
- Five weapon enchants present at the key start besides the shaman's.
