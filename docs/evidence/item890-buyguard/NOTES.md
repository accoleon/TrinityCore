Guide.buy.bought (collect_fallback) is read with: telemetry slice-890-buyguard timeline Rayna --kind '^Guide\.buy' --full
(events live in bots-events.sqlite, not in Bots.log, so the .check holds only the log/db lines).

Sell guard pass (bot Agdem, gifts at -5560 -580, then teleport to -5503 -660):
tools/telemetry/telemetry slice-890-buyguard timeline Agdem --since "2026-11-21 20:56:00" --kind '^Items\.(sell|vendor|bags\.kept)' --full
output: no rows (the vendor check never ran: the bot fought Crag Boars and walked off). Not a pass.

Sell guard through the sweep (test-only slice conf: Bot.AutoSell.Enabled = 1, Bot.AutoSell.Interval = 5; bot Agdem, 384 incomplete in the log):
tools/telemetry/telemetry slice-890-buyguard timeline Agdem --kind '^Items\.(sell|bags\.kept)|^Guide\.quest' --full --limit 8
21:01:25.393 Items.bags.kept  {"item":2894,"name":"Rhapsody Malt","why":"quest_item"}
21:01:25.393 Items.sell.sold  {"how":"remote","why":"sweep","n":6,"items":[[117,1,1],[2653,1,1],[961,3,6],[36,1,5],[2886,15,75],[3171,6,36]]}
21:01:35.410 Items.sell.sold  {"how":"remote","why":"sweep","n":1,"items":[[2886,5,25]]}
After saveall: Agdem item 2894 count = 1; character_queststatus 384 rows = 1 (no turned_in).
