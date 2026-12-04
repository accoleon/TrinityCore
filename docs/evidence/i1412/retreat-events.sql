-- run against stacks/active/slice-i1412/logs/worldserver/bots-events.sqlite (Agdem guid 15, events after the step 65 stage)
SELECT id, t, feature, type, substr(payload,1,260) FROM event
 WHERE guid=15 AND id >= (SELECT MAX(id) FROM event WHERE guid=15 AND type='staged')
   AND (feature='retreat' OR (feature='rotation' AND type IN ('cast_verified','cast_unverified','interrupt','cast'))
        OR (subsystem='Guide' AND type IN ('open','done')) OR (feature='damage' AND type='taken'))
 ORDER BY id;
