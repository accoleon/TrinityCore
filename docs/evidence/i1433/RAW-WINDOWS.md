# i1433 raw windows

| file | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-12-04/docs/evidence/i1433/bots-events.sqlite | 81455f008cbed6046d8b7511b16729ad | slice i1433 bot event log (copy of stacks/active/i1433/logs/worldserver/bots-events.sqlite) |
| stacks/evidence-archive-2026-12-04/docs/evidence/i1433/67100-events.txt | 2e337954faa62c33f0ac168e92af88a4 | Giftpal and Spiritpal events naming quest 67100 |

Key rows (Guide.interact.gossip, Guide.quest.objective, Guide.quest.turned_in):

- Giftpal 4191 interact.gossip: menu 28453 option 2 gossip_option_id 55059, submenu_picks 2, last_menu 28463, last_gossip_option_id 55066, total 0 -> 1
- Giftpal 4194 quest.objective: 429053 (192586) 0 -> 1
- Spiritpal 6140/6141: same gossip chain, 429053 0 -> 1
- Spiritpal 6653/6808/6871 quest.objective: 429088 (194729 Fiery Spirits) 0 -> 1 -> 2 -> 3 (drops of Destructive Flames 188174)
- Spiritpal 8244 quest.turned_in: 67100 to npc 192574
