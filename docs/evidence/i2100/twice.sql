SELECT COUNT(*) AS all_steps, SUM(quest_id = 39774 AND action = 'turnin') AS turnin_39774,
       SUM(source = 'rxp' AND quest_id = 42104 AND action = 'talk' AND npc_id = 100520) AS talk_42104,
       SUM(spell_id = 210891) AS cast_left FROM bot_guide_step;
SELECT COUNT(*) AS points FROM bot_guide_step_point;
SELECT id, guide, step_order FROM bot_guide_step WHERE quest_id = 39774 AND action = 'turnin' ORDER BY id;
CHECKSUM TABLE bot_guide_step, bot_guide_step_point, bot_condition;
