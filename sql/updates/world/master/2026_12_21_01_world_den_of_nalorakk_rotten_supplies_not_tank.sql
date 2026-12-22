-- Den of Nalorakk: Thornclaw Gatherer 241813 Rotten Supplies 1297699 hits a random player other than its top threat. In 12 stored
-- Mythic+ runs (wcl-ref events --ability 1297699) the tanks took 6 of 547 hits (a random player of five would take about 110),
-- so the Rotten Ground 1297700 it leaves lands under the damage dealers and the healer, not under the tank's stack.
UPDATE `smart_scripts` SET `target_type`=6,
    `comment`='Thornclaw Gatherer - In Combat - Cast ''Rotten Supplies'' on a random player other than the top threat (reference: 106 hits, one per Gatherer every 17.0-18.2 s; tanks 6 of 547 hits in 12 runs)'
    WHERE `entryorguid`=241813 AND `source_type`=0 AND `id`=0 AND `action_param1`=1297699;
