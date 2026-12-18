# BotAI::UpdateAI layers and their cadence (Bot.AI.SlowLayerIntervalMs, default 100 ms)

"slow" = the bot's slow interval (staggered by guid; the first tick after login runs every layer).
"engaged" = `BotAI::EngagedThisTick`: in combat, a live movement claim (`ClaimMove` until-time not passed), a party
assist target, or a questing assist under way.

| layer (code) | cadence | reason |
|---|---|---|
| facing hold, knockback landing (`UpdateFaceHold`) | every tick | a cast in progress re-faces its target before any layer reads the facing |
| prelude: `TrackCombat`, `TrackPartySight`, `DropUnreachableUnengaged`, `DropSightBlockedVictim`, `UpdateFightWalk`, dps spot / stand reset | every tick | combat edges and the fight's target and walk bookkeeping |
| `BotQuestMgr::UpdateActivity` | every tick | per-update accounting of `bot_activity` spans (diagnostic; measures the move since the last update) |
| `BotSteer::NoteAirLanding`, `KeepOnSurface`, `NoteSplineLift`, `NoteLedgeDrop` | every tick | movement correctness every layer reads |
| `UpdateMoveTo` (`.bots moveto` staging) | every tick | a staging command owns the tick and expects an immediate reaction |
| spec (`BotSpecMgr::UpdateBot`), skill-zone check, talents (`BotTalentMgr::UpdateBot`) | slow | re-evaluated on a change; the managers already throttle internally (getMSTime) |
| talent hold (`HasPendingChange`) | every tick | a gate that holds the whole tick while a change is pending (a bool lookup) |
| dead bot's run tick (`BotDungeonMgr::UpdateBot(.., true)`), `HandleCorpseRecovery` | every tick | death handling and the wipe book |
| repair (`RepairEquipment`, 15 s throttle) | slow | upkeep |
| pet layer (stance, taunt autocast, catch-up, assist, cleave spot, `OpenAllowed`, `TryGrantStarterPet`) | engaged: every tick; else slow | the pet's victim and taunt are fight behaviour; the stance and the starter pet are upkeep |
| gear (`BotGearMgr::UpdateBot`) | slow | throttled scan (`GEAR_SCAN_INTERVAL_MS`) |
| fight recording (`BotFightMgr::Tick`) | every tick | a bool read when idle; records the fight while in combat |
| surplus sell (`SellSurplus`, `Bot.AutoSell.Interval`), `EnsureMountAbility`, `BotOmniumFolio::Ensure` | slow | upkeep |
| liquid hazard, breath (`UpdateLiquidHazard`, `UpdateBreath`) | every tick | hazard step-out |
| spacing (`UpdateSpacing`) | every tick | combat posture: de-stack / caster kite of a fighting bot (2 s sweep inside) |
| goal reads (`GetBotGoal`, `ConsumeGoalChange`, `HoldsRouteInInstance`, `Bot.Assist.OpenWorld*`) | slow, and at once on a map or instance change | the dispatch below hangs on them; a teleport into an instance must switch the dispatch on its first tick there |
| rotation (`BotRotationMgr::UpdateBot`), both call sites | every tick | combat |
| `StopPartyAssist` outside an instance | every tick | teardown of the in-instance assist |
| run exit outside an instance (`BotDungeonMgr::UpdateBot` from the open-world branch) | instanced map or engaged: every tick; else slow | on the open world it is the bot's exit bookkeeping from a run (`LeaveRun`) |
| archaeology (`BotArchaeologyMgr::UpdateBot`) | engaged: every tick; else slow | its own travel and dig, throttled inside (`TICK_MS`) |
| questing assist (`UpdateQuestingAssist`) and quest controller (`BotQuestMgr::UpdateBot`) | engaged: every tick; else slow, and when the controller's own 250 ms action throttle comes due | travel and steps out of a fight; its target layer in a fight. The controller reports its next action time, so step execution keeps its 250 ms cadence |
| instance party (`UpdateInstanceParty`), run controller inside an instance | every tick | encounter mechanics and the run |
| Leveling follow (`UpdatePartyAssistOpenWorld`, `FollowPartyAnchor`) | engaged: every tick; else slow | the follow is a motion-master generator once issued; the assist joins a fight |
| combat facing tail (`UpdateCombatFacing`) | every tick | facing read by the melee swing right after the tick |

Layers that take a `diff` (spec, gear, quest, run exit, archaeology) get the diff summed since they last ran
(`BotAI::LayerClock`); none of them reads it today (each throttles on `getMSTime`), so the sum keeps them correct if one
starts to.
