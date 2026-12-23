# Zul'Aman village celebration gossip

Scope: quest 86693 "De Legend of de Hash'ey", Zygor step 145 (talk, creature 241306, gossip option 134131) to the turn-in
at step 146. Migration `sql/updates/world/master/2026_12_24_81_world_zulaman_celebration_gossip.sql`.

The run applied the migration under the id 2026_12_24_43; the rebased file has the same content. One wave, two level 83 Retribution paladins (Carter, Gregory) staged by `celebration.stage`:

- both picked option 134131 on 241306 (`picked_by` = `step_gossip_id`);
- both got objectives 462112 (spell 1226965, cast by the invoker) and 464154 (SmartAI kill credit 249642);
- both turned in at 249653 in the building; the route cursor reached Zygor step 148;
- for 86693, no `mechanic_skip`, `step_timeout` or `objective_no_credit` event and no GM credit; neither bot in `bot_stopped`;
- the next quest, 91062, had objective 462114 (creature 245643) credited by `mechanic_skip` for both bots: outside this scope;
- spell 1226965 also has a teleport effect with no stored destination; both bots stayed where they stood.

`events.txt` is the event extract, `celebration.check` the check file (`observe i2026 check --since-boot`, 7 of 7 pass).

`DBErrors.log` holds `Quest 39521 has RewardCurrencyId1 = 392 but currency ... does not exist` on every boot, the boot
before this migration included: it names a quest id that equals the new gossip menu id.

Not covered: a real client's view of the gossip window, and the option being hidden without the incomplete quest.
