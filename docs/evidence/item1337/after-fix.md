# Item 1337 after the fix

Runs 4 (Dknine, Dkten Alliance; Dkeleven, Dktwelve Horde; binary da4100312dd2+ = the code committed as 6f657a4f60) and 5 (Dkalpha, Dkbravo Alliance; Dkcharlie, Dkdelta Horde staged at step_order 7 at once, plus Dkecho Alliance from guide step 1 organically; binary 6f657a4f60d9). Prisons each bot clicked (plain use on the click row):

```
SELECT b.name, group_concat(DISTINCT json_extract(e.payload,'$.entry')) FROM event e JOIN bot b ON b.guid=e.guid WHERE e.run_id IN (4,5) AND e.feature='interact' AND e.type='click' AND json_extract(e.payload,'$.result')='used_no_credit' AND json_extract(e.payload,'$.step')=16 GROUP BY b.name ORDER BY b.guid
Dkfive | 191580
Dksix | 191577
Dkseven | 191580
Dkeight | 191577
Dknine | 191590
Dkten | 191581
Dkeleven | 191577
Dktwelve | 191581
Dkalpha | 191577,191580,191582
Dkbravo | 191581
Dkcharlie | 191577,191580
Dkdelta | 191581,191582
Dkecho | 191580
```

Acceptance: `tools/observe/observe slice-i1337 check docs/evidence/item1337/acceptance.check` -> 2 passed, 0 failed (9 of 9 rewarded 12848, none in bot_stopped).

Step 16/17 events:

```
SELECT e.run_id, datetime(e.t/1000,'unixepoch','-8 hours')||' PST', b.name, e.feature||'.'||e.type, e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE e.run_id IN (4,5) AND b.name IN ('Dknine','Dkten','Dkeleven','Dktwelve','Dkalpha','Dkbravo','Dkcharlie','Dkdelta','Dkecho') AND e.feature IN ('interact','step','quest') AND e.type NOT IN ('hold') AND json_extract(e.payload,'$.step') IN (16,17) AND e.payload NOT LIKE '%report_use%' ORDER BY e.id
```

```
4 | 2026-12-02 00:03:51 PST | Dknine | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":5,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625}
4 | 2026-12-02 00:03:55 PST | Dkten | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":5,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625}
4 | 2026-12-02 00:03:55 PST | Dkten | interact.use | {"step":16,"kind":"scripted","result":"joining_fight","quest":12848,"trigger":"click:191577","other":"Dknine"}
4 | 2026-12-02 00:03:55 PST | Dkten | interact.click | {"step":16,"entry":191581,"guid":"GameObject-0-1-609-0-191581-0000000011","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
4 | 2026-12-02 00:03:59 PST | Dkeleven | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":5,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375}
4 | 2026-12-02 00:04:01 PST | Dkeleven | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191577,"object_guid":13,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
4 | 2026-12-02 00:04:01 PST | Dkeleven | interact.click | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","quest":12848,"result":"used_no_credit","kind":"plain_use"}
4 | 2026-12-02 00:04:02 PST | Dkeleven | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375,"alive_within_reach":[{"entry":29565,"alive":1}],"reach_yd":45,"phases":""}
4 | 2026-12-02 00:04:02 PST | Dktwelve | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":5,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375}
4 | 2026-12-02 00:04:02 PST | Dktwelve | interact.click | {"step":16,"entry":191580,"guid":"GameObject-0-1-609-0-191580-000000000E","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
4 | 2026-12-02 00:04:03 PST | Dktwelve | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191581,"object_guid":17,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
4 | 2026-12-02 00:04:03 PST | Dktwelve | interact.click | {"step":16,"entry":191581,"guid":"GameObject-0-1-609-0-191581-0000000011","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
4 | 2026-12-02 00:04:03 PST | Dktwelve | interact.click | {"step":16,"entry":191581,"guid":"GameObject-0-1-609-0-191581-0000000011","quest":12848,"result":"used_no_credit","kind":"plain_use"}
4 | 2026-12-02 00:04:04 PST | Dktwelve | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375,"alive_within_reach":[{"entry":29565,"alive":1}],"reach_yd":45,"phases":""}
4 | 2026-12-02 00:04:12 PST | Dktwelve | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":8206}
4 | 2026-12-02 00:04:12 PST | Dkeleven | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":10273}
4 | 2026-12-02 00:04:26 PST | Dkten | interact.use | {"step":16,"kind":"scripted","result":"rearm","quest":12848,"trigger":"click:191577","rearm":1,"of":3}
4 | 2026-12-02 00:04:27 PST | Dkten | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191581,"object_guid":17,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
4 | 2026-12-02 00:04:27 PST | Dkten | interact.click | {"step":16,"entry":191581,"guid":"GameObject-0-1-609-0-191581-0000000011","quest":12848,"result":"used_no_credit","kind":"plain_use"}
4 | 2026-12-02 00:04:27 PST | Dkten | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625,"alive_within_reach":[{"entry":29565,"alive":1},{"entry":29567,"alive":3}],"reach_yd":45,"phases":""}
4 | 2026-12-02 00:04:32 PST | Dkeleven | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
4 | 2026-12-02 00:04:32 PST | Dkeleven | quest.objectives_done | {"step":17,"quest":12848}
4 | 2026-12-02 00:04:32 PST | Dkeleven | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
4 | 2026-12-02 00:04:32 PST | Dkeleven | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":30647}
4 | 2026-12-02 00:04:33 PST | Dktwelve | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
4 | 2026-12-02 00:04:33 PST | Dktwelve | quest.objectives_done | {"step":17,"quest":12848}
4 | 2026-12-02 00:04:33 PST | Dktwelve | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
4 | 2026-12-02 00:04:33 PST | Dktwelve | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":28950}
4 | 2026-12-02 00:04:33 PST | Dknine | interact.click | {"step":16,"entry":191590,"guid":"GameObject-0-1-609-0-191590-000000001A","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
4 | 2026-12-02 00:04:35 PST | Dknine | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191590,"object_guid":26,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
4 | 2026-12-02 00:04:35 PST | Dknine | interact.click | {"step":16,"entry":191590,"guid":"GameObject-0-1-609-0-191590-000000001A","quest":12848,"result":"used_no_credit","kind":"plain_use"}
4 | 2026-12-02 00:04:35 PST | Dknine | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625,"alive_within_reach":[{"entry":29565,"alive":1},{"entry":29567,"alive":3}],"reach_yd":45,"phases":""}
4 | 2026-12-02 00:04:39 PST | Dknine | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":4249}
4 | 2026-12-02 00:04:39 PST | Dkten | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":12023}
4 | 2026-12-02 00:04:49 PST | Dkten | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
4 | 2026-12-02 00:04:49 PST | Dkten | quest.objectives_done | {"step":17,"quest":12848}
4 | 2026-12-02 00:04:49 PST | Dkten | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
4 | 2026-12-02 00:04:49 PST | Dkten | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":21864}
4 | 2026-12-02 00:04:49 PST | Dknine | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
4 | 2026-12-02 00:04:49 PST | Dknine | quest.objectives_done | {"step":17,"quest":12848}
4 | 2026-12-02 00:04:49 PST | Dknine | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
4 | 2026-12-02 00:04:49 PST | Dknine | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":14107}
5 | 2026-12-02 00:07:12 PST | Dkalpha | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":2,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625}
5 | 2026-12-02 00:07:15 PST | Dkalpha | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191577,"object_guid":13,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
5 | 2026-12-02 00:07:15 PST | Dkalpha | interact.click | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","quest":12848,"result":"used_no_credit","kind":"plain_use"}
5 | 2026-12-02 00:07:15 PST | Dkalpha | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625,"alive_within_reach":[{"entry":29565,"alive":0},{"entry":29567,"alive":2}],"reach_yd":45,"phases":""}
5 | 2026-12-02 00:07:17 PST | Dkbravo | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":2,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625}
5 | 2026-12-02 00:07:18 PST | Dkbravo | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191581,"object_guid":17,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
5 | 2026-12-02 00:07:18 PST | Dkbravo | interact.click | {"step":16,"entry":191581,"guid":"GameObject-0-1-609-0-191581-0000000011","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
5 | 2026-12-02 00:07:18 PST | Dkbravo | interact.click | {"step":16,"entry":191581,"guid":"GameObject-0-1-609-0-191581-0000000011","quest":12848,"result":"used_no_credit","kind":"plain_use"}
5 | 2026-12-02 00:07:19 PST | Dkbravo | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625,"alive_within_reach":[{"entry":29565,"alive":0},{"entry":29567,"alive":2}],"reach_yd":45,"phases":""}
5 | 2026-12-02 00:07:22 PST | Dkcharlie | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":2,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375}
5 | 2026-12-02 00:07:25 PST | Dkcharlie | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191577,"object_guid":13,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
5 | 2026-12-02 00:07:25 PST | Dkcharlie | interact.click | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","quest":12848,"result":"used_no_credit","kind":"plain_use"}
5 | 2026-12-02 00:07:25 PST | Dkcharlie | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375,"alive_within_reach":[{"entry":29565,"alive":1}],"reach_yd":45,"phases":""}
5 | 2026-12-02 00:07:27 PST | Dkdelta | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":2,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375}
5 | 2026-12-02 00:07:28 PST | Dkdelta | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191581,"object_guid":17,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
5 | 2026-12-02 00:07:28 PST | Dkdelta | interact.click | {"step":16,"entry":191581,"guid":"GameObject-0-1-609-0-191581-0000000011","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
5 | 2026-12-02 00:07:28 PST | Dkdelta | interact.click | {"step":16,"entry":191581,"guid":"GameObject-0-1-609-0-191581-0000000011","quest":12848,"result":"used_no_credit","kind":"plain_use"}
5 | 2026-12-02 00:07:28 PST | Dkdelta | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375,"alive_within_reach":[{"entry":29565,"alive":1}],"reach_yd":45,"phases":""}
5 | 2026-12-02 00:07:29 PST | Dkalpha | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":13984}
5 | 2026-12-02 00:07:29 PST | Dkbravo | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":10677}
5 | 2026-12-02 00:07:48 PST | Dkalpha | interact.use | {"step":17,"kind":"scripted","result":"rearm","quest":12848,"trigger":"click:191577","rearm":1,"of":3}
5 | 2026-12-02 00:07:48 PST | Dkbravo | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
5 | 2026-12-02 00:07:48 PST | Dkbravo | quest.objectives_done | {"step":17,"quest":12848}
5 | 2026-12-02 00:07:48 PST | Dkbravo | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
5 | 2026-12-02 00:07:48 PST | Dkbravo | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":28937}
5 | 2026-12-02 00:07:48 PST | Dkalpha | step.bound | {"step":17,"kind":"loop","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","from_step":17,"to_step":16,"action":"click","quest":12848,"objective":1}
5 | 2026-12-02 00:07:48 PST | Dkalpha | interact.use | {"step":16,"kind":"scripted","result":"to_sender","quest":12848,"trigger":"click:191577","from_step":17,"to_step":16}
5 | 2026-12-02 00:07:48 PST | Dkalpha | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":17,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625}
5 | 2026-12-02 00:07:48 PST | Dkalpha | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191580,"object_guid":14,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
5 | 2026-12-02 00:07:48 PST | Dkalpha | interact.click | {"step":16,"entry":191580,"guid":"GameObject-0-1-609-0-191580-000000000E","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
5 | 2026-12-02 00:07:48 PST | Dkalpha | interact.click | {"step":16,"entry":191580,"guid":"GameObject-0-1-609-0-191580-000000000E","quest":12848,"result":"used_no_credit","kind":"plain_use"}
5 | 2026-12-02 00:07:48 PST | Dkalpha | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625,"alive_within_reach":[{"entry":29565,"alive":0},{"entry":29567,"alive":2}],"reach_yd":45,"phases":""}
5 | 2026-12-02 00:07:59 PST | Dkalpha | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":10567}
5 | 2026-12-02 00:08:09 PST | Dkecho | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":15,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625}
5 | 2026-12-02 00:08:09 PST | Dkecho | interact.use | {"step":16,"kind":"scripted","result":"joining_fight","quest":12848,"trigger":"click:191577","other":"Dkalpha"}
5 | 2026-12-02 00:08:09 PST | Dkecho | interact.click | {"step":16,"entry":191582,"guid":"GameObject-0-1-609-0-191582-0000000012","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
5 | 2026-12-02 00:08:17 PST | Dkecho | interact.click | {"step":16,"entry":191590,"guid":"GameObject-0-1-609-0-191590-000000001A","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
5 | 2026-12-02 00:08:21 PST | Dkecho | interact.click | {"step":16,"entry":191582,"guid":"GameObject-0-1-609-0-191582-0000000012","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
5 | 2026-12-02 00:08:24 PST | Dkecho | interact.use | {"step":16,"kind":"scripted","result":"rearm","quest":12848,"trigger":"click:191577","rearm":1,"of":3}
5 | 2026-12-02 00:08:24 PST | Dkecho | interact.click | {"step":16,"entry":191580,"guid":"GameObject-0-1-609-0-191580-000000000E","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
5 | 2026-12-02 00:08:25 PST | Dkecho | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191580,"object_guid":14,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
5 | 2026-12-02 00:08:25 PST | Dkecho | interact.click | {"step":16,"entry":191580,"guid":"GameObject-0-1-609-0-191580-000000000E","quest":12848,"result":"used_no_credit","kind":"plain_use"}
5 | 2026-12-02 00:08:25 PST | Dkecho | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625,"alive_within_reach":[{"entry":29565,"alive":0},{"entry":29567,"alive":2}],"reach_yd":45,"phases":""}
5 | 2026-12-02 00:08:28 PST | Dkalpha | interact.use | {"step":17,"kind":"scripted","result":"rearm","quest":12848,"trigger":"click:191577","rearm":2,"of":3}
5 | 2026-12-02 00:08:28 PST | Dkalpha | interact.use | {"step":16,"kind":"scripted","result":"to_sender","quest":12848,"trigger":"click:191577","from_step":17,"to_step":16}
5 | 2026-12-02 00:08:28 PST | Dkalpha | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":17,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625}
5 | 2026-12-02 00:08:28 PST | Dkalpha | interact.click | {"step":16,"entry":191582,"guid":"GameObject-0-1-609-0-191582-0000000012","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
5 | 2026-12-02 00:08:30 PST | Dkalpha | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191582,"object_guid":18,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
5 | 2026-12-02 00:08:30 PST | Dkalpha | interact.click | {"step":16,"entry":191582,"guid":"GameObject-0-1-609-0-191582-0000000012","quest":12848,"result":"used_no_credit","kind":"plain_use"}
5 | 2026-12-02 00:08:30 PST | Dkalpha | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625,"alive_within_reach":[{"entry":29565,"alive":0},{"entry":29567,"alive":2}],"reach_yd":45,"phases":""}
5 | 2026-12-02 00:08:35 PST | Dkalpha | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":4792}
5 | 2026-12-02 00:08:35 PST | Dkecho | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":10265}
5 | 2026-12-02 00:08:42 PST | Dkecho | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
5 | 2026-12-02 00:08:42 PST | Dkecho | quest.objectives_done | {"step":17,"quest":12848}
5 | 2026-12-02 00:08:42 PST | Dkecho | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
5 | 2026-12-02 00:08:42 PST | Dkecho | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":16849}
5 | 2026-12-02 00:09:03 PST | Dkalpha | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
5 | 2026-12-02 00:09:03 PST | Dkalpha | quest.objectives_done | {"step":17,"quest":12848}
5 | 2026-12-02 00:09:03 PST | Dkalpha | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
5 | 2026-12-02 00:09:03 PST | Dkalpha | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":33226}
5 | 2026-12-02 00:09:25 PST | Dkcharlie | interact.use | {"step":17,"kind":"scripted","result":"restarted","quest":12848,"trigger":"click:191577","why":"no_end","end":"targets_attackable","ms":120097}
5 | 2026-12-02 00:09:25 PST | Dkcharlie | step.bound | {"step":17,"kind":"loop","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","from_step":17,"to_step":16,"action":"click","quest":12848,"objective":1}
5 | 2026-12-02 00:09:25 PST | Dkcharlie | interact.use | {"step":16,"kind":"scripted","result":"to_sender","quest":12848,"trigger":"click:191577","from_step":17,"to_step":16}
5 | 2026-12-02 00:09:25 PST | Dkcharlie | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":17,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375}
5 | 2026-12-02 00:09:25 PST | Dkcharlie | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191580,"object_guid":14,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
5 | 2026-12-02 00:09:25 PST | Dkcharlie | interact.click | {"step":16,"entry":191580,"guid":"GameObject-0-1-609-0-191580-000000000E","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
5 | 2026-12-02 00:09:25 PST | Dkcharlie | interact.click | {"step":16,"entry":191580,"guid":"GameObject-0-1-609-0-191580-000000000E","quest":12848,"result":"used_no_credit","kind":"plain_use"}
5 | 2026-12-02 00:09:26 PST | Dkcharlie | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375,"alive_within_reach":[{"entry":29565,"alive":1}],"reach_yd":45,"phases":""}
5 | 2026-12-02 00:09:28 PST | Dkdelta | interact.use | {"step":17,"kind":"scripted","result":"restarted","quest":12848,"trigger":"click:191577","why":"no_end","end":"targets_attackable","ms":120189}
5 | 2026-12-02 00:09:28 PST | Dkdelta | step.bound | {"step":17,"kind":"loop","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","from_step":17,"to_step":16,"action":"click","quest":12848,"objective":1}
5 | 2026-12-02 00:09:28 PST | Dkdelta | interact.use | {"step":16,"kind":"scripted","result":"to_sender","quest":12848,"trigger":"click:191577","from_step":17,"to_step":16}
5 | 2026-12-02 00:09:29 PST | Dkdelta | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":17,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375}
5 | 2026-12-02 00:09:29 PST | Dkdelta | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","object":191582,"object_guid":18,"hold_ms":0,"hold_src":"none","end":"targets_attackable"}
5 | 2026-12-02 00:09:29 PST | Dkdelta | interact.click | {"step":16,"entry":191582,"guid":"GameObject-0-1-609-0-191582-0000000012","quest":12848,"result":"substituted_ready","wanted_entry":191577,"used_guid":65915}
5 | 2026-12-02 00:09:29 PST | Dkdelta | interact.click | {"step":16,"entry":191582,"guid":"GameObject-0-1-609-0-191582-0000000012","quest":12848,"result":"used_no_credit","kind":"plain_use"}
5 | 2026-12-02 00:09:29 PST | Dkdelta | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375,"alive_within_reach":[{"entry":29565,"alive":1}],"reach_yd":45,"phases":""}
5 | 2026-12-02 00:09:36 PST | Dkcharlie | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":10572}
5 | 2026-12-02 00:09:36 PST | Dkdelta | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":7180}
5 | 2026-12-02 00:09:58 PST | Dkdelta | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
5 | 2026-12-02 00:09:58 PST | Dkdelta | quest.objectives_done | {"step":17,"quest":12848}
5 | 2026-12-02 00:09:58 PST | Dkdelta | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
5 | 2026-12-02 00:09:58 PST | Dkdelta | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":28658}
5 | 2026-12-02 00:09:59 PST | Dkcharlie | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
5 | 2026-12-02 00:09:59 PST | Dkcharlie | quest.objectives_done | {"step":17,"quest":12848}
5 | 2026-12-02 00:09:59 PST | Dkcharlie | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
5 | 2026-12-02 00:09:59 PST | Dkcharlie | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":33221}
```
