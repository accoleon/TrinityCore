# Stellar Vortex chain and the buy rewind (item 2105)

`vortex.stage` on slice i2105g, build 53565f9f3be5: three level 87 paladins accept 92944 on two RestedXP guides and the Zygor guide; a level 34
paladin holds 40520 with objectives 2 and 3 done at its turn-in row, the state Kaisa stopped in on live.

- 92944, 92946: turned in by all three. 92948 turn-ins are listed below.
- 40520: the turn-in rewound to the `buy` row, the bot bought 132247 and turned the quest in.
- 39983 stops with `no_route` to map 1515, which this change does not cover.

```
Worxaa|21:08:55|turned_in|92944||
Worxaa|21:09:46|turned_in|92946||
Worxaa|21:14:09|failed||92948|objective_no_credit
Worxab|21:09:42|turned_in|92944||
Worxab|21:10:35|turned_in|92946||
Worxac|21:08:44|turned_in|92944||
Worxac|21:09:36|turned_in|92946||
Worxac|21:12:32|turned_in|92948||
Worxbuy|21:07:18|rewound|40520||objectives
Worxbuy|21:08:17|bought||40520|
Worxbuy|21:09:56|turned_in|40520||
Worxbuy|21:12:00|failed||39983|no_route
```

Worxaa's 92948 stop: three bots took turns at one Akintunde (120 s respawn) and the third waited past the 240 s step budget.
