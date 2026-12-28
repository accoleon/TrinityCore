# Den of Nalorakk: the Territorial Matriarch's swings against the logs

The enrage is Mother's Wrath 1238053: a dying Curious Yearling 241809 casts it, every Territorial Matriarch 241808 within 40 yd deals
50 % more damage and runs 50 % faster for 60 s, up to 10 stacks. The server applies it as the logs show it. The logged swings are larger
on average because the players take the enrage off later than the bots do.

- Swings before reductions, thousands, in steps of the stacks: log nMHxvArXQThRCywN#8 (Brewmaster) 1400, 2100, 2800, 3500, 4200;
  ours by the Yearlings dead since the last removal: `swing-stacks.txt` (`mean_k`; 104 Guardian, 250 Blood, 268 Brewmaster).
- Swings without a stack, median of the Brewmaster keys, log / ours: Matriarch 1434 / 1359, Thornclaw Gatherer 857 / 812, Frigid Mauler
  1135 / 1088, Frostfang 570 / 542, Curious Yearling 433 / 414. One ratio (1.05) for all: her base is not lower than the others'.
- In all three logs each `removebuff` of Mother's Wrath is in the second of a Soothe 2908, Shiv 5938 or Paralysis 115078.
- Seconds from a Yearling's death to the next removal, median (quarters): logs 5.3 (4.0-6.4), 8.6 (4.2-10.9), 5.1 (2.2-7.2);
  ours 1.3 (0.6-2.9), read as the next cast of one of those spells in the instance, whatever its target.
- Share of her swings with a stack: logs 17, 18, 13 %; ours 9 % (Guardian), 5 % (Brewmaster), 6 % (Blood).

Source: `sqlite3 -readonly zbl.sqlite < swing-stacks.sql` (14 keys of level 22, md5 7684437003e5d7dc59fb69cd5147a948); logs with
`tools/wcl-ref/wcl-ref events 12825 --difficulty dungeon-mythic-plus --ref CODE#FIGHT --ability 1238053` (and `1 --type damage --json`,
`2908,5938,115078`) for nMHxvArXQThRCywN#8, KdxzMVGT7PgJZ4LW#4, t41RFVfwqBxCT8Pr#4.
