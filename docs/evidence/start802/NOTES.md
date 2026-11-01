# Earthen 'New Awakenings' exit chain (79202 -> 81887 / 81889) on map 2739

Migration: `sql/updates/world/master/2026_10_31_06_world_earthen_new_awakenings_exit.sql` (id from `wow-sql-migration next
--db world --stream tree`; `check` verdict ok; `updates` row RELEASED on the slice). Creature guids 99275090..99275104,
gameobject guids 70708115..70708116. Functional data, not retail: the Zygor guide points (guide `Earthen Starter (10-11)`,
steps 10-25) are the positions, z read on the slice with `.bots position` (navmesh / vmap) at each point.

## Data
- Duplicate Dawn 221839: item 671's guid 99275074 deleted; upstream's 10006985 (phase 23759) stays. Upstream's Hall of
  Awakening spawns (10006984..10006987: 221839, 221841, 224782, 224783) cover 79200 only; no new spawn uses those entries.
- Spawns on 2739: six Awakened Machinists 227273 around the spar point (1430.77,144.052, z 24.6, respawn 30 s, npcflag 1),
  Dawn 221889 + Speaker Kuldas 221898 (z 46), two Phalanx of Authorization 221917 (z 46, respawn 30 s), Kuldas 221900 (z 57),
  Dawn 221890 (z 59.7). Portals: GO 442743 (1451.77,465.749) and 442744 (1413.72,466.988), z 59.6 - the compiler's own world
  coordinates of guide steps 18 / 22. Adhelda 224806 (map 0, Stormwind Embassy), Ambassador Blackguard 133407 and Brunhold 224807
  (map 1).
- `spell_target_position` 453340 -> map 0 (-8196.3, 745.3, 78.4), 453339 -> map 1 (1557.15, -4216.37, 54.1): the
  `Bot.StartFastForward` hubs, effect 0 (SPELL_EFFECT 252, ImplicitTarget2 17), facing from the effect's EffectPosFacing.
- Starters / enders / `quest_template_addon.PrevQuestID` as the brief lists; 79202's PrevQuestID is 79200 (its predecessor is
  79201 or the hunter's 83328, and PrevQuestID names one quest).
- 221917 faction 14; 221917 and 227273 ContentTuningID 863 (the chain's: min level 10, scaling). Without it both spawn at
  the expansion's top level (first run: the machinist was level 75 and killed the bot three times at step 11).
- Ambassador Moorgard 133362 is in phase 10275, whose condition is a race mask of five allied races; an ElseGroup 1 row
  (race mask 262144, race 85) lets the Alliance earthen see him.
- 79202 spar (SmartAI on 227273, gossip menu 90530 option 0 'Let's spar!', GossipOptionID 122263): on the gossip select, close
  the gossip, faction 14, invincibility at 10% health, attack the invoker; `SMART_EVENT_DAMAGED` (cooldown 0) with a
  `CONDITION_HP_PCT` <= 30 condition on the machinist credits 222871 to the attacker, restores the template faction (35) and
  evades. Event-driven: no SmartAI timer (item 872) and no cooldown timer is needed.
- 79203 'Golem Awakened' 223284 (an optional objective, flags 28) and 79204 'Meet Dawn in the Awakening Vestibule' 223288:
  `SMART_EVENT_OOC_LOS` 16 yd on Kuldas 221898 / Dawn 221890, as item 671 did. Both points have a vmap floor (46.0 / 59.6),
  so no z-0 twin is needed.

## Bot changes (BotQuestMgr.cpp, generic)
1. `DoBoundTalk` -> `CreditStepQuestSmartGossip`: a bound talk row whose NPC no objective of its incomplete quest names opens
   the gossip of the nearest idle (alive, friendly, out of combat, not evading, at its home point) NPC of that entry with a
   SmartAI gossip-select row and picks that option; it repeats while the quest stays incomplete. `BOT_PAID_GOSSIP_MAX_ATTEMPTS`
   (12) is unchanged; for this path it counts picks since the last credit (`State::StepGossipTotal`). Why: with two bots at
   the point, both picked the same nearest machinist and a spar the other bot's damage ended credited that bot - one run's
   Horde bot needed 9 picks for 6 credits (`bots-run3-spar-attempts.log`), so a flat count leaves 3 picks of margin.
2. `DoKill`: a bound kill row with no creature id whose quest's credit no spawned creature's death gives (`GetQuestKillTargets`
   empty: 222871 has no spawn and no template names it in KillCredit) holds through `HoldBoundRow` when its group has another
   row, instead of `FailStep(STOP_KILL_NO_TARGET)`. The target layer fights the machinist that attacks the bot; no KillCredit
   data is added (a friendly machinist would then be "interacted with" by `DoKill` and fail the step).
3. `FindStepZoneExitCaster` + `IsStepSatisfied` + `DoHint`: an objective step whose `|complete` conditions are all
   `area_zone` (not met yet) with a spawned spellcaster gameobject (type 22) within 15 yd of its point is not done when its
   quest is (81886 / 81888 have no objectives and are complete at accept); the bot walks to the object and calls
   `GameObject::Use` (the client's click). The existing "objective step done and the bot left the map" rule then advances it.
4. Off-map `|only` skip (UpdateBot, before the route-trip check): a step on another map whose `only` condition is false for
   the bot is advanced past without starting a trip. Without it the Horde bot stopped at `route stop: no_route (from map 2739
   ... to map 0 ... step 35)` - the Alliance capital leg, which the step itself would have skipped.

## Results (slice slice-earthen802, binary at 67c980321d, AutoLogin Min/Max 0, startchecks staggered 30 s)
- `startcheck ... --race 85 --class 1 --expect-map 0 --near -8200,746 --quest 81887 --within 1500`: PASS, bot Scifbsvqlwm.
- `startcheck ... --race 84 --class 1 --expect-map 1 --near 1554,-4215 --quest 81889 --within 1500`: PASS, bot Sciebtobttk.
- Per bot (Bots.log, `--since-boot --match count`): `start park exit` 0, `start fast-forward` 0, one `turned in quest` each
  for 79202, 79203, 79204, 81886/81888, 81887/81889. `character_queststatus_rewarded` (after `saveall`): Scifbsvqlwm race 85
  79202,79203,79204,81886,81887; Sciebtobttk race 84 79202,79203,79204,81888,81889.
- `vplan.check` (live plan steps 1-3 and 6 on the slice): 6/6 PASS.
- start671 matrix (`startcheck matrix <slice> docs/evidence/start671/cases.tsv --poll 1`): 3/3 PASS (hunter Scifdqxyhgc 93 s,
  warrior Scifblbuyrf 82 s, haranir Scigbjnradw 56 s). With the default 10 s poll the earthen warrior row failed once: the route no longer ends at
  Dawn 221888 (1401,107) - the old end point is now a waypoint the bot leaves within seconds - so a position poll catches it
  there only by timing (the hunter row passed that way). The 671 quests themselves are turned in by every bot of this set.

Raw windows: `RAW-WINDOWS.md`.
