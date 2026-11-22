Guide.buy.bought (collect_fallback) is read with: telemetry slice-890-buyguard timeline Rayna --kind '^Guide\.buy' --full
(events live in bots-events.sqlite, not in Bots.log, so the .check holds only the log/db lines).

Sell guard pass (bot Agdem, gifts at -5560 -580, then teleport to -5503 -660):
tools/telemetry/telemetry slice-890-buyguard timeline Agdem --since "2026-11-21 20:56:00" --kind '^Items\.(sell|vendor|bags\.kept)' --full
output: no rows (the vendor check never ran: the bot fought Crag Boars and walked off). Not a pass.
