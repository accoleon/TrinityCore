# i1712bt: Caustic Globule soak order reassignment and soaker pick

Cause (i1712bq raw logs): the soak lane (BotSoakPlan::PlanSoaks) ranked globule candidates by stacks of Eternal Venom
first, then distance, and accepted any non-tank-flagged member within MaxWalkYd (30 yd) whatever the time left. The
Protection Warrior Gelchanes is seated as damage (`IsPartyTank` is the seat's role, not the spec), so it was not a tank to the
lane; with 0 stacks and 25.4 yd to a globule 6 s from rupture it was picked; it refused (`range`) 4.4 s later at 1.5 s left,
too late for the replacement rule (a run of 1.5 s - 1.5 s reaction reaches nobody).

Fix: BotSoakPlanner.cpp ReachTier / candidate sort, BotSoakPlanner.h TravelSlack, BotAI.cpp ExecuteSoakOrder,
BotSoakOrders.cpp Tank.
- reach tier 2 = the run at TravelSlack (0.6) of run speed reaches the circle in the time left; tier 1 = only at full speed
  (or, in a cast's first plan, within MaxWalkYd); a healer is never walked beyond MaxWalkYd. Candidates sort tier first, then the
  pull plan's, then fewest stacks (prefer_low), then nearest.
- a tank (seat role OR spec role Tank) outside the circle is tier 0: taken only when no other member reaches it.
- the executor refuses (`range`) once a bot is behind that same pace, so the controller replaces it with time left.
Tests: run-soak-tests.sh builds the [botsoak] Catch2 tests standalone (Catch2 v3.5.3 from github, BotSoakPlanner + BotOrderBoard);
soak-tests.txt: all pass (632 assertions, 11 cases). The five assertions of the globule case that failed at the base commit
(i1712bq tip) were a fixture defect (the Raid25 tank stood at the globule's centre and counted as the hit), fixed here.
