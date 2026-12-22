-- The hazard escapes from The Winter Squall's ring (Harsh Winter 1309947), per bot and state of its victim hold. Run on a bots-events archive.
SELECT b.name, b.class, json_extract(e.payload,'$.chosen') chosen, round(json_extract(e.payload,'$.victim_yd'),1) victim_yd,
  round((SELECT min(c.t) FROM event c WHERE c.guid=e.guid AND c.feature='avoid' AND json_extract(c.payload,'$.what')='clear' AND c.t>=e.t)-e.t) clear_after_ms,
  round(json_extract(e.payload,'$.spot_x')-e.x,1) dx, round(json_extract(e.payload,'$.spot_y')-e.y,1) dy
FROM event e JOIN bot b USING(guid)
WHERE e.feature='avoid' AND json_extract(e.payload,'$.what')='ground' AND json_extract(e.payload,'$.spell_id')=1309947 ORDER BY b.name, e.t;
