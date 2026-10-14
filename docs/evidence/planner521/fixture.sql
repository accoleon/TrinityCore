-- Hand fixture for planner slice 1 (NOT a migration): the Dark Iron Mole Machine edge, plus a gate.
-- Run against the slice's `characters` DB, then restart the worldserver (the loader reads at boot).
DELETE FROM bot_travel_edge; DELETE FROM bot_travel_gate;
INSERT INTO bot_travel_gate (id, expr, src_text) VALUES (1, '{"cmp":">=","p":"level","a":[],"v":1}', 'fixture: level >= 1');
INSERT INTO bot_travel_edge (id, kind, src_map, src_x, src_y, src_z, dst_map, dst_x, dst_y, dst_z, two_way, faction, gate_id,
  db_ref_type, db_ref_id, spell_id, cost_s, title, src_line)
VALUES (1, 2, 2081, 1683.99, 483.582, 201.619, 0, -8195.65, 776.15, 72.5, 0, 1, 1, 1, 143567, 288150, 15,
  'Mole Machine: Shadowforge City to Stormwind', 'fixture');
