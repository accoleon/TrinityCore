E=$1
DB=/home/accoleon/wowmidnight/stacks/active/i1716q/logs/worldserver/bots-events.sqlite
read O C < <(sqlite3 -readonly -separator ' ' $DB "select opened_ms, ended_ms from encounter where id=$E")
echo "== encounter $E: trinket uses in the pull (name | item | used | seconds into the pull)"
sqlite3 -readonly $DB "select b.name, json_extract(payload,'\$.name'), count(*), group_concat(round((e.t-$O)/1000.0,1),' ') from event e join bot b on b.guid=e.guid where subsystem='Items' and feature='trinket' and type='used' and e.t between $O and $C group by 1,2 order by 2"
echo "== encounter $E: trinket/lust spell rows (player | spell | kind | amount | hits)"
sqlite3 -readonly $DB "select p.name, s.spell, s.kind, s.amount, s.hits from encounter_spell s join encounter_player p on p.encounter=s.encounter and p.guid=s.guid where s.encounter=$E and s.spell in (80353,390386,2825,32182,1250580,1259352,1293326,1295735,1297761,1291894,1307578,267402,267410,1297908,1293316,1295123,1307641,1307767,1250533) order by s.spell, p.name"
echo "== encounter $E: auras (spell | source | players | applications | uptime s)"
sqlite3 -readonly $DB "select spell, source_name, count(*), sum(applications), round(sum(uptime_ms)/1000.0,1) from encounter_aura where encounter=$E and spell in (80353,390386,1259352,1295735,1293316,1295123,1297761,1307578,1250533,1293326) group by 1,2"
