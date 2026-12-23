# Quest 67100 A Gift for Miguel: gossip submenu credit

The guide's bound `talk` row (step_order 112) names GossipOptionID 55060, which Thomas Bright 192574 does not
offer, and his SmartAI credits only the pick in menu 28463. `FindGossipSubmenuCreditOption`
(`BotQuestMgrActions.cpp`) picks the option of the shown menu whose submenus end in that credit
(`picked_by` `submenu_credit`), and `FollowGossipSubmenus` clicks down to it.

## Build and run

- Build: `./dev-loop.sh --stack i2014` at code commit `8bcb6b371fa`, running revision `e832bd0ce1d9` (that commit
  plus the evidence commit, on the `bots` tip `6752637d15a`).
- Stage: `./stack.sh stage i2014 .../docs/evidence/i2014/i2014.stage --suffix x` (bots `Miguelax`, `Miguelbx`):
  12 lines, 12 ok, 0 failed.
- The stage file spells the guide key with one backslash (`RestedXP Midnight\bb) ...`); the parser refuses the
  doubled spelling.

## Event rows

From `stacks/active/i2014/logs/worldserver/bots-events.sqlite`, table `event` joined to `bot`
(`id|bot|subsystem.feature.type|payload`):

```
2569|Miguelax|Guide.step.open|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":186,"zygor_step":112,"action":"talk","quest_id":67100,"objective":1,"npc_id":192574,"npc_name":"Thomas Bright","gameobject_id":0,"item_id":0,"from_step":-1,"step_map":2444,"step_x":1532.3399658203125,"step_y":-150.85699462890625}
2571|Miguelax|Guide.interact.gossip|{"step":186,"entry":192574,"guid":"Creature-0-1-2444-0-192574-000000031A","quest":67100,"result":"credited","kind":"bound_step","menu":28453,"option":2,"gossip_option_id":55059,"picked_by":"submenu_credit","option_text":"|cFF0000FF(Quest)|r What do you mean, \"high quality\"?","submenu_picks":2,"last_menu":28463,"last_gossip_option_id":55066,"last_option_text":"I will find these for you.","total_from":0,"total_to":1,"attempt":1,"attempts_max":12}
2572|Miguelbx|Guide.step.open|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":186,"zygor_step":112,"action":"talk","quest_id":67100,"objective":1,"npc_id":192574,"npc_name":"Thomas Bright","gameobject_id":0,"item_id":0,"from_step":-1,"step_map":2444,"step_x":1532.3399658203125,"step_y":-150.85699462890625}
2574|Miguelbx|Guide.interact.gossip|{"step":186,"entry":192574,"guid":"Creature-0-1-2444-0-192574-000000031A","quest":67100,"result":"credited","kind":"bound_step","menu":28453,"option":2,"gossip_option_id":55059,"picked_by":"submenu_credit","option_text":"|cFF0000FF(Quest)|r What do you mean, \"high quality\"?","submenu_picks":2,"last_menu":28463,"last_gossip_option_id":55066,"last_option_text":"I will find these for you.","total_from":0,"total_to":1,"attempt":1,"attempts_max":12}
2575|Miguelax|Guide.quest.objective|{"step":186,"quest":67100,"objective":429053,"objective_type":0,"object":192586,"from":0,"to":1,"required":1}
2576|Miguelax|Guide.step.bound|{"step":186,"kind":"complete","guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","quest":67100,"objective":1,"action":"talk","group_first":186,"group_end":186}
2577|Miguelax|Guide.step.done|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":186,"zygor_step":112,"ms":260}
2579|Miguelax|Guide.step.open|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":188,"zygor_step":113,"action":"accept","quest_id":65118,"objective":-1,"npc_id":0,"npc_name":"How to Glide with Your Dragon","gameobject_id":0,"item_id":0,"from_step":186,"step_map":2444,"step_x":1813.81005859375,"step_y":54.26100158691406}
2588|Miguelbx|Guide.quest.objective|{"step":186,"quest":67100,"objective":429053,"objective_type":0,"object":192586,"from":0,"to":1,"required":1}
2589|Miguelbx|Guide.step.bound|{"step":186,"kind":"complete","guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","quest":67100,"objective":1,"action":"talk","group_first":186,"group_end":186}
2590|Miguelbx|Guide.step.done|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":186,"zygor_step":112,"ms":253}
2592|Miguelbx|Guide.step.open|{"guide":"RestedXP Midnight\\bb) The Waking Shores Midnight (A) 2","step":188,"zygor_step":113,"action":"accept","quest_id":65118,"objective":-1,"npc_id":0,"npc_name":"How to Glide with Your Dragon","gameobject_id":0,"item_id":0,"from_step":186,"step_map":2444,"step_x":1813.81005859375,"step_y":54.26100158691406}
```

No event of either bot holds `talk_target_unusable`, `given_up` or `objective_no_credit`.

`CreditGossipSelectObjective` takes the same fallback; this run goes through `CreditStepQuestSmartGossip` only.
