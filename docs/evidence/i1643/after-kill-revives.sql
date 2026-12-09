-- The map-3004 revives after each encounter's end (until the next encounter opens): kind, delay from the end,
-- and the revive point the row carries (at_x/at_y/at_z, the entrance target), with its distance to the
-- raid finder wing 3316 port-in point lfg_dungeon_template (471.883, -1.88572, 510.213).
SELECT e.id AS enc, e.name, v.guid, json_extract(v.payload, '$.how') AS how,
  round((v.t - e.ended_ms) / 1000.0, 1) AS s_after_end, json_extract(v.payload, '$.dead_ms') AS dead_ms,
  round(json_extract(v.payload, '$.at_x'), 1) AS at_x, round(json_extract(v.payload, '$.at_y'), 1) AS at_y,
  round(json_extract(v.payload, '$.at_z'), 1) AS at_z,
  round(sqrt(power(json_extract(v.payload, '$.at_x') - 471.883, 2) + power(json_extract(v.payload, '$.at_y') + 1.88572, 2)
    + power(json_extract(v.payload, '$.at_z') - 510.213, 2)), 2) AS yd_from_port_in
FROM encounter e JOIN event v ON v.subsystem = 'Combat' AND v.feature = 'death' AND v.type = 'revived' AND v.map = e.map
  AND v.t >= e.ended_ms AND v.t < coalesce((SELECT min(n.opened_ms) FROM encounter n WHERE n.id > e.id AND n.map = e.map), e.ended_ms + 600000)
WHERE e.map = 3004 ORDER BY v.t;
