# Displaced Denizens: the six use-spell goobers

The quest's two creature objectives are credited only by the use spells of six goobers that had no spawn.
`sql/updates/world/master/2026_12_23_26_world_displaced_denizens_objects.sql` spawns them at the x, y of the
quest's `quest_poi_points` rows, with z = the terrain height `.bots floors` reports there (no object is moved).

Run: `displaced_denizens.stage`, three solo bots (Denizenpal guid 95, Denizenmag 96, Denizenwar 97) from guide
step 170. All three used the six objects, filled both objectives to 3/3 and turned the quest in; no manual step
move, stop or skipped click step. Checks in `displaced_denizens.check` (output beside it), events in
`quest-events.tsv`.
