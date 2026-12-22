# i1903fh: Sentinel of Winter 244100 and Nalorakk 246404 from the pull to the kill at +24 (item 1903)

Offline: no party was staged. Reference: Rq8vjW6TXLaMwYPA#1 (+24) and the kills at +21, +22, +23 and +25. Fight ends are our scripts' schedules
continued to the reference's kill time; our own party has never been recorded past 88 s at Nalorakk.

## Result

- Four boss defects against the logs are fixed: swings during three channels, and Glacial Torment picking the tank.
- In the replay our party's deaths at Nalorakk go from every fight to none at our measured healing, and at the Sentinel from 95% to 5-10%. **With 15% less healing
  every fight with the carried pack still loses a member.** Without the pack's Rumbling Ward the Sentinel has none at either.
- The kill inside the reference's time + 25% is a projection from i1903ek (227 s at both, nobody dying), not a measurement.

## Timelines (`ref-timeline-*.txt`, `ref-counts.txt`, `ref-swings.txt`, `ref-lust.txt`)

Times in seconds from the pull; the five logs agree within the ranges. No phase by health on either boss.

| Nalorakk | references | our script |
|---|---|---|
| Echoing Maul | 5, 30, 70, 95, 136, 160, 201, 225 | same; the third waits for the 12-Echo Fury's end |
| Overwhelming Onslaught | 13, 38, 78, 103, 143, 168, 208, 233; hits 8, 9, 10 s later | same |
| Forceful Slam | 23, 48, 88, 113, 153, 178, 218 | same |
| Fury of the War God | 54, 119, 184; 6, 12, 12 Echoing Fury hits | same |
| boss melee swings | 3.5 to 4 per 65 s cycle, none in Fury or Onslaught | 7.7 to 10 a minute; every 2 s through Fury. **Fixed** |
| boss position in Fury | stands still | followed the tank. **Fixed** |

| Sentinel | references | our script |
|---|---|---|
| Glacial Torment | 7, then every 63.1; 3 targets, 54 in all, never the tank | same times; tank could be picked. **Fixed** |
| Raging Squall / Frostspike / Frozen Tempest | 13 / 25.2 / 50.7, every 63.1 | same |
| boss melee | 12.5 to 15 s gap from the Tempest cast to the storm's end | swung through the storm (read from the code). **Fixed** |

| +24, means | Sentinel | Nalorakk |
|---|---|---|
| length, boss health | 222.5 s, 178M | 223 s, 183M |
| party on the boss / on others, M/s | 0.80 / 0.92 | 0.82 / 0.53 |
| tank before / after reduction, M/s | 0.73 / 0.40 | 0.99 / 0.46 |
| four others before / after, M/s | 0.33 / 0.22 | 1.07 / 0.23 |
| healing and absorbs, M/s | 0.72 | 0.81 |
| Spirit Link, Healing Tide, Rallying Cry | -, 12, 140 | 20 and 214, 48, 203 |
| Bloodlust | none in any of the five | 13 (+21: 2, +23: 21, none at +22, +25) |

Hit sizes were settled in i1903ee and i1903ey and are not measured again here.

## Changes

- `boss_nalorakk_loa_of_war.cpp`: in Mythic and keystones Nalorakk does not swing or move while Zul'jarra channels Overwhelming Onslaught and during Fury.
- `boss_sentinel_of_winter.cpp`: no swing from the Frozen Tempest cast to the storm's end; Glacial Torment leaves the boss's current target out.
- `SpellMgr.cpp`: Cloak of Shadows' immunity 35729 takes harmful magic already on the rogue off. In the logs Torment ends within 60 ms of all 4 Cloaks.
- `260_outlaw.dsl`: Cloak of Shadows on Glacial Torment.
- `BotHazardMgr`, `BotAICarried`: a tank that nothing swings at blocks Echoes, on the spot that covers the most, and nobody waits beyond full coverage. Before, the four
  others took all 30 and left the boss for it; the +24 Brewmaster takes 17.

## How the reference gets rid of Torment (`ref-torment.txt`)

51 of 54 applications ended before their 16 s. 17 by Purify Spirit, 9 by a Paladin's 4987, 14 with Stoneform (65116, Dwarf), 4 with Shadowmeld (Night Elf), 4 with Cloak of Shadows,
the rest by others such as Prowl. Our staged party (Blood Elf, Orc, Tauren, Troll, Undead) has only Purify Spirit, one every 8 s, and now Cloak. A Dwarf rogue and Night Elf warrior and
druid would match; that is a choice of the stage file, not made here.

## Replay (`replay.py`, `replay.txt`)

40 draws a row; share of fights with a death. The columns are healing x1.0 / x0.85.

| | Sentinel | Nalorakk |
|---|---|---|
| reference's logged hits | lives at 1.0 and 0.9, tank dies at 0.8 | the same |
| before | 95% / 100%, mostly the tank at 60 s and the Warrior | 100% / 100%, the tank at 50-70 s, in Fury |
| + bosses hold still | 32% / 100% | 0% / 100% |
| + tank blocks Echoes, Torment targets, Cloak | 10% / 100% | 0% / 100% |
| + Bear Form with Frenzied Regeneration (i1903fc, not in this base) | 5% / 100% | 0% / 100% |
| + Frenzied Regeneration in Cat Form (not built) | 5% / 100% | 0% / 100% |
| all, without the carried Terra Rumbler's Rumbling Ward | 0% / 0% | |
| all, with the reference's own Torment removals | 0% / 100% | |

- The remaining Sentinel deaths are the Warrior at 10-20 s and 60-70 s: a Torment that runs its 16 s, on top of Rumbling Ward (15.4M on the four others in the reference).
- The Nalorakk deaths at x0.85 are the tank at 90-100 s, under the reference's own hits. Tank survival is i1903fd's.
- The Echo blocks show no effect on deaths at Nalorakk in this replay; the reason for them is the damage dealers' time on the boss.
- Stacking two raid cooldowns on the first Tempest or spreading three over three Tempests made no difference (tried under an earlier healing rule), so the planner is unchanged.

**The healing rule was chosen after seeing results.** Two earlier rules (the reference's logged rate by time; our constant mean of 278k/s, `ours-heal.txt`) also let the reference live but
left a death in 82 to 100% of Sentinel fights after all fixes. The one used, raw healing by missing health as measured in i1903fc, is the only one that lets a healer heal more when
members are hurt. Nalorakk improved under the first rule too (100% to 15%). Treat the Sentinel percentages as weak and the order of the causes as the finding.
Changing Torment ticks to not trigger a defensive was a correction made in the same way.

## Damage per spec

There is no recording of our +24 party at either boss, so there is no measured ratio here. From The Hoardmonger (i1903ek): Brewmaster 1.57, Feral 0.94, Arms 0.93, Outlaw 0.92, Restoration 0.67.
Only Restoration is under 0.9; its cause is a rotation defect (Lava Burst 1.0 a minute against 5.0, i1903ek). Rules of the fight: the reference's damage dealers keep 75 to 125% of their
boss damage in Fury (`ref-fury.txt`); ours all left the boss to block, changed here. Raid cooldown planning over seven Onslaughts keeps a Spirit Link or its like for the last one (new test).

## Proposed, not built

`103_feral.dsl` on the merged tree: Frenzied Regeneration also in Cat Form. The references cast it 1 to 11 times a kill, mostly without Bear Form (`ref-feral.txt`); each heals about 45%
of maximum health. That our core allows the cast in Cat Form through Empowered Shapeshifting 441689 is read from client data, not tried.

    when in_combat and knows(441689) and knows(22842) and ready(22842) and group_members < 10 and not has_aura(22842) and self_hp_pct <= 50 and affordable(22842) -> cast 22842 self

No guide line changed; `../i1903ea/den-of-nalorakk.guide.diff` stands.

## What this cannot show

- A kill, a wipe or our damage at either boss. Positions, shelter, Rimeshatter soaks, interrupts and movement are not in the replay; a missed soak or a late shelter kills regardless.
- That the holds, the Torment targets, Cloak and the tank's blocks work in a fight: they are built, booted and (blocks only) unit-tested.
- The tank in the replay takes the reference Brewmaster's hits and healing, so our own Brewmaster's survival is not tested.

## Numbers for one later party run

| what | command | expected |
|---|---|---|
| Nalorakk swings | `ours_swings.py DB` | 3 to 5 a minute, none in 55-65, 120-136, 185-201 s |
| Torment targets | `observe <slice> logs --grep "Glacial Torment .* selected" --match tail` and the hit lines | 3 a cast, never the tank |
| Echoes blocked by the tank | `observe <slice> logs --grep "Echoing Fury [0-9]+ on"` | about half of 6, 12, 12 (reference 5, 6, 6) |
| Rogue's Torment | the `hit` line to its removal | one tick when Cloak is ready |
| kill time, deaths | `telemetry <slice> encounter <id> --ref` | up to 278 s at both, one pull |
