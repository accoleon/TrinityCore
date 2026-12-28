Compile time of the split sources: user seconds of one compile each with the build's own flags, no ccache, both columns at the same time on a loaded host.

Before (b9bbfb7d351):
BotLfgMgr 11.177s 5725 lines
BotTravelMgr 8.919s 5308 lines
BotRotationMgr 12.925s 6706 lines
BotPullApproachOrders 21.825s 8537 lines

After:
BotLfgMgr 3.278s 1049 lines
BotLfgMgrRuns 3.166s 1081 lines
BotLfgMgrQueue 4.843s 1910 lines
BotLfgMgrFill 6.439s 1709 lines
BotTravelMgr 2.768s 534 lines
BotTravelMgrFlight 4.304s 2121 lines
BotTravelMgrHop 3.204s 881 lines
BotTravelMgrTrip 3.006s 1881 lines
BotRotationMgr 6.710s 1182 lines
BotRotationMgrDslParser 3.702s 1343 lines
BotRotationMgrDslGates 8.096s 3138 lines
BotRotationMgrStrategy 4.790s 1186 lines
BotPullApproachOrders 16.980s 6551 lines
BotPullApproachOrdersStand 7.656s 2067 lines

Offline tests:
===============================================================================
All tests passed (1836168 assertions in 435 test cases)

