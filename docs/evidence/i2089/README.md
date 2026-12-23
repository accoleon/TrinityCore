# The Hunter Awaits: credit sources for both objectives

Migration `sql/updates/world/master/2026_12_26_15_world_harandar_hunter_awaits_credit.sql`. World data only; no C++ change.

## Run
One build (689471cae0b), one wave on a slice. Times are 2026-12-23 PST.

| bot | stage file | start to Orweyna's spawn | 459378 credited | distance at the credit row (3D) | turned in to 237236 |
|---|---|---|---|---|---|
| Aldric | i2089far.stage | 588 yd (The Den, flies) | 13:49:51.954 | 3.8 yd (row written at landing) | 13:49:52.213 |
| Mirel | i2089near.stage | 55 yd | 13:50:22.489 | 18.9 yd | 13:50:24.277 |
| Sylra | i2089near.stage | 55 yd | 13:50:20.837 | 21.1 yd (20 yd plus combat reach) | 13:50:21.857 |
| Teren | i2089talk.stage | 588 yd (The Den, flies) | 13:53:53.142 | 15.8 yd (still in the air) | 13:53:53.658 |

The position is the bot's position on the credit's event row (`events.txt`). No mechanic skip or controller credit row names
quest 86836; the skip rows are quest 86855 (objective 459416, creature 241210, which has no credit source), the step after
the turn-in.

## Not exercised
The talk credit (objective 469410, kill credit 259090) was not exercised. The bot's `talk` step and quest turn-in at
237234 send no gossip hello (Teren turned 86864 in there while holding 86836), no guide step for 86836 names 237234 and
no `.bots` console command opens a creature's gossip. The rows load with no DBErrors line. In code:
`SmartAI::OnGossipHello` processes `SMART_EVENT_GOSSIP_HELLO` and returns false unless the script sets the return,
`SmartScript::ProcessEventsFor` checks `IsObjectMeetingSmartEventConditions(entryOrGuid, event_id, source_type)`, which
keys on the signed guid, and `SmartScript::GetScript` reads the guid's rows before the entry's.

## Checks
`acceptance.check` / `acceptance.txt`. Raw logs: `RAW-WINDOWS.md`.
