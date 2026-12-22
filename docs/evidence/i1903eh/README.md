# i1903eh: dangerous casts stopped in packs of 7 or more

Offline run: no party was staged, so the effect of the change in a fight is **not measured**. Our side is 72 parties at +24
(archives i1903df and i1903dg); the reference is mplus-ref 26582959 (+24) and the eight stored runs at +18 to +25.

## What is stopped now

Begun / interrupted / crowd control / stopped by something else / caster died / completed. Full tables, with who stopped them and
with which spell: `ref-casts.txt`, `our-casts.txt`. Damage is the mean net damage of one completed cast.

| cast | ours, all | ours, 7+ targets | +24 reference | +18 to +25 | damage ours / +24 reference |
|---|---|---|---|---|---|
| Earth Bolt 1241214 (Earthwhisper Tender) | 2189/1697/180/31/20/261 | 547/459/22/5/2/59 | 64/48/7/1/3/5 | 397/267/26/10/16/78 | 682k / 609k |
| Healing Breeze 1297696 (Earthwhisper Tender) | 247/176/18/2/3/48 | 53/40/2/0/0/11 | 22/16/3/0/2/1 | 118/94/12/4/2/6 | 303k, and 15.9M healed (27.0M at 7+) |
| Insatiable Hunger 1238801 (Starvation Effigy) | 2305/0/3/76/555/1671 | 431/0/3/23/65/340 | 8/0/1/0/4/3 | 45/0/1/4/23/17 | none direct |
| Frigid Roar 1309919, Lightning Bolt 1246687 and 1290205, Arc Lightning 1297778, Winter's Shroud 1235829 | not reached | not reached | 102 begun, 73 interrupted, 6 completed | 682 begun, 504 interrupted, 63 completed | see `ref-casts.txt` |

- At 7+ targets the party already stops about as large a share of Earth Bolts as the +24 reference (11% completed against 8%; 20%
  at +18 to +25). It lets through more Healing Breezes (21% against 5%). The lower kicks per minute is therefore not a lower
  interrupted share: the archives stop before the later packs, where the reference's other kickable casts are.
- Never stopped by the reference: Feast of Misery, Starvation Effigy, Primal Echo, Poison Spear Volley and the boss casts. Shoot
  1246847 is not interruptible and is stopped by crowd control in 3% of the +18 to +25 casts.
- Insatiable Hunger cannot be interrupted, and the Effigy has the bosses' creature immunities (-172), so crowd control does not stop
  it: the reference kills the Effigy during the cast (23 of 45). The stops the tables list for it are casts that happened to fall in its window.
- Ring of Peace is used once and Ursol's Vortex not at all on these casts, so neither was added. Another kickable cast begins within
  1 s in 9% (ours) and 11% (reference) of Earth Bolts and Healing Breezes, so stops for several casts at once matter little here.

## Why casts completed

`unfired-kicks.txt`: 133 kick orders were accepted and not fired before the cast's last window (about 114 of 261 completed Earth
Bolts and 15 of 48 Healing Breezes). They were logged as `refused cooldown`, which hid the cause.

| cause | orders | fix |
|---|---|---|
| Pummel refused during Bladestorm (`SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW`): the core compared the cast with the aura spell's own family flags, not the effect's class mask | 56 | `Unit::IsCastingDisabledFor` |
| a step-in changed the victim and the targeting changed it back every tick, so the kicker crept 3 to 6 yd away | about 45 | the step-in is a walk under its own movement claim and keeps the victim |
| the interrupt came back in the cast's last moments | about 24 | `Config::ReadyMarginMs` (300 ms) |
| a healer casting a heal | about 8 | none: rare, and healer rows belong to another run |

The other completed casts had no order: every kicker was out of reach (Tenders 20 to 45 yd away during a gather) or on cooldown.
Every kick fired in archive i1903df landed (928 of 928).

Kicks also came very early (median 0.14 s; reference 1.38 s). A Tender's next cast starts a fixed 5.0 s after the interrupt, so an
early kick brings the next cast sooner (`recast.txt`: 5.14 s from start to start, 6.28 s when kicked at 1.0 to 1.5 s).

The reference casts Pummel, Spell Reflection, Storm Bolt, Rallying Cry and Die by the Sword inside Bladestorm and never Cleave or
Overpower (`ref-bladestorm-casts.txt`); before this change our Warriors could do the reverse.

## Rules now

- Casts are kicked in order of cost: projected damage in members' full healths, one more per projected death, healing as the
  time to deal it again times the party's health loss, and a fixed amount for control or damage with no projection
  (`BotKickPlan::CastCost`). Equal costs fall back to the danger rank, then the end.
- A melee damage dealer walks up to 25 yd to an open heal, if the walk fits in the cast and does not wake an unpulled pack.
- A standing kicker holds the kick for 1.2 s, or half of a shorter cast. Channels and moving kickers do not hold.
- Stops are chosen by the summed cost of the casts they cover. An area stop takes a single cast only when it costs a full member's
  health; a stop that cannot be paid for or that an aura refuses is not ordered.
- Spell Reflection goes out when `projected_loss_pct(3000) >= 25`.

## Replay of the decisions (`replay.txt`)

One interrupt cooldown per member, positions from the last event. It assumes that every corrected walk and every Pummel in Bladestorm
succeeds, so it is an upper estimate. The kick hold is not part of it.

| cast | begun | completed, archive | completed, replay | newly stopped | lost to a cooldown spent earlier |
|---|---|---|---|---|---|
| Earth Bolt, 7+ targets | 547 | 59 | 29 | 31 | 1 |
| Earth Bolt, fewer | 1642 | 202 | 164 | 75 | 37 |
| Healing Breeze, 7+ targets | 53 | 11 | 8 | 4 | 1 |
| Healing Breeze, fewer | 194 | 37 | 24 | 16 | 3 |

## Spell Reflection (`ref-reflect.txt`, `reflect-replay.txt`)

The +24 reference presses it 34 times: all 4 Feasts of Misery, Razor Dive, Ravenous Bellow, Spoiled Supplies, Cryo Surge, Glacial Tomb,
Frozen Tempest, Primal Echo and Echoing Maul; about 5 presses have nothing hitting the Warrior.

The replay presses on the damage that really came in the next 3 s, which the live projection only approximates.

| rule | presses | magic damage covered | Feast ticks covered |
|---|---|---|---|
| on cooldown (i1903dr) | 907 | 14% | 9% |
| loss >= 15 and two members >= 20 (i1903dy) | 557 | 50% | 57% |
| loss >= 25 (chosen) | 668 | 59% | 64% |
| magic loss >= 20 (no such gate exists) | 571 | 58% | 62% |

182 of the chosen rule's 668 presses meet no magic hit on the Warrior: the gate counts physical damage too. The archives hold only
the first part of the dungeon, so the later abilities are not replayed.

## Checks

Build and boot at e7612cdb013; `wow-sql-migration check` verdict ok; no new DBErrors.log line against the base boot of this
slice (creature guids aside); `unit-tests.txt`: the whole offline suite, 340 cases, four of them new for the kick lane. No offline
test covers the Bladestorm lock, the step-in walk, the stop choice or the Spell Reflection rule in the running server.

## Numbers for the combined party run

| number | before | expected |
|---|---|---|
| `cast_refused` result 215 for Pummel 6552 with an open kick order | 56 orders in 72 parties | 0 |
| Cleave, Overpower or Execute cast by the Warrior inside Bladestorm | present | 0 |
| Earth Bolts completed at 7+ targets | 11% | 5 to 8% |
| Healing Breezes completed at 7+ targets | 21% | 15% or less |
| median time from cast start to kick | 0.14 s | about 1.2 s for standing kickers |
| time from a kicked Tender cast to its next | 5.17 s | about 6.3 s |
| magic damage on the Warrior inside Spell Reflection | 14% (replay) | well above 14%; 59% is the replay's upper estimate |

Watch Arms damage: Cleave, Overpower and Execute no longer go out during Bladestorm. Kicks per minute may fall while the share of casts stopped
rises, because later kicks leave fewer casts to stop; compare the share first.
