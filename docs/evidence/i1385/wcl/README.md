# The Venomous Abyss raid finder - Warcraft Logs reference data

Read-only pull from the Warcraft Logs API v2 (client credentials, the `tools/spawn-recon` client pattern; every response cached under `$RUNTIME_ROOT/cache/warcraftlogs`, keyed by the sha256 of the query text). Scripts: `/home/accoleon/.claude-personal/jobs/62492d1f/tmp/` (`wcl.py` client, `harvest.py`, `fights.py`, `analyze.py`, `gearfetch.py`, `gearan.py`, `readme.py`).

## Method

- Zone: `worldData.expansions.zones` -> zone **53 The Venomous Abyss** (Midnight; difficulties 1 LFR, 3, 4, 5). Its encounter list also carries Nymrissa Wavecaller (3379, fights on map 2987) and Kith'ix (3513, map 3095); neither is on map 3004, so neither is a raid finder wing boss. Zone 510 is the WCL "Complete Raid" pseudo-encounter, zone 54 the PTR.
- `reportData.reports(zoneID: 53)` returns mostly heroic/mythic logs (0 of the 50 newest reports had a difficulty-1 fight), so the report sample comes from rankings instead: `worldData.encounter(id).characterRankings(difficulty: 1, metric: dps, page: 1..5)` for the 8 map-3004 encounters -> 2219 distinct report codes. (`fightRankings(difficulty: 1)` holds only 4-11 entries per encounter, too few.)
- 300 reports drawn from those codes (seeded shuffle, seed 1385); each: `report(code) { startTime fights { id encounterID difficulty kill startTime endTime size fightPercentage bossPercentage gameZone { id } } }`. Report dates (UTC): 2026-10-08T08:13 to 2026-12-07T14:07.
- Session rule: consecutive difficulty-1 fights on map 3004 in one report; a session ends at a fight of another difficulty or a gap > 30 min (fight start - previous fight end); trash difficulty taken from the next boss fight. 347 sessions in 300 reports.
- Gear: `report(code).playerDetails(fightIDs: [id], includeCombatantInfo: true)` for 155 distinct raid finder kills of Nek'zali and 40 of The Twin Fangs (kills deduplicated by encounter + start time to 10 s). Player item level = WCL `maxItemLevel` (average equipped; equals `minItemLevel` in every row).
- Rate: about 820 of 1000 points/hour used for the whole pull (reports listing 29 pts/25 reports, report fights about 1 pt, playerDetails 3 pts per fight).

## 1. Wings (pairing and order)

Counts are consecutive kill pairs inside one session (the next boss killed after this one, wipes and trash ignored).

| LFGDungeons | wing | first boss -> second boss | first followed by second | second followed by first | sessions killing both / first killed before second | median min between the two kills |
|---|---|---|---|---|---|---|
| 3316 | The Soulcoilers | Nek'zali the Soulcoiler -> The Twin Fangs | 126 / 128 | 2 | 129 / 125 | 4.1 |
| 3317 | The Essence of Venom | Entombed Sentinels -> Vashnik the Malignant | 100 / 105 | 0 | 100 / 98 | 4.8 |
| 3318 | The Serpent Warren | The Lost Explorers -> Sszorak | 82 / 83 | 0 | 82 / 79 | 6.0 |
| 3319 | The Tomb of Ula'tek | The Coiled Altar -> Ula'tek | 107 / 109 | 0 | 106 / 105 | 2.8 |

The web list holds: wing 1 Nek'zali + The Twin Fangs, wing 2 Entombed Sentinels + Vashnik, wing 3 The Lost Explorers + Sszorak, wing 4 The Coiled Altar + Ula'tek, each in that order. No disagreement. After a wing's second boss the next kill is any other wing's first boss (e.g. after The Twin Fangs: Entombed Sentinels 42, The Lost Explorers 21, The Coiled Altar 16 of 93), i.e. players queue the wings in any order; the few second-boss-first cases (Twin Fangs -> Nek'zali 2, "first before second" shortfalls of 1-4) are backfill joins where the logger entered after the first boss died. The full matrix is in `wings.json` (`kill_followed_by`, `adjacent_kill_pairs`).

## 2. Times

Per encounter: kill fight duration from report fights with `kill=true`, difficulty 1 (endTime - startTime). Wipes = pulls of that encounter with `kill=false` between the previous boss kill in the session and the kill.

| id | encounter | kill s median / p25 / p75 / n | wipes before kill median (p75) | killed on first pull |
|---|---|---|---|---|
| 3470 | Nek'zali the Soulcoiler | 153.4 / 128.2 / 204.0 / 155 | 0 (0.0) | 100% |
| 3445 | Entombed Sentinels | 217.2 / 147.6 / 252.9 / 131 | 0 (0.0) | 93% |
| 3497 | The Lost Explorers | 153.8 / 121.4 / 188.5 / 101 | 0 (0.0) | 99% |
| 3455 | Vashnik the Malignant | 176.8 / 142.7 / 207.5 / 123 | 0.0 (0.0) | 95% |
| 3420 | Sszorak | 259.0 / 197.2 / 306.3 / 99 | 0.0 (0.0) | 86% |
| 3421 | The Twin Fangs | 206.8 / 149.9 / 271.1 / 155 | 0.0 (0.0) | 87% |
| 3429 | The Coiled Altar | 235.1 / 208.9 / 264.5 / 121 | 0.0 (0.0) | 96% |
| 3492 | Ula'tek | 389.1 / 366.0 / 413.8 / 129 | 0 (0.0) | 85% |

Per wing: a clear is a session segment where the wing's first boss kill is followed directly by its second boss kill and the segment has a fight (trash or a pull) before the first boss kill, or is the session start. Start = the first fight after the previous boss kill in the session (trash included as logged), end = the second boss kill's end. Queue/teleport time before the first logged fight is not in a log.

| LFGDungeons | wing | clear min, first fight -> last kill (median / p25 / p75 / n) | first boss pull -> last kill | trash fights logged per clear (median) |
|---|---|---|---|---|
| 3316 | The Soulcoilers | 12.0 / 9.9 / 16.3 / 125 | 10.4 / 8.2 / 13.0 / 125 | 5 |
| 3317 | The Essence of Venom | 15.8 / 12.0 / 22.9 / 95 | 11.7 / 9.6 / 13.3 / 95 | 4 |
| 3318 | The Serpent Warren | 20.1 / 16.2 / 25.2 / 79 | 14.1 / 10.7 / 16.8 / 79 | 4 |
| 3319 | The Tomb of Ula'tek | 17.0 / 14.6 / 22.1 / 104 | 13.5 / 12.2 / 15.3 / 104 | 2.0 |

## 3. Gear

| encounter | kills | characters | raid average ilvl median / p25 / p75 / n | player ilvl | tanks | healers | dps |
|---|---|---|---|---|---|---|---|
| 3470 Nek'zali the Soulcoiler | 155 | 3778 | 309.4 / 300.1 / 317.1 / 155 | 316.0 / 291.0 / 327.0 / 3778 | 325 / 304.5 / 328.0 / 311 | 315 / 290.0 / 327.0 / 717 | 315.0 / 291.0 / 327.0 / 2750 |
| 3421 The Twin Fangs | 40 | 993 | 311.7 / 301.1 / 318.1 / 40 | 317 / 293.0 / 327.0 / 993 | 321.5 / 299.0 / 327.0 / 82 | 321.0 / 293.8 / 327.0 / 192 | 316 / 291.0 / 327.0 / 719 |

The player item level is spread wide (p25 about 292, p75 327; the largest cluster is 324-329, geared characters running raid finder). Per-role rows are one row per character (its latest kill).

Per-spec gear: characters with item level within +-3 of the player median 316.0, pooled from both encounters (characters of both encounters, one row per character (the Nek'zali kill when both)), 361 characters with gear. Per slot the most common item id among the spec's band; its bonus ids are the most common sorted bonus-id set of that item, ilvl the most common item level with that set. Bonus ids, shares and the alternate ilvl are in `gear.json` (`specs.<Class-Spec>.slots.<slot>`). Small n (1-5) specs are noisy: a share of 1/n is one character's item, not a norm. Cells: item id @ ilvl.

| spec | role | n | ilvl | head | neck | shoulder | chest | waist | legs | feet | wrist | hands | finger1 | finger2 | trinket1 | trinket2 | back | main_hand | off_hand |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| DeathKnight-Blood | tanks | 5 | 314 | 271474@321 | 251173@308 | 271472@321 | 271477@321 | 268259@302 | 271473@321 | 272256@305 | 268239@318 | 271475@321 | 251136@308 | 272147@305 | 250229@318 | 270163@321 | 193763@308 | 272274@321 | - |
| DeathKnight-Frost | dps | 12 | 316.5 | 271474@321 | 268265@328 | 271472@321 | 271477@321 | 272261@315 | 271473@321 | 272256@321 | 237834@331 | 271475@321 | 251513@318 | 272149@311 | 274493@321 | 273796@311 | 272225@308 | 237839@331 | 272283@321 |
| DeathKnight-Unholy | dps | 13 | 317 | 271474@321 | 268265@324 | 271472@321 | 271477@321 | 272261@321 | 271473@321 | 272256@321 | 272262@308 | 271475@321 | 272150@321 | 272150@305 | 274493@321 | 248583@321 | 272230@308 | 272280@321 | - |
| DemonHunter-Devourer | dps | 4 | 315.5 | 271537@321 | 268265@324 | 271535@318 | 271540@305 | 244573@305 | 271536@321 | 272240@305 | 268240@305 | 271538@321 | 251148@308 | 251136@321 | 270164@334 | 250215@321 | 279217@308 | 237840@331 | 272277@321 |
| DemonHunter-Havoc | dps | 12 | 316.0 | 271537@321 | 272229@305 | 271535@321 | 271540@321 | 272245@311 | 271536@321 | 272240@321 | 244576@331 | 271538@321 | 272148@308 | 272147@321 | 270168@321 | 270173@308 | 271532@308 | 237840@331 | 268201@321 |
| Druid-Balance | dps | 9 | 316 | 271528@321 | 272229@295 | 271526@321 | 271531@321 | 272245@321 | 271527@321 | 272240@308 | 272246@321 | 271529@321 | 272147@321 | 272150@305 | 270164@308 | 274493@321 | 272230@305 | 271092@331 | 272275@321 |
| Druid-Feral | dps | 6 | 318.0 | 271528@321 | 272228@315 | 271526@321 | 271531@321 | 272245@315 | 271527@321 | 272240@315 | 272246@311 | 271529@321 | 275529@308 | 272150@308 | 274493@308 | 264507@295 | 271523@321 | 245771@331 | - |
| Druid-Guardian | tanks | 6 | 315.5 | 271528@315 | 251173@308 | 271526@321 | 271531@318 | 272245@321 | 271527@321 | 272240@308 | 244576@331 | 271529@321 | 272147@318 | 273792@311 | 250245@321 | 251792@321 | 193763@308 | 268215@321 | 159667@321 |
| Druid-Restoration | healers | 13 | 317 | 271528@321 | 268265@334 | 271526@321 | 271531@321 | 272245@305 | 271527@321 | 271530@321 | 272246@311 | 271529@321 | 272147@321 | 272150@321 | 270164@321 | 273796@308 | 271523@321 | 272270@321 | 272275@321 |
| Evoker-Augmentation | dps | 1 | 314 | 271501@321 | 251234@318 | 251184@321 | 271504@321 | 156188@308 | 271500@308 | 272248@308 | 251200@308 | 271502@308 | 251136@308 | 252258@321 | 270168@308 | 251786@308 | 193763@318 | 273778@321 | 245769@331 |
| Evoker-Devastation | dps | 2 | 316.0 | 244579@331 | 272229@308 | 271499@321 | 271504@321 | 251155@321 | 271500@321 | 159371@311 | 159380@311 | 271502@321 | 252258@311 | 273792@308 | 273796@321 | 270167@321 | 272225@305 | 273778@334 | 245769@318 |
| Evoker-Preservation | healers | 3 | 314 | 271501@321 | 251173@321 | 271499@321 | 271504@285 | 244581@331 | 271500@321 | 159388@318 | 159380@321 | 271502@321 | 162544@321 | 251148@321 | 270162@308 | 270164@308 | 268248@318 | 158369@305 | 268197@321 |
| Hunter-BeastMastery | dps | 36 | 316.0 | 271492@321 | 272229@321 | 271490@321 | 271495@321 | 272253@315 | 271491@321 | 272248@321 | 272254@321 | 271493@321 | 272147@321 | 272148@308 | 274493@308 | 251785@308 | 271487@318 | 272278@321 | - |
| Hunter-Marksmanship | dps | 10 | 315.0 | 271492@321 | 272229@321 | 271490@321 | 271495@321 | 272253@321 | 271491@321 | 272248@321 | 244584@318 | 271493@321 | 275526@305 | 272149@321 | 248583@315 | 251792@308 | 272225@321 | 265337@331 | - |
| Hunter-Survival | dps | 4 | 318.0 | 271492@308 | 251234@308 | 271490@321 | 271495@321 | 272253@321 | 271491@318 | 272248@321 | 276532@308 | 271493@321 | 272149@308 | 272148@321 | 270175@321 | 251785@321 | 272225@321 | 268215@321 | 251885@308 |
| Mage-Arcane | dps | 15 | 316 | 271564@321 | 268265@308 | 271562@321 | 271567@321 | 272237@308 | 271563@321 | 272232@308 | 272238@321 | 271565@321 | 251148@318 | 272150@311 | 250215@321 | 270164@321 | 272225@308 | 272266@321 | 272275@321 |
| Mage-Fire | dps | 3 | 318 | 239047@311 | 251173@311 | 271562@334 | 271567@305 | 251185@334 | 271563@311 | 159259@318 | 239648@331 | 271565@305 | 273792@311 | 252258@311 | 273796@318 | 273794@318 | 193763@311 | 245770@331 | 159667@321 |
| Mage-Frost | dps | 16 | 317.0 | 271564@321 | 272229@321 | 271562@321 | 271567@321 | 272237@321 | 271563@308 | 272232@318 | 272238@311 | 271565@321 | 272149@321 | 272149@321 | 251792@321 | 274493@318 | 271559@321 | 251935@321 | 272275@321 |
| Monk-Brewmaster | tanks | 2 | 315.0 | 271519@321 | 273781@321 | 271517@321 | 271522@321 | 277781@305 | 244574@331 | 275514@305 | 251183@308 | 271520@311 | 272149@311 | 162544@315 | 264701@308 | 273796@308 | 156322@321 | 272272@321 | - |
| Monk-Mistweaver | healers | 8 | 315.5 | 271519@318 | 272229@321 | 271517@334 | 271522@321 | 271516@311 | 271518@311 | 244569@331 | 244576@318 | 271520@315 | 240949@331 | 159459@311 | 274495@308 | 273796@311 | 251190@308 | 245770@331 | 193766@318 |
| Monk-Windwalker | dps | 7 | 318 | 271519@321 | 273781@321 | 271517@321 | 271522@321 | 159317@321 | 271518@321 | 244569@331 | 272246@308 | 271520@321 | 272147@321 | 272149@308 | 248583@308 | 270164@308 | 271514@321 | 245771@331 | 270930@321 |
| Paladin-Holy | healers | 14 | 317.0 | 271465@321 | 272229@321 | 271463@334 | 271468@321 | 159418@311 | 271464@321 | 272256@321 | 237834@318 | 271466@308 | 272150@321 | 240949@305 | 270162@324 | 274493@321 | 251190@318 | 237843@331 | 237831@331 |
| Paladin-Protection | tanks | 7 | 319 | 271465@321 | 273781@318 | 271463@321 | 271468@321 | 159442@318 | 271464@334 | 193728@311 | 251133@311 | 271466@334 | 273792@311 | 252258@311 | 270175@321 | 270173@321 | 251190@311 | 251218@334 | 237831@331 |
| Paladin-Retribution | dps | 31 | 316 | 271465@321 | 272229@321 | 271463@321 | 271468@321 | 272261@321 | 271464@321 | 272256@321 | 272262@321 | 271466@321 | 272150@308 | 272149@321 | 274493@321 | 265657@321 | 272225@311 | 237846@331 | - |
| Priest-Discipline | healers | 6 | 316.5 | 271555@321 | 268265@318 | 271553@321 | 271558@321 | 271552@308 | 271554@311 | 251219@315 | 272238@308 | 271556@321 | 251136@315 | 272149@308 | 250215@311 | 274493@321 | 251190@311 | 272270@321 | 245769@331 |
| Priest-Holy | healers | 16 | 315.5 | 271555@321 | 268265@308 | 271553@321 | 271558@321 | 272237@315 | 271554@321 | 272232@321 | 239648@331 | 271556@321 | 273792@311 | 272149@308 | 270162@295 | 274493@321 | 193763@311 | 245770@331 | 272275@321 |
| Priest-Shadow | dps | 4 | 315.0 | 271555@321 | 272228@298 | 271553@318 | 271558@308 | 268232@318 | 271554@321 | 272232@321 | 272238@305 | 271556@321 | 171699@318 | 272148@308 | 274493@315 | 274493@308 | 259360@295 | 272273@321 | 273779@308 |
| Rogue-Assassination | dps | 3 | 317 | 272242@308 | 273781@318 | 271508@311 | 271513@321 | 159317@315 | 271509@321 | 272240@305 | 251135@334 | 271511@302 | 272147@308 | 162544@321 | 273797@324 | 250259@321 | 251190@321 | 237837@331 | 272268@321 |
| Rogue-Outlaw | dps | 2 | 315.0 | 273791@321 | 272229@321 | 272244@321 | 251226@321 | 275513@315 | 277783@308 | 251153@308 | 272246@311 | 272241@308 | 279010@308 | 272150@315 | 274497@308 | 248583@315 | 272230@308 | 251186@315 | 275535@315 |
| Rogue-Subtlety | dps | 10 | 317.0 | 271510@321 | 272229@321 | 271508@321 | 271513@321 | 272245@305 | 271509@321 | 272240@305 | 244576@331 | 271511@321 | 272150@305 | 272147@305 | 251792@321 | 274493@308 | 272225@321 | 237837@331 | 272268@321 |
| Shaman-Elemental | dps | 11 | 316 | 271483@308 | 272229@315 | 271481@321 | 271486@321 | 272253@318 | 271482@311 | 272248@321 | 272254@315 | 271484@315 | 272147@315 | 272148@308 | 270167@315 | 274495@311 | 251190@315 | 272266@321 | 272276@321 |
| Shaman-Enhancement | dps | 5 | 314 | 271483@321 | 272228@321 | 271481@321 | 271486@321 | 272253@308 | 271482@321 | 268233@321 | 156029@321 | 271484@321 | 272150@321 | 272149@308 | 270175@308 | 274493@321 | 239656@331 | 237850@331 | 272269@321 |
| Shaman-Restoration | healers | 11 | 317 | 271483@321 | 273781@311 | 271481@321 | 271486@321 | 251155@318 | 271482@321 | 244577@331 | 272254@308 | 271484@321 | 272148@321 | 251513@301 | 273796@311 | 248583@321 | 272225@308 | 272270@315 | 272276@321 |
| Warlock-Affliction | dps | 4 | 317.0 | 271546@321 | 272228@318 | 271544@305 | 271549@321 | 272237@308 | 271545@321 | 272232@308 | 272238@308 | 271547@308 | 272150@321 | 251513@331 | 251792@321 | 274493@315 | 272226@321 | 272266@321 | 272275@321 |
| Warlock-Demonology | dps | 18 | 315.0 | 271546@308 | 272229@315 | 271544@321 | 271549@321 | 239649@331 | 271545@321 | 272232@321 | 272238@321 | 271547@321 | 272150@308 | 272147@321 | 274493@321 | 250259@311 | 239656@331 | 245770@331 | 272275@315 |
| Warlock-Destruction | dps | 8 | 314.5 | 271546@321 | 268265@308 | 271544@321 | 271549@321 | 272237@311 | 271545@321 | 272232@321 | 239648@331 | 271547@321 | 272148@315 | 275527@315 | 251784@272 | 274496@321 | 271541@308 | 251935@321 | 272275@318 |
| Warrior-Arms | dps | 12 | 317.0 | 271456@308 | 272229@321 | 271454@318 | 271459@321 | 272261@305 | 271455@308 | 237828@331 | 272262@311 | 271457@321 | 252258@321 | 273792@318 | 273796@321 | 273796@321 | 275523@292 | 237846@331 | - |
| Warrior-Fury | dps | 10 | 317.0 | 271456@321 | 272228@308 | 271454@321 | 271459@321 | 271453@315 | 271455@321 | 271458@321 | 272262@315 | 271457@321 | 272150@308 | 272149@308 | 274493@321 | 248583@321 | 272230@315 | 237846@331 | 272280@321 |
| Warrior-Protection | tanks | 2 | 318.0 | 271456@308 | 273781@321 | 271454@318 | 271459@315 | 268259@321 | 273776@298 | 193728@311 | 237834@331 | 271457@321 | 272147@305 | 158366@311 | 250245@321 | 250229@321 | 156047@311 | 237839@331 | 237831@331 |

WCL gear slot numbers are the game's equipment slots 0-16 (head 0 ... off hand 16); the shirt (3) and tabard rows are left out. Enchants and gems are not in the combatantInfo rows returned.

## Files

- `wings.json`: per-wing pairing counts, the follow matrix, first/last kill of session counts.
- `times.json`: per-encounter kill durations and wipes, per-wing clear times.
- `gear.json`: item level stats (`item_level`), band (`gear_band`), `specs` -> `{role, n, ilvl_median, slots: {slot: {item, ilvl, bonus_ids, share, bonus_share, ilvl_most_common_any_bonus}}}`.
