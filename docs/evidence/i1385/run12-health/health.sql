-- Boss max health per pull (encounter_target) against the retail raid finder max health (Warcraft Logs, 25 players).
.headers on
.mode column
WITH retail(entry, retail) AS (VALUES (257911, 132120576), (259854, 109720810), (268956, 394000000), (259555, 394000000))
SELECT t.encounter, t.entry, t.name, t.max_health, r.retail, ROUND(100.0 * (t.max_health - r.retail) / r.retail, 3) AS diff_pct, t.killed
  FROM encounter_target t JOIN retail r ON r.entry = t.entry ORDER BY t.encounter, t.entry;
