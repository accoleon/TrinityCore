# Item 571 P1 - vendor index + opportunistic visit (slice-vendor571)

## Implementation
- `Bots/BotVendorMgr.{h,cpp}` (new): `Load()` indexes creature spawns with npcflag & (VENDOR|REPAIR) (spawn override via COALESCE), by map;
  `FindNearest(bot, wantRepair)` = nearest same-map, faction reaction >= REP_NEUTRAL; `Update(bot)` is the per-tick visit state machine
  (10 s work check, walk <= 60 s, interact 4.5 yd, `DoVisit`). Visit memory per bot per spawn guid: 10 min, re-allowed only when
  more sellable items / more repair cost than the visit left behind.
- Repair: `DurabilityRepairAll(true, GetReputationPriceDiscount(vendor), false)`; it is all-or-nothing when the purse cannot cover everything,
  so a fallback repairs item by item, cheapest first; leftover cost logs `could not afford repair`.
- Sell: `BotLootMgr::CollectSurplus` (new static, the SellSurplus predicate factored out, ignores Bot.AutoSell.Enabled), sold with
  `Player::CanSellItemToVendor`/`SellItemToVendor` (money + buyback slot as the opcode does).
- Hook: `BotQuestMgr.cpp` after `LogTravelEstimate` / casting check in the step tick (every tick, so it also lands right after a DoTurnIn).
- `BotLootMgr::RepairEquipment` default `Bot.AutoRepair.Enabled` false. `Bot.AutoSell.*` untouched (default on).
- Simulated repair log text: `Bot '{}' repaired broken equipment` (INFO; debug `repaired damaged equipment`).

## Slice conf (never the live conf)
`Bot.AutoSell.Enabled = 0` in the slice's `configs/bots.d/bots.conf` ONLY (staging: the in-place sweep sold the junk before the visit on the first
try; note the key line must carry no trailing `# comment`, the parser then ignores the 0). `Bot.AutoRepair.Enabled = 0`.
Conf diff for live (orchestrator): replace the `Bot.AutoRepair.Enabled` comment block, set `Bot.AutoRepair.Enabled = 0`, and add
`Bot.Vendor.Enabled = 1`, `Bot.Vendor.DetourRange = 60`, `Bot.Vendor.RepairBelowPct = 90`, `Bot.Vendor.SellMinItems = 1` with the comment blocks
(see `git show HEAD -- ` of the slice conf; the blocks follow the existing style). No dist file carries Bot.* keys (they live only in bots.conf).

## Run
- Boot: `Bot vendor index: 4936 vendors (1355 repair) on 79 maps` (count 1 in Bots.log since boot).
- Bot Trailbot (guid 6, Human warrior lvl 40, Feralas Alliance guide, hub (-3162,1919)); vendor Afran, entry 40967 (spawn 370016, faction 80, repair).
- Staging (parked, `stage2.sql`): equipped durability x0.2, one grey item (556 Buzzard Beak x5, SellPrice 106) in slot 37, money 3,000,000.
  The first junk insert (empty `enchantments`) was dropped by the loader at login: enchantments must be the 39-zero string, createTime set.
- Visit line: `Bot 'Trailbot' vendor 40967 'Afran': repaired 606846c, sold 1 item(s) for 530c`
- Durability before -> after (`before_durability.txt`/`after_durability.txt`): 13->65, 13->65, 4->115, 7->35, 16->80, 11->55, 7->35, 7->35, 10->50, 17->85 (all full).
- Money: 3000000 -> 2393684 = -606846 + 530 (exact). Bags: slot 37 item 556 gone (`before_bags.txt` vs `after_bags.txt`).
- Resume: next line after the visit is the guide's `step 7 travel estimate` (same second). Visits per vendor: 1 (Trailbot, spawn 370016).
- Simulated repair line `repaired broken equipment`: 0 since boot.
- Earlier attempt with money 500000: DurabilityRepairAll repaired 0 (all-or-nothing) and logged could not afford; after the item-by-item fallback:
  `could not afford repair (114172c left to repair, 24547c in purse)` + `repaired 475983c` (the P2-lite broke path works).
- No SQL added, no migration check needed.

## Left (P2/P3, not started)
Buying, stock caps, broke-bot priority, critical trips, AutoSell/Bags default off, cross-map/quest-hub fallback.
Not exercised: the post-DoTurnIn visit (hook is generic per tick), the 10-min revisit guard under load (code only).

## Run 2 (fix)
- Fix: `BotVendorMgr::_stateMutex` (std::mutex) guards `_state` lookup and every `_visits` access; never held across `DurabilityRepairAll`/`SellItemToVendor`/`CollectSurplus` (DoVisit re-locks only for the Visit row write). `_byMap` stays unlocked (built in Load()). `Update` idle check and the `st.Walking` branch (abandon reason `travel`) now test `IsInFlight() || !m_taxi.empty() || GetTransport() || GetVehicle()`. `FindNearest` skips spawns with |dz| > 30.
- Build: `./dev-loop.sh --stack slice-vendor571` built; the first deploy hit a stopped db container (stack was down), so `stack.sh up` + `dev-loop --force` redeployed. `grep -c "std::mutex _stateMutex" BotVendorMgr.h` -> 1; `grep -c "IsInFlight()" BotVendorMgr.cpp` -> 2.
- Regression (Trailbot, restaged with stage.sql line 1 durability x0.2 + stage2.sql junk/money 3,000,000; logout -> DB -> login -> teleport creature 40967 -> goal questing). The `bots` logger writes to **Bots.log**, not Server.log:
  `Bot 'Trailbot' detours to vendor 40967 'Afran' (0 yd): repair work true, 1 sellable item(s)`
  `Bot 'Trailbot' vendor 40967 'Afran': repaired 584446c, sold 1 item(s) for 530c`
  Money 3000000 -> 2416084 (= -584446 + 530). Durability sum 124 -> full (65,65,115,...). Junk item row gone.
- Soak: first attempt capped by slice `Bot.AutoLogin.Max = 2` (bots were logged out). Slice conf set Min=Max=14, restart (--sql). 14 bots online on maps 1/571/0/2444/1220 (MapUpdate.Threads = 4 in slice worldserver.conf). After 590 s: worldserver Up, 14 online, `ASSERTION FAILED` count 0, no Crash line, detours in the soak window 0 (fresh bots had no repair/sell work), `abandoned (travel)` 0. The soak therefore proves no crash under concurrent Update calls, not any visit under load.
- Left: a soak with bots carrying work (damaged gear + junk) would exercise the lock with visits.
