# Sszorak (DungeonEncounter 3420), raid finder wing 3318: no pull happened - the raid never reaches the boss

Slice `i1711` on the `bots` tip 8bc12e6917. Config: `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3318"`,
`Bot.Raid.PartiesPerWing = 3`, `Bot.Debug.SpellHits = 1`, `Bot.Debug.CombatMetrics = 1`. Rosters: `wing-all.stage` (the
`wing1-sj` roster under va/vb/vc, one file), then `wing-all-w/x/y/z.stage` with the previous suffix's `release-*.stage`
staged first after each restart. Five boots, 15 raid finder groups.

## Result

Sszorak was not pulled by any of the 15 groups: no kill time, no deaths, no `telemetry encounter` for 3420 (`encounters.txt`:
every row is The Lost Explorers 3497, kills 2:15 to 2:54, 0 deaths, raid dps 2.46-3.16 M). Part 2 (the recording) is not run: part 1
did not pass and a code change was tried.

## Cause 1: the walk from the tomb to Sszorak never starts

After the explorers die the guide's step 4 (kill Sszorak, anchored at (388.6, 405.6, 528.2)) walks the party, which stands
on Mor'zahi's Tomb floor (z 451.7), a closed navmesh island (`Travel.steer.floor_exit` `closed_island` true, every bearing
`fall`). The own walk dead-ends at the west rim (644, 448); nothing moves for 60 s and the step is given up
(`guide-steps-explorers-sszorak.txt`: `no_progress ... gave_up`, boots 1-4). In boots 3-5 the step was sometimes skipped
at once (`encounter_not_engageable`: Sszorak is still gated when the explorers' step ends) or the explorers were not yet
fought when step 2 gave up. Steps 5-7 (Vexhul, Zul'jan, Ula'tek: bosses of other wings) are skipped or walked at, then
`guide_end` and the `boss_left` anchor (item 1709's fallback) walks to Sszorak again (`route-boss-left-sszorak.txt`).

The nav links that serve the tomb (`nav-links-3004.txt`): 15 east bridge (698.6, 377.5 <-> 414.5), 16 west bridge (525.5
<-> 563.5, the way to the venom hall), 17 Sszorak causeway (326, 488 <-> 357, 457), 18 north bridge. The near-mouth
approach (`BotDungeonMgr::TryNavLinkApproach`) refused them (`navlink-approach-refusals-tomb.txt`, with an added `none`
row naming each refusal): the mouths are 64 and 94 yd from the rim, past the 40 yd reach (`BOT_DUNGEON_NAV_APPROACH_YARDS`),
and with the reach raised to 120 yd both bridges end `far_gap:286>=own_gap:272`: the far side's walk is cut at the
polygon cap, so its straight-line end is no nearer the target than the rim. `AdvanceRoute` (the `boss_left` walk) never
calls the approach at all.

## Cause 2: the entrance corridor north has no floor

The walk that does proceed goes through the east bridge (link 15), the corridor to the entrance hall and north along
x 362-376, y 74-146 (the navmesh path to Sszorak). Six leaders stopped or fell there (`leader-falls.txt`, `leader-va-chokepoint-367-74.txt`):
- at (366.9, 74.0, z 516.4) `walk_reject knee_hit` (a hit at z 518.02, 1.64 yd over the floor, 0.07 yd ahead);
- the leader that walks on stands at (368.5, 89.0, z 516.9) with no ground (`Travel.steer.fall` `ground_z` 0, `why` hover, `drop` 516.9) and falls to z 0;
- others fall at (375.8, 144.7) and (375.3, 145.8).
The navmesh polygons there have no collision floor. Item 1702's two Sszorak kills took the other way: `Bots-boot2.log` of that
run has the Sszorak party stepping out of the Deadly Venom liquid at (689, 640, z 467.8), i.e. over the west bridge (link 16)
into the venom hall, with the old route fallback anchoring on the nearest live spawn; that took 10 min after the explorers' kill
(23:52 -> 00:02). Item 1709's `boss_left` anchor sends the wing 3318 party the direct way instead.

## Tried (patch `nav-approach-experiments.patch`, reverted on the branch)
1. Approach reach 120 yd for a bot whose own walk dead-ends (INCOMPLETE, not capped): link 15 only was reached, for other targets; Sszorak refused (far_gap above).
2. `AdvanceRoute` asks `TryNavLinkApproach`: same refusals.
3. A boss the walk gave up on hands the party to the spawn-anchor fill instead of the authored rows: zc went to Venomfang Juggernaut (174, 12) near the entrance, away from the venom hall; no run reached Sszorak by 05:42.

## What would fix it (not done)
- The way to Sszorak is west bridge (link 16) -> venom hall (y 560-665, z 468) -> Sszorak causeway (link 17). Either route the `boss_left` anchor
  through authored waypoints in the venom hall (`bot_instance_route` rows for map 3004 hold only the Zygor entrance and boss points), or let
  `TryNavLinkApproach` accept a far side whose walk is cut at the polygon cap while the bot is stranded and rank the capped far sides by
  where they lead (links 15 and 16 tie at 286 yd, and 15 leads into the floorless corridor).
- Map data: the corridor floor at x 362-376, y 74-146, z 516-519 exists in the navmesh and not in the collision (vmap); the same class as item 1598.
- Step 4 is skipped or given up before it can walk: the guide should hold Sszorak's step until the explorers' encounter is DONE and give the tomb leave route the time a bridge walk needs.

## Mechanics report (Ravage 1277101 tank swap, Raging Crosswinds / Venomous Surge bearers within 8 yd, `telemetry encounter --wcl`)
Not measurable: no Sszorak pull.

## Files
`wing-all*.stage`, `release-*.stage`, `rec-vd.stage` (the recording roster minus its Protection warrior, unused), `encounters.txt`,
`guide-steps-explorers-sszorak.txt`, `route-boss-left-sszorak.txt`, `navlink-approach-refusals-tomb.txt`, `leader-falls.txt`,
`leader-va-chokepoint-367-74.txt`, `nav-links-3004.txt`, `gameobjects-3004.txt`, `nav-approach-experiments.patch`, `RAW-WINDOWS.md`.
