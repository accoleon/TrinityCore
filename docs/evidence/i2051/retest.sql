-- run on the archived bots-events-retest.sqlite; bot guids 107-109 Duela-c, 110-111 Caveda-b, 112-113 Blooma, Bloomz
SELECT guid, time(t/1000,'unixepoch','localtime'), feature, type, payload FROM event
 WHERE guid BETWEEN 107 AND 113 AND subsystem = 'Guide' AND (feature = 'quest' OR type = 'failed') ORDER BY id;
SELECT guid, COUNT(*), SUM(json_extract(payload,'$.result') = 'credits_nothing') FROM event
 WHERE guid IN (107,108,109) AND type = 'gossip' GROUP BY guid;
SELECT guid, json_extract(payload,'$.result'), COUNT(*) FROM event
 WHERE guid IN (107,108,109) AND type = 'fight_end' GROUP BY 1, 2;
SELECT guid, COUNT(*), MIN(json_extract(payload,'$.z')), MAX(json_extract(payload,'$.z')) FROM event
 WHERE guid IN (110,111) AND type = 'bound' GROUP BY guid;
