# +24 Den of Nalorakk: how the reference tank survives the first gather's stand, and why ours dies (item 1903)

Reference: raider.io 26582959, Warcraft Logs `Rq8vjW6TXLaMwYPA#1`, read offline from the Warcraft Logs cache (no query).
Window 1 = fight time 28-60 s (the first gather's stand at 31 s: route pulls 1-8, 17-19 creatures). Window 2 = 107-140 s
(route pull 10), reference only: no +24 party of i1903bv reached route pull 10 (every one wiped on the first gather).
Ours: `$RUNTIME_ROOT/evidence/i1903bv/bots-events-final.sqlite.zst`, the 18 +24 parties that reached the stand (run 3 a c e f
g h i, run 4 k m n o p q r, run 5 t u v w); window = the tank's chain 12 `stand` row -3 s to +29 s, cut at the tank's
death; rates pooled over 282 tank-alive seconds. 16 of the 18 tanks die in the window, 1.2-19.3 s after the stand.

Units: damage "after mitigation" = after armor, versatility and damage-taken modifiers, before absorbs (Warcraft Logs
`amount + absorbed`, our `original`), so both sides are on one scale. Avoided swings are valued at the mean landed hit of
the same creature.

Readers (this directory): `wcl.py` (cache reader), `ref_survival.py FROM TO` (-> `ref-w1.txt`, `ref-w2.txt`, json),
`ours_survival.py DB RUN:SUFFIXES...` (-> `ours-w1-bv.txt`, json), `stagger.py` (-> `stagger-w1.txt`), `dodge.py`
(-> `dodge-w1.txt`), `stand_state.py` (-> `stand-state.txt`), `death_recap.py` (-> `death-recap-bv.txt`). The scratch
copy of the database and the cache index are in `$RUNTIME_ROOT/scratch/i1903-survival24/`.

## The answer in one paragraph

The per-second balance of health is nearly the same on both sides (reference: 421k/s taken, 398k/s healed; ours: 390k/s
taken, 347k/s healed), and our tank takes *fewer* swings (2.45/s against 5.8/s). What differs is the damage that is
deferred in Stagger and never shows in "taken" until it ticks. The reference clears about 76% of what it staggers (nine
Purifying Brews in 32 s, one every 3.2 s, plus three Celestial Infusions and a Black Ox Brew); ours clears 36% (one
Purifying Brew every 5.8 s). And a third of the swings on our tank come from behind it, where nothing is dodged or parried:
those 32% of swings carry 59% of the melee damage that lands. With the pool counted as health already lost (health minus
pending Stagger), the reference loses 156k/s and ours 335k/s; our tank also reaches the stand with less: 53% health and a
pool of 0.68 of its maximum health (reference 65% and 0.34). Its pool climbs to 2-4.7 times its maximum health; in the last
8 s before each death the Stagger ticks remove 1.5M (190k/s), a third of the damage that kills it.

## Ranked survival terms (window 1)

"Effect" = how much of our tank's effective health loss per second (health lost + Stagger pool growth - healing: ours
335k/s, reference 156k/s) the term accounts for, computed as the change if ours matched the reference on that term alone.
Terms interact (1 and 2 both feed the pool).

| # | term | reference | ours | effect on ours (k/s) | likely cause |
|---|---|---|---|---|---|
| 1 | Stagger cleared, share of the staggered damage | staggered 1207k/s in, ~913k/s cleared (76%): Purifying Brew 9 casts (30.2, 37.1, 40.0, 41.8, 46.5, 49.7, 52.8, 54.9, 58.6 s) clear ~692k/s (Gai Plin's Imperial Brew heals 25% of it: 173k/s amount), the rest by Celestial Infusion x3, Black Ox Brew x1; pool (tick x20) 0.3-2.2x max health | staggered 683k/s in, 247k/s cleared (36%), all Purifying Brew: 49 clears in 282 s (one per 5.8 s, 60% of the pool each); Celestial Infusion 0.4 and Black Ox Brew 0.1 per party; pool 0.7x max health at the stand, 2.05x median at +12 s, 2.0-4.7x at death | **-272** (36% -> 76% of 683k/s) | rotation: the tank casts 1.1 GCD abilities/s against 1.5/s (Keg Smash 0.17/s vs 0.22/s, Tiger Palm 0.10 vs 0.19, Blackout Kick 0.09 vs 0.19), so less Brew cooldown reduction; Purifying Brew is spent late (2 casts refused "the Stagger pool did not drop by a quarter"); Celestial Infusion and Black Ox Brew rarely cast. The core's Purifying Brew (60% of the pool) and Gai Plin's 25% heal match retail's ratio. |
| 2 | Swings from behind the tank (cannot be dodged or parried) | none seen: the reference's dodge share of all swings, 56%, equals our dodge share of front swings, 59%; 36% of its swings land | 224 of 690 swings (32%) from behind (`front` false): 212 land (95%) = 538k/s of the 914k/s melee that lands; Thornclaw Gatherer 128 of them. Front swings: dodge 59%, miss 7%, parry 2%, land 32% | **-254** (538k/s landed -> 205k/s at the front landing rate; one third direct, two thirds into the pool at our 36% clear share) | positioning: at the stand the pack wraps around the tank; the reference holds the pack on one side. The dodge mechanic itself matches: after a landed swing (Elusive Brawler stacks) ours dodges 84% of front swings, after a dodge 34%; the reference 80% with Elusive Brawler, 34% without. |
| 3 | Mitigation per landed hit | Thornclaw Gatherer swing 1031k raw -> 587k after mitigation (43% mitigated) | Thornclaw Gatherer 685k after mitigation (raw ~1068k: 970k before armor at a 9.2% versatility reduction); armor share 29.5%, versatility 9.2% | **-110** (14% of 1031k/s landed) | stat: versatility rating 730-925 against the reference's 1486 (damage reduction 7.7% + 1.5% Mark of the Wild against 13.8% + 1.5%); ~3 points unexplained (no damage-taken aura on the reference identified). Armor matches (1712-1802 vs 1803). |
| 4 | Self-healing | 325k/s: Celestial Fortune 72, Vital Flame 71, Gai Plin's 52, Leech 45, Gift of the Ox 37, Refreshing Drink 26, Health Potion 19 | 204k/s: Gai Plin's 51, Celestial Fortune 49, Vital Flame 33, Gift of the Ox 19, Health Potion 19, Leech 15, Refreshing Drink 12 | **-121** | rotation and damage done: Leech and Vital Flame scale with what the tank deals and heals (our Brewmaster deals 0.36 of the reference per in-combat second, `i1903-audit24`); Gift of the Ox 41 orbs in 32 s on the reference; leech rating 555 vs ~306 from our gear's Leech tertiaries |
| 5 | Absorbs other than Stagger | 143k/s: Celestial Infusion 80 (uptime 49%), Elixir of Determination 40, Soulcoil Barrier 17, Yu'lon's Grace 5 | 53k/s: Celestial Infusion 25 (uptime 35%), Elixir 14, Soulcoil 11, Yu'lon's 3 | **-90** | rotation: Celestial Infusion 3 casts vs 0.4 per party |
| 6 | Stand entry state | health 65%, pool 0.34x max health (health minus pool +0.31x) | median health 53%, pool 0.68x (health minus pool -0.15x) | 0.46x max health = 680k at the stand | the gather: our tank arrives having staggered the gather's swings without purifying them down |
| 7 | Shuffle uptime | 100% (every landed swing) | 68%; landed melee staggered 75% with Shuffle, 50% without | -20 at our clear share (55k/s moved from the pool to direct damage); more once clearing improves | rotation: Keg Smash / Blackout Kick cadence |
| 8 | Earth Bolt (Earthwhisper Tender) | 4 begin, 4 interrupted, 0 land | 4.5 begin, 1.7 complete per party; 56k/s after mitigation, 23k/s health on the tank; 1.7 kicks per party land on a target not casting | -23 | interrupt assignment and timing |
| 9 | Healer on the tank | 73k/s (Chain Heal, totems, Riptide, Earth Shield) | 143k/s | **+70 (ours better)** | the reference healer spends on Razor Dive targets (Restoration takes 263k/s, 202k/s of it Razor Dive) |
| 10 | Swings received | 5.8/s (Thornclaw 2.5/s) | 2.45/s (Thornclaw 1.4/s); Arms takes Territorial Matriarch and Thornclaw melee (36k/s) | **ours better** (the reference holds the whole pack) | threat: the pack is not all on our tank |
| 11 | Damage multiplier after absorbs | - | `damage_mult` 0.869 cuts 55k/s after absorbs (Stagger absorbs the hit before it) | +55 (ours better) | core: creature damage multiplier applied after the absorb |
| 12 | Kill speed | party 6.64M/s into the pack; 5 deaths in the window (4 Curious Yearlings 45-54 s, a Starvation Effigy); the rest of the pack lives 66-122 s (Thornclaw Gatherers die 93-104 s) | 1.48M/s pooled (median 1.35M/s); median 0 deaths, 15 units in the window | not a term inside the window (the reference also fights 13-18 creatures for 30 s); it makes ours face the pack ~4.5x longer | damage (`i1903-audit24`) |

Defensive cooldowns: the reference tank uses Invoke Niuzao (78% uptime from 30.1 s), Celestial Infusion x3, Black Ox Brew,
a Health Potion and Light's Potential in window 1; Fortifying Brew is up 100% of window 2 (with Stoneform). Ours casts
Invoke Niuzao 0.9, Health Potion 0.6, Fortifying Brew 0.1 per party in the window. No Dampen Harm, Diffuse Magic, Zen
Meditation, Ring of Peace or Leg Sweep in either window 1; Ring of Peace once in the reference's window 2. Party: the
reference keeps Die by the Sword 25%, Barkskin 38%, Survival Instincts 13%, Astral Shift 38%, Feint 17%; ours casts Die by
the Sword 0.4, Barkskin 0.1, Evasion/Cloak of Shadows 0.2 per party, no Astral Shift. Enemy-side reductions (Breath of
Fire, Keg Smash debuffs, Mystic Touch) are not separable in the cache (no Debuffs page for the window); Breath of Fire 7 vs
2.2 and Keg Smash 7 vs 2.6 casts per window (ours per ~16 alive seconds).

## How the tank dies (ours)

Last 8 s before each of 16 deaths (`death-recap-bv.txt`), per death: 4.3M removed, 3.0M healed. Stagger ticks 1.5M,
Thornclaw Gatherer melee 1.2M, Territorial Matriarch 0.4M, Keen-Eyed Striker 0.3M, Earthwhisper Tender melee 0.3M + Earth Bolt
0.2M. The fatal second takes 60-80% of maximum health: three to four landed swings inside 0.5 s (in the last second only
~45% of a landed swing is staggered, against 75-79% early; the cause - Shuffle or the Stagger percentage - is not
separated here) on top of a 110-180k Stagger tick; the pool cleared at death is
2.9-6.9M.

## Window 2 (reference only)

107-140 s: tank raw 2.81M/s, avoided 1.69M/s (54 of 100 swings), Stagger 468k/s, taken 269k/s (139k/s ticks), healing
241k/s (Gai Plin's 66k/s from 5 Purifying Brews), Fortifying Brew and Stoneform 100%, minimum health 15%. 21 units in the
window; party 37-120k/s each (Razor Dive and Feast of Misery). Ours: no +24 party of i1903bv reached route pull 10.

## Party (window 1)

| | reference k/s (amount + absorbed) | ours k/s (after mitigation) |
|---|---|---|
| Restoration | 263 (Razor Dive 202, Rotten Supplies 38) | 28 |
| Arms | 116 (Razor Dive 65, Feast of Misery 28) | 63 (Territorial Matriarch melee 23, Thornclaw melee 13) |
| Outlaw | 59 (Feast of Misery 35) | 50 (Rotten Ground 22) |
| Feral | 55 (Feast of Misery 23) | 33 |
| healer throughput | 280k/s effective, mana 100% -> 82% | 210k/s, mana 77-100% at the end |

No member of the reference party dies; ours die in a cascade 1-10 s after the tank. Razor Dive on ours is 3-7k/s per member
against 11-202k/s on the reference (Keen-Eyed Striker casts Razor Dive 5 times in the reference's window; our telemetry
shows no Razor Dive cast rows).

## Stats check (combatant info vs ours)

Reference from the log's combatant info (rating) and its events' resources (max health, armor); ours from
`i1903ac/bots-stats-in-combat.txt`, `i1903aj/bots-stats-run2.txt` (slice/i1903bv branch) and this run's `damage.taken`
rows (max_hp, armor, vers_dr).

| Brewmaster | reference | ours | verdict |
|---|---|---|---|
| stamina | 66,597 | 66,560-66,583 | same |
| max health | 1,331,940 unbuffed / 1,465,134 buffed | 1,331,660 / 1,464,320-1,466,564 | same |
| armor | 1,803 | 1,712 (1,802 buffed) | same |
| agility | 2,520 | 2,441 (no procs) | 0.97 |
| crit | 1,154 | 1,102-1,232 | same |
| haste | 215 | 522-1,011 | ours higher |
| mastery (Elusive Brawler) | 818 | 863-1,308 | same or higher; dodge per stack matches |
| versatility | 1,486 | 719-925 | **0.5-0.6**: damage reduction 7.7% vs 13.8% (+1.5% Mark of the Wild both) |
| leech | 555 | ~306 from gear tertiaries (4 items) | **lower**; not in our stat dump |
| avoidance | 0 | - | - |
| item level | 335 (stage), 315.4 Warcraft Logs mean of 16 slots | 335.8 | same gear |

The versatility gap was already measured in `i1903ac/stat-table.txt` (Brewmaster 0.50, Arms 0.49, Restoration 0.71; the
reference's gear model gives 567 versatility against its 1,486 sheet, so ~900 comes from buffs). Our "Hearty Well Fed"
1233713 rating effect has amount 0 in the in-combat stat dump (`aura 1233713 'Hearty Well Fed' eff 8 type 189 misc 0
amount 0`): a candidate for part of the missing rating. Other specs: armor 3,044 / 2,856 / 1,200 match Restoration, Arms
and Outlaw exactly; mastery 0.72 (Restoration), haste 0.82 (Arms), crit and haste 0.81-0.82 (Outlaw) per `i1903ac`.
"Same gear" holds for stamina, health, armor and primary stat; it fails for versatility (and leech), which is a
buff/consumable difference, not an item difference.
