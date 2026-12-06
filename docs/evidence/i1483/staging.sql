-- Removed before the second pass: DELETE FROM bot_condition WHERE owner='guide' AND cond_id=2147483001; UPDATE bot_guide_step SET complete_cond=NULL WHERE id=37949;
-- Hand-staged in the slice characters DB only (not a migration): one guide condition on
-- RestedXP Midnight\a) Atal'Aman step_order 9 (bot_guide_step 37949, talk Fleek 252930).
INSERT INTO bot_condition (owner,cond_id,alt,kind,arg1,arg2,arg3,op,negate,raw) VALUES
 ('guide',2147483001,0,'scenario_criteria',16161,0,NULL,NULL,0,'scenario 16161 step (slice staging)'),
 ('guide',2147483001,1,'scenario_criteria',16163,217066,3,NULL,0,'scenario 16163,1,3 (slice staging)'),
 ('guide',2147483001,2,'scenario_criteria',999999,0,NULL,NULL,0,'arg1 999999 not a ScenarioStep (slice staging)'),
 ('guide',2147483001,3,'in_scenario',3147,NULL,NULL,NULL,1,'not in_scenario 3147 (slice staging: false while the bot is in the scenario)');
UPDATE bot_guide_step SET complete_cond=2147483001 WHERE id=37949;
