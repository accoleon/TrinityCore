# spellclick634
Census (census.sql) of never-spawned flagless spellclick templates: before 143 (reason '' 28, vehicle:runtime 65, toggled:cpp 29, ride-novehicle 21); after the migration 115 (reason '' 0), listed in exceptions.tsv.
ride-novehicle covers every click spell with DB2 SpellEffect aura 236 (control vehicle), not only 46598: 39128 Aronus (76649), 211559 Creaky Mine Cart (Kobold) (424882) and 228881 [DNT] Tank Turret (268221) have VehicleId 0, so their ride click fails and the flag is left off (39128 is summoned by 73518 with SummonProperties 827 and no vehicle id, the same case as 47973).
Migration 2026_11_08_02_world_spellclick_unspawned_npcflag.sql flags the 28; 47973, 29602, 25460 stay 0.
Slice run (31-entry first version): applied once (updates row), 31/31 flagged, Server.log ASSERT 0; DBErrors.log names 228881 once (SPELL_AURA_CONTROL_VEHICLE aura 268221 in creature_template_addon), unrelated to npcflag.
