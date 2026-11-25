# Item 1219 step 1: Den of Nalorakk (map 2825) Normal as a dungeon frame

Scripts: `con.sh`, `parties.sh`, `create.sh`, `gear90.sh` (item 1118's recipe), `partyc.sh` (a third set of five),
`boss.sh` (places one party at a boss point). Static acceptance: `acceptance.check` (10 PASS). Run half:
`runs.txt` (telemetry excerpt + bag readback), `server-lines.txt` (Server.log excerpts). Raw windows: RAW-WINDOWS.md.

Parties (level 90; Protection Warrior 73 / Holy Paladin 65 / 3 Frost Mage 64):
- finder party `Party-0-000000000002` (instance 2): Ratank, Raheal, Ramagea, Ramageb, Ramagec - entered by the
  all-bot finder queue (Bot.Dungeon.QueueWithoutPlayer = 1, DungeonId = 3051), boss rooms by `bots place`.
- finder party `Party-0-000000000006` (instance 17): Ratank, Rcheal, Ramagea, Ramageb, Ramagec.
- finder party `Party-0-000000000007` (instance 18): Rctank, Raheal, Rcmagea, Rcmageb, Rcmagec.
- GM party (Rbtank leader, invited Rbheal, Rbmagea, Rbmageb, Rbmagec): placed at each boss; all three DONE, no loot
  event (no dungeon run drives a GM-grouped bot with goal none, so nothing loots its corpses).

Console readings (`observe slice-i1219 console`, verbatim):
- GM party: `instance getbossstate 0 Rbtank` -> `Boss id 0 state is 3 (DONE).`; `1 Rbtank` -> `Boss id 1 state is 3 (DONE).`;
  `2 Rbtank` -> `Boss id 2 state is 3 (DONE).`
- party 2: `0 Ratank` -> `Boss id 0 state is 3 (DONE).`, `1 Ratank` -> `Boss id 1 state is 3 (DONE).`; Nalorakk evade:
  engaged (`Boss id 2 state is 1 (IN_PROGRESS).`), party placed 500 yd away -> `Boss id 2 state is 2 (FAIL).`, 30 s later
  `Boss id 2 state is 0 (NOT_STARTED).`; re-engaged, then `Boss id 2 state is 3 (DONE).`. Both Nalorakk pulls
  (telemetry 40447 and 41605) target (5015.96, -4846), the spawn point: the respawned boss is home.
- Rctank alone (its party torn down by the QueueWithoutPlayer = 0 reload) and party 7: Hoardmonger engaged, party moved
  away -> `Boss id 0 state is 2 (FAIL).` -> `Boss id 0 state is 0 (NOT_STARTED).`, then DONE in party 7's own kill.
