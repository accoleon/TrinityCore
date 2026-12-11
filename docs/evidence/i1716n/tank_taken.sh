#!/bin/sh
# Tank damage taken per hit by ability (melee 0 summed over every source) in the given encounters: bots-events.sqlite ENCOUNTER...
db=$1; shift
for e in "$@"; do
  sqlite3 -readonly -header "$db" "select e.encounter, p.name, e.spell, sum(e.hits) hits, sum(e.amount)/sum(e.hits) per_hit, (sum(e.amount)+sum(e.absorbed))/sum(e.hits) per_hit_with_absorbed from encounter_spell e join encounter_player p on p.encounter=e.encounter and p.guid=e.guid where e.encounter=$e and e.kind='taken' and p.spec in (73,104) and e.spell in (0,1284109,1288554,1288772,1292034) group by p.name, e.spell order by p.name, e.spell"
done
