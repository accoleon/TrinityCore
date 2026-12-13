-- run against stacks/active/i1763w/logs/worldserver/bots-events.sqlite
-- Q1: every Group.finder.queue 'queued' row and every finder.instant row, with the bot name
SELECT datetime(e.t/1000,'unixepoch','-8 hours') AS pst, b.name, e.type, json_extract(e.payload,'$.result') AS result,
       json_extract(e.payload,'$.by_queue') AS by_queue
  FROM event e LEFT JOIN bot b ON b.guid=e.guid
 WHERE e.subsystem='Group' AND e.feature='finder' AND ((e.type='queue' AND json_extract(e.payload,'$.result')='queued') OR e.type='instant');
-- Q2: run end / leave rows and the candidate verdicts after the leave, per reason
SELECT datetime(e.t/1000,'unixepoch','-8 hours'), e.type, json_extract(e.payload,'$.result'), json_extract(e.payload,'$.ended_by'), COUNT(*)
  FROM event e WHERE e.subsystem='Group' AND e.feature='run' AND e.type IN ('end','leave') GROUP BY 2,3,4;
SELECT json_extract(e.payload,'$.verdict'), json_extract(e.payload,'$.reason'), COUNT(DISTINCT e.guid)
  FROM event e WHERE e.subsystem='Group' AND e.feature='finder' AND e.type='candidate'
   AND e.t > (SELECT MIN(t) FROM event WHERE subsystem='Group' AND feature='run' AND type='leave') GROUP BY 1,2;
-- Q3: provision spec per bot (Items.gear.role_set)
SELECT b.name, json_extract(e.payload,'$.spec'), json_extract(e.payload,'$.role'), json_extract(e.payload,'$.equipped')
  FROM event e JOIN bot b ON b.guid=e.guid WHERE e.type='role_set' GROUP BY b.name ORDER BY b.name;
