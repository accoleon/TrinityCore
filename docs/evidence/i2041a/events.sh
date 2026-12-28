#!/bin/bash
# The rewind, stop, login and turn-in events of the staged bots, from a slice's bots-events database.
# usage: events.sh <bots-events.sqlite>
sqlite3 -readonly -separator ' ' "$1" "
SELECT strftime('%H:%M:%S',e.t/1000,'unixepoch'), b.name, e.subsystem||'.'||e.feature||'.'||e.type, substr(json_remove(e.payload,'\$.guide','\$.giver_guid'),1,420)
FROM event_row e JOIN bot b ON b.guid=e.guid
WHERE ((b.name IN ('Hrwarr','Kozal','Hrwarrb','Kozalb') AND json_extract(e.payload,'\$.quest')=66848)
    OR (b.name IN ('Corpsa','Gathera','Gatherb','Ridera','Riderb') AND (json_extract(e.payload,'\$.quest') IN (66104,66827,66114) OR json_extract(e.payload,'\$.quest_id') IN (66104,66827,66114) OR e.type='resumed'))
    OR (b.name IN ('Stopc','Stopd','Stope','Stopk','Stopl')))
  AND e.subsystem||'.'||e.feature||'.'||e.type IN ('Guide.cursor.rewound','Guide.cursor.resumed','Guide.step.failed','Guide.step.retry',
    'Guide.quest.turned_in','Guide.quest.objective','Guide.quest.mechanic_skip','Pool.login.entered','Pool.logout.logout','Pool.park.parked','Pool.park.released')
   OR (b.name IN ('Gathera','Gatherb') AND e.feature='step' AND e.type='hold' AND json_extract(e.payload,'\$.kind')='wait_respawn')
ORDER BY b.name, e.id"
