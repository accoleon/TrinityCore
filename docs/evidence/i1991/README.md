# Kill row credited by a gossip hello

Staging: `priest.stage`, then `.bots quest Kaisahello remove 66101`, `.bots quest Kaisahello add 66101`,
`.bots guide stage Kaisahello 38 RestedXP Midnight\bb) The Waking Shores Midnight (A) 2`.

`events.tsv` holds the window's event rows. Two hellos at creature 193712 credit the quest: the first from the
step_order 38 row (objective of entry 184913), the second from step_order 39 (entries 184905, 184903, 184904).
The quest is turned in at step_order 40 with no step_timeout. The wait before the first hello is the bot resting
for mana.
