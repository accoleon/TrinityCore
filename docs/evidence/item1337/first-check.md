# Item 1337 first check (bots tip a40739d031, before the fix)

Staging: four DK bots (Dkone, Dktwo Alliance; Dkthree, Dkfour Horde) staged at the same time on 'Death Knight Starter' step_order 7 per the task's Staging block. Query (bots-events.sqlite, run_id 1):

```
SELECT datetime(e.t/1000,'unixepoch','-8 hours')||' PST', b.name, e.feature||'.'||e.type, e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE b.name IN ('Dkone','Dktwo','Dkthree','Dkfour') AND e.run_id=1 AND e.feature IN ('interact','step','quest') AND (json_extract(e.payload,'$.step') IN (16,17)) ORDER BY e.id
```

```
2026-12-01 23:51:40 PST | Dkone | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":0,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625}
2026-12-01 23:51:42 PST | Dkone | interact.click | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","quest":12848,"result":"used_no_credit","kind":"plain_use"}
2026-12-01 23:51:42 PST | Dkone | interact.use | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","gameobject":191577,"quest":0,"result":"report_use"}
2026-12-01 23:51:42 PST | Dkone | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625,"alive_within_reach":[{"entry":29565,"alive":1},{"entry":29567,"alive":3}],"reach_yd":45,"phases":""}
2026-12-01 23:51:42 PST | Dkone | interact.use | {"step":17,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","hold_ms":0,"hold_src":"none","end":"targets_attackable"}
2026-12-01 23:51:43 PST | Dktwo | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":0,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625}
2026-12-01 23:51:46 PST | Dktwo | interact.click | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","quest":12848,"result":"used_no_credit","kind":"plain_use"}
2026-12-01 23:51:46 PST | Dktwo | interact.use | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","gameobject":191577,"quest":0,"result":"report_use"}
2026-12-01 23:51:46 PST | Dktwo | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5581.72900390625,"alive_within_reach":[{"entry":29565,"alive":1},{"entry":29567,"alive":3}],"reach_yd":45,"phases":""}
2026-12-01 23:51:46 PST | Dktwo | interact.use | {"step":17,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","hold_ms":0,"hold_src":"none","end":"targets_attackable"}
2026-12-01 23:51:47 PST | Dkthree | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":0,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375}
2026-12-01 23:51:50 PST | Dkthree | interact.click | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","quest":12848,"result":"used_no_credit","kind":"plain_use"}
2026-12-01 23:51:50 PST | Dkthree | interact.use | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","gameobject":191577,"quest":0,"result":"report_use"}
2026-12-01 23:51:50 PST | Dkthree | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375,"alive_within_reach":[{"entry":29565,"alive":1}],"reach_yd":45,"phases":""}
2026-12-01 23:51:50 PST | Dkthree | interact.use | {"step":17,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","hold_ms":0,"hold_src":"none","end":"targets_attackable"}
2026-12-01 23:51:50 PST | Dkfour | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":0,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375}
2026-12-01 23:51:53 PST | Dkfour | interact.click | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","quest":12848,"result":"used_no_credit","kind":"plain_use"}
2026-12-01 23:51:53 PST | Dkfour | interact.use | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","gameobject":191577,"quest":0,"result":"report_use"}
2026-12-01 23:51:53 PST | Dkfour | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375,"alive_within_reach":[{"entry":29565,"alive":1}],"reach_yd":45,"phases":""}
2026-12-01 23:51:53 PST | Dkfour | interact.use | {"step":17,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","hold_ms":0,"hold_src":"none","end":"targets_attackable"}
2026-12-01 23:51:56 PST | Dktwo | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":10068}
2026-12-01 23:51:56 PST | Dkone | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":13815}
2026-12-01 23:52:03 PST | Dkfour | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":10077}
2026-12-01 23:52:03 PST | Dkthree | interact.use | {"step":17,"kind":"scripted","result":"event_ended","how":"targets_attackable","ms":13630}
2026-12-01 23:52:06 PST | Dkone | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
2026-12-01 23:52:06 PST | Dkone | quest.objectives_done | {"step":17,"quest":12848}
2026-12-01 23:52:06 PST | Dkone | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
2026-12-01 23:52:06 PST | Dkone | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":23796}
2026-12-01 23:52:06 PST | Dktwo | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
2026-12-01 23:52:06 PST | Dktwo | quest.objectives_done | {"step":17,"quest":12848}
2026-12-01 23:52:06 PST | Dktwo | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
2026-12-01 23:52:06 PST | Dktwo | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":20130}
2026-12-01 23:52:24 PST | Dkthree | interact.use | {"step":17,"kind":"scripted","result":"rearm","quest":12848,"trigger":"click:191577","rearm":1,"of":3}
2026-12-01 23:52:24 PST | Dkfour | quest.objective | {"step":17,"quest":12848,"objective":263139,"objective_type":0,"object":29519,"from":0,"to":1,"required":1}
2026-12-01 23:52:24 PST | Dkfour | quest.objectives_done | {"step":17,"quest":12848}
2026-12-01 23:52:24 PST | Dkfour | step.bound | {"step":17,"kind":"complete","guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","quest":12848,"objective":1,"action":"kill","group_first":16,"group_end":17}
2026-12-01 23:52:24 PST | Dkfour | step.done | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"ms":30744}
2026-12-01 23:52:24 PST | Dkthree | interact.use | {"step":17,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","hold_ms":0,"hold_src":"none","end":"targets_attackable"}
2026-12-01 23:54:25 PST | Dkthree | interact.use | {"step":17,"kind":"scripted","result":"restarted","quest":12848,"trigger":"click:191577","why":"no_end","end":"targets_attackable","ms":120243}
2026-12-01 23:54:25 PST | Dkthree | interact.use | {"step":17,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","hold_ms":0,"hold_src":"none","end":"targets_attackable"}
2026-12-01 23:56:25 PST | Dkthree | interact.use | {"step":17,"kind":"scripted","result":"gave_up","quest":12848,"trigger":"click:191577","why":"no_end","end":"targets_attackable","ms":120213,"triggers":2}
2026-12-01 23:56:25 PST | Dkthree | step.failed | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"reason":"scripted_event_timeout","detail":"scripted event click:191577 sent 2 times, no targets_attackable within 120000 ms","framework_attempts":1,"then":"relog"}
2026-12-01 23:56:28 PST | Dkthree | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":16,"zygor_step":7,"action":"click","quest_id":12848,"objective":1,"npc_id":0,"npc_name":"","gameobject_id":191577,"item_id":0,"from_step":-1,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375}
2026-12-01 23:56:28 PST | Dkthree | interact.use | {"step":16,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","hold_ms":0,"hold_src":"none","end":"targets_attackable"}
2026-12-01 23:56:28 PST | Dkthree | interact.click | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","quest":12848,"result":"used_no_credit","kind":"plain_use"}
2026-12-01 23:56:28 PST | Dkthree | interact.use | {"step":16,"entry":191577,"guid":"GameObject-0-1-609-0-191577-000000000D","gameobject":191577,"quest":0,"result":"report_use"}
2026-12-01 23:56:28 PST | Dkthree | step.open | {"guide":"Leveling Guides\\Starter Guides\\Death Knight Starter","step":17,"zygor_step":7,"action":"kill","quest_id":12848,"objective":1,"npc_id":29565,"npc_name":"Unworthy Initiate","gameobject_id":0,"item_id":0,"from_step":16,"step_map":609,"step_x":2476.5048828125,"step_y":-5576.35302734375,"alive_within_reach":[{"entry":29565,"alive":1}],"reach_yd":45,"phases":""}
2026-12-01 23:58:28 PST | Dkthree | interact.use | {"step":17,"kind":"scripted","result":"restarted","quest":12848,"trigger":"click:191577","why":"no_end","end":"targets_attackable","ms":120240}
2026-12-01 23:58:28 PST | Dkthree | interact.use | {"step":17,"kind":"scripted","result":"started","quest":12848,"trigger":"click:191577","hold_ms":0,"hold_src":"none","end":"targets_attackable"}
```
