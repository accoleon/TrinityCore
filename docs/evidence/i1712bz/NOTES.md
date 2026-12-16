# i1712bz: Coiling Ichor bearers carry the ichor to the platform edge

## Timing (reference vNkXcCVTYx2p8BZD#1, `wcl-ref events 3421 --ability 1290878`)
1290878 hits per second after each volley: 54.0 s volley 26, 25, 16, 16, 16, 13, 9, 9, 7, 7, 7, 7;
130.2 s volley 30, 30, 22, 19, 13, 13, 10, 7, 7, 8, 8, 7. The raid stands on the bearers for ticks 1-2,
the count falls from tick 3 and reaches 7 (the bearers alone) by ticks 7-9. DropEdgeHoldMs = 2200
(after the second tick).

## Mechanism (commit b1c89bd571 + lookahead fix)
- Hazard loader reads `bot_hazard_spell_area.drop_edge` (BotHazardMgr.cpp LoadSpellAreas, SpellAreaRow::DropEdge).
- BotPositionOrders::Plan: for a drop_edge aura, SpreadNeed.DropEdge/ElapsedMs; past the hold, the outer-edge
  spots of the bearer's floor (FloorOuterEdge: 24 rays round the bearer, 2 yd steps of Map::GetHeight, the last
  floor point before a drop of > 2 yd, 2.5 yd back; a ray whose floor returns at that height within 80 yd is a
  hole, not the edge) cached per aura cast; SpreadNeed.Drops = the aura caster's areatriggers of the learned
  drop spell (LearnDrops: the unattached areatrigger at the bearer's last place after expiry -> 1292505).
- BotPositionPlanner PlanSpreads: no order before the hold; ChooseSpreadSpot ranks clear edge spots first (no
  SpreadMaxCentreYd cap), rejects spots within 2 x drop radius + 2 yd of a live drop; rings stand in.
- BotAI::ExecuteCarriedOrder: a drop_edge bearer without an order keeps its place (no own spot) until the hold
  plus the 1 s order wait.
- Others: the per-bot hazard rule leaves members inside a bearer's carried area in place (the bearer takes it
  away), unchanged.

## Results
Round 1 (lookahead 25 yd), pulls 1-3: r1-pull{1,2,3}.txt, r1-pool-places.txt. Round 2 (80 yd), pulls 4-6:
pull{4,5,6}.txt, pool-places.txt. Pool distances from the centre pool (605, 2):
| round | <40 yd | 40-60 | >=60 | at the edge order spot |
|---|---|---|---|---|
| i1712bw (before) | pools near the boss, 30-84 yd | | | no edge order |
| r1 | 11 | 14 | 18 | 39/42 |
| r2 | 4 | 17 | 22 | 41/42 |
Round 1's <30 yd pools stood on the rim of the centre hole (the hole is wider than 25 yd); round 2's 37 yd
pools are on a side of the triangular ring (its sides run ~37-40 yd from the centre, the corner tips 72-84).
Spread orders round 2: 41 landed, 0 missed, 4 refused (range, re-issued).

## Open
- Coiling Ichor 1290878 hits 262/286/295 vs 332 (0.58-0.75 damage): the raid finder ranged stand 32-40 yd out
  so fewer members stand within 8 yd of a bearer on ticks 1-2 than retail's 26-30 hits; per-tick counts of ours
  need a per-hit log (encounter_spell holds totals only).
- Congealed Gore 1292552 17/25/11 vs 38 (avoidable; bots avoid the pools).
- GM-client stills not taken: `.appear` refused (cs_misc.cpp:388, LANG_CANNOT_GO_TO_INST_PARTY: the server holds
  Andra in a group other than the raid's), client GetNumGroupMembers() = 0.
- Decal (task 2): `wowdb2 get DecalProperties` -> "no layout for table 'DecalProperties'"; no local listfile
  found; decal ids sniffed on areatrigger_create_properties (82, 115-117, 89, 352, 492, ...) cannot be told apart
  by colour without the table. Decal 82 kept.
