#!/bin/bash
# check.sh <label>: saveall, then where the 25 stage bots stand, their specs, and their LFG group.
cd /home/accoleon/wowmidnight
O=tools/observe/observe
STAGE=stacks/active/i1797/tree/docs/evidence/i1797/nekzali-restage.stage
NAMES=$(grep '^bot ' $STAGE | awk '{printf "%s\"%s\"", (NR>1?",":""), $2}' | tr '"' "'")
$O i1797 console saveall >/dev/null 2>&1
sleep 5
echo "== $1 $(date +%T)"
echo "-- map, instance_id, bots, dead"
$O i1797 db "SELECT map, instance_id, COUNT(*), SUM(health=0) FROM characters WHERE name IN ($NAMES) GROUP BY map, instance_id"
echo "-- group, type, members of it that are stage bots, lfg dungeon, lfg state"
$O i1797 db "SELECT g.guid, g.groupType, COUNT(*), l.dungeon, l.state FROM group_member m JOIN characters c ON c.guid=m.memberGuid JOIN \`groups\` g ON g.guid=m.guid LEFT JOIN lfg_data l ON l.guid=g.guid WHERE c.name IN ($NAMES) GROUP BY g.guid, g.groupType, l.dungeon, l.state"
echo "-- groups rows, lfg_data rows, boss locks"
$O i1797 db "SELECT (SELECT GROUP_CONCAT(guid) FROM \`groups\`) AS all_groups, (SELECT GROUP_CONCAT(guid) FROM lfg_data) AS lfg_rows, (SELECT COUNT(*) FROM character_instance_lock) AS locks"
echo "-- name:spec md5"
$O i1797 db "SELECT MD5(GROUP_CONCAT(CONCAT(name,':',primarySpecialization) ORDER BY name)) AS specs, COUNT(*) FROM characters WHERE name IN ($NAMES)"
