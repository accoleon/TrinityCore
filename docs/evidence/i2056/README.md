# Item 2056: Harandar quest 86914

Migration `sql/updates/world/master/2026_12_26_01_world_harandar_tending_to_harmara.sql`. Stage files:
`i2056.stage` (both bots at the guide's start), `i2056-botb-restage.stage` (bot B once more beside a Rotting Refuse
spawn). Telemetry: the slice's `logs/worldserver/bots-events.sqlite`, guid 95 (Harlanda, bot A) and 96 (Harmond, bot B).

## Result: check not passed

World data loads: updater row RELEASED, 10 / 13 / 11 spawns, no DBErrors line for the new rows.

Bot A: 12 `spell_click` events, objective 461326 raised 3 times by the spell's hit, then 7 `bound_step` direct
credits; guide step 74 (Zygor 42) done and 86914 turned in.

- Spell 1224416 uses SpellRange 330 (melee flag), so the core limits it to melee range (5 yd centre to centre for
  this creature), not the row's 25 yd.
- `BotQuestMgr::CreditNpcGossipObjective` clicks once `GetDistance(npc) <= BOT_INTERACT_RANGE` (up to 6.5 yd centre
  to centre): 8 of 12 clicks were refused at once; one more cast failed with no credit. `InSpellClickReach`, which
  allows 2 yd for a melee-range click spell, is not used on this path.
- After 12 click attempts (`BOT_PAID_GOSSIP_MAX_ATTEMPTS`) the talk row credits with `KilledMonsterCredit`.

Bot B: objective 457579 raised by uses of 523801 (10 of 15, then 12 of 15 after the restage); 508743 never used, so
no Swiftsting was summoned. The guide row's action is `objective`: `CreditGameObjectObjective` takes only the first
unfinished GAMEOBJECT objective (523801); `AddProgressBarGatherTargets` runs only for `click` rows. Both bot B
attempts also ended `objective_unhandled` after standing 180 s at the last used object (cause not traced).
