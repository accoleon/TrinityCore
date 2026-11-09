-- Ride spells (DB2 SpellEffect aura 236, control vehicle) among these templates' click spells: 46598 Ride Vehicle,
-- 76649 Aronus Custom Ride, 268221 Ride Vehicle, 424882 Cart Ride Dummy Aura [DNT]. With VehicleId 0 the ride fails.
SELECT ct.entry, ct.name,
  CASE WHEN ct.ScriptName<>'' THEN 'toggled:cpp'
       WHEN ct.VehicleId<>0 THEN 'vehicle:runtime'
       WHEN NOT EXISTS (SELECT 1 FROM npc_spellclick_spells s WHERE s.npc_entry=ct.entry AND s.spell_id NOT IN (46598,76649,268221,424882))
        AND NOT EXISTS (SELECT 1 FROM conditions k WHERE k.SourceTypeOrReferenceId=18 AND k.SourceGroup=ct.entry)
       THEN 'ride-novehicle' ELSE '' END AS reason
FROM creature_template ct
WHERE (ct.npcflag & 16777216)=0
  AND EXISTS (SELECT 1 FROM npc_spellclick_spells s WHERE s.npc_entry=ct.entry)
  AND NOT EXISTS (SELECT 1 FROM creature c WHERE c.id=ct.entry)
ORDER BY reason, ct.entry;
