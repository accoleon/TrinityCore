# npe878 - Exile's Reach NPE ship start (Alliance and Horde)

Acceptance on the clean binary `5f3d23472efe`: `tools/observe/observe slice-i878 check --since-boot
docs/evidence/npe878/acceptance-clean.check` (8 passed, 0 failed; bots Npehumang / Npeorcg).
`acceptance.check` is the same run on Npehumanf / Npeorcf (binary `be441ab99f+`, the 0c15caaaad source;
9 passed, 0 failed). Bots: Npehuman* (race 1 class 1) and Npeorc* (race 2 class 1),
created with `Bot.Test.UseNPE = 1` and staged online with `./stack.sh party`; no GM command acted on them.

Arms, in order (each on fresh bots; raw lines in `earlier-arms-Bots.log`):

1. StartStepTravel passenger check only: Human `route stop: no_route` unchanged - the check found 0
   creatures of entry 156280 at the first step tick; Orc `has no guide for race 2 class 1` (guide start map
   2369 = the Horde transport's spawn map).
2. + guide selection / step-map on the transport's spawn map: Orc selects `Exile's Reach (1-10)`; both
   still stop (`on a transport, the step's target is not aboard (entry N: 0 in range ...)`).
3. + wait up to 60 s for the crew: step 1 finds Jaina / Thrall aboard; the accept never lands -
   `Travel.steer.blocked dst_shortcut=start_tile` every tick (no navmesh under the ship).
4. + straight deck walk in BotSteer: Human turns in 56775; Orc stands 10 yd from Thrall -
   `rooted=true, spline_launched=false` (`npeorce-rooted-deck-legs.log`): aura 290901 "Attention!"
   (MOD_ROOT, AuraInterruptFlags = Turning), cast by 295600 Begin Tutorial on scene completion.
5. + turn to break a turn-interruptible root: `Travel.steer.turn why=root_breaks_on_turning`, then
   `quest.turned_in quest 59926` (Orc) and `quest.turned_in quest 56775` (Human).

After the turn-ins both bots accept Stand Your Ground (58209 / 59927) and stop at its kill step:
`step.failed reason=interaction_no_credit detail='Alliance Sparring Partner' (entry 157051) is not an
objective, starter or ender of quest 58209`, then `step_stopped`. The quest credits 155607 from the
partner's script (zone_exiles_reach.cpp npc_sparring_partner_exiles_reach::DamageTaken), and the partner
is immune to players until its point move to the spar point ends. Not fixed here (item 708's scope).
