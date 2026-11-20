-- The spawns classify.py reads (spawns.tsv): ./stack.sh db --batch <slice> "<this query>"
SELECT c.guid, c.id, ct.name, c.position_x, c.position_y, c.position_z, c.MovementType, c.wander_distance,
       COALESCE(f.leaderGUID, 0), COALESCE(ca.PathId, 0), ct.faction, c.map
FROM world.creature c JOIN world.creature_template ct ON ct.entry = c.id
LEFT JOIN world.creature_formations f ON f.memberGUID = c.guid LEFT JOIN world.creature_addon ca ON ca.guid = c.guid
WHERE c.map IN (33, 34);
