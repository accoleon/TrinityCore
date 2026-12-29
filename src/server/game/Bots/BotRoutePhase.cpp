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
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "BotRoutePhase.h"
#include "BotDungeonMgrInternal.h"
#include "BotEncounterBoss.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotPullChainOrders.h"
#include "BotResourceBoard.h"
#include "BotWakeGate.h"
#include "CombatManager.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "StringConvert.h"
#include "Timer.h"
#include "Util.h"
#include <algorithm>
#include <shared_mutex>

namespace
{
    using Phase = BotRoutePhase::Phase;
    using PartyState = BotRoutePhase::PartyState;
    using Kind = BotRoutePhase::Kind;
    using Step = BotRoutePhase::Step;

    using Marks = std::map<std::pair<uint32, uint32>, std::vector<Phase>>;

    std::shared_mutex MarksLock;
    Marks MarksOfRoute;             // (map, route) -> its phases without their creatures; guarded by MarksLock

    constexpr uint32 PLAN_MS = 100;
    /// A tank this near the marked point is at it, as `mplus-compare` reads the logs, unless the guide gives the phase a radius.
    constexpr float AT_YD = 10.0f;
    /// No creature of a gather fights the party this long: it is drawn anew.
    constexpr uint32 GAP_MS = 6000;

    char const* StepName(Step step)
    {
        switch (step)
        {
            case Step::Walk:    return "walk";
            case Step::Draw:    return "draw";
            case Step::Stand:   return "stand";
            case Step::Fight:   return "fight";
            case Step::Over:    return "over";
        }
        return "unknown";
    }

    char const* KindName(Kind kind)
    {
        switch (kind)
        {
            case Kind::Gather:  return "gather";
            case Kind::Boss:    return "boss";
            case Kind::Way:     return "way";
        }
        return "unknown";
    }

    /// The phases of \a run's route with the creatures its pulls hold; empty when the guide marks none.
    std::vector<Phase> PhasesOf(BotInstanceController::Run const& run)
    {
        std::vector<Phase> phases;
        {
            std::shared_lock<std::shared_mutex> const guard(MarksLock);
            if (auto const it = MarksOfRoute.find({ run.MapId, run.PullRoute.RouteId }); it != MarksOfRoute.end())
                phases = it->second;
        }
        for (Phase& phase : phases)
            if (phase.Is == Kind::Gather)
                for (BotDungeonRoute::Pull const& pull : run.PullRoute.Route->Pulls)
                    for (uint64 const spawn : pull.Spawns)
                        if (phase.Chain ? BotPullChainOrders::PullChainOf(run.MapId, run.PullRoute.RouteId, spawn) == phase.Chain : phase.Pulls.count(pull.Number) != 0)
                        {
                            phase.Spawns.insert(spawn);
                            phase.Pulls.insert(pull.Number);
                        }
        return phases;
    }

    /// What the present phase is read from: the creatures and bosses in the fight, and the gather the party draws.
    struct Seen
    {
        std::set<uint64> Fighting;
        std::set<uint32> Bosses;
        std::optional<std::size_t> Drawn;       // the phase that holds most of the creatures of the run's gather
        bool Draws = false;                     // the gather is still drawn
    };

    /// The creatures of one gather.
    struct Count
    {
        uint32 Fighting = 0, Undrawn = 0, Dead = 0;
        uint64 FightHealth = 0, UndrawnHealth = 0;
    };

    Seen Look(PartyState const& party, Map* map, Group* group, BotInstanceController::Run const& run)
    {
        Seen seen;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map)
                for (auto const& [guid, combat] : member->GetCombatManager().GetPvECombatRefs())
                    if (Creature const* const creature = combat->GetOther(member)->ToCreature(); creature && creature->IsAlive() && !creature->IsControlledByPlayer())
                    {
                        if (creature->GetSpawnId())
                            seen.Fighting.insert(creature->GetSpawnId());
                        if (BotDungeonDetail::IsEncounterBoss(creature))
                            seen.Bosses.insert(creature->GetEntry());
                    }
        if (run.Chain.ChainId && (run.Chain.ChainGathering || run.Chain.ChainFighting))
        {
            std::vector<uint32> held(party.Phases.size(), 0);
            for (ObjectGuid const& guid : run.Chain.ChainOrder)
                if (Creature const* const creature = map->GetCreature(guid); creature && creature->GetSpawnId())
                    for (std::size_t i = 0; i < party.Phases.size(); ++i)
                        held[i] += party.Phases[i].Spawns.count(creature->GetSpawnId());
            auto const most = std::max_element(held.begin(), held.end());
            if (most != held.end() && *most)
            {
                seen.Drawn = std::size_t(most - held.begin());
                seen.Draws = run.Chain.ChainGathering;
            }
        }
        return seen;
    }

    Count CountOf(Phase const& phase, Map* map, Group const* group, Seen const& seen)
    {
        Count count;
        for (uint64 const spawn : phase.Spawns)
        {
            auto const [first, last] = map->GetCreatureBySpawnIdStore().equal_range(spawn);
            if (first == last)
                continue;
            auto const living = std::find_if(first, last, [](auto const& one) { return one.second->IsAlive(); });
            if (living == last)
                ++count.Dead;
            else if (seen.Fighting.count(spawn) || BotWakeGate::FightsParty(living->second, group))
            {
                ++count.Fighting;
                count.FightHealth += living->second->GetHealth();
            }
            else
            {
                ++count.Undrawn;
                count.UndrawnHealth += living->second->GetHealth();
            }
        }
        return count;
    }

    void SetStep(PartyState& party, BotInstanceController::Run const& run, Player const* tank, Step step, char const* why, Count const& count, uint32 now)
    {
        Phase const& phase = party.Now();
        BotEvent row = BotDungeonDetail::RunRow("phase", "step", tank, run.Group, run.InstanceId);
        row.Str("result", why).UInt("phase", party.Index + 1).Str("name", phase.Name).Str("kind", KindName(phase.Is)).Str("from", StepName(party.At))
            .Str("to", StepName(step)).Real("seconds", party.StepMs ? getMSTimeDiff(party.StepMs, now) / 1000.0 : 0.0);
        if (phase.Is == Kind::Gather)
            row.UInt("chain", phase.Chain).UInt("creatures", phase.Spawns.size()).UInt("fighting", count.Fighting).UInt("undrawn", count.Undrawn)
                .UInt("dead", count.Dead).Real("place_yd", tank->GetExactDist2d(phase.Place));
        else if (phase.Is == Kind::Boss)
            row.UInt("boss", phase.Boss);
        row.Emit();
        party.At = step;
        party.StepMs = now;
        party.StandMs = 0;
    }

    void Enter(PartyState& party, BotInstanceController::Run const& run, Player const* tank, std::size_t index, char const* why, uint32 now)
    {
        if (index >= party.Phases.size())
        {
            if (party.At != Step::Over)
                SetStep(party, run, tank, Step::Over, why, Count(), now);
            return;
        }
        party.Index = index;
        party.Drawn.clear();
        party.FoughtMs = 0;
        SetStep(party, run, tank, Step::Walk, why, Count(), now);
    }

    void PlanGather(PartyState& party, Map* map, Group const* group, BotInstanceController::Run const& run, Player const* tank, Seen const& seen, uint32 now)
    {
        Phase const& phase = party.Now();
        Count const count = CountOf(phase, map, group, seen);
        bool const own = seen.Drawn == party.Index;
        bool const draws = own && seen.Draws;
        for (uint32 const number : phase.Pulls)
            if (!party.Drawn.count(number))
            {
                auto const pull = std::ranges::find(run.PullRoute.Route->Pulls, number, &BotDungeonRoute::Pull::Number);
                if (pull == run.PullRoute.Route->Pulls.end())
                    continue;
                bool const walked = draws && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size() && run.Pull.WalkLegs[run.Pull.WalkLegIdx].Spawn
                    && std::ranges::find(pull->Spawns, run.Pull.WalkLegs[run.Pull.WalkLegIdx].Spawn) != pull->Spawns.end();
                if (walked || std::any_of(pull->Spawns.begin(), pull->Spawns.end(), [&](uint64 spawn) { return seen.Fighting.count(spawn) != 0; }))
                    party.Drawn.insert(number);
            }
        if (count.Fighting)
            party.FoughtMs = now;
        else if (party.At != Step::Walk && getMSTimeDiff(party.FoughtMs, now) >= GAP_MS)
        {
            party.Drawn.clear();
            SetStep(party, run, tank, Step::Walk, "fight_over", count, now);
        }
        if (!count.Fighting)
            return;
        if (party.At == Step::Walk)
            SetStep(party, run, tank, Step::Draw, "first_blow", count, now);
        // The run's own walk ended at the place it had for this gather: the marked one, or a clear one near it.
        bool const arrived = own && run.Chain.StandAtMs;
        if (party.At == Step::Stand)
        {
            if (draws && !arrived && count.UndrawnHealth > count.FightHealth)
                SetStep(party, run, tank, Step::Draw, "drawn_again", count, now);
            return;
        }
        // A tank that still brings the gather to a stand of its own only passes a marked point on the way there.
        bool const passes = draws && (run.Chain.StandKind == BotPullChainOrders::ChainStandKind::Party || run.Chain.TankPlace)
            && tank->GetExactDist2d(run.Chain.StandPos) > AT_YD;
        bool const atPlace = tank->GetGUID() == run.Tank && tank->IsAlive() && !count.Undrawn && !passes
            && tank->GetExactDist2d(phase.Place) <= (phase.Radius > 0.0f ? phase.Radius : AT_YD);
        bool const ended = !draws && count.UndrawnHealth <= count.FightHealth;
        if (!arrived && !atPlace && !ended)
            return;
        SetStep(party, run, tank, Step::Stand, arrived ? "arrived" : atPlace ? "at_place" : "draw_ended", count, now);
        party.StandMs = arrived ? run.Chain.StandAtMs : now;
    }

    bool IsOver(PartyState const& party, Map* map, Group const* group, BotInstanceController::Run const& run, Seen const& seen)
    {
        Phase const& phase = party.Now();
        if (phase.Is == Kind::Boss)
            return run.Walk.GuideKilled.count(phase.Boss) != 0;
        return phase.Is == Kind::Gather && !phase.Spawns.empty() && CountOf(phase, map, group, seen).Dead == phase.Spawns.size();
    }

    /// The tank of \a run on \a map, or a member there while it is away; null without any.
    Player const* TankOf(Map* map, Group const* group, BotInstanceController::Run const& run)
    {
        if (Player const* const tank = ObjectAccessor::GetPlayer(map, run.Tank))
            return tank;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map)
                return member;
        return nullptr;
    }

    void PlanParty(PartyState& party, Map* map, Group* group, BotInstanceController::Run const& run, Player const* tank, uint32 now)
    {
        Seen const seen = Look(party, map, group, run);
        while (party.At != Step::Over && IsOver(party, map, group, run, seen))
            Enter(party, run, tank, party.Index + 1, party.Now().Is == Kind::Boss ? "boss_dead" : "creatures_dead", now);
        if (party.At == Step::Over)
            return;
        for (std::size_t i = party.Index + 1; i < party.Phases.size(); ++i)
            if (party.Phases[i].Is == Kind::Boss && seen.Bosses.count(party.Phases[i].Boss))
                Enter(party, run, tank, i, "boss_engaged", now);
        if (seen.Draws && *seen.Drawn != party.Index && !(party.Now().Is == Kind::Boss && seen.Bosses.count(party.Now().Boss))
            && CountOf(party.Phases[*seen.Drawn], map, group, seen).Dead < party.Phases[*seen.Drawn].Spawns.size())
            Enter(party, run, tank, *seen.Drawn, "gather_drawn", now);
        else if (!seen.Draws && (party.Now().Is == Kind::Way || (party.Now().Is == Kind::Gather && party.At != Step::Walk
            && !CountOf(party.Now(), map, group, seen).Fighting)))
        {
            // A gather the tank pulls without a walk over its packs begins with its first blow.
            auto const next = std::find_if(party.Phases.begin() + party.Index + 1, party.Phases.end(), [](Phase const& phase) { return phase.Is != Kind::Way; });
            if (next != party.Phases.end() && next->Is == Kind::Gather && CountOf(*next, map, group, seen).Fighting)
                Enter(party, run, tank, std::size_t(next - party.Phases.begin()), "first_blow", now);
        }
        if (party.Now().Is == Kind::Gather)
            PlanGather(party, map, group, run, tank, seen, now);
        else if (party.Now().Is == Kind::Boss)
        {
            bool const fights = seen.Bosses.count(party.Now().Boss) != 0;
            if (fights != (party.At == Step::Fight))
                SetStep(party, run, tank, fights ? Step::Fight : Step::Walk, fights ? "boss_engaged" : "fight_over", Count(), now);
        }
    }
}

void BotRoutePhase::Load(bool reload)
{
    Marks fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_PHASE)))
        do
        {
            Field* const fields = result->Fetch();
            // The phases of a boss's fight (kind 3) are parts of his own.
            uint8 const kind = fields[2].GetUInt8();
            if (kind > uint8(Kind::Way))
                continue;
            Phase phase;
            phase.Is = Kind(kind);
            phase.Name = fields[3].GetString();
            phase.Chain = fields[4].GetUInt32();
            for (std::string_view const token : Trinity::Tokenize(fields[5].GetStringView(), ',', false))
                if (Optional<uint32> const pull = Trinity::StringTo<uint32>(token))
                    phase.Pulls.insert(*pull);
            phase.Boss = fields[6].GetUInt32();
            phase.Place.Relocate(fields[7].GetFloat(), fields[8].GetFloat(), fields[9].GetFloat());
            phase.Radius = fields[10].GetFloat();
            fresh[{ fields[0].GetUInt32(), fields[1].GetUInt32() }].push_back(std::move(phase));
            ++rows;
        } while (result->NextRow());
    std::size_t const routes = fresh.size();
    {
        std::unique_lock<std::shared_mutex> const guard(MarksLock);
        MarksOfRoute.swap(fresh);
    }
    BotEvent("Debug", "startup", "route_phases").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).UInt("routes", routes).Emit();
}

void BotRoutePhase::Plan(BotInstanceController& controller, Map* map)
{
    if (!map->IsDungeon() || map->IsRaid())
        return;
    uint32 const now = std::max(getMSTime(), 1u);
    std::map<ObjectGuid, PartyState>& parties = controller.ResourceBoard().Phase.Parties;
    std::vector<ObjectGuid> const groups = controller.RunGroups();
    std::erase_if(parties, [&](auto const& one) { return std::ranges::find(groups, one.first) == groups.end(); });
    for (ObjectGuid const& guid : groups)
    {
        Group* const group = sGroupMgr->GetGroupByGUID(guid);
        BotInstanceController::Run const* const run = controller.FindRun(guid);
        if (!group || !run || run->MapId != map->GetId() || run->Ending)
            continue;
        Player const* const tank = TankOf(map, group, *run);
        if (!tank)
            continue;
        if (!run->PullRoute.Route || !run->PullRoute.KeyLevel)
        {
            parties.erase(guid);
            continue;
        }
        PartyState& party = parties[guid];
        if (party.MapId != run->MapId || party.RouteId != run->PullRoute.RouteId)
        {
            party = PartyState();
            party.MapId = run->MapId;
            party.RouteId = run->PullRoute.RouteId;
            party.Phases = PhasesOf(*run);
            if (!party.Phases.empty())
                Enter(party, *run, tank, 0, "begin", now);
        }
        if (party.Phases.empty() || (party.PlanMs && getMSTimeDiff(party.PlanMs, now) < PLAN_MS))
            continue;
        party.PlanMs = now;
        PlanParty(party, map, group, *run, tank, now);
    }
}

BotRoutePhase::PartyState const* BotRoutePhase::Of(BotInstanceController& controller, ObjectGuid group)
{
    std::map<ObjectGuid, PartyState> const& parties = controller.ResourceBoard().Phase.Parties;
    auto const it = parties.find(group);
    return it == parties.end() || it->second.Phases.empty() ? nullptr : &it->second;
}
