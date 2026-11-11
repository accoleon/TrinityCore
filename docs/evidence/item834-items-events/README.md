# Items structured events (loot, sell, bags, gear, repair, vendor)

Slice `slice-i834`. Bot `Itemwulf` (human warrior, created level 1 on the slice, mode staged, spec 100001:
the initial specialization below level 10). Slice `configs/bots.d/bots.conf`: `Bot.AutoSell.Interval = 30`,
`Bot.Vendor.RepairBelowPct = 100`, `Bot.EventLog.Level = 1`.

- `store-reads.txt` - run 3 (rev 77052188481f): every Itemwulf Items row of the run, ordered by t, id; kept rows per run.
- `store-reads-run4.txt` - run 4 (rev a17576356a2a, `bags.kept` carries `item_guid`): kept rows per item guid,
  a later sweep over a kept item writing no second row, the live plan's query 2.
- `items.check` - the moved Bots.log text lines, counted since boot (`observe slice-i834 check --since-boot`).
- `root-docs.patch` - `docs/bot-events.md` and `docs/structured-log-design.md`; `git apply` from the repo root.

Stage rows (run 3, `store-reads.txt`):

1. loot - 1613/1614 `loot.looted` from=creature entry 49871 (Blackrock Worg, the bot's own Northshire step) +
   `loot.pass`; Young Wolf 299 was not the bot's target, Mangy Wolf 525 / Forest Spider 30 rows follow (3444, 4875).
2. gear - Tarnished Chain Gloves 2385: the hands slot is not empty on a human warrior (starter gloves 187746,
   score 0.04 against 2385's 0.03), so the advisor sells 2385 (1985). An empty slot: Linen Cloak 2570 ->
   2394 `gear.equipped` slot 14 replaced_item 0; a swap: 2208 item 57255 slot 9 replaced_item 187746.
3. bags - Worn Wooden Shield 2362 is already worn in the off hand (starter kit). The second copy is sold by the
   sweep (2652): `KeepForRole` evaluates it for Protection (73), it is not an upgrade over the same worn shield,
   and the worn piece is role-legal, so `keepForRole = !worn || !IsRoleLegal(worn)` is false. Once-per-guid is read
   from the pool bots' kept items (run 4 file).
4. sell - 4843 `sell.sold` how=remote why=sweep n 1 copper 5 items [[4865,1,5]] (run 4: Halsey 6516, same row).
5. vendor - 4976 `vendor.visit` detour (Andrew Krighton 2046, repair vendor beside Kurran Steele 74),
   4986 `repair.repaired` how=vendor copper 8, 4987 `sell.sold` how=vendor (4865 in items), 4988 phase=done.
   The durability loss came from fights: `.bots set Itemwulf hp 1` twice did not kill it (retreat, then a won
   fight at 0.8% hp). Kurran Steele was `passed` (4726: 49 yd off its way, 20 yd allowance) until the bot was placed
   on its line of travel.
