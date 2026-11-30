-- Item 1293 acceptance against bots-events.sqlite; run with: sqlite3 -header <db> ".param set :run N" ".read i1293_acceptance.sql"
-- 1. every Group.follow.unstick mode=teleport row, with the same bot's chase_short / cut rows in the preceding 30 s
SELECT 'teleport' AS what, u.guid, u.t, u.x, u.y, u.z, json_extract(u.payload,'$.why') AS why,
  (SELECT count(*) FROM event c WHERE c.run_id=u.run_id AND c.guid=u.guid AND c.t BETWEEN u.t-30000 AND u.t
     AND c.subsystem='Travel' AND c.feature='steer' AND c.type IN ('leg','blocked')
     AND json_extract(c.payload,'$.caller')='chase_short') AS chase_short_30s,
  (SELECT count(*) FROM event c WHERE c.run_id=u.run_id AND c.guid=u.guid AND c.t BETWEEN u.t-30000 AND u.t
     AND c.subsystem='Group' AND c.feature='follow' AND c.type='stop' AND json_extract(c.payload,'$.cut')=1) AS cut_30s
FROM event u WHERE u.run_id=:run AND u.subsystem='Group' AND u.feature='follow' AND u.type='unstick'
  AND json_extract(u.payload,'$.mode')='teleport' ORDER BY u.t;
-- 2. Travel.navlink.cross link 10 by reason and result, per party (group key)
SELECT 'cross10' AS what, json_extract(payload,'$.reason') AS reason, json_extract(payload,'$.result') AS result, count(*) AS n,
  count(DISTINCT guid) AS bots
FROM event WHERE run_id=:run AND subsystem='Travel' AND feature='navlink' AND type='cross' AND json_extract(payload,'$.link')=10
GROUP BY 2,3 ORDER BY 2,3;
-- 3. Fix exercised: a link-10 hop with reason follow/chase from a bot with a chase_short or cut=true row in the previous 30 s
SELECT 'exercised' AS what, h.guid, h.t, json_extract(h.payload,'$.reason') AS reason,
  (SELECT json_extract(e.payload,'$.result') FROM event e WHERE e.run_id=h.run_id AND e.guid=h.guid AND e.t>=h.t AND e.subsystem='Travel'
     AND e.feature='navlink' AND e.type='cross' AND json_extract(e.payload,'$.link')=10 AND json_extract(e.payload,'$.result')!='hop' ORDER BY e.t LIMIT 1) AS ended
FROM event h WHERE h.run_id=:run AND h.subsystem='Travel' AND h.feature='navlink' AND h.type='cross'
  AND json_extract(h.payload,'$.link')=10 AND json_extract(h.payload,'$.result')='hop'
  AND json_extract(h.payload,'$.reason') IN ('follow','chase')
  AND EXISTS (SELECT 1 FROM event c WHERE c.run_id=h.run_id AND c.guid=h.guid AND c.t BETWEEN h.t-30000 AND h.t AND (
     (c.subsystem='Travel' AND c.feature='steer' AND json_extract(c.payload,'$.caller')='chase_short')
     OR (c.subsystem='Combat' AND c.feature='spacing' AND c.type='posture' AND json_extract(c.payload,'$.what')='chase_short')
     OR (c.subsystem='Group' AND c.feature='follow' AND c.type='stop' AND json_extract(c.payload,'$.cut')=1)))
ORDER BY h.t;
