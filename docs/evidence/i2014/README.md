# Quest 67100 A Gift for Miguel: gossip submenu credit

The guide's bound `talk` row (step_order 112) names GossipOptionID 55060, which Thomas Bright 192574 does not
offer, and his SmartAI credits only the pick in menu 28463. `FindGossipSubmenuCreditOption`
(`BotQuestMgrActions.cpp`) picks the option of the shown menu whose submenus end in that credit
(`picked_by` `submenu_credit`), and `FollowGossipSubmenus` clicks down to it.

## Build and run

- Build: `./dev-loop.sh --stack i2014`, revision `9eaf380a8f28+` (the `bots` tip `9eaf380a8f2` plus the source
  diff committed with this set).
- Stage: `./stack.sh stage i2014 .../docs/evidence/i2014/i2014.stage`: 12 lines, 12 ok, 0 failed.
- The stage file spells the guide key with one backslash (`RestedXP Midnight\bb) ...`); the parser refuses the
  doubled spelling.

## Event rows

From `stacks/active/i2014/logs/worldserver/bots-events.sqlite`, table `event` joined to `bot`
(`id|bot|subsystem.feature.type|payload`):

```
1414|Miguela|Guide.step.open|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":186,"zygor_step":112,"action":"talk","quest_id":67100,"objective":1,"npc_id":192574,"npc_name":"Thomas Bright","gameobject_id":0,"item_id":0,"from_step":-1,"step_map":2444,"step_x":1532.3399658203125,"step_y":-150.85699462890625}
1418|Miguela|Guide.interact.gossip|{"step":186,"entry":192574,"guid":"Creature-0-1-2444-0-192574-0000000CBA","quest":67100,"result":"credited","kind":"bound_step","menu":28453,"option":2,"gossip_option_id":55059,"picked_by":"submenu_credit","option_text":"|cFF0000FF(Quest)|r What do you mean, \"high quality\"?","submenu_picks":2,"last_menu":28463,"last_gossip_option_id":55066,"last_option_text":"I will find these for you.","total_from":0,"total_to":1,"attempt":1,"attempts_max":12}
1433|Miguelb|Guide.step.open|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":186,"zygor_step":112,"action":"talk","quest_id":67100,"objective":1,"npc_id":192574,"npc_name":"Thomas Bright","gameobject_id":0,"item_id":0,"from_step":-1,"step_map":2444,"step_x":1532.3399658203125,"step_y":-150.85699462890625}
1435|Miguelb|Guide.interact.gossip|{"step":186,"entry":192574,"guid":"Creature-0-1-2444-0-192574-0000000CBA","quest":67100,"result":"credited","kind":"bound_step","menu":28453,"option":2,"gossip_option_id":55059,"picked_by":"submenu_credit","option_text":"|cFF0000FF(Quest)|r What do you mean, \"high quality\"?","submenu_picks":2,"last_menu":28463,"last_gossip_option_id":55066,"last_option_text":"I will find these for you.","total_from":0,"total_to":1,"attempt":1,"attempts_max":12}
1436|Miguela|Guide.quest.objective|{"step":186,"quest":67100,"objective":429053,"objective_type":0,"object":192586,"from":0,"to":1,"required":1}
1437|Miguela|Guide.step.bound|{"step":186,"kind":"complete","guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","quest":67100,"objective":1,"action":"talk","group_first":186,"group_end":186}
1438|Miguela|Guide.step.done|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":186,"zygor_step":112,"ms":251}
1440|Miguela|Guide.step.open|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":188,"zygor_step":113,"action":"accept","quest_id":65118,"objective":-1,"npc_id":0,"npc_name":"How to Glide with Your Dragon","gameobject_id":0,"item_id":0,"from_step":186,"step_map":2444,"step_x":1813.81005859375,"step_y":54.26100158691406}
1449|Miguelb|Guide.quest.objective|{"step":186,"quest":67100,"objective":429053,"objective_type":0,"object":192586,"from":0,"to":1,"required":1}
1450|Miguelb|Guide.step.bound|{"step":186,"kind":"complete","guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","quest":67100,"objective":1,"action":"talk","group_first":186,"group_end":186}
1451|Miguelb|Guide.step.done|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":186,"zygor_step":112,"ms":254}
1453|Miguelb|Guide.step.open|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":188,"zygor_step":113,"action":"accept","quest_id":65118,"objective":-1,"npc_id":0,"npc_name":"How to Glide with Your Dragon","gameobject_id":0,"item_id":0,"from_step":186,"step_map":2444,"step_x":1813.81005859375,"step_y":54.26100158691406}
```

No event of either bot holds `talk_target_unusable`, `given_up` or `objective_no_credit`.

`CreditGossipSelectObjective` takes the same fallback; this run goes through `CreditStepQuestSmartGossip` only.
