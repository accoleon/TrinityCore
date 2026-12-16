# i1712bu: The Twin Fangs vs the retail guide (raid finder)

## Gap 1 - pre-pull pose (open)
Our twins show only frills before the pull. Tried on the slice with the GM client (stills in the archive,
contact sheets emotes.jpg, probe.jpg, st.jpg): emote states 0, 26, 27, 193, 333, 375, 391, 416-422, 438, 468, 469,
474, 498, 501, 564, 601, 615, 638; AnimTier Hover/Fly; SetHover; the encounter's DB2 auras 1290661 Submerge -> Emerge,
1293913 [DNT] Emerge Aura, 1288046 Twins, 1303055 [DNT]Submerge (through a temporary SetData probe, since removed).
None raises the body; 373/429 (submerged states), 468, 1290661 and 1303055 sink the twins fully. The swim flag is
not the cause (unit_flags 0, so Unit::CanSwim is false). The body rises in our footage only during casts (the
submerge still a-submerge shows Ithraz upright). No sniff, creature_addon or AnimKit source found
(tools/research run 20261216T053649Z; third-party-cores have no twins). Needs a sniff/AnimKit id.

## Gap 2 - Noxious Slick
Submerge 1308556: effect 0 damage at the destination (6 yd), effect 1 areatrigger 44108 (create properties: sphere 6 yd,
at_venomous_abyss_ground, aura 1309471 on entry; SpellMisc DurationIndex 21 = infinite; GroundEffect EncounterBound).
Was: Ithraz only, 3 impacts at random players. Now both twins, 8 impacts each on their side of the corner they stand
at; pull 1: Noxious Slick 1309471 7.69 M damage, 216 hits on 19 players.

## Gap 3 - corners
Platform ring from the collision floor along rays from the centre pool (605, 2) in 3 yd steps (a temporary probe):
inner edge 24-39 yd; corner tips 84 yd at 0 deg, 72 yd at 117 deg, 75 yd at 245 deg. Each twin keeps its spawn's
bearing offset and distance past the tip at the next corner; Ithraz rises there at the emergence, Vexhul after
Vile Flood; the home position moves with them (the bots' tank plan, still_home and stand-between read the home or
the live position; the guide has no fixed twin coordinates). Reset returns them to the spawn.
Log: "Ithraz (257368) rises at corner 1 (560.6, 63.0)".
The retail reference kills carry no boss x/y; the corner order (0 -> 1 -> 2) is chosen so three submerges cover the platform.

## Gap 4 - Vile Flood
Retail raid finder logs (YrXcwT3CxzbGtPQg#6, 4FPYv9xTKHgcLfrM#6, zrG1KwxhtqMYaLCy#42, vA1kCT6mPNJVq8yc#9):
begincast 1294293 on Environment at 168.5 s, cast and applybuff on "Surge" at 172.5 s. Surge = 265238 (display 11686,
invisible). Now Vile Flood is cast at a summoned Surge kept 10 yd from Vexhul on the torrent's bearing. The orb ring:
not confirmed in our stills (the camera stood where Vexhul rose; a-flood-sweep shows dark spheres at the camera).

## Gap 5
Ravenous Feast 1290516 tooltip: "knocking them away" only on DIFF15|DIFF16 (Heroic/Mythic): raid finder has no
knock-back; ours matches. Stone Breaker slams already land one after another (EVENT_STONE_BREAKER_IMPACT).
