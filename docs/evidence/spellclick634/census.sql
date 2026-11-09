SELECT ct.entry, ct.name,
  CASE WHEN ct.ScriptName<>'' THEN 'toggled:cpp'
       WHEN ct.VehicleId<>0 THEN 'vehicle:runtime'
       WHEN NOT EXISTS (SELECT 1 FROM npc_spellclick_spells s WHERE s.npc_entry=ct.entry AND s.spell_id<>46598)
        AND NOT EXISTS (SELECT 1 FROM conditions k WHERE k.SourceTypeOrReferenceId=18 AND k.SourceGroup=ct.entry)
       THEN 'ride-novehicle' ELSE '' END AS reason
FROM creature_template ct
WHERE (ct.npcflag & 16777216)=0
  AND EXISTS (SELECT 1 FROM npc_spellclick_spells s WHERE s.npc_entry=ct.entry)
  AND NOT EXISTS (SELECT 1 FROM creature c WHERE c.id=ct.entry)
ORDER BY reason, ct.entry;
