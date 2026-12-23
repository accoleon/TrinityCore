.mode list
.separator |
select id,run_id,guid,subsystem,feature,type,payload from event where
 (subsystem='Guide' and feature='route' and json_extract(payload,'$.result')='reordered')
 or (guid in (95,96) and subsystem='Guide' and (
    (feature='step' and type='open' and json_extract(payload,'$.zygor_step') between 104 and 110)
    or (feature='quest' and json_extract(payload,'$.quest')=66115)
    or (feature='interact' and json_extract(payload,'$.entry')=189260)
    or (type in ('failed','rewound') and json_extract(payload,'$.quest_id')=66115)
    or (type in ('failed','rewound') )
    or (feature='cursor')
 )) order by id;
