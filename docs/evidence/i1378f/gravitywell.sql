-- Gravity Well per bot, on a throwaway build with the combat of slice/i1378c. Prey*c: chase hold only; Well??: and the charge gate; Well??b: and script-cast charges; Well??c, Well??d: and the stand in melee range outside the area.
SELECT b.name, sum(json_extract(payload,'$.what')='ground' AND json_extract(payload,'$.source')='Gravity Well') escapes,
  sum(json_extract(payload,'$.what')='chase_hold') chase_holds,
  count(DISTINCT CASE WHEN json_extract(payload,'$.source')='Gravity Well' THEN json_extract(payload,'$.hazard_x') END) wells,
  sum(type='taken' AND json_extract(payload,'$.spell')=1255854) well_ticks,
  max(CASE WHEN feature='hunt' AND type='end' THEN json_extract(payload,'$.fight_ms')/1000 END) fight_s,
  sum(feature='hunt' AND type='end' AND json_extract(payload,'$.quest')=91114) done, sum(feature='hunt' AND type='death') deaths,
  sum(feature='fight' AND type='lost') lost
FROM event e JOIN bot b USING(guid) WHERE b.name GLOB 'Well*' OR b.name GLOB 'Prey*c' GROUP BY b.name;
