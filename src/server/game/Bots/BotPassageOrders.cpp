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


#include "BotPassageOrders.h"
#include "BotAI.h"
#include "BotCarryOrders.h"
#include "BotCrossOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotGuideMgr.h"
#include "BotForcesOrders.h"
#include "BotGroupEvent.h"
#include "BotHoldOrders.h"
#include "BotIds.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotPatrolRules.h"
#include "BotPrepOrders.h"
#include "BotPullApproachOrders.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotSteer.h"
#include "Creature.h"
#include "CreatureGroups.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Pet.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Totem.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <shared_mutex>
#include <tuple>

using namespace BotDungeonDetail;

namespace
{
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotPassageRules::Means;
    using BotPassageRules::Point;
    using BotPassageRules::Result;
    using Step = BotPassageRules::Step;
    using Passage = BotPassageOrders::Passage;
    using Party = BotPassageOrders::Party;
    using Run = BotPassageOrders::Run;

    constexpr uint32 SPELL_STEALTH = 1784;
    /// The puller's reading that a passage comes next counts this long.
    constexpr uint32 DUE_MS = 2000;
    /// The party's health is waited for this long (the healers' mana before the pull behind the passage, `BotPrepOrders::HealersHold`), and the passage is given up when it has not begun after the bound.
    constexpr uint32 REST_WAIT_MS = 30000;
    constexpr uint32 BEGIN_BOUND_MS = 60000;
    constexpr float REST_HEALTH_PCT = 80.0f;
    /// The members stand round the first point this far from it.
    constexpr float SPOT_YD = 1.5f;
    using BotPassageRules::AT_SPOT_YD;
    /// A member walks nearer to its place by at least this.
    constexpr float NEARER_YD = 0.25f;
    constexpr uint32 CLAIM_MS = 1000;
    constexpr uint32 TRY_MS = 200;
    constexpr uint32 KEEP_MS = 20000;
    /// The control on a held creature outlasts the walk by this.
    constexpr uint32 HOLD_RESERVE_MS = 5000;
    /// The turning spell is cast this far inside its range: the member runs on.
    constexpr float TURN_MARGIN_YD = 1.0f;
    constexpr float JUMP_SPEED = 10.0f;
    constexpr float JUMP_RISE_YD = 1.0f;

    std::shared_mutex PassagesLock;
    std::map<uint32, std::vector<Passage>> PassagesByMap;       // map id -> its passages

    std::vector<Passage> PassagesOf(Run const& run)
    {
        std::vector<Passage> of;
        std::shared_lock<std::shared_mutex> guard(PassagesLock);
        if (auto const it = PassagesByMap.find(run.MapId); it != PassagesByMap.end())
            std::copy_if(it->second.begin(), it->second.end(), std::back_inserter(of), [&run](Passage const& passage)
                { return passage.Difficulty == run.PullRoute.Difficulty && passage.Route == run.PullRoute.RouteId; });
        return of;
    }

    /// The living creatures the party passes there.
    std::vector<Creature*> PassedOf(Map* map, Passage const& passage)
    {
        std::vector<Creature*> creatures;
        for (uint64 const spawn : passage.Spawns)
        {
            auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
            for (auto it = range.first; it != range.second; ++it)
                if (Creature* const creature = it->second; creature && creature->IsInWorld() && creature->IsAlive())
                    creatures.push_back(creature);
        }
        return creatures;
    }

    std::vector<Player*> MembersOf(Player const* tank)
    {
        std::vector<Player*> members;
        if (Group const* const group = tank->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == tank->GetMap())
                    members.push_back(member);
        return members;
    }

    /// Whether every member of the party takes the controller's orders: a person walks her own way.
    bool AllBots(Player const* tank)
    {
        std::vector<Player*> const members = MembersOf(tank);
        return std::none_of(members.begin(), members.end(), [](Player* member) { return BotIds::IsRealPlayer(member); });
    }

    bool Concealed(Unit const* unit)
    {
        return unit->HasStealthAura() || unit->HasInvisibilityAura();
    }

    /// The damage over time on \a member that lasts longest: its spell and the time it has left (`BotPassageRules::HURTS_OPEN`: no end of its own).
    std::pair<uint32, uint32> HurtOf(Player const* member)
    {
        std::pair<uint32, uint32> longest{ 0, 0 };
        for (AuraType const type : { SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_DAMAGE_PERCENT, SPELL_AURA_PERIODIC_LEECH })
            for (AuraEffect const* const effect : member->GetAuraEffectsByType(type))
            {
                if (effect->GetSpellInfo()->HasAttribute(SPELL_ATTR4_REACTIVE_DAMAGE_PROC))
                    continue;
                int32 const left = effect->GetBase()->GetDuration();
                uint32 const ms = left < 0 ? BotPassageRules::HURTS_OPEN : uint32(left);
                if (ms > longest.second)
                    longest = { effect->GetId(), ms };
            }
        return longest;
    }

    uint32 ReadyMs(Player* member, SpellInfo const* info)
    {
        return uint32(std::max<int64>(0, duration_cast<Milliseconds>(member->GetSpellHistory()->GetRemainingCooldown(info)).count()));
    }

    float SpeedOf(std::vector<Player*> const& members)
    {
        float speed = 7.0f;
        for (Player const* const member : members)
            speed = std::min(speed, member->GetSpeed(MOVE_RUN));
        return std::max(1.0f, speed);
    }

    /// The party's walk from the way's point \a from to its end.
    uint32 WalkMs(std::vector<Player*> const& members, Passage const& passage, std::size_t from = 0)
    {
        return uint32((BotPassageRules::LengthOf(passage.Way) - BotPassageRules::YardsTo(passage.Way, from)) / SpeedOf(members) * 1000.0f);
    }

    /// The places at which \a passed would notice \a tank: where each stands, for one that walks its whole walk.
    std::vector<BotPassageRules::Passed> ReachesOf(Player* tank, std::vector<Creature*> const& passed)
    {
        constexpr float WALK_SEC = 120.0f, STEP_YD = 3.0f, MARGIN_YD = 1.5f;
        std::vector<BotPassageRules::Passed> reaches;
        for (Creature* const creature : passed)
        {
            float const radius = AggroRadius(creature, tank) + MARGIN_YD;
            reaches.push_back({ creature->GetPositionX(), creature->GetPositionY(), radius });
            // One that keeps a place in another's formation walks beside it.
            CreatureGroup* const formation = creature->GetFormation();
            Creature* const leader = formation && formation->GetLeader() ? formation->GetLeader() : creature;
            if (uint32 const path = PatrolPathOf(leader))
                for (BotPatrolRules::TrackPoint const& at : BotPatrolRules::Spread(PatrolTrackOf(leader, path, WALK_SEC), STEP_YD))
                    reaches.push_back({ at.X, at.Y, radius + (leader != creature ? leader->GetExactDist2d(creature) : 0.0f) });
        }
        return reaches;
    }

    /// Whether the party is still before \a passage: nearer to its first point than to its last.
    bool Before(Player const* tank, Passage const& passage)
    {
        Point const& from = passage.Way.front();
        Point const& to = passage.Way.back();
        return tank->GetExactDist(from.X, from.Y, from.Z) < tank->GetExactDist(to.X, to.Y, to.Z);
    }

    bool Open(Player* tank, Party const& party, Passage const& passage)
    {
        return !party.Over.count(passage.Id) && Before(tank, passage) && !PassedOf(tank->GetMap(), passage).empty();
    }

    Party& PartyOf(BotInstanceController& controller, Run const& run)
    {
        return controller.PassageState().Parties[run.Group];
    }

    /// Where the passage begins that the puller read as the party's next thing.
    std::optional<Point> DueFrom(Player* tank, Run const& run, Party const& party)
    {
        if (!party.Due || getMSTimeDiff(party.DueMs, getMSTime()) > DUE_MS)
            return {};
        for (Passage const& passage : PassagesOf(run))
            if (passage.Id == party.Due && Open(tank, party, passage))
                return passage.Way.front();
        return {};
    }

    /// Whether one of \a passage's creatures is on a pull of the run's route other than the one it leads to, which is the party's next thing.
    bool OnPull(Run const& run, Passage const& passage)
    {
        return run.PullRoute.Route && std::any_of(passage.Spawns.begin(), passage.Spawns.end(),
            [&](uint64 spawn)
            {
                BotDungeonRoute::Pull const* const pull = run.PullRoute.Route->PullOfSpawn(spawn);
                return pull && pull->Number != passage.BeforePull;
            });
    }

    BotEvent Row(char const* type, Player const* bot, Run const& run, Passage const& passage)
    {
        BotEvent ev = RunRow("passage", type, bot, run.Group, run.InstanceId);
        ev.UInt("passage", passage.Id).UInt("before_pull", passage.BeforePull);
        return ev;
    }
}

uint32 BotPassageOrders::LoadTable()
{
    std::map<uint32, std::vector<Passage>> fresh;
    uint32 rows = 0;
    auto const find = [&fresh](Field* fields) -> Passage*
    {
        for (Passage& passage : fresh[fields[0].GetUInt32()])
            if (passage.Difficulty == fields[1].GetUInt32() && passage.Route == fields[2].GetUInt32() && passage.Id == fields[3].GetUInt32())
                return &passage;
        return nullptr;
    };
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_PASSAGES)))
        do
        {
            Field* const fields = result->Fetch();
            Passage passage;
            passage.Difficulty = fields[1].GetUInt32();
            passage.Route = fields[2].GetUInt32();
            passage.Id = fields[3].GetUInt32();
            passage.BeforePull = fields[4].GetUInt32();
            fresh[fields[0].GetUInt32()].push_back(std::move(passage));
        } while (result->NextRow());
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_PASSAGE_POINTS)))
        do
        {
            Field* const fields = result->Fetch();
            if (Passage* const passage = find(fields))
                passage->Way.push_back({ fields[4].GetFloat(), fields[5].GetFloat(), fields[6].GetFloat(), fields[7].GetUInt8() != 0 });
        } while (result->NextRow());
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_PASSAGE_SPAWNS)))
        do
        {
            Field* const fields = result->Fetch();
            if (Passage* const passage = find(fields))
                passage->Spawns.push_back(fields[4].GetUInt64());
        } while (result->NextRow());
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_PASSAGE_MEANS)))
        do
        {
            Field* const fields = result->Fetch();
            std::string const kind = fields[4].GetString();
            MeansRow means;
            means.Kind = kind == "conceal" ? Means::Conceal : kind == "hold" ? Means::Hold : Means::Walk;
            means.Spell = fields[5].GetUInt32();
            means.HoldSpawn = fields[6].GetUInt64();
            means.TurnSpell = fields[7].GetUInt32();
            means.Turn = { fields[8].GetFloat(), fields[9].GetFloat(), fields[10].GetFloat() };
            if (Passage* const passage = find(fields); passage && (means.Kind != Means::Conceal || means.Spell) && (means.Kind != Means::Hold || means.HoldSpawn))
                passage->Means.push_back(means);
        } while (result->NextRow());
    for (auto& [mapId, passages] : fresh)
    {
        std::erase_if(passages, [](Passage const& passage) { return passage.Way.size() < 2 || passage.Spawns.empty() || !passage.BeforePull; });
        rows += uint32(passages.size());
    }
    std::unique_lock<std::shared_mutex> guard(PassagesLock);
    PassagesByMap.swap(fresh);
    return rows;
}

bool BotPassageOrders::OpenBefore(BotInstanceController& controller, Player* tank, Run const& run, uint32 pull)
{
    if (!pull)
        return false;
    for (Passage const& passage : PassagesOf(run))
        if (passage.BeforePull == pull && Open(tank, PartyOf(controller, run), passage) && AllBots(tank))
            return true;
    return false;
}

bool BotPassageOrders::LeadsPast(Run const& run, Creature const* creature)
{
    std::vector<Passage> const passages = PassagesOf(run);
    return std::any_of(passages.begin(), passages.end(), [&](Passage const& passage)
    {
        std::vector<Creature*> const passed = PassedOf(creature->GetMap(), passage);
        return std::find(passed.begin(), passed.end(), creature) != passed.end();
    });
}

bool BotPassageOrders::OnWay(Player* tank, Run const& run, Party& party, Passage const& passage, BotDungeonRoute::Pull const* next)
{
    constexpr uint32 ASK_MS = 1000;
    Point const& from = passage.Way.front();
    if (!BotPassageRules::PullerWaits(tank->GetExactDist(from.X, from.Y, from.Z)))
        return false;
    uint32 const now = std::max<uint32>(1, getMSTime());
    if (party.OnWay == passage.Id && getMSTimeDiff(party.OnWayMs, now) < ASK_MS)
        return party.LeadsThrough;
    party.OnWay = passage.Id;
    party.OnWayMs = now;
    party.LeadsThrough = false;
    std::optional<Position> goal;
    if (next)
        for (uint64 const spawn : next->Spawns)
        {
            auto const range = tank->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawn);
            for (auto it = range.first; it != range.second && !goal; ++it)
                if (Creature const* const creature = it->second; creature && creature->IsInWorld() && creature->IsAlive())
                    goal = creature->GetPosition();
        }
    else if (BotGuideStep const* const step = sBotDungeonMgr->CurrentGuideStep(run); step && step->HasWorldCoordinate && step->InstanceMap == run.MapId)
        if (float z = 0.0f; sBotDungeonMgr->GuideStepZ(tank, run, *step, z))
            goal = Position(step->WorldX, step->WorldY, z);
    Movement::PointsArray points;
    if (!goal || !BotSteer::WalkedPath(tank, goal->GetPositionX(), goal->GetPositionY(), goal->GetPositionZ(), points))
        return false;
    std::vector<Point> way;
    for (G3D::Vector3 const& p : points)
        way.push_back({ p.x, p.y, p.z });
    party.LeadsThrough = !BotPassageRules::WayClear(way, ReachesOf(tank, PassedOf(tank->GetMap(), passage)));
    return party.LeadsThrough;
}

bool BotPassageOrders::Cut(BotInstanceController& controller, Player* tank, Run const& run, BotDungeonRoute::Route const& route,
    std::vector<std::size_t>& pending)
{
    std::vector<Passage> const passages = PassagesOf(run);
    if (passages.empty() || !AllBots(tank))
        return false;
    Party& party = PartyOf(controller, run);
    auto const due = [&party](Passage const& passage)
    {
        party.Due = passage.Id;
        party.DueMs = std::max<uint32>(1, getMSTime());
    };
    // A pull is done once none of its creatures lives.
    auto const done = [&](uint32 number)
    {
        auto const pull = std::find_if(route.Pulls.begin(), route.Pulls.end(), [number](BotDungeonRoute::Pull const& of) { return !of.Added && of.Number == number; });
        return pull != route.Pulls.end() && std::none_of(pull->Spawns.begin(), pull->Spawns.end(), [&](uint64 spawn)
        {
            auto const range = tank->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawn);
            return std::any_of(range.first, range.second, [](auto const& of) { return of.second && of.second->IsInWorld() && of.second->IsAlive(); });
        });
    };
    auto const first = std::find_if(pending.begin(), pending.end(), [&route](std::size_t index) { return !route.Pulls[index].Added; });
    BotDungeonRoute::Pull const* const next = first != pending.end() ? &route.Pulls[*first] : nullptr;
    for (Passage const& passage : passages)
        if ((!next || next->Number > passage.BeforePull) && Open(tank, party, passage) && done(passage.BeforePull)
            && BotPassageRules::ComesDue(passage.BeforePull, true, next ? next->Number : 0, OnWay(tank, run, party, passage, next)))
        {
            due(passage);
            pending.clear();
            return true;
        }
    for (std::size_t i = 0; i < pending.size(); ++i)
        for (Passage const& passage : passages)
        {
            BotDungeonRoute::Pull const& pull = route.Pulls[pending[i]];
            if (pull.Added || passage.BeforePull != pull.Number || !Open(tank, party, passage))
                continue;
            if (!i)
                due(passage);
            pending.resize(i);
            return !i;
        }
    return false;
}

bool BotPassageOrders::ComesNext(BotInstanceController& controller, Player* tank, Run& run)
{
    BotDungeonRoute::Route const* const route = PassagesOf(run).empty() ? nullptr : BotPullerOrders::RunRoute(tank, run);
    if (!route)
        return false;
    std::vector<std::vector<Creature*>> creatures;
    std::vector<std::size_t> pending = BotPullerOrders::PendingRoutePulls(controller, tank, run, *route, creatures, true);
    return Cut(controller, tank, run, *route, pending);
}

float BotPassageOrders::DueYd(BotInstanceController& controller, Player* tank, Run const& run)
{
    std::optional<Point> const from = DueFrom(tank, run, PartyOf(controller, run));
    return from ? tank->GetExactDist(from->X, from->Y, from->Z) : -1.0f;
}

bool BotPassageOrders::WalksToDue(BotInstanceController& controller, Player* tank, Run const& run)
{
    std::optional<Point> const from = run.Pull.Leftover.empty() ? std::nullopt : DueFrom(tank, run, PartyOf(controller, run));
    if (!from || tank->GetExactDist2d(from->X, from->Y) <= AT_SPOT_YD)
        return false;
    if (BotAI::MayMoveBot(tank, MoveOwner::Run, "passage_due"))
        BotSteer::MoveTo(tank, from->X, from->Y, from->Z, "passage_due");
    return true;
}

bool BotPassageOrders::HoldsPuller(BotInstanceController& controller, Player* tank, Run const& run, uint32 now)
{
    Party& party = PartyOf(controller, run);
    if (!party.Due || getMSTimeDiff(party.DueMs, now) > DUE_MS)
        return false;
    for (Passage const& passage : PassagesOf(run))
        if (passage.Id == party.Due && Open(tank, party, passage))
        {
            Point const& from = passage.Way.front();
            if (!BotPassageRules::PullerWaits(tank->GetExactDist(from.X, from.Y, from.Z)))
                return false;
            if (!party.HeldSinceMs)
                party.HeldSinceMs = std::max<uint32>(1, now);
            // A member far behind has the one bound of all the party's waits (`BotPrepOrders::FarBehindSpent`).
            if (!BotPrepOrders::FarBehindSpent(controller, tank, run, now, "passage") && getMSTimeDiff(party.HeldSinceMs, now) < BEGIN_BOUND_MS)
                return true;
            party.NotBegun = passage.Id;
            party.Over.insert(passage.Id);
            party.HeldSinceMs = 0;
        }
    return false;
}

void BotPassageOrders::Plan(BotInstanceController& controller, Map* map)
{
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller.OrderBoard();
    for (auto& [group, party] : controller.PassageState().Parties)
    {
        Run* const run = controller.FindRun(group);
        Player* const tank = run ? ObjectAccessor::GetPlayer(map, run->Tank) : nullptr;
        if (!run || !tank)
        {
            for (auto const& [guid, walk] : party.Now.Members)
                if (Order* const order = party.Walks ? board.Find(walk.OrderId) : nullptr; order && BotOrder::IsOpen(order->State))
                    board.SetState(*order, OrderState::Cancelled, Reason::WindowClosed, now);
            if (party.Walks)
                ReleaseSummons(map, party.Now);
            party.Walks = false;
            continue;
        }
        if (party.Walks)
            Advance(controller, tank, *run, party, now);
        Uncover(tank, *run, party);
        if (party.Walks)
            continue;
        if (uint32 const id = std::exchange(party.NotBegun, 0))
            for (Passage const& passage : PassagesOf(*run))
                if (passage.Id == id)
                {
                    char const* const pull = GivePull(controller, tank, *run, passage, Result::NotBegun);
                    Row("result", tank, *run, passage).Str("result", BotPassageRules::ResultName(Result::NotBegun)).Str("pull", pull).Emit();
                }
        // A wiped party comes back from the start of the dungeon: its passages are before it again.
        if (run->Wipe)
            party.Over.clear();
        if (!party.Due || getMSTimeDiff(party.DueMs, now) > DUE_MS)
        {
            party.HeldSinceMs = 0;
            continue;
        }
        if (run->Wipe || run->Ending || run->Recovery.Active || !tank->IsAlive())
            continue;
        std::vector<Passage> const passages = PassagesOf(*run);
        auto const passage = std::find_if(passages.begin(), passages.end(), [&](Passage const& of) { return of.Id == party.Due && Open(tank, party, of); });
        if (passage == passages.end())
            continue;
        Point const& from = passage->Way.front();
        std::vector<Player*> const members = MembersOf(tank);
        bool const rested = party.HeldSinceMs && getMSTimeDiff(party.HeldSinceMs, now) >= REST_WAIT_MS;
        bool const ready = members.size() == tank->GetGroup()->GetMembersCount() && std::all_of(members.begin(), members.end(), [&](Player* member)
        {
            return member->IsAlive() && !member->IsInCombat() && !BotPullApproachOrders::Imprisoned(member) && !BotCrossOrders::IsCrossing(member) && !member->IsBeingTeleported()
                && BotPassageRules::MemberNear(member->GetExactDist(from.X, from.Y, from.Z))
                && (rested || member->GetHealthPct() >= REST_HEALTH_PCT);
        });
        if (ready)
            Begin(controller, tank, *run, party, *passage, now);
    }
    board.EraseIf([now](Order const& order)
    {
        return order.Kind == OrderKind::Passage && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
    });
    BotOrder::EmitChanges(board, map);
}

void BotPassageOrders::Begin(BotInstanceController& controller, Player* tank, Run const& run, Party& party, Passage const& passage, uint32 now)
{
    party.Now = Active();
    party.Now.Of = passage;
    party.Now.SinceMs = party.Now.StepMs = now;
    party.Walks = true;
    party.HeldSinceMs = 0;
    if (!Choose(controller, tank, run, party, now))
        return;
    BotOrder::Board& board = controller.OrderBoard();
    std::vector<Player*> const members = MembersOf(tank);
    for (std::size_t i = 0; i < members.size(); ++i)
    {
        MemberWalk& walk = party.Now.Members[members[i]->GetGUID()];
        Order order;
        order.Kind = OrderKind::Passage;
        order.Bot = members[i]->GetGUID();
        order.BotName = members[i]->GetName();
        order.Party = run.Group;
        order.Passage.Id = passage.Id;
        order.Passage.BeforePull = passage.BeforePull;
        Order& issued = board.Issue(std::move(order), now);
        walk.OrderId = issued.Id;
        board.SetState(issued, OrderState::Accepted, Reason::None, now);
    }
    Place(party.Now, 0);
}

void BotPassageOrders::Place(Active& active, std::size_t point)
{
    std::size_t i = 0;
    for (auto& [guid, walk] : active.Members)
    {
        float const angle = 2.0f * float(M_PI) * float(i++) / float(active.Members.size());
        walk.SpotX = active.Of.Way[point].X + SPOT_YD * std::cos(angle);
        walk.SpotY = active.Of.Way[point].Y + SPOT_YD * std::sin(angle);
        walk.SpotYd = -1.0f;
        walk.StillMs = 0;
        walk.Stands = false;
    }
}

/// Picks the means the party uses now and the member that has it; false when none serves.
bool BotPassageOrders::Choose(BotInstanceController& controller, Player* tank, Run const& run, Party& party, uint32 now)
{
    Active& active = party.Now;
    std::vector<Player*> const members = MembersOf(tank);
    std::vector<Creature*> const passed = PassedOf(tank->GetMap(), active.Of);
    uint32 const walkMs = WalkMs(members, active.Of);
    std::vector<BotPassageRules::Offer> offers;
    std::vector<ObjectGuid> casters;
    std::vector<std::size_t> covers;
    std::string answers;
    for (std::size_t i = 0; i < active.Of.Means.size(); ++i)
    {
        MeansRow const& row = active.Of.Means[i];
        BotPassageRules::Offer offer;
        offer.Kind = row.Kind;
        offer.Tried = active.Tried.count(i) != 0;
        offer.WalkMs = walkMs;
        ObjectGuid caster;
        std::size_t cover = 0;
        std::vector<BotPassageRules::Passed> awake;
        Creature* held = nullptr;
        for (Creature* const creature : passed)
            if (row.Kind == Means::Hold && creature->GetSpawnId() == row.HoldSpawn)
                held = creature;
            else
                awake.push_back({ creature->GetPositionX(), creature->GetPositionY(), AggroRadius(creature, tank) });
        offer.Clear = BotPassageRules::WayClear(active.Of.Way, awake);
        if (row.Kind == Means::Conceal)
        {
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(row.Spell, DIFFICULTY_NONE))
                for (Player* const member : members)
                    if (member->IsAlive() && member->HasSpell(row.Spell) && (caster.IsEmpty() || ReadyMs(member, info) < offer.ReadyMs))
                    {
                        caster = member->GetGUID();
                        offer.ReadyMs = ReadyMs(member, info);
                        offer.LastsMs = uint32(std::max(0, info->GetMaxDuration()));
                    }
            if (!caster.IsEmpty() && walkMs + BotPassageRules::CONCEAL_RESERVE_MS > offer.LastsMs)
                cover = BotPassageRules::CoverFrom(active.Of.Way, ReachesOf(tank, passed), SpeedOf(members), offer.LastsMs);
            offer.WalkMs = WalkMs(members, active.Of, cover);
        }
        else if (row.Kind == Means::Hold && held && !offer.Tried)
        {
            if (std::optional<BotHoldOrders::Choice> const choice = BotHoldOrders::Choose(controller, run, held, walkMs + HOLD_RESERVE_MS,
                BotPassageRules::TAKES_MS, { tank->GetGUID() }, now))
                caster = choice->Member;
        }
        offer.Caster = !caster.IsEmpty();
        char const* const miss = BotPassageRules::MissOf(offer);
        answers += Trinity::StringFormat("{}{}:{}", answers.empty() ? "" : " ", BotPassageRules::MeansName(row.Kind), *miss ? miss : "ok");
        offers.push_back(offer);
        casters.push_back(caster);
        covers.push_back(cover);
    }
    std::size_t const pick = BotPassageRules::PickMeans(offers);
    bool const found = pick < offers.size();
    active.Means = pick;
    active.Caster = found ? casters[pick] : ObjectGuid::Empty;
    active.Held = ObjectGuid::Empty;
    active.Cast = active.Turned = false;
    active.From = found ? covers[pick] : 0;
    active.Nears = false;
    Player const* const caster = active.Caster.IsEmpty() ? nullptr : ObjectAccessor::GetPlayer(tank->GetMap(), active.Caster);
    Row("means", caster ? caster : tank, run, active.Of).Str("means", found ? BotPassageRules::MeansName(offers[pick].Kind) : "pull").Str("offers", answers)
        .UInt("walk_ms", walkMs).UInt("from", active.From).UInt("ready_ms", found ? offers[pick].ReadyMs : 0).UInt("lasts_ms", found ? offers[pick].LastsMs : 0)
        .UInt("passed", passed.size()).Emit();
    return found;
}

void BotPassageOrders::Advance(BotInstanceController& controller, Player* tank, Run& run, Party& party, uint32 now)
{
    Active& active = party.Now;
    std::vector<Creature*> const passed = PassedOf(tank->GetMap(), active.Of);
    if (active.Means >= active.Of.Means.size())
        return End(controller, tank, run, party, Result::NoMeans, now);
    MeansRow const& means = active.Of.Means[active.Means];
    std::vector<Player*> const members = MembersOf(tank);
    Player* const caster = active.Caster.IsEmpty() ? nullptr : ObjectAccessor::GetPlayer(tank->GetMap(), active.Caster);
    float const wayYd = BotPassageRules::LengthOf(active.Of.Way);

    BotPassageRules::Reading reading;
    reading.At = active.At;
    reading.With = means.Kind;
    reading.StepMs = getMSTimeDiff(active.StepMs, now);
    reading.WalkMs = WalkMs(members, active.Of, active.At == Step::Gather ? 0 : active.From);
    reading.Awake = std::any_of(passed.begin(), passed.end(), [](Creature const* creature) { return creature->IsInCombat(); });
    reading.Members = uint32(active.Members.size());
    bool concealed = true;
    uint32 seen = 0;
    for (Player* const member : members)
    {
        auto const walk = active.Members.find(member->GetGUID());
        if (walk == active.Members.end())
            continue;
        ++seen;
        reading.Fights = reading.Fights || member->IsInCombat();
        reading.Dead = reading.Dead || !member->IsAlive();
        concealed = concealed && Concealed(member);
        for (Creature const* const creature : passed)
            if (float const yd = member->GetExactDist2d(creature); walk->second.NearestYd < 0.0f || yd < walk->second.NearestYd)
                walk->second.NearestYd = yd;
        if (active.At != Step::Walk)
        {
            float const spotYd = member->GetExactDist2d(walk->second.SpotX, walk->second.SpotY);
            if (walk->second.SpotYd < 0.0f || spotYd < walk->second.SpotYd - NEARER_YD)
            {
                walk->second.SpotYd = spotYd;
                walk->second.StillMs = std::max<uint32>(1, now);
            }
            Point const& at = active.Of.Way[active.Nears ? active.From : 0];
            bool const stood = std::exchange(walk->second.Stands,
                BotPassageRules::StandsAt(spotYd, member->GetExactDist2d(at.X, at.Y), getMSTimeDiff(walk->second.StillMs, now)));
            if (walk->second.Stands && !stood && spotYd > AT_SPOT_YD)
                Row("near", member, run, active.Of).Real("spot_yd", spotYd).UInt("ms", getMSTimeDiff(active.StepMs, now)).Emit();
        }
        bool const placed = active.At == Step::Walk
            ? wayYd - BotPassageRules::ProgressOf(active.Of.Way, walk->second.Next, member->GetPositionX(), member->GetPositionY()) <= BotPassageRules::ARRIVED_YD
                && walk->second.Next + 1 == active.Of.Way.size() && !member->HasUnitState(UNIT_STATE_JUMPING)
            : walk->second.Stands;
        reading.Placed += placed ? 1 : 0;
    }
    // A member that left the map or the group walks no more with the party.
    reading.Dead = reading.Dead || seen < reading.Members;

    if (active.At == Step::Gather)
    {
        std::vector<Position> way;
        for (Point const& point : active.Of.Way)
            way.emplace_back(point.X, point.Y, point.Z);
        reading.Hazard = !active.Nears && !BotShelterOrders::CalmHolds(tank, way, reading.WalkMs + (means.Kind == Means::Walk ? 0 : BotPassageRules::TAKE_NEEDS_MS));
        if (reading.Hazard)
            active.HazardMs += getMSTimeDiff(active.TickMs ? active.TickMs : active.StepMs, now);
        active.TickMs = now;
        reading.HazardMs = active.HazardMs;
        if (reading.Hazard && !active.HazardWaits)
            Row("hazard", tank, run, active.Of).UInt("ms", getMSTimeDiff(active.SinceMs, now)).UInt("walk_ms", reading.WalkMs).Emit();
        active.HazardWaits = active.HazardWaits || reading.Hazard;
        if (reading.Hazard || reading.Placed < reading.Members)
            active.PlacedMs = 0;
        else if (!active.PlacedMs)
            active.PlacedMs = std::max<uint32>(1, now);
        if (active.PlacedMs && means.Kind == Means::Conceal)
            for (Player* const member : members)
                if (auto const [spell, leftMs] = HurtOf(member); BotPassageRules::WaitsForHurt(leftMs, getMSTimeDiff(active.PlacedMs, now)))
                {
                    reading.Unsettled = true;
                    if (!active.Settles)
                        Row("settle", member, run, active.Of).UInt("spell", spell).UInt("left_ms", leftMs).UInt("ms", getMSTimeDiff(active.SinceMs, now)).Emit();
                    active.Settles = true;
                }
    }

    if (active.At != Step::Gather && means.Kind == Means::Conceal)
    {
        reading.Taken = active.Cast && concealed;
        reading.Exposed = !caster || !caster->HasAura(means.Spell);
        if (active.At == Step::Walk && reading.Exposed)
        {
            std::vector<BotPassageRules::Passed> awake;
            for (Creature* const creature : passed)
                awake.push_back({ creature->GetPositionX(), creature->GetPositionY(), AggroRadius(creature, tank) });
            reading.Exposed = BotPassageRules::WalksExposed(true, BotPassageRules::WayClear(active.Of.Way, awake));
        }
    }
    else if (active.At != Step::Gather && means.Kind == Means::Hold)
    {
        Creature const* const held = active.Held.IsEmpty() ? nullptr : tank->GetMap()->GetCreature(active.Held);
        uint32 const needMs = active.At == Step::Take ? reading.WalkMs + HOLD_RESERVE_MS : 0;
        BotHoldRules::Stand const stand = held ? BotHoldOrders::StandOf(controller, run, held, needMs) : BotHoldRules::Stand::Over;
        reading.Taken = stand == BotHoldRules::Stand::Held;
        reading.Exposed = stand == BotHoldRules::Stand::Over;
        // The member's control failed: the next means is tried from here.
        if (active.At == Step::Take && active.Cast && reading.Exposed)
            reading.StepMs = std::numeric_limits<uint32>::max();
    }

    Result const result = BotPassageRules::Judge(reading);
    if (result == Result::Going)
        return;
    if (result == Result::Next && active.At == Step::Gather && active.From && !active.Nears)
    {
        // Everybody is at the start and the calm holds the walk: on to where the means takes effect.
        active.Nears = true;
        active.StepMs = now;
        active.PlacedMs = 0;
        active.HazardMs = 0;
        Place(active, active.From);
        Row("step", tank, run, active.Of).Str("step", "near").UInt("from", active.From).UInt("ms", getMSTimeDiff(active.SinceMs, now)).Emit();
        return;
    }
    if (result == Result::Next)
    {
        if (active.At == Step::Gather)
            for (auto& [guid, walk] : active.Members)
                walk.Next = active.From + 1;
        active.At = active.At == Step::Gather ? Step::Take : Step::Walk;
        active.StepMs = now;
        if (active.At == Step::Take && means.Kind == Means::Hold)
            for (Creature* const creature : passed)
                if (creature->GetSpawnId() == means.HoldSpawn)
                    if (std::optional<BotHoldOrders::Choice> const choice = BotHoldOrders::Choose(controller, run, creature,
                        reading.WalkMs + HOLD_RESERVE_MS, BotPassageRules::TAKES_MS, { tank->GetGUID() }, now))
                    {
                        active.Held = creature->GetGUID();
                        active.Caster = choice->Member;
                        BotHoldOrders::Issue(controller, run, *choice, creature, reading.WalkMs + HOLD_RESERVE_MS, BotPassageRules::TAKES_MS,
                            creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), "passage", now);
                    }
        active.Cast = active.Cast || means.Kind == Means::Hold;
        Row("step", tank, run, active.Of).Str("step", BotPassageRules::StepName(active.At)).Str("means", BotPassageRules::MeansName(means.Kind))
            .UInt("members", reading.Members).UInt("ms", getMSTimeDiff(active.SinceMs, now)).UInt("walk_ms", reading.WalkMs).Real("way_yd", wayYd)
            .UInt("placed_ms", active.PlacedMs ? getMSTimeDiff(active.PlacedMs, now) : 0).UInt("hazard_ms", active.HazardMs).Emit();
        return;
    }
    // The means did not take effect and nothing woke: the next one is tried from the start point.
    if (active.At == Step::Take && result == Result::TooLong)
    {
        active.Tried.insert(active.Means);
        if (Choose(controller, tank, run, party, now))
        {
            active.At = Step::Gather;
            active.StepMs = now;
            active.PlacedMs = 0;
            active.HazardMs = active.TickMs = 0;
            for (auto& [guid, walk] : active.Members)
                walk.Next = 1;
            Place(active, 0);
            return;
        }
    }
    End(controller, tank, run, party, result, now);
}

char const* BotPassageOrders::GivePull(BotInstanceController& controller, Player* tank, Run& run, Passage const& passage, Result result)
{
    if (!BotPassageRules::BecomesPull(result, OnPull(run, passage)))
        return "";
    // The pack stands on the only way: it becomes a pull of the run before the one the passage led to. One that waits for a boss it is carried into
    // waits no more, or the party would stand before it for good.
    std::vector<Creature*> const passed = PassedOf(tank->GetMap(), passage);
    if (std::any_of(passed.begin(), passed.end(), [&run](Creature const* creature) { return BotCarryOrders::Waits(run, creature); }))
        BotCarryOrders::EndsFor(run, tank, passed, "passage_failed");
    Creature* target = nullptr;
    if (run.PullRoute.Route)
        for (BotDungeonRoute::Pull const& of : run.PullRoute.Route->Pulls)
            if (!of.Added && of.Number == passage.BeforePull)
                for (uint64 const spawn : of.Spawns)
                {
                    auto const range = tank->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawn);
                    for (auto it = range.first; it != range.second && !target; ++it)
                        if (it->second && it->second->IsInWorld() && it->second->IsAlive())
                            target = it->second;
                }
    uint32 taken = 0;
    bool fits = false;
    char const* why = "";
    BotForcesOrders::WayTake const take = BotForcesOrders::TakeWay(controller, run, tank, passed, target, false, taken, fits, why);
    return take == BotForcesOrders::WayTake::Refused ? why : "taken";
}

void BotPassageOrders::End(BotInstanceController& controller, Player* tank, Run& run, Party& party, Result result, uint32 now)
{
    ReleaseSummons(tank->GetMap(), party.Now);
    Active const active = std::move(party.Now);
    party.Now = Active();
    party.Walks = false;
    party.Due = 0;
    party.HeldSinceMs = 0;
    if (active.Means < active.Of.Means.size() && active.Of.Means[active.Means].Kind == Means::Conceal && active.Cast)
    {
        party.Concealer = active.Caster;
        party.ConcealSpell = active.Of.Means[active.Means].Spell;
    }
    std::vector<Creature*> const passed = PassedOf(tank->GetMap(), active.Of);
    if (BotPassageRules::EndsForGood(result, active.At, std::any_of(passed.begin(), passed.end(), [](Creature const* creature) { return creature->IsInCombat(); })))
        party.Over.insert(active.Of.Id);
    char const* const pull = GivePull(controller, tank, run, active.Of, result);
    char const* const means = active.Means < active.Of.Means.size() ? BotPassageRules::MeansName(active.Of.Means[active.Means].Kind) : "pull";
    BotOrder::Board& board = controller.OrderBoard();
    for (auto const& [guid, walk] : active.Members)
    {
        Player const* const member = ObjectAccessor::GetPlayer(tank->GetMap(), guid);
        if (Order* const order = board.Find(walk.OrderId); order && BotOrder::IsOpen(order->State))
        {
            order->Passage.Means = means;
            order->Passage.NearestYd = walk.NearestYd;
            board.SetState(*order, result == Result::Passed ? OrderState::Landed : OrderState::Missed,
                result == Result::Passed ? Reason::None : result == Result::TooLong ? Reason::Deadline : result == Result::Died ? Reason::Dead : Reason::NoOutcome, now);
        }
        if (member)
        {
            BotSteer::Forget(guid);
            Row("member", member, run, active.Of).Str("result", BotPassageRules::ResultName(result)).Str("means", means)
                .Str("step", BotPassageRules::StepName(active.At)).Bool("caster", guid == active.Caster).Real("nearest_yd", walk.NearestYd)
                .Real("progress_yd", BotPassageRules::ProgressOf(active.Of.Way, walk.Next, member->GetPositionX(), member->GetPositionY()))
                .Bool("concealed", Concealed(member)).Bool("in_combat", member->IsInCombat()).Real("health_pct", member->GetHealthPct()).Emit();
        }
    }
    uint32 awake = 0;
    for (Creature const* const creature : passed)
        awake += creature->IsInCombat() ? 1 : 0;
    Row("result", tank, run, active.Of).Str("result", BotPassageRules::ResultName(result)).Str("means", means)
        .Str("step", BotPassageRules::StepName(active.At)).UInt("ms", getMSTimeDiff(active.SinceMs, now)).UInt("step_ms", getMSTimeDiff(active.StepMs, now))
        .UInt("passed", passed.size()).UInt("awake", awake).Real("way_yd", BotPassageRules::LengthOf(active.Of.Way)).Str("pull", pull).Emit();
    BotOrder::EmitChanges(board, tank->GetMap());
}

void BotPassageOrders::Uncover(Player* tank, Run const& run, Party& party)
{
    if (!party.ConcealSpell)
        return;
    Player* const concealer = ObjectAccessor::GetPlayer(tank->GetMap(), party.Concealer);
    bool const covers = concealer && concealer->HasAura(party.ConcealSpell);
    std::vector<Player*> const members = MembersOf(tank);
    bool const fights = std::any_of(members.begin(), members.end(), [](Player const* member) { return member->IsInCombat(); });
    if (covers && !BotPassageRules::EndsConcealment(!party.Walks, fights))
        return;
    if (covers)
    {
        BotEvent ev = RunRow("passage", "uncover", concealer, run.Group, run.InstanceId);
        ev.UInt("spell", party.ConcealSpell).UInt("concealed", uint32(std::count_if(members.begin(), members.end(), [](Player const* member) { return Concealed(member); })))
            .Bool("tank_concealed", Concealed(tank)).Emit();
        concealer->RemoveAurasDueToSpell(party.ConcealSpell);
    }
    party.Concealer = ObjectGuid::Empty;
    party.ConcealSpell = 0;
}

bool BotPassageOrders::Underway(BotInstanceController& controller, Run const& run)
{
    auto const& parties = controller.PassageState().Parties;
    auto const party = parties.find(run.Group);
    return party != parties.end() && party->second.Walks && (party->second.Now.Nears || party->second.Now.At != Step::Gather);
}

bool BotPassageOrders::PassedBefore(BotInstanceController& controller, Player const* bot, Run const& run, float x, float y)
{
    auto const& parties = controller.PassageState().Parties;
    auto const party = parties.find(run.Group);
    if (party == parties.end() || party->second.Over.empty())
        return false;
    for (Passage const& passage : PassagesOf(run))
        if (party->second.Over.count(passage.Id) && BotPassageRules::LiesBehind(passage.Way, bot->GetPositionX(), bot->GetPositionY(), x, y))
            if (std::vector<Creature*> const passed = PassedOf(bot->GetMap(), passage); std::any_of(passed.begin(), passed.end(),
                [](Creature const* creature) { return !creature->IsInCombat(); }))
                return true;
    return false;
}

bool BotPassageOrders::HoldsBot(Player const* bot)
{
    if (!bot || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    for (auto const& [group, party] : controller->PassageState().Parties)
        if (party.Walks && party.Now.Members.count(bot->GetGUID()))
            return true;
    return false;
}

bool BotPassageOrders::CastUncovers(Player const* bot)
{
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    for (auto const& [group, party] : controller->PassageState().Parties)
        if (party.Walks && party.Now.At != Step::Gather && party.Now.Members.count(bot->GetGUID()))
            return party.Now.Means < party.Now.Of.Means.size() && party.Now.Of.Means[party.Now.Means].Kind == Means::Conceal;
    return false;
}

void BotPassageOrders::QuietSummons(Player* bot, Active& active)
{
    std::vector<Totem*> dismissed;
    for (Unit* const summon : bot->m_Controlled)
    {
        Creature* const creature = summon ? summon->ToCreature() : nullptr;
        if (!creature || !creature->IsInWorld() || !creature->IsAlive())
            continue;
        if (creature->IsTotem())
        {
            Totem* const totem = static_cast<Totem*>(creature);
            SpellInfo const* const info = totem->GetTotemType() == TOTEM_ACTIVE ? sSpellMgr->GetSpellInfo(totem->GetSpell(), DIFFICULTY_NONE) : nullptr;
            if (!info || info->IsPositive())
                continue;
            std::vector<Creature*> const passed = PassedOf(bot->GetMap(), active.Of);
            if (std::any_of(passed.begin(), passed.end(), [&](Creature const* of) { return totem->GetDistance(of) <= info->GetMaxRange(false); }))
                dismissed.push_back(totem);
            continue;
        }
        if (!creature->HasReactState(REACT_PASSIVE))
        {
            active.Summons.emplace(creature->GetGUID(), creature->GetReactState());
            creature->SetReactState(REACT_PASSIVE);
        }
        if (creature->GetVictim())
            creature->AttackStop();
    }
    for (Totem* const totem : dismissed)
        totem->UnSummon();
}

void BotPassageOrders::ReleaseSummons(Map* map, Active& active)
{
    for (auto const& [guid, state] : active.Summons)
        if (Creature* const creature = guid.IsPet() ? static_cast<Creature*>(map->GetPet(guid)) : map->GetCreature(guid); creature && creature->IsAlive())
            creature->SetReactState(state);
    active.Summons.clear();
}

/// The concealing member turns the creatures away from the way as soon as the spell reaches the guide's point.
void BotPassageOrders::Turn(Player* bot, Run const& run, Active& active, uint32 now)
{
    MeansRow const& means = active.Of.Means[active.Means];
    if (!means.TurnSpell || active.Turned || bot->GetGUID() != active.Caster || !bot->HasSpell(means.TurnSpell))
        return;
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(means.TurnSpell, DIFFICULTY_NONE);
    if (!info || !bot->GetSpellHistory()->IsReady(info) || bot->GetSpellHistory()->HasGlobalCooldown(info)
        || bot->GetExactDist(means.Turn.X, means.Turn.Y, means.Turn.Z) > info->GetMaxRange(false, bot) - TURN_MARGIN_YD
        || !bot->IsWithinLOS(means.Turn.X, means.Turn.Y, means.Turn.Z + 1.0f))
        return;
    SpellCastResult const result = bot->CastSpell(Position(means.Turn.X, means.Turn.Y, means.Turn.Z), means.TurnSpell);
    active.Turned = result == SPELL_CAST_OK;
    Row("turn", bot, run, active.Of).UInt("spell", means.TurnSpell).UInt("result", uint32(result)).UInt("ms", getMSTimeDiff(active.StepMs, now)).Emit();
}

bool BotPassageOrders::Execute(BotInstanceController& controller, Player* bot, Run const& run, uint32 now, bool movementOverridden)
{
    auto const of = controller.PassageState().Parties.find(run.Group);
    if (of == controller.PassageState().Parties.end() || !of->second.Walks)
        return false;
    Active& active = of->second.Now;
    auto const own = active.Members.find(bot->GetGUID());
    if (own == active.Members.end() || active.Means >= active.Of.Means.size())
        return false;
    MemberWalk& walk = own->second;
    // The member that holds a creature is walked and cast by the hold lane.
    if (BotHoldOrders::HoldsBot(bot))
        return false;
    if (movementOverridden || bot->HasUnitState(UNIT_STATE_LOST_CONTROL | UNIT_STATE_JUMPING))
        return true;
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
        ai->ClaimMove(MoveOwner::Run, "passage", getMSTime() + CLAIM_MS);
    if (bot->IsMounted())
        bot->Dismount();
    if (bot->GetVictim())
        bot->AttackStop();
    QuietSummons(bot, active);
    auto const stand = [bot]
    {
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != IDLE_MOTION_TYPE)
            bot->GetMotionMaster()->MoveIdle();
        if (bot->isMoving())
            bot->StopMoving();
    };

    std::vector<Point> const& way = active.Of.Way;
    if (active.At != Step::Walk)
    {
        // From the start to where the means takes effect: point by point along the way.
        if (active.Nears && walk.Next < active.From)
            walk.Next = BotPassageRules::NextOf(way, walk.Next, bot->GetPositionX(), bot->GetPositionY());
        if (active.Nears && walk.Next < active.From)
        {
            BotSteer::MoveTo(bot, way[walk.Next].X, way[walk.Next].Y, way[walk.Next].Z, "passage");
            return true;
        }
        if (!walk.Stands && bot->GetExactDist2d(walk.SpotX, walk.SpotY) > AT_SPOT_YD)
        {
            BotSteer::MoveTo(bot, walk.SpotX, walk.SpotY, way[active.Nears ? active.From : 0].Z, "passage");
            return true;
        }
        stand();
        MeansRow const& means = active.Of.Means[active.Means];
        if (active.At != Step::Take || means.Kind != Means::Conceal || bot->GetGUID() != active.Caster || active.Cast
            || (active.TryMs && getMSTimeDiff(active.TryMs, now) < TRY_MS))
            return true;
        active.TryMs = std::max<uint32>(1, now);
        // The rogue's shroud covers the others, its own stealth covers itself.
        if (!Concealed(bot) && bot->HasSpell(SPELL_STEALTH))
        {
            SpellInfo const* const stealth = sSpellMgr->GetSpellInfo(SPELL_STEALTH, DIFFICULTY_NONE);
            if (stealth && bot->GetSpellHistory()->IsReady(stealth) && !bot->GetSpellHistory()->HasGlobalCooldown(stealth))
                bot->CastSpell(bot, SPELL_STEALTH);
            return true;
        }
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(means.Spell, DIFFICULTY_NONE);
        if (!info || !bot->GetSpellHistory()->IsReady(info) || bot->GetSpellHistory()->HasGlobalCooldown(info))
            return true;
        SpellCastResult const result = bot->CastSpell(bot, means.Spell);
        active.Cast = result == SPELL_CAST_OK;
        Row("cast", bot, run, active.Of).UInt("spell", means.Spell).UInt("result", uint32(result)).UInt("ms", getMSTimeDiff(active.SinceMs, now)).Emit();
        return true;
    }

    Turn(bot, run, active, now);
    walk.Next = BotPassageRules::NextOf(way, walk.Next, bot->GetPositionX(), bot->GetPositionY());
    float const mine = BotPassageRules::ProgressOf(way, walk.Next, bot->GetPositionX(), bot->GetPositionY());
    float last = mine;
    for (auto const& [guid, other] : active.Members)
        if (Player const* const member = ObjectAccessor::GetPlayer(bot->GetMap(), guid); member && member->IsAlive())
            last = std::min(last, BotPassageRules::ProgressOf(way, other.Next, member->GetPositionX(), member->GetPositionY()));
    Point const& next = way[walk.Next];
    walk.Waits = BotPassageRules::WaitsForLast(mine, last);
    if (walk.Waits || bot->GetExactDist2d(next.X, next.Y) <= BotPassageRules::REACHED_YD)
    {
        stand();
        walk.SentTo = 0;
        return true;
    }
    if (next.Jump && walk.SentTo != walk.Next)
    {
        walk.SentTo = walk.Next;
        BotSteer::Forget(bot->GetGUID());
        float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), next.X, next.Y, next.Z + 2.0f, true, 10.0f);
        bot->GetMotionMaster()->MoveJump(EVENT_JUMP, Position(next.X, next.Y, ground > INVALID_HEIGHT ? ground : next.Z, bot->GetOrientation()),
            JUMP_SPEED, JUMP_RISE_YD);
        return true;
    }
    walk.SentTo = walk.Next;
    BotSteer::MoveTo(bot, next.X, next.Y, next.Z, "passage");
    return true;
}
