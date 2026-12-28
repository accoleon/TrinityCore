/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "BotConfig.h"
#include "BotTurn.h"
#include "ClientlessReceiver.h"
#include "Config.h"
#include "RaceMask.h"
#include "SharedDefines.h"
#include "StringConvert.h"
#include "Util.h"
#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>

namespace
{
    std::atomic<BotConfig const*> s_current{ nullptr };
    std::mutex s_loadMutex;
    // Every snapshot ever published: a reader may still hold an older one.
    std::vector<std::unique_ptr<BotConfig const>> s_snapshots;

    /// An icon list value: every digit 0-7 in order ("7 6").
    std::vector<uint8> ParseIconList(std::string const& text)
    {
        std::vector<uint8> icons;
        for (char c : text)
            if (c >= '0' && c <= '7')
                icons.push_back(uint8(c - '0'));
        return icons;
    }

    /// An LFGDungeons id list value: one id, or a comma/space separated list; the distinct non-zero ids in order.
    std::vector<uint32> ParseDungeonIds(std::string const& text)
    {
        std::vector<uint32> ids;
        for (std::string_view token : Trinity::Tokenize(text, ',', false))
            for (std::string_view part : Trinity::Tokenize(token, ' ', false))
                if (Optional<uint32> id = Trinity::StringTo<uint32>(part))
                    if (*id && std::find(ids.begin(), ids.end(), *id) == ids.end())
                        ids.push_back(*id);
        return ids;
    }

    /// A race id list value: one id, or a comma/space separated list; every id 1-255 in order, repeats kept.
    std::vector<uint8> ParseRaceIds(std::string const& text)
    {
        std::vector<uint8> ids;
        for (std::string_view token : Trinity::Tokenize(text, ',', false))
            for (std::string_view part : Trinity::Tokenize(token, ' ', false))
                if (Optional<uint32> id = Trinity::StringTo<uint32>(part))
                    if (*id && *id <= 255)
                        ids.push_back(uint8(*id));
        return ids;
    }

    void Read(BotConfig& c)
    {
        c.AcceptInvites = sConfigMgr->GetBoolDefault("Bot.AcceptInvites", true);
        c.AI.SlowLayerIntervalMs = sConfigMgr->GetIntDefault("Bot.AI.SlowLayerIntervalMs", 100, true);
        c.ClientlessReceivers = sConfigMgr->GetBoolDefault("Bot.ClientlessReceivers", false);
        c.Approach.ActReachYd = sConfigMgr->GetFloatDefault("Bot.Approach.ActReachYd", 5.5f);
        c.Approach.DetourMarginYd = sConfigMgr->GetFloatDefault("Bot.Approach.DetourMarginYd", 8.0f);
        c.Approach.EntryLeadYd = sConfigMgr->GetFloatDefault("Bot.Approach.EntryLeadYd", 25.0f);
        c.Approach.FightClearYd = sConfigMgr->GetFloatDefault("Bot.Approach.FightClearYd", 3.0f);
        c.Approach.HoldLookaheadYd = sConfigMgr->GetFloatDefault("Bot.Approach.HoldLookaheadYd", 10.0f);
        c.Approach.HoldMarginYd = sConfigMgr->GetFloatDefault("Bot.Approach.HoldMarginYd", 5.0f);
        c.Approach.HoldMaxMs = sConfigMgr->GetIntDefault("Bot.Approach.HoldMaxMs", 120000);
        c.Approach.LaneRefreshMs = sConfigMgr->GetIntDefault("Bot.Approach.LaneRefreshMs", 1000);
        c.Approach.LeaveClearYd = sConfigMgr->GetFloatDefault("Bot.Approach.LeaveClearYd", 3.0f);
        c.Approach.LeaveMaxMs = sConfigMgr->GetIntDefault("Bot.Approach.LeaveMaxMs", 60000);
        c.Approach.MaxDetours = sConfigMgr->GetIntDefault("Bot.Approach.MaxDetours", 8);
        c.Approach.MaxPackNeighbours = sConfigMgr->GetIntDefault("Bot.Approach.MaxPackNeighbours", 1);
        c.Approach.PackRadiusYd = sConfigMgr->GetFloatDefault("Bot.Approach.PackRadiusYd", 9.0f);
        c.Approach.PackWaitMs = sConfigMgr->GetIntDefault("Bot.Approach.PackWaitMs", 30000);
        c.Approach.PatrolMarginYd = sConfigMgr->GetFloatDefault("Bot.Approach.PatrolMarginYd", 8.0f);
        c.Approach.PlanRangeYd = sConfigMgr->GetFloatDefault("Bot.Approach.PlanRangeYd", 150.0f);
        c.Approach.PullAheadYd = sConfigMgr->GetFloatDefault("Bot.Approach.PullAheadYd", 40.0f);
        c.Approach.PullCostYd = sConfigMgr->GetFloatDefault("Bot.Approach.PullCostYd", 30.0f);
        c.Approach.RunForVehicleYd = sConfigMgr->GetFloatDefault("Bot.Approach.RunForVehicleYd", 40.0f);
        c.Approach.SwitchCostYd = sConfigMgr->GetFloatDefault("Bot.Approach.SwitchCostYd", 25.0f);
        c.Archaeology.SiteBlacklistMinutes = sConfigMgr->GetIntDefault("Bot.Archaeology.SiteBlacklistMinutes", 30, true);
        c.Archaeology.SiteLeaveCombatMinutes = sConfigMgr->GetIntDefault("Bot.Archaeology.SiteLeaveCombatMinutes", 5, true);
        c.Archaeology.SiteLeaveDeaths = sConfigMgr->GetIntDefault("Bot.Archaeology.SiteLeaveDeaths", 2, true);
        c.Archaeology.SiteUnreachableSeconds = sConfigMgr->GetIntDefault("Bot.Archaeology.SiteUnreachableSeconds", 120, true);
        c.Assist.Enabled = sConfigMgr->GetBoolDefault("Bot.Assist.Enabled", true);
        c.Assist.Leash = sConfigMgr->GetFloatDefault("Bot.Assist.Leash", 40.0f);
        c.Assist.Marks.Melee = sConfigMgr->GetStringDefault("Bot.Assist.Marks.Melee", "7 6");
        c.Assist.Marks.NoDamage = sConfigMgr->GetStringDefault("Bot.Assist.Marks.NoDamage", "4");
        c.Assist.Marks.Ranged = sConfigMgr->GetStringDefault("Bot.Assist.Marks.Ranged", "7 6");
        c.Assist.Marks.Tank = sConfigMgr->GetStringDefault("Bot.Assist.Marks.Tank", "7");
        c.Assist.Marks.TankPlaces = sConfigMgr->GetBoolDefault("Bot.Assist.Marks.TankPlaces", true);
        c.Assist.OpenWorld.Enabled = sConfigMgr->GetBoolDefault("Bot.Assist.OpenWorld", false, true);
        c.Assist.OpenWorld.Questing = sConfigMgr->GetBoolDefault("Bot.Assist.OpenWorld.Questing", false, true);
        c.Assist.ThreatCeiling = sConfigMgr->GetFloatDefault("Bot.Assist.ThreatCeiling", 0.8f);
        c.Assist.ThreatCeilingAoe = sConfigMgr->GetFloatDefault("Bot.Assist.ThreatCeilingAoe", 0.9f);
        c.Assist.WaitForAttack = sConfigMgr->GetIntDefault("Bot.Assist.WaitForAttack", 3000);
        c.AutoGear.Enabled = sConfigMgr->GetBoolDefault("Bot.AutoGear.Enabled", true);
        c.AutoGear.MinQuality = sConfigMgr->GetIntDefault("Bot.AutoGear.MinQuality", 1);
        c.AutoGear.RoleSets.Enabled = sConfigMgr->GetBoolDefault("Bot.AutoGear.RoleSets", true);
        c.AutoGear.RoleSets.LevelWindow = sConfigMgr->GetIntDefault("Bot.AutoGear.RoleSets.LevelWindow", 6);
        c.AutoGear.RoleSets.MaxQuality = sConfigMgr->GetIntDefault("Bot.AutoGear.RoleSets.MaxQuality", ITEM_QUALITY_UNCOMMON);
        c.AutoGear.SellReplaced = sConfigMgr->GetBoolDefault("Bot.AutoGear.SellReplaced", true);
        c.AutoLogin.CoverCombinations = sConfigMgr->GetBoolDefault("Bot.AutoLogin.CoverCombinations", false);
        c.AutoLogin.Max = sConfigMgr->GetIntDefault("Bot.AutoLogin.Max", 0);
        c.AutoLogin.Min = sConfigMgr->GetIntDefault("Bot.AutoLogin.Min", 0);
        c.AutoLogin.Races = sConfigMgr->GetStringDefault("Bot.AutoLogin.Races", "");
        c.AutoLogin.Classes = sConfigMgr->GetStringDefault("Bot.AutoLogin.Classes", "");
        c.AutoRepair.Enabled = sConfigMgr->GetBoolDefault("Bot.AutoRepair.Enabled", false);
        c.AutoRepair.Instance = sConfigMgr->GetBoolDefault("Bot.AutoRepair.Instance", true);
        c.AutoSell.Enabled = sConfigMgr->GetBoolDefault("Bot.AutoSell.Enabled", false);
        c.AutoSell.Interval = sConfigMgr->GetIntDefault("Bot.AutoSell.Interval", 60);
        c.AutoSell.MaxQuality = sConfigMgr->GetIntDefault("Bot.AutoSell.MaxQuality", 1);
        c.Avoid.CombatHazards = sConfigMgr->GetBoolDefault("Bot.Avoid.CombatHazards", true);
        c.Avoid.Hazards = sConfigMgr->GetBoolDefault("Bot.Avoid.Hazards", true);
        c.Bags.Count = sConfigMgr->GetIntDefault("Bot.Bags.Count", 0);
        c.Bags.ItemId = sConfigMgr->GetIntDefault("Bot.Bags.ItemId", 240161);
        c.ChromieTime.Expansion = sConfigMgr->GetStringDefault("Bot.ChromieTime.Expansion", "df");
        c.Combat.FacingController = sConfigMgr->GetIntDefault("Bot.Combat.FacingController", 1, true);
        c.Combat.MeleeBehind = sConfigMgr->GetBoolDefault("Bot.Combat.MeleeBehind", true, true);
        c.Combat.RangedDistance = sConfigMgr->GetFloatDefault("Bot.Combat.RangedDistance", 25.0f);
        c.Combat.TankFrontArc = sConfigMgr->GetBoolDefault("Bot.Combat.TankFrontArc", true, true);
        c.Controller.BattleResOrders = sConfigMgr->GetBoolDefault("Bot.Controller.BattleResOrders", true);
        c.Controller.Chat.Enable = sConfigMgr->GetBoolDefault("Bot.Controller.Chat.Enable", true);
        c.Controller.Chat.KindGapMs = sConfigMgr->GetIntDefault("Bot.Controller.Chat.KindGapMs", 2000);
        c.Controller.Chat.LinesPerWindow = sConfigMgr->GetIntDefault("Bot.Controller.Chat.LinesPerWindow", 3);
        c.Controller.Chat.MergeMs = sConfigMgr->GetIntDefault("Bot.Controller.Chat.MergeMs", 300);
        c.Controller.Chat.RepeatMs = sConfigMgr->GetIntDefault("Bot.Controller.Chat.RepeatMs", 10000);
        c.Controller.Chat.WindowMs = sConfigMgr->GetIntDefault("Bot.Controller.Chat.WindowMs", 2000);
        c.Controller.DefensiveOrders = sConfigMgr->GetBoolDefault("Bot.Controller.DefensiveOrders", true);
        c.CorpseRecovery.Enabled = sConfigMgr->GetBoolDefault("Bot.CorpseRecovery.Enabled", true);
        c.CorpseRecovery.GroupRezWaitMs = sConfigMgr->GetIntDefault("Bot.CorpseRecovery.GroupRezWaitMs", 90000);
        c.CorpseRecovery.InDungeons = sConfigMgr->GetBoolDefault("Bot.CorpseRecovery.InDungeons", true);
        c.CorpseRecovery.ReleaseStallMs = sConfigMgr->GetIntDefault("Bot.CorpseRecovery.ReleaseStallMs", 20000);
        c.CorpseRecovery.RezReachYards = sConfigMgr->GetFloatDefault("Bot.CorpseRecovery.RezReachYards", 150.0f);
        c.Debug.CombatMetrics = sConfigMgr->GetBoolDefault("Bot.Debug.CombatMetrics", false);
        c.Debug.Empower = sConfigMgr->GetBoolDefault("Bot.Debug.Empower", false);
        c.Debug.InterruptClaimMiss = sConfigMgr->GetBoolDefault("Bot.Debug.InterruptClaimMiss", false);
        c.Debug.SpellHits = sConfigMgr->GetBoolDefault("Bot.Debug.SpellHits", false);
        c.Dungeon.BossRoomClearRange = sConfigMgr->GetFloatDefault("Bot.Dungeon.BossRoomClearRange", 40.0f);
        c.Dungeon.CompletionGraceSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.CompletionGraceSeconds", 300);
        c.Dungeon.ConjureHoldSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.ConjureHoldSeconds", 30);
        c.Dungeon.DungeonId = sConfigMgr->GetStringDefault("Bot.Dungeon.DungeonId", "0");
        c.Dungeon.Enabled = sConfigMgr->GetBoolDefault("Bot.Dungeon.Enabled", false);
        c.Dungeon.EndingSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.EndingSeconds", 5);
        c.Dungeon.EntrySettleTimeoutSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.EntrySettleTimeoutSeconds", 60);
        c.Dungeon.GatherTimeoutSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.GatherTimeoutSeconds", 45);
        c.Dungeon.Goal.Enabled = sConfigMgr->GetBoolDefault("Bot.Dungeon.Goal.Enabled", true);
        c.Dungeon.GroupStuck.CohereYards = sConfigMgr->GetFloatDefault("Bot.Dungeon.GroupStuck.CohereYards", 30.0f);
        c.Dungeon.GroupStuck.Enabled = sConfigMgr->GetBoolDefault("Bot.Dungeon.GroupStuck.Enabled", true);
        c.Dungeon.GroupStuck.MoveYards = sConfigMgr->GetFloatDefault("Bot.Dungeon.GroupStuck.MoveYards", 12.0f);
        c.Dungeon.GroupStuck.SplitYards = sConfigMgr->GetFloatDefault("Bot.Dungeon.GroupStuck.SplitYards", 45.0f);
        c.Dungeon.GroupStuck.WindowSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.GroupStuck.WindowSeconds", 20);
        c.Dungeon.GuideChat = sConfigMgr->GetBoolDefault("Bot.Dungeon.GuideChat", true);
        c.Dungeon.GuideStepMaxDistanceYards = sConfigMgr->GetIntDefault("Bot.Dungeon.GuideStepMaxDistanceYards", 2200);
        c.Dungeon.GuideWalkTimeoutSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.GuideWalkTimeoutSeconds", 60);
        c.Dungeon.HumanLeashCallSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.HumanLeashCallSeconds", 10);
        c.Dungeon.HumanLeashGraceSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.HumanLeashGraceSeconds", 30);
        c.Dungeon.HumanLeashWaitSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.HumanLeashWaitSeconds", 180);
        c.Dungeon.HumanLeashYards = sConfigMgr->GetFloatDefault("Bot.Dungeon.HumanLeashYards", 15.0f);
        c.Dungeon.KillBookRadius = sConfigMgr->GetFloatDefault("Bot.Dungeon.KillBookRadius", 60.0f);
        c.Dungeon.LootSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.LootSeconds", 4);
        c.Dungeon.MaxLevelDelta = sConfigMgr->GetIntDefault("Bot.Dungeon.MaxLevelDelta", 3);
        c.Dungeon.MaxPackSize = sConfigMgr->GetIntDefault("Bot.Dungeon.MaxPackSize", 0);
        c.Dungeon.PackProbes = sConfigMgr->GetIntDefault("Bot.Dungeon.PackProbes", 8);
        c.Dungeon.PackRadius = sConfigMgr->GetFloatDefault("Bot.Dungeon.PackRadius", 12.0f);
        c.Dungeon.PartiesPerDungeon = sConfigMgr->GetIntDefault("Bot.Dungeon.PartiesPerDungeon", 1);
        c.Dungeon.PartyGatherRadius = sConfigMgr->GetFloatDefault("Bot.Dungeon.PartyGatherRadius", 12.0f);
        c.Dungeon.PartySize = sConfigMgr->GetIntDefault("Bot.Dungeon.PartySize", 0);
        c.Dungeon.PullMaxEngaged = sConfigMgr->GetIntDefault("Bot.Dungeon.PullMaxEngaged", 1);
        c.Dungeon.PullMaxNearby = sConfigMgr->GetIntDefault("Bot.Dungeon.PullMaxNearby", 12);
        c.Dungeon.PullMinHealthPct = sConfigMgr->GetFloatDefault("Bot.Dungeon.PullMinHealthPct", 35.0f);
        c.Dungeon.PullRange = sConfigMgr->GetFloatDefault("Bot.Dungeon.PullRange", 60.0f);
        c.Dungeon.PullTimeoutSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.PullTimeoutSeconds", 25);
        c.Dungeon.QueueWithoutPlayer = sConfigMgr->GetBoolDefault("Bot.Dungeon.QueueWithoutPlayer", false);
        c.Dungeon.Route.Enabled = sConfigMgr->GetBoolDefault("Bot.Dungeon.Route.Enabled", true);
        c.Dungeon.StuckSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.StuckSeconds", 60);
        c.Dungeon.WalkClearRange = sConfigMgr->GetFloatDefault("Bot.Dungeon.WalkClearRange", 30.0f);
        c.Dungeon.WalkOnLeftoverSeconds = sConfigMgr->GetFloatDefault("Bot.Dungeon.WalkOnLeftoverSeconds", 4.0f);
        c.Dungeon.OverlapPullYards = sConfigMgr->GetFloatDefault("Bot.Dungeon.OverlapPullYards", 120.0f);
        c.Dungeon.CarriedBossMaxChance = sConfigMgr->GetFloatDefault("Bot.Dungeon.CarriedBossMaxChance", 0.45f);
        c.Dungeon.GatherMaxCreatures = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.GatherMaxCreatures", 0)));
        c.Dungeon.GatherLearn = sConfigMgr->GetBoolDefault("Bot.Dungeon.GatherLearn", true);
        c.Dungeon.KeystoneForces = sConfigMgr->GetBoolDefault("Bot.Dungeon.KeystoneForces", true);
        c.Dungeon.ForcesLeaveOut = sConfigMgr->GetBoolDefault("Bot.Dungeon.ForcesLeaveOut", false);
        c.Dungeon.WipeDeaths = sConfigMgr->GetIntDefault("Bot.Dungeon.WipeDeaths", 3);
        c.Dungeon.WipeMaxRecoveries = sConfigMgr->GetIntDefault("Bot.Dungeon.WipeMaxRecoveries", 2);
        c.Dungeon.WipeRecoverySeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.WipeRecoverySeconds", 600);
        c.Dungeon.WipeRegroupRadius = sConfigMgr->GetFloatDefault("Bot.Dungeon.WipeRegroupRadius", 10.0f);
        c.Dungeon.WipeReviveOffsetYards = sConfigMgr->GetFloatDefault("Bot.Dungeon.WipeReviveOffsetYards", 30.0f);
        c.Dungeon.WipeWindowSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.WipeWindowSeconds", 30);
        c.Enabled = sConfigMgr->GetBoolDefault("Bot.Enabled", false);
        c.EncounterReport.Enabled = sConfigMgr->GetBoolDefault("Bot.EncounterReport.Enabled", true);
        c.EventLog.File = sConfigMgr->GetStringDefault("Bot.EventLog.File", "/logs/bots-events.sqlite", true);
        c.EventLog.HealAmounts = sConfigMgr->GetBoolDefault("Bot.EventLog.HealAmounts", true, true);
        c.EventLog.KeepFiles = sConfigMgr->GetIntDefault("Bot.EventLog.KeepFiles", 4, true);
        c.EventLog.Level = sConfigMgr->GetIntDefault("Bot.EventLog.Level", 1, true);
        c.EventLog.MaxAgeDays = sConfigMgr->GetIntDefault("Bot.EventLog.MaxAgeDays", 7, true);
        c.EventLog.TrackedAuras = ParseDungeonIds(sConfigMgr->GetStringDefault("Bot.EventLog.TrackedAuras", "", true));
        c.Fight.EliteMult = sConfigMgr->GetFloatDefault("Bot.Fight.EliteMult", 2.5f, true);
        c.Fight.GreyWeight = sConfigMgr->GetFloatDefault("Bot.Fight.GreyWeight", 0.25f, true);
        c.Fight.LevelGapStep = sConfigMgr->GetFloatDefault("Bot.Fight.LevelGapStep", 0.15f, true);
        c.Fight.RareMult = sConfigMgr->GetFloatDefault("Bot.Fight.RareMult", 1.5f, true);
        c.Fight.Record = sConfigMgr->GetBoolDefault("Bot.Fight.Record", true, true);
        c.Follow.Distance = sConfigMgr->GetFloatDefault("Bot.Follow.Distance", 2.0f);
        c.Follow.Enabled = sConfigMgr->GetBoolDefault("Bot.Follow.Enabled", true);
        c.Heal.Enabled = sConfigMgr->GetBoolDefault("Bot.Heal.Enabled", true);
        c.Heal.IncomingPredict = sConfigMgr->GetBoolDefault("Bot.Heal.IncomingPredict", true);
        c.Heal.LeadMs.Absorb = sConfigMgr->GetIntDefault("Bot.Heal.LeadMs.Absorb", 2500);
        c.Heal.LeadMs.External = sConfigMgr->GetIntDefault("Bot.Heal.LeadMs.External", 4000);
        c.Heal.LeadMs.Heal = sConfigMgr->GetIntDefault("Bot.Heal.LeadMs.Heal", 2000);
        c.Heal.OpenWorld = sConfigMgr->GetBoolDefault("Bot.Heal.OpenWorld", false);
        c.Heal.PredictMs = sConfigMgr->GetIntDefault("Bot.Heal.PredictMs", 2500);
        c.Heal.Range = sConfigMgr->GetFloatDefault("Bot.Heal.Range", 30.0f);
        c.Heal.SpotDistance = sConfigMgr->GetFloatDefault("Bot.Heal.SpotDistance", 15.0f);
        c.Heal.SwapDeltaPct = sConfigMgr->GetIntDefault("Bot.Heal.SwapDeltaPct", 30);
        c.Heal.SwapEnabled = sConfigMgr->GetBoolDefault("Bot.Heal.SwapEnabled", false);
        c.Heal.SwapFloorMs = sConfigMgr->GetIntDefault("Bot.Heal.SwapFloorMs", 1000);
        c.Heal.SwapIntervalMs = sConfigMgr->GetIntDefault("Bot.Heal.SwapIntervalMs", 1500);
        c.Loot.Area = sConfigMgr->GetBoolDefault("Bot.Loot.Area", true);
        c.Loot.DiscardJunk = sConfigMgr->GetBoolDefault("Bot.Loot.DiscardJunk", true);
        c.Loot.Enabled = sConfigMgr->GetBoolDefault("Bot.Loot.Enabled", true);
        c.Loot.Money = sConfigMgr->GetBoolDefault("Bot.Loot.Money", true);
        c.OmniumFolio.DefaultBuild = sConfigMgr->GetBoolDefault("Bot.OmniumFolio.DefaultBuild", true);
        c.AI.IntervalMs = sConfigMgr->GetIntDefault("Bot.AI.IntervalMs", 0, true);
        BotTurn::SetLength(uint32(std::max({ c.AI.IntervalMs, sConfigMgr->GetIntDefault("MapUpdateInterval", 10, true), 1 })));
        c.Perf.Enable = sConfigMgr->GetBoolDefault("Bot.Perf.Enable", false, true);
        c.Perf.WindowSeconds = sConfigMgr->GetIntDefault("Bot.Perf.WindowSeconds", 60, true);
        c.Problems.LevelStallMinutes = sConfigMgr->GetIntDefault("Bot.Problems.LevelStallMinutes", 60);
        c.Problems.StepDwellMinutes = sConfigMgr->GetIntDefault("Bot.Problems.StepDwellMinutes", 20);
        c.Quest.HuntPoints = sConfigMgr->GetIntDefault("Bot.Quest.HuntPoints", 1);
        c.Quest.RewardedAtAttach = sConfigMgr->GetStringDefault("Bot.Quest.RewardedAtAttach", "79573");
        c.Questing.AbandonUnwantedQuests = sConfigMgr->GetBoolDefault("Bot.Questing.AbandonUnwantedQuests", true);
        c.Questing.Debug = sConfigMgr->GetBoolDefault("Bot.Questing.Debug", false);
        c.Questing.Enabled = sConfigMgr->GetBoolDefault("Bot.Questing.Enabled", true);
        c.Questing.GrindBudget = sConfigMgr->GetIntDefault("Bot.Questing.GrindBudget", 30);
        c.Questing.GrindRadius = sConfigMgr->GetFloatDefault("Bot.Questing.GrindRadius", 100.0f);
        c.Questing.GuideSource = sConfigMgr->GetStringDefault("Bot.Questing.GuideSource", "zygor");
        c.Questing.KillTimeout = sConfigMgr->GetIntDefault("Bot.Questing.KillTimeout", 240);
        c.Questing.LogProblems = sConfigMgr->GetBoolDefault("Bot.Questing.LogProblems", true);
        c.Questing.MaxTargetLevelDelta = sConfigMgr->GetIntDefault("Bot.Questing.MaxTargetLevelDelta", 3);
        c.Questing.ObjectiveTimeout = sConfigMgr->GetIntDefault("Bot.Questing.ObjectiveTimeout", 180);
        c.Questing.SceneHoldSeconds = sConfigMgr->GetIntDefault("Bot.Questing.SceneHoldSeconds", 120);
        c.Questing.StepTimeout = sConfigMgr->GetIntDefault("Bot.Questing.StepTimeout", 30);
        c.Questing.StickyKillRadius = sConfigMgr->GetFloatDefault("Bot.Questing.StickyKillRadius", 30.0f);
        c.Questing.TargetSnapYd = sConfigMgr->GetFloatDefault("Bot.Questing.TargetSnapYd", 15.0f);
        c.Questing.TravelTimeout = sConfigMgr->GetIntDefault("Bot.Questing.TravelTimeout", 240);
        c.Questing.TurnInRetry = sConfigMgr->GetIntDefault("Bot.Questing.TurnInRetry", 10);
        c.Questing.TurnInTimeout = sConfigMgr->GetIntDefault("Bot.Questing.TurnInTimeout", 180);
        c.Raid.DungeonId = sConfigMgr->GetStringDefault("Bot.Raid.DungeonId", "3316");
        c.Raid.Enabled = sConfigMgr->GetBoolDefault("Bot.Raid.Enabled", false);
        c.Raid.PartiesPerWing = sConfigMgr->GetIntDefault("Bot.Raid.PartiesPerWing", 1);
        c.Resurrect.Enabled = sConfigMgr->GetBoolDefault("Bot.Resurrect.Enabled", true);
        c.Resurrect.Range = sConfigMgr->GetFloatDefault("Bot.Resurrect.Range", 30.0f);
        c.Retreat.CooldownMs = sConfigMgr->GetIntDefault("Bot.Retreat.CooldownMs", 10000);
        c.Retreat.Distance = sConfigMgr->GetFloatDefault("Bot.Retreat.Distance", 40.0f);
        c.Retreat.Enabled = sConfigMgr->GetBoolDefault("Bot.Retreat.Enabled", true);
        c.Retreat.FinishPct = sConfigMgr->GetFloatDefault("Bot.Retreat.FinishPct", 25.0f);
        c.Retreat.FloorPct = sConfigMgr->GetFloatDefault("Bot.Retreat.FloorPct", 20.0f);
        c.Retreat.HorizonMs = sConfigMgr->GetIntDefault("Bot.Retreat.HorizonMs", 20000);
        c.Retreat.Margin = sConfigMgr->GetFloatDefault("Bot.Retreat.Margin", 1.25f);
        c.Retreat.MaxMs = sConfigMgr->GetIntDefault("Bot.Retreat.MaxMs", 20000);
        c.Retreat.MinSampleMs = sConfigMgr->GetIntDefault("Bot.Retreat.MinSampleMs", 3000);
        c.Retreat.ProgressYd = sConfigMgr->GetFloatDefault("Bot.Retreat.ProgressYd", 2.0f);
        c.Retreat.RecoverPct = sConfigMgr->GetFloatDefault("Bot.Retreat.RecoverPct", 80.0f);
        c.Retreat.SafeRadius = sConfigMgr->GetFloatDefault("Bot.Retreat.SafeRadius", 30.0f);
        c.Retreat.WindowMs = sConfigMgr->GetIntDefault("Bot.Retreat.WindowMs", 5000);
        c.Rotation.AoePreference = sConfigMgr->GetBoolDefault("Bot.Rotation.AoePreference", true);
        c.Rotation.CastingKick = sConfigMgr->GetBoolDefault("Bot.Rotation.CastingKick", true);
        c.Rotation.Debug = sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false);
        c.Rotation.Enabled = sConfigMgr->GetBoolDefault("Bot.Rotation.Enabled", true);
        c.Rotation.InterruptClaim = sConfigMgr->GetBoolDefault("Bot.Rotation.InterruptClaim", true);
        c.Rotation.Strategy = sConfigMgr->GetStringDefault("Bot.Rotation.Strategy", "native");
        c.Spacing.Unstack = sConfigMgr->GetBoolDefault("Bot.Spacing.Unstack", true, true);
        c.Spec.AutoAssign = sConfigMgr->GetBoolDefault("Bot.Spec.AutoAssign", true);
        c.Stage.CameraAccount = sConfigMgr->GetStringDefault("Bot.Stage.CameraAccount", "test@test");
        c.Stage.Dir = sConfigMgr->GetStringDefault("Bot.Stage.Dir", "/stage");
        c.Stage.File = sConfigMgr->GetStringDefault("Bot.Stage.File", "");
        c.Stage.WaitTimeout = sConfigMgr->GetIntDefault("Bot.Stage.WaitTimeout", 120);
        c.Target.AggroCap = sConfigMgr->GetFloatDefault("Bot.Target.AggroCap", 30.0f);
        c.Target.AggroMargin = sConfigMgr->GetFloatDefault("Bot.Target.AggroMargin", 10.0f);
        c.Target.Area.DwellMs = sConfigMgr->GetIntDefault("Bot.Target.Area.DwellMs", 10000);
        c.Target.Area.Enter = sConfigMgr->GetFloatDefault("Bot.Target.Area.Enter", 0.6f);
        c.Target.Area.Exit = sConfigMgr->GetFloatDefault("Bot.Target.Area.Exit", 0.35f);
        c.Target.Area.PointRange = sConfigMgr->GetFloatDefault("Bot.Target.Area.PointRange", 120.0f);
        c.Target.Area.PointWeight = sConfigMgr->GetFloatDefault("Bot.Target.Area.PointWeight", 0.7f);
        c.Target.Area.ViewRange = sConfigMgr->GetFloatDefault("Bot.Target.Area.ViewRange", 60.0f);
        c.Target.Area.ViewWeight = sConfigMgr->GetFloatDefault("Bot.Target.Area.ViewWeight", 0.3f);
        c.Target.CaughtMs = sConfigMgr->GetIntDefault("Bot.Target.CaughtMs", 6000);
        c.Target.CorridorHalfWidth = sConfigMgr->GetFloatDefault("Bot.Target.CorridorHalfWidth", 10.0f);
        c.Target.CorridorLength = sConfigMgr->GetFloatDefault("Bot.Target.CorridorLength", 35.0f);
        c.Target.EdgeWindow = sConfigMgr->GetFloatDefault("Bot.Target.EdgeWindow", 15.0f);
        c.Target.Grab.MaxBreakOffs = sConfigMgr->GetIntDefault("Bot.Target.Grab.MaxBreakOffs", 2);
        c.Target.Hunt.AreaYd = sConfigMgr->GetFloatDefault("Bot.Target.Hunt.AreaYd", 400.0f);
        c.Target.Hunt.DangerLimit = sConfigMgr->GetFloatDefault("Bot.Target.Hunt.DangerLimit", 0.5f);
        c.Target.Hunt.DangerStep = sConfigMgr->GetFloatDefault("Bot.Target.Hunt.DangerStep", 0.1f);
        c.Target.Hunt.DefaultKillSec = sConfigMgr->GetFloatDefault("Bot.Target.Hunt.DefaultKillSec", 12.0f);
        c.Target.Hunt.DefaultLoss = sConfigMgr->GetFloatDefault("Bot.Target.Hunt.DefaultLoss", 0.15f);
        c.Target.Hunt.Enabled = sConfigMgr->GetBoolDefault("Bot.Target.Hunt.Enabled", true);
        c.Target.Hunt.HoldMs = sConfigMgr->GetIntDefault("Bot.Target.Hunt.HoldMs", 10000);
        c.Target.Hunt.MarginYd = sConfigMgr->GetFloatDefault("Bot.Target.Hunt.MarginYd", 4.0f);
        c.Target.Hunt.RangeYd = sConfigMgr->GetFloatDefault("Bot.Target.Hunt.RangeYd", 400.0f);
        c.Target.Hunt.RankMs = sConfigMgr->GetIntDefault("Bot.Target.Hunt.RankMs", 5000);
        c.Target.Hunt.RecheckMs = sConfigMgr->GetIntDefault("Bot.Target.Hunt.RecheckMs", 1000);
        c.Target.Hunt.SkipMs = sConfigMgr->GetIntDefault("Bot.Target.Hunt.SkipMs", 60000);
        c.Target.Hunt.WaitMs = sConfigMgr->GetIntDefault("Bot.Target.Hunt.WaitMs", 30000);
        c.Target.Hunt.WalkYd = sConfigMgr->GetFloatDefault("Bot.Target.Hunt.WalkYd", 70.0f);
        c.Target.IdleDecisionMs = sConfigMgr->GetIntDefault("Bot.Target.IdleDecisionMs", 750);
        c.Target.Leave.ClearYd = sConfigMgr->GetFloatDefault("Bot.Target.Leave.ClearYd", 40.0f);
        c.Target.Leave.FightBackMs = sConfigMgr->GetIntDefault("Bot.Target.Leave.FightBackMs", 8000);
        c.Target.MaxLevelAbove = sConfigMgr->GetIntDefault("Bot.Target.MaxLevelAbove", 3);
        c.Target.PackRadius = sConfigMgr->GetFloatDefault("Bot.Target.PackRadius", 10.0f);
        c.Target.SwitchYd = sConfigMgr->GetFloatDefault("Bot.Target.SwitchYd", 10.0f);
        c.Target.UnreachableMs = sConfigMgr->GetIntDefault("Bot.Target.UnreachableMs", 8000);
        c.Test.CharacterName = sConfigMgr->GetStringDefault("Bot.Test.CharacterName", "Botwarrior");
        c.Test.Class = sConfigMgr->GetIntDefault("Bot.Test.Class", CLASS_WARRIOR);
        c.Test.Email = sConfigMgr->GetStringDefault("Bot.Test.Email", "bot@bot");
        c.Test.Gender = sConfigMgr->GetIntDefault("Bot.Test.Gender", GENDER_MALE);
        c.Test.Password = sConfigMgr->GetStringDefault("Bot.Test.Password", "bot");
        c.Test.Race = sConfigMgr->GetIntDefault("Bot.Test.Race", RACE_HUMAN);
        c.Test.UseNPE = sConfigMgr->GetBoolDefault("Bot.Test.UseNPE", false);
        c.Timeline.DeadlyFloorPct = sConfigMgr->GetIntDefault("Bot.Timeline.DeadlyFloorPct", 10);
        c.Timeline.Enable = sConfigMgr->GetBoolDefault("Bot.Timeline.Enable", true);
        c.Timeline.ExternalReserve = sConfigMgr->GetBoolDefault("Bot.Timeline.ExternalReserve", true);
        c.Timeline.GroupCooldown = sConfigMgr->GetBoolDefault("Bot.Timeline.GroupCooldown", true);
        c.Timeline.GroupCooldownMembers = sConfigMgr->GetIntDefault("Bot.Timeline.GroupCooldownMembers", 3);
        c.Timeline.HealWindowMs = sConfigMgr->GetIntDefault("Bot.Timeline.HealWindowMs", 5000);
        c.Timeline.HorizonMs = sConfigMgr->GetIntDefault("Bot.Timeline.HorizonMs", 6000);
        c.Timeline.KickAssign = sConfigMgr->GetBoolDefault("Bot.Timeline.KickAssign", true);
        c.Timeline.KickStepInYards = sConfigMgr->GetFloatDefault("Bot.Timeline.KickStepInYards", 10.0f);
        c.Timeline.PeriodicCounting = sConfigMgr->GetBoolDefault("Bot.Timeline.PeriodicCounting", true);
        c.Timeline.PredictedDefensive = sConfigMgr->GetBoolDefault("Bot.Timeline.PredictedDefensive", true);
        c.Timeline.RefreshMs = sConfigMgr->GetIntDefault("Bot.Timeline.RefreshMs", 200);
        c.Travel.Executor.Enabled = sConfigMgr->GetBoolDefault("Bot.Travel.Executor.Enabled", true);
        c.Travel.Executor.WalkValidator = sConfigMgr->GetIntDefault("Bot.Travel.Executor.WalkValidator", 2);
        c.Travel.Flight.Enabled = sConfigMgr->GetBoolDefault("Bot.Travel.Flight.Enabled", true);
        c.Travel.Flight.MinDistance = sConfigMgr->GetFloatDefault("Bot.Travel.Flight.MinDistance", 150.0f);
        c.Travel.Flight.Speed = sConfigMgr->GetFloatDefault("Bot.Travel.Flight.Speed", 65.0f);
        c.Travel.NavLink.CooldownSeconds = sConfigMgr->GetIntDefault("Bot.Travel.NavLink.CooldownSeconds", 15);
        c.Travel.NavLink.Enabled = sConfigMgr->GetBoolDefault("Bot.Travel.NavLink.Enabled", true);
        c.Vendor.CriticalDurabilityPct = sConfigMgr->GetIntDefault("Bot.Vendor.CriticalDurabilityPct", 20);
        c.Vendor.CriticalFreeSlots = sConfigMgr->GetIntDefault("Bot.Vendor.CriticalFreeSlots", 2);
        c.Vendor.DetourRange = sConfigMgr->GetFloatDefault("Bot.Vendor.DetourRange", 60.0f);
        c.Vendor.Enabled = sConfigMgr->GetBoolDefault("Bot.Vendor.Enabled", true);
        c.Vendor.Mount.Enabled = sConfigMgr->GetBoolDefault("Bot.Vendor.Mount.Enabled", true);
        c.Vendor.RepairBelowPct = sConfigMgr->GetIntDefault("Bot.Vendor.RepairBelowPct", 90);
        c.Vendor.SellMinItems = sConfigMgr->GetIntDefault("Bot.Vendor.SellMinItems", 1);

        c.Assist.Marks.TankIcons = ParseIconList(c.Assist.Marks.Tank);
        c.Assist.Marks.MeleeIcons = ParseIconList(c.Assist.Marks.Melee);
        c.Assist.Marks.RangedIcons = ParseIconList(c.Assist.Marks.Ranged);
        c.Assist.Marks.NoDamageIcons = ParseIconList(c.Assist.Marks.NoDamage);
        c.AutoLogin.RaceIds = ParseRaceIds(c.AutoLogin.Races);
        c.AutoLogin.ClassIds = ParseRaceIds(c.AutoLogin.Classes);
        c.Dungeon.DungeonIds = ParseDungeonIds(c.Dungeon.DungeonId);
        c.Raid.DungeonIds = ParseDungeonIds(c.Raid.DungeonId);
    }
}

std::atomic<bool> ClientlessReceiver::Enabled{ false };

BotConfig const* BotConfig::Get()
{
    if (BotConfig const* current = s_current.load(std::memory_order_acquire))
        return current;
    Load();
    return s_current.load(std::memory_order_acquire);
}

void BotConfig::Load()
{
    auto snapshot = std::make_unique<BotConfig>();
    Read(*snapshot);
    std::lock_guard<std::mutex> lock(s_loadMutex);
    s_current.store(snapshot.get(), std::memory_order_release);
    ClientlessReceiver::Enabled.store(snapshot->ClientlessReceivers, std::memory_order_relaxed);
    s_snapshots.push_back(std::move(snapshot));
}
