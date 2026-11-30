# Item 1015: Crowley's Horse 35231 rider seat, PASSENGER_NOT_SELECTABLE -> uninteractible (build c0ba0794da + temporary I1015TMP log)

Staging (console, per rider, Bswar warrior then Bsmag mage 18 s later; both already logged in, `bots mode <n> staged` parked Bsmag once, `bots login` + re-run fixed it):
bots mode <n> staged / bots quest <n> reward 14293 / reward 14294 / remove 14212 / add 14212 / character level <n> 6 /
bots teleport <n> -1737.7 1655.1 20.6 654 / bots cast <n> 67001 self (result 0 both; 67766 not needed, bots resume not needed).

Results (uninteractible-lines.txt, ride-windows.txt):
- Seated: join Bswar seat 0 / join Bsmag seat 0 on entry 35231, uninteractible=true, riderAttackers=0.
- Eject at node 33 (-1541.7, 1574.6): Bswar 771->861 s, Bsmag 801->893 s (epoch s offset 1796075000), both alive, no death inside a ride.
- Rider attackers 0 at join and leave for both; horse attackers 0 at leave; horse hp at eject Bswar 3349/6844, Bsmag 6844/6844 (horse survived).
- Uninteractible false after eject: NOT read (the leave line prints the state before RemovePassenger restores it).
- Bsmag died once at 781 s on foot at (-1573, 1616) (Bloodfang Stalker, guide step 99 walk) BEFORE its staging commands and horse; not a ride death.
- Credit 14212: Bswar 30/30 (12 credit rows + 53 Throw Torch casts); Bsmag 1/30 - its guide cursor is step 99 (quest 0), and
  BotQuestMgr::EngageFromQuestVehicle (BotQuestMgrUse.cpp:2201-2202) returns without the vehicle_target torch casts when questId is 0 or the
  quest is not incomplete for that step; only CastVehicleSpellAtAttackers (line 2198, "vehicle_attacker", 1 cast) ran. Item 946 baseline 30/30.
