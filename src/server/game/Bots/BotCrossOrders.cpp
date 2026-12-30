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

#include "BotCrossOrders.h"
#include "BotGuideWalkOrders.h"
#include "BotTravelMgr.h"
#include "BotAI.h"
#include "BotCarryOrders.h"
#include "BotConfig.h"
#include "BotDungeonMgrInternal.h"
#include "BotGuideMgr.h"
#include "BotHealerReach.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotPrepOrders.h"
#include "BotSteer.h"
#include "BotWalkValidator.h"
#include "CombatManager.h"

namespace
{
    using BotCrossRules::Gap;
    using BotCrossRules::Point;
    using BotCrossRules::Walk;
    using BotOrder::CrossFields;
    using BotOrder::CrossStep;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    /// A link whose crossing the walk validator refused from inside its mouth, or whose mouth the walk gained no ground to, is
    /// neither crossed nor approached by that bot again for this long: its geometry does not change, and a shorter cooldown
    /// walked a follower round the mouths of a ledge's drop links, refused at each, without end.
    constexpr uint32 REFUSED_COOLDOWN_MS = 120000;
    /// How often a bot in a mouth asks the pathfinder again (the march asks every tick, and a path is not free), one outside
    /// every mouth looks for one, and a held approach is checked for still being the way.
    constexpr uint32 REPROBE_MS = 1000;
    constexpr uint32 APPROACH_PROBE_MS = 2000;
    constexpr uint32 Z_SAMPLE_MS = 1000;
    /// How often a hop's point move is emitted again, and a refused use tried again.
    constexpr uint32 REEMIT_MS = 250;
    constexpr uint32 USE_RETRY_MS = 1000;
    /// A member that leaves a use link to its tank says so at most this often.
    constexpr uint32 TANK_WAIT_ROW_MS = 5000;
    /// The farthest a member's own point in a mouth lies from the mouth's coordinate.
    constexpr float APPROACH_SPREAD_YD = 2.5f;
    /// The wider corridor search of a walk cut at the polygon cap (`PathGenerator::SearchLongPath`).
    constexpr uint32 LONG_SEARCH_NODES = 8192;
    constexpr uint32 LONG_SEARCH_POLYS = 2048;
    /// A flood of one navmesh island visits at most this many polygons, and an instance's islands are flooded again after this.
    constexpr uint32 ISLAND_POLYS = 32768;
    constexpr uint32 ISLAND_TTL_MS = 60000;

    /// A millisecond stamp that is never 0 (0: no clock).
    uint32 Stamp(uint32 now) { return now ? now : 1; }

    Point At(WorldObject const* object) { return { object->GetPositionX(), object->GetPositionY(), object->GetPositionZ() }; }
    G3D::Vector3 Vec(Point const& point) { return G3D::Vector3(point.X, point.Y, point.Z); }
    float Yd(WorldObject const* object, Point const& point) { return object->GetExactDist(point.X, point.Y, point.Z); }
    bool Asks(char const* asker, std::string_view name) { return asker && name == asker; }

    /// The pathfinder's answer for the walk from \a from to \a to.
    Walk WalkOf(PathGenerator& path, Point const& from, Point const& to)
    {
        Walk walk;
        walk.Built = path.CalculatePath(from.X, from.Y, from.Z, to.X, to.Y, to.Z);
        PathType const type = path.GetPathType();
        walk.Normal = type == PATHFIND_NORMAL;
        walk.Incomplete = type & PATHFIND_INCOMPLETE;
        walk.NoPath = type & PATHFIND_NOPATH;
        walk.FarFromPoly = type & PATHFIND_FARFROMPOLY;
        walk.FarStart = type & PATHFIND_FARFROMPOLY_START;
        walk.NotUsingPath = type & PATHFIND_NOT_USING_PATH;
        walk.OnePolygon = path.GetPolyLength() <= 1;
        walk.Capped = path.GetPolyLength() >= MAX_PATH_LENGTH;
        G3D::Vector3 const& end = path.GetActualEndPosition();
        walk.End = { end.x, end.y, end.z };
        return walk;
    }

    uint32 CooldownMs() { return uint32(std::max(0, sBotConfig->Travel.NavLink.CooldownSeconds)) * 1000; }
    bool Cooling(std::map<uint32, uint32> const& cooldowns, uint32 link, uint32 now)
    {
        auto const it = cooldowns.find(link);
        return it != cooldowns.end() && now < it->second;
    }

    char const* UseTypeName(uint8 useType) { return useType == 1 ? "gameobject" : "creature"; }

    /// A row of an approach's life.
    BotEvent ApproachRow(Player const* bot, uint32 link, char const* result)
    {
        BotEvent row("Travel", "navlink", "approach");
        row.Bot(bot).Str("via", "dungeon").UInt("link", link).Str("result", result);
        return row;
    }

    /// The row of a hop's end.
    BotEvent HopRow(Player const* bot, Order const& order, char const* result)
    {
        CrossFields const& hop = order.Cross;
        BotEvent row("Travel", "navlink", "cross");
        row.Bot(bot).Str("via", "dungeon").UInt("link", hop.LinkId).Str("kind", hop.LinkKind).Str("result", result)
            .Str("reason", hop.Asker).Real("from_x", hop.FromX).Real("from_y", hop.FromY).Real("from_z", hop.FromZ)
            .Real("far_x", hop.FarX).Real("far_y", hop.FarY).Real("far_z", hop.FarZ);
        if (hop.UseType)
            row.Str("use_type", UseTypeName(hop.UseType)).UInt("use_entry", order.TargetEntry).UInt("gossip_menu", hop.GossipMenu)
                .UInt("gossip_option", hop.GossipOption).Bool("used", hop.Used).Str("use_summary", hop.LastSummary)
                .Str("use_fail", hop.LastFail);
        return row;
    }

    /// Emits the hop's straight point move, which ends before a closed door it would cross.
    void MoveHop(Player* bot, float x, float y, float z)
    {
        if (BotDoorRows::CutBotPoint(bot, x, y, z, "dungeon_nav_link") != 2)
            if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_nav_link"))
                bot->GetMotionMaster()->MovePoint(0, x, y, z, false);
    }
}

std::atomic<std::size_t> BotCrossOrders::HopsLive{ 0 };
std::atomic<std::size_t> BotCrossOrders::ApproachesLive{ 0 };

BotCrossOrders::Member::Member() : Hop(HopsLive), Approach(ApproachesLive) { }

// ---- the lane's state and orders --------------------------------------------------------------------------------------

Order* BotCrossOrders::OrderOf(BotOrder::Board& board, OpenOrder& slot)
{
    Order* const order = slot ? board.Find(slot.Id()) : nullptr;
    if (order && BotOrder::IsOpen(order->State))
        return order;
    slot.Set(0);
    return nullptr;
}

void BotCrossOrders::Close(BotOrder::Board& board, OpenOrder& slot, OrderState state, Reason why, uint32 now)
{
    if (Order* const order = OrderOf(board, slot))
        board.SetState(*order, state, why, now);
    slot.Set(0);
}

void BotCrossOrders::Give(BotOrder::Board& board, OpenOrder& slot, Order&& order, uint32 now)
{
    Order& issued = board.Issue(std::move(order), now);
    board.SetState(issued, OrderState::Accepted, Reason::None, now);
    slot.Set(issued.Id);
}

void BotCrossOrders::Forget(BotInstanceController& controller, ObjectGuid bot)
{
    std::map<ObjectGuid, Member>& members = controller.CrossState().Members;
    auto const it = members.find(bot);
    if (it == members.end())
        return;
    uint32 const now = getMSTime();
    Close(controller.OrderBoard(), it->second.Hop, OrderState::Cancelled, Reason::WindowClosed, now);
    Close(controller.OrderBoard(), it->second.Approach, OrderState::Cancelled, Reason::WindowClosed, now);
    members.erase(it);
}

BotCrossOrders::Member BotCrossOrders::Take(BotInstanceController& controller, ObjectGuid bot)
{
    std::map<ObjectGuid, Member>& members = controller.CrossState().Members;
    auto const it = members.find(bot);
    if (it == members.end())
        return Member();
    uint32 const now = getMSTime();
    Close(controller.OrderBoard(), it->second.Hop, OrderState::Cancelled, Reason::WindowClosed, now);
    Close(controller.OrderBoard(), it->second.Approach, OrderState::Cancelled, Reason::WindowClosed, now);
    Member taken = std::move(it->second);
    members.erase(it);
    return taken;
}

void BotCrossOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller.OrderBoard();
    State& state = controller.CrossState();
    std::vector<ObjectGuid> gone;
    for (auto const& [guid, member] : state.Members)
        if (!controller.HasMember(guid))
            gone.push_back(guid);
    for (ObjectGuid const& guid : gone)
        Forget(controller, guid);
    for (Order& order : board.Of(OrderKind::Cross))
    {
        if (!BotOrder::IsOpen(order.State))
            continue;
        auto const it = state.Members.find(order.Bot);
        if (it == state.Members.end() || (it->second.Hop.Id() != order.Id && it->second.Approach.Id() != order.Id))
            board.SetState(order, OrderState::Cancelled, Reason::WindowClosed, now);
    }
    // Nothing reads a closed crossing order: its row is written from the change below.
    board.EraseIf([](Order const& order) { return order.Kind == OrderKind::Cross && !BotOrder::IsOpen(order.State); });
    BotOrder::EmitChanges(board, map);
}

// ---- what the other lanes ask -----------------------------------------------------------------------------------------

bool BotCrossOrders::IsCrossing(Player const* bot)
{
    // A bot's hop is given and ended on its own map's thread, so that thread reads no stale zero for it.
    if (!bot || !HopsLive.load(std::memory_order_relaxed))
        return false;
    BotRunRef const ref = BotRunRef::OfBot(bot->GetGUID());
    if (!ref.Member())
        return false;
    std::map<ObjectGuid, Member> const& members = ref.Controller()->CrossState().Members;
    auto const it = members.find(bot->GetGUID());
    return it != members.end() && it->second.Hop;
}

uint32 BotCrossOrders::TankUses(BotInstanceController& controller, Run const& run)
{
    std::map<ObjectGuid, Member>& members = controller.CrossState().Members;
    auto const it = members.find(run.Tank);
    if (it == members.end())
        return 0;
    Order const* const hop = OrderOf(controller.OrderBoard(), it->second.Hop);
    return hop && hop->Cross.UseType && hop->Cross.Used ? hop->Cross.LinkId : 0;
}

bool BotCrossOrders::TankComesTo(BotInstanceController& controller, Run const& run, Point const& at)
{
    std::map<ObjectGuid, Member>& members = controller.CrossState().Members;
    auto const it = members.find(run.Tank);
    if (it == members.end())
        return false;
    for (OpenOrder* const open : { &it->second.Hop, &it->second.Approach })
        if (Order const* const order = OrderOf(controller.OrderBoard(), *open); order && order->Cross.UseType
            && Gap(at, { order->Cross.FarX, order->Cross.FarY, order->Cross.FarZ }) <= BotCrossRules::FAR_MOUTH_YD)
            return true;
    return false;
}

bool BotCrossOrders::TankUsesLink(Player const* member)
{
    if (!member || !HopsLive.load(std::memory_order_relaxed))
        return false;
    BotRunRef const ref = BotRunRef::OfBot(member->GetGUID());
    return ref.Member() && ref && ref->Tank != member->GetGUID() && ref->MapId == member->GetMapId() && TankUses(*ref.Controller(), *ref) != 0;
}

bool BotCrossOrders::IsApproaching(Player const* bot)
{
    if (!bot || !ApproachesLive.load(std::memory_order_relaxed))
        return false;
    BotRunRef const ref = BotRunRef::OfBot(bot->GetGUID());
    if (!ref.Member())
        return false;
    std::map<ObjectGuid, Member> const& members = ref.Controller()->CrossState().Members;
    auto const it = members.find(bot->GetGUID());
    return it != members.end() && it->second.Approach;
}

float BotCrossOrders::YardsOverLink(Player const* member, Player const* other)
{
    if (!member || !other || !ApproachesLive.load(std::memory_order_relaxed))
        return -1.0f;
    BotRunRef const ref = BotRunRef::OfBot(member->GetGUID());
    if (!ref.Member())
        return -1.0f;
    std::map<ObjectGuid, Member>& members = ref.Controller()->CrossState().Members;
    auto const it = members.find(member->GetGUID());
    Order const* const held = it == members.end() ? nullptr : OrderOf(ref.Controller()->OrderBoard(), it->second.Approach);
    return !held ? -1.0f : member->GetExactDist(held->Cross.NearX, held->Cross.NearY, held->Cross.NearZ)
        + other->GetExactDist(held->Cross.FarX, held->Cross.FarY, held->Cross.FarZ);
}

bool BotCrossOrders::ApproachesMouthOf(Player const* member, Player const* other)
{
    if (!member || !other || !ApproachesLive.load(std::memory_order_relaxed))
        return false;
    BotRunRef const ref = BotRunRef::OfBot(member->GetGUID());
    if (!ref.Member())
        return false;
    std::map<ObjectGuid, Member>& members = ref.Controller()->CrossState().Members;
    auto const it = members.find(member->GetGUID());
    if (it == members.end())
        return false;
    Order const* const held = OrderOf(ref.Controller()->OrderBoard(), it->second.Approach);
    return held && other->GetExactDist(held->Cross.NearX, held->Cross.NearY, held->Cross.NearZ) <= held->Cross.Radius;
}

bool BotCrossOrders::IsAtLink(Player const* tank)
{
    if (IsCrossing(tank) || IsApproaching(tank))
        return true;
    std::shared_ptr<BotNavLinks::Links const> const links = BotNavLinks::Of(tank->GetMapId());
    for (Link const& link : *links)
        if (link.UseType && tank->GetExactDist(link.Ax, link.Ay, link.Az) <= link.Radius)
            return true;
    return false;
}

BotCrossOrders::UseLinkHint BotCrossOrders::FollowUseLink(Player const* member, Player const* anchor)
{
    UseLinkHint hint;
    if (!member || !anchor || !member->GetMap() || !member->GetMap()->IsDungeon())
        return hint;
    BotRunRef const ref = BotRunRef::OfBot(member->GetGUID());
    if (!ref || ref->MapId != member->GetMapId())
        return hint;
    State& state = ref.Controller()->CrossState();
    if (auto const it = state.Members.find(member->GetGUID()); it != state.Members.end())
        if (Order const* const held = OrderOf(ref.Controller()->OrderBoard(), it->second.Approach))
        {
            hint.What = UseLinkHint::Approach;
            hint.LinkId = held->Cross.LinkId;
            hint.Nx = held->Cross.NearX;
            hint.Ny = held->Cross.NearY;
            hint.Nz = held->Cross.NearZ;
            hint.Radius = held->Cross.Radius;
            return hint;
        }
    Party const* party = nullptr;
    if (auto const it = state.Parties.find(ref->Group); it != state.Parties.end())
        party = &it->second;
    uint32 const now = getMSTime();
    std::shared_ptr<BotNavLinks::Links const> const links = BotNavLinks::Of(member->GetMapId());
    for (Link const& link : *links)
    {
        if (!link.UseType)
            continue;
        switch (BotCrossRules::FollowOf(anchor->GetExactDist(link.Ax, link.Ay, link.Az) <= link.Radius,
            party && party->TankLinkMs && party->TankLinkId == link.Id, party ? getMSTimeDiff(party->TankLinkMs, now) : 0,
            std::hypot(member->GetPositionX() - link.Ax, member->GetPositionY() - link.Ay),
            std::hypot(member->GetPositionX() - link.Bx, member->GetPositionY() - link.By), member->GetExactDist2d(anchor)))
        {
            case BotCrossRules::Follow::None:
                continue;
            case BotCrossRules::Follow::InMouth:
                hint.What = UseLinkHint::InMouth;
                break;
            case BotCrossRules::Follow::Crossed:
                hint.What = UseLinkHint::Crossed;
                break;
        }
        hint.LinkId = link.Id;
        hint.Nx = link.Ax;
        hint.Ny = link.Ay;
        hint.Nz = link.Az;
        hint.Radius = link.Radius;
        return hint;
    }
    return hint;
}

bool BotCrossOrders::DropApproach(Player* bot, char const* why)
{
    if (!bot || !ApproachesLive.load(std::memory_order_relaxed))
        return false;
    BotRunRef const ref = BotRunRef::OfBot(bot->GetGUID());
    if (!ref.Member())
        return false;
    std::map<ObjectGuid, Member>& members = ref.Controller()->CrossState().Members;
    auto const it = members.find(bot->GetGUID());
    BotOrder::Board& board = ref.Controller()->OrderBoard();
    Order const* const held = it == members.end() ? nullptr : OrderOf(board, it->second.Approach);
    if (!held)
        return false;
    ApproachRow(bot, held->Cross.LinkId, "released").Str("why", why)
        .Real("to_mouth", bot->GetExactDist(held->Cross.NearX, held->Cross.NearY, held->Cross.NearZ))
        .Real("start_z", held->Cross.StartZ).Emit();
    Close(board, it->second.Approach, OrderState::Cancelled, Reason::NeedGone, getMSTime());
    return true;
}

bool BotCrossOrders::ReleaseChaseApproach(Player* bot, char const* why)
{
    if (!bot || !ApproachesLive.load(std::memory_order_relaxed))
        return false;
    BotRunRef const ref = BotRunRef::OfBot(bot->GetGUID());
    if (!ref.Member())
        return false;
    std::map<ObjectGuid, Member>& members = ref.Controller()->CrossState().Members;
    auto const it = members.find(bot->GetGUID());
    BotOrder::Board& board = ref.Controller()->OrderBoard();
    Order const* const held = it == members.end() ? nullptr : OrderOf(board, it->second.Approach);
    if (!held || held->Target.IsEmpty())
        return false;
    ApproachRow(bot, held->Cross.LinkId, "released").Str("why", why).Str("reason", "chase")
        .Real("to_mouth", bot->GetExactDist(held->Cross.NearX, held->Cross.NearY, held->Cross.NearZ))
        .UInt("target_guid", held->Target.GetCounter()).Emit();
    Close(board, it->second.Approach, OrderState::Cancelled, Reason::NeedGone, getMSTime());
    return true;
}

// ---- the chain of links -----------------------------------------------------------------------------------------------

bool BotCrossOrders::PlanChain(BotInstanceController& controller, Member const& member, Player* bot, BotNavLinks::Links const& links,
    Point const& to, uint32 now, Chain& chain)
{
    if (links.empty())
        return false;
    NavIslands& islands = controller.CrossState().Islands;
    if (!islands.BuiltMs || getMSTimeDiff(islands.BuiltMs, now) >= ISLAND_TTL_MS)
    {
        islands.ByPoly.clear();
        islands.Count = 0;
        islands.BuiltMs = Stamp(now);
    }

    PathGenerator gen(bot);
    // The island of a point: its polygon's, flooded the first time a polygon off every known island is asked for. A flood that
    // reaches a known island's polygon (a flood bounded by an unloaded tile, now loaded) takes that island's polygons over.
    auto const islandOf = [&](Point const& point) -> int32
    {
        uint64 const poly = gen.PolyOf(Vec(point));
        if (!poly)
            return -1;
        if (auto const it = islands.ByPoly.find(poly); it != islands.ByPoly.end())
            return int32(it->second);
        PathGenerator::IslandFlood const flood = gen.FloodIsland(Vec(point), ISLAND_POLYS);
        if (!flood.Ran)
            return -1;
        uint32 const island = islands.Count++;
        for (uint64 const p : flood.Polys)
            islands.ByPoly[p] = island;
        islands.ByPoly[poly] = island;
        return int32(island);
    };

    Point const from = At(bot);
    int32 const start = islandOf(from);
    int32 const goal = islandOf(to);
    if (start < 0 || goal < 0 || start == goal)
        return false;

    // Every crossing direction whose two mouths lie on two known islands.
    std::vector<BotCrossRules::Crossing> crossings;
    std::vector<Link const*> linkOf;
    for (Link const& link : links)
    {
        auto const add = [&](Point const& near, Point const& far)
        {
            int32 const nearIsland = islandOf(near);
            int32 const farIsland = islandOf(far);
            if (nearIsland < 0 || farIsland < 0 || nearIsland == farIsland)
                return;
            crossings.push_back({ near, far, nearIsland, farIsland, Cooling(member.Cooldowns, link.Id, now) });
            linkOf.push_back(&link);
        };
        add({ link.Ax, link.Ay, link.Az }, { link.Bx, link.By, link.Bz });
        if (link.Bidirectional && link.Kind != "drop")
            add({ link.Bx, link.By, link.Bz }, { link.Ax, link.Ay, link.Az });
    }

    float length = 0.0f;
    std::vector<std::size_t> const path = BotCrossRules::ShortestChain(crossings, start, goal, from, to, length);
    if (path.empty())
        return false;
    chain.First = { linkOf[path.front()], crossings[path.front()].Near, crossings[path.front()].Far };
    chain.Hops = path.size();
    chain.Trail.clear();
    for (std::size_t const c : path)
        chain.Trail += Trinity::StringFormat("{}{}", chain.Trail.empty() ? "" : ">", linkOf[c]->Id);
    chain.Trail += Trinity::StringFormat(" islands:{}>{} len:{:.0f}", start, goal, length);
    return true;
}

// ---- the walk to a near mouth -----------------------------------------------------------------------------------------

void BotCrossOrders::WalkToMouth(Player* bot, Point const& point)
{
    if (!BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_navlink_approach"))
        return;
    // The carry lane's way round a creature that waits for its carry boss (`BotCarryOrders`).
    float x = point.X, y = point.Y, z = point.Z;
    BotCarryOrders::WaypointRound(bot, point.X, point.Y, point.Z, x, y, z, "dungeon_navlink_approach");
    BotSteer::MoveTo(bot, x, y, z, "dungeon_navlink_approach");
}

bool BotCrossOrders::HoldApproach(BotInstanceController& controller, Member& member, Player* bot, Point const& to, char const* asker,
    ObjectGuid targetGuid, uint32 now)
{
    BotOrder::Board& board = controller.OrderBoard();
    Order& order = *OrderOf(board, member.Approach);
    CrossFields& a = order.Cross;
    char const* const reason = asker ? asker : "";
    bool const useLink = a.UseType != 0;
    Point const here = At(bot);
    Point const near{ a.NearX, a.NearY, a.NearZ };
    Point const far{ a.FarX, a.FarY, a.FarZ };
    float const toMouth = Yd(bot, near);
    bool const inMouth = toMouth <= a.Radius;
    BotCrossRules::HeldFor const held = BotCrossRules::HeldForOf(useLink, a.Chain, Asks(asker, "chase"), !order.Target.IsEmpty(),
        !targetGuid.IsEmpty(), order.Target == targetGuid, a.GoalX - to.X, a.GoalY - to.Y);

    // A use link's and a chain's approach is long: it is released when the link stopped being the way.
    if (held.Same && (useLink || a.Chain) && !inMouth)
    {
        char const* release = nullptr;
        if (!a.ZMs || getMSTimeDiff(a.ZMs, now) >= Z_SAMPLE_MS)
        {
            if (BotCrossRules::Fell(a.ZMs != 0, a.LastZ, here.Z))
                release = "z_change";
            a.LastZ = here.Z;
            a.ZMs = Stamp(now);
        }
        else if (!a.CheckMs || getMSTimeDiff(a.CheckMs, now) >= APPROACH_PROBE_MS)
        {
            a.CheckMs = Stamp(now);
            PathGenerator path(bot);
            Walk const own = WalkOf(path, here, to);
            switch (BotCrossRules::ReleaseOf(own, Gap(own.End, to), a.Chain, Gap(far, to), Gap(here, to)))
            {
                case BotCrossRules::Release::None:          break;
                case BotCrossRules::Release::OwnPathNormal: release = "own_path_normal"; break;
                case BotCrossRules::Release::OwnPathShort:  release = "own_path_short"; break;
                case BotCrossRules::Release::FarNoNearer:   release = "far_no_nearer"; break;
            }
        }
        if (release)
        {
            ApproachRow(bot, a.LinkId, "released").Str("why", release).Str("reason", reason).Real("to_mouth", toMouth)
                .Real("start_z", a.StartZ).Real("target_x", to.X).Real("target_y", to.Y).Real("target_z", to.Z).Emit();
            Close(board, member.Approach, OrderState::Cancelled, Reason::NeedGone, now);
            return false;
        }
    }

    // A walk that gains no ground is given up: the follow layer's stall and cut recovery take the bot.
    if (held.Same && !inMouth && !useLink)
    {
        uint32 const since = getMSTimeDiff(a.MouthGainMs, now);
        switch (BotCrossRules::ProgressOf(a.MouthGainMs != 0, toMouth, a.BestMouthYd, since))
        {
            case BotCrossRules::Progress::Gained:
                a.BestMouthYd = toMouth;
                a.MouthGainMs = Stamp(now);
                break;
            case BotCrossRules::Progress::Waits:
                break;
            case BotCrossRules::Progress::Stuck:
                ApproachRow(bot, a.LinkId, "released").Str("why", "no_progress").Str("reason", reason).Real("to_mouth", toMouth)
                    .UInt("stuck_ms", since).Real("x", here.X).Real("y", here.Y).Real("z", here.Z).Emit();
                member.Cooldowns[a.LinkId] = now + REFUSED_COOLDOWN_MS;
                Close(board, member.Approach, OrderState::Expired, Reason::Deadline, now);
                return false;
        }
    }

    if (held.Same && now < a.UntilMs && !inMouth)
    {
        if (DungeonMoveNeedsIssue(bot))
            WalkToMouth(bot, { a.PointX, a.PointY, a.PointZ });
        return true;
    }

    {
        BotEvent row = ApproachRow(bot, a.LinkId, inMouth ? "in_mouth" : !held.Same ? "target_changed" : "timed_out");
        row.Str("reason", reason).Real("to_mouth", toMouth);
        if (!order.Target.IsEmpty())
            row.UInt("target_guid", order.Target.GetCounter()).Real("target_moved", std::hypot(a.GoalX - to.X, a.GoalY - to.Y));
        row.Emit();
    }
    switch (BotCrossRules::AfterOf(held.ChaseChanged, a.Chain, inMouth, useLink))
    {
        case BotCrossRules::After::Open:
            break;
        case BotCrossRules::After::ProbeNow:
            member.ApproachProbeMs = 0;
            member.RunBackApproachMs = 0;
            break;
        case BotCrossRules::After::Cooldown:
            member.Cooldowns[a.LinkId] = now + CooldownMs();
            break;
    }
    if (inMouth)
        Close(board, member.Approach, OrderState::Landed, Reason::None, now);
    else if (!held.Same)
        Close(board, member.Approach, OrderState::Cancelled, Reason::TargetGone, now);
    else
        Close(board, member.Approach, OrderState::Expired, Reason::Deadline, now);
    return false;
}

BotCrossOrders::Choice BotCrossOrders::ChooseMouth(BotInstanceController& controller, Member const& member, Player* bot,
    BotNavLinks::Links const& links, Point const& to, BotCrossRules::OwnWalk const& own, bool chainAsk, uint32 now, Chain& chain)
{
    Point const here = At(bot);
    Choice choice;

    // A target on another navmesh island is reached over the chain of links that joins the two islands, whatever the
    // straight-line gain of its first crossing: Mor'zahi's Tomb floor to Sszorak crosses the west bridge into the venom hall and
    // the causeway, while the east bridge's far side walks the navmesh toward the target and ends in the entrance corridor. A
    // chase keeps the near-mouth rule below.
    bool const chained = chainAsk && PlanChain(controller, member, bot, links, to, now, chain);
    if (chained)
    {
        // The near mouth lies on the bot's own island, so a path that does not end in it is a walk cut at the polygon cap, walked
        // leg after leg when the wider corridor search reaches the mouth.
        PathGenerator path(bot);
        Walk const walk = WalkOf(path, here, chain.First.Near);
        bool reached = walk.Normal && Gap(walk.End, chain.First.Near) <= chain.First.Of->Radius;
        if (!reached)
        {
            reached = path.SearchLongPath(Vec(here), Vec(chain.First.Near), LONG_SEARCH_NODES, LONG_SEARCH_POLYS).Reached;
            choice.LongWalk = reached;
        }
        if (reached)
        {
            choice.To = chain.First;
            choice.FarGap = Gap(chain.First.Far, to);
        }
        else
            choice.UseRefusal = Trinity::StringFormat("chain:{}:near_mouth_unreached", chain.Trail);
    }

    auto const consider = [&](Link const& link, Point const& near, Point const& far)
    {
        bool const useLink = link.UseType != 0;
        if (!BotCrossRules::InApproachReach(Yd(bot, near), link.Radius, useLink)
            || !BotCrossRules::CappedAllows(own.Capped, useLink, Gap(far, to), own.Gap) || Cooling(member.Cooldowns, link.Id, now))
            return;
        ++choice.Considered;

        PathGenerator farPath(bot);
        Walk const farSide = WalkOf(farPath, far, to);
        if (farSide.NoPath || farSide.FarStart || farSide.NotUsingPath)
            return;
        float const farGap = Gap(farSide.End, to);
        if (!BotCrossRules::FarSideWins(farGap, own.Gap, choice.To.Of != nullptr, choice.FarGap))
        {
            if (useLink)
                choice.UseRefusal = Trinity::StringFormat("link{}:far_gap:{:.0f}>=own_gap:{:.0f}", link.Id, farGap, own.Gap);
            return;
        }

        // A use link's near mouth may lie past the polygon cap; the production query's node budget also runs out short of it and
        // answers the explored polygon nearest the mouth. Either way the wider corridor search decides, and the walk is then
        // BotSteer's far leg (`capped_path`), leg after leg.
        PathGenerator nearPath(bot);
        Walk const walk = WalkOf(nearPath, here, near);
        bool longWalk = false;
        switch (BotCrossRules::NearWalkOf(walk, Gap(walk.End, near), link.Radius, useLink))
        {
            case BotCrossRules::NearWalk::Reaches:
                break;
            case BotCrossRules::NearWalk::None:
                if (useLink)
                    choice.UseRefusal = Trinity::StringFormat("link{}:to_mouth_type:{}", link.Id, uint32(nearPath.GetPathType()));
                return;
            case BotCrossRules::NearWalk::AskLong:
            {
                PathGenerator::LongPathResult const search = nearPath.SearchLongPath(Vec(here), Vec(near), LONG_SEARCH_NODES, LONG_SEARCH_POLYS);
                if (!search.Reached)
                {
                    choice.UseRefusal = Trinity::StringFormat("link{}:long_search_unreached:searched={}", link.Id, search.Searched);
                    return;
                }
                longWalk = true;
                break;
            }
        }
        choice.To = { &link, near, far };
        choice.LongWalk = longWalk;
        choice.FarGap = farGap;
    };
    if (!choice.To.Of)
        for (Link const& link : links)
        {
            Point const a{ link.Ax, link.Ay, link.Az };
            Point const b{ link.Bx, link.By, link.Bz };
            consider(link, a, b);
            if (link.Bidirectional && link.Kind != "drop")
                consider(link, b, a);
        }
    choice.Chained = chained && choice.To.Of && choice.To.Of == chain.First.Of;
    return choice;
}

bool BotCrossOrders::NeedsLink(Player* bot, float tx, float ty, float tz)
{
    if (!sBotConfig->Travel.NavLink.Enabled || BotNavLinks::Of(bot->GetMapId())->empty())
        return false;
    Point const to{ tx, ty, tz };
    PathGenerator path(bot);
    Walk const walk = WalkOf(path, At(bot), to);
    return BotCrossRules::OwnWalkOf(walk, Yd(bot, to), Gap(walk.End, to)).NeedsLink;
}

bool BotCrossOrders::TryApproach(Player* bot, float tx, float ty, float tz, char const* asker, ObjectGuid targetGuid)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || !sBotConfig->Travel.NavLink.Enabled)
        return false;
    BotRunRef const runRef = BotRunRef::OfBot(bot->GetGUID());
    if (!runRef)
        return false;
    std::shared_ptr<BotNavLinks::Links const> const links = BotNavLinks::Of(bot->GetMapId());
    if (links->empty())
        return false;
    BotInstanceController& controller = *runRef.Controller();
    BotOrder::Board& board = controller.OrderBoard();
    Member& member = controller.CrossState().Members[bot->GetGUID()];
    if (member.Hop)
        return false;

    uint32 const now = getMSTime();
    Point const here = At(bot);
    Point const to{ tx, ty, tz };
    // An approach held for this target: walk on until the bot stands in the mouth (`TryCross`, asked first at every march site,
    // takes the link there) or the approach's time is up.
    if (OrderOf(board, member.Approach))
        return HoldApproach(controller, member, bot, to, asker, targetGuid, now);

    uint32& probeMs = Asks(asker, "run_back") ? member.RunBackApproachMs : member.ApproachProbeMs;
    if (probeMs && getMSTimeDiff(probeMs, now) < APPROACH_PROBE_MS)
        return false;
    probeMs = Stamp(now);

    PathGenerator ownPath(bot);
    Walk const ownWalk = WalkOf(ownPath, here, to);
    BotCrossRules::OwnWalk const own = BotCrossRules::OwnWalkOf(ownWalk, Yd(bot, to), Gap(ownWalk.End, to));
    if (!own.NeedsLink)
        return false;

    Chain chain;
    Choice const choice = ChooseMouth(controller, member, bot, *links, to, own, targetGuid.IsEmpty() && !Asks(asker, "chase"), now, chain);
    Link const* const link = choice.To.Of;
    if (!link)
    {
        if (Asks(asker, "stalled"))
            BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").Str("result", "none").Str("reason", asker)
                .UInt("own_path_type", uint32(ownPath.GetPathType())).Real("own_gap", own.Gap).UInt("mouths", choice.Considered)
                .Str("use_refusal", choice.UseRefusal).Real("target_x", tx).Real("target_y", ty).Real("target_z", tz).Emit();
        return false;
    }

    // Every member walks to a point of its own inside the mouth, not the mouth's coordinate, which would stack them: a random
    // bearing and offset on the navmesh along a straight walk from the mouth, away from the other members and their spots; the
    // mouth itself when no draw passes.
    Point const& near = choice.To.Near;
    Point const& far = choice.To.Far;
    Point point = near;
    float const reach = std::min(APPROACH_SPREAD_YD, link->Radius * 0.5f);
    for (uint32 draw = 0; draw < 8 && reach > 0.5f; ++draw)
    {
        float const bearing = frand(0.0f, float(2.0 * M_PI));
        float const offset = frand(0.5f, reach);
        float px = near.X + std::cos(bearing) * offset, py = near.Y + std::sin(bearing) * offset, pz = near.Z;
        bool hit = false;
        if (!BotSteer::MeshRay(bot->GetMap(), bot->GetPhaseShift(), near.X, near.Y, near.Z, px, py, pz, hit) || hit
            || std::fabs(pz - near.Z) > 2.0f || BotAI::SpotCrowded(bot, px, py, 0.5f))
            continue;
        point = { px, py, pz };
        break;
    }
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
        ai->ClaimSpot(point.X, point.Y);

    Order order;
    order.Kind = OrderKind::Cross;
    order.Bot = bot->GetGUID();
    order.BotName = bot->GetName();
    order.Party = runRef->Group;
    order.Target = targetGuid;
    order.TargetEntry = link->UseEntry;
    CrossFields& a = order.Cross;
    a.Step = CrossStep::Approach;
    a.LinkId = link->Id;
    a.LinkKind = link->Kind;
    a.Asker = asker ? asker : "";
    a.UseType = link->UseType;
    a.NearX = near.X; a.NearY = near.Y; a.NearZ = near.Z;
    a.FarX = far.X; a.FarY = far.Y; a.FarZ = far.Z;
    a.UntilMs = now + BotCrossRules::ApproachMs(choice.LongWalk, link->UseType != 0, choice.Chained);
    a.Radius = link->Radius;
    a.GoalX = tx; a.GoalY = ty;
    a.PointX = point.X; a.PointY = point.Y; a.PointZ = point.Z;
    a.Chain = choice.Chained;
    a.StartZ = here.Z;
    a.LastZ = here.Z;
    a.ZMs = Stamp(now);
    a.CheckMs = Stamp(now);
    Give(board, member.Approach, std::move(order), now);

    ApproachRow(bot, link->Id, "walking").Str("kind", link->Kind).Str("reason", asker ? asker : "")
        .Real("from_x", here.X).Real("from_y", here.Y).Real("from_z", here.Z)
        .Real("near_x", near.X).Real("near_y", near.Y).Real("near_z", near.Z)
        .Real("far_x", far.X).Real("far_y", far.Y).Real("far_z", far.Z)
        .Real("target_x", tx).Real("target_y", ty).Real("target_z", tz)
        .UInt("own_path_type", uint32(ownPath.GetPathType())).Real("own_gap", own.Gap).Real("far_gap", choice.FarGap)
        .Real("to_mouth", Yd(bot, near)).UInt("mouths", choice.Considered).Bool("long_walk", choice.LongWalk)
        .Str("chain", choice.Chained ? chain.Trail : std::string()).UInt("chain_hops", choice.Chained ? chain.Hops : 0u)
        .Real("point_x", point.X).Real("point_y", point.Y).Real("point_z", point.Z).Emit();

    WalkToMouth(bot, point);
    return true;
}

// ---- the crossing -----------------------------------------------------------------------------------------------------

BotCrossOrders::Way BotCrossOrders::MouthOf(Member const& member, Player const* bot, BotNavLinks::Links const& links, uint32 now)
{
    Way way;
    bool chosenSwim = false;
    float chosenDistSq = 0.0f;
    Point const here = At(bot);
    auto const consider = [&](Link const& link, Point const& near, Point const& far)
    {
        float const dx = here.X - near.X, dy = here.Y - near.Y, dz = here.Z - near.Z;
        BotCrossRules::Mouth mouth;
        mouth.DistSq = dx * dx + dy * dy + dz * dz;
        mouth.Radius = link.Radius;
        mouth.Swim = link.Kind == "swim";
        mouth.Sunk = BotCrossRules::SunkBelow(here.Z, far.Z);
        mouth.Cooling = Cooling(member.Cooldowns, link.Id, now);
        if (!BotCrossRules::TakesMouth(way.Of != nullptr, chosenSwim, chosenDistSq, mouth))
            return;
        way = { &link, near, far };
        chosenSwim = mouth.Swim;
        chosenDistSq = mouth.DistSq;
    };
    // The near end A is a mouth always, B only when the link is bidirectional; the hop goes to the other end.
    for (Link const& link : links)
    {
        Point const a{ link.Ax, link.Ay, link.Az };
        Point const b{ link.Bx, link.By, link.Bz };
        consider(link, a, b);
        if (link.Bidirectional)
            consider(link, b, a);
        if (way.Of && !chosenSwim)
            break;
    }
    return way;
}

bool BotCrossOrders::NeedsCrossing(BotInstanceController& controller, Member const& member, Player* bot, BotNavLinks::Links const& links,
    Way const& way, Point const& to, bool chase, uint32 now, std::string& trail)
{
    Point const here = At(bot);
    bool const swim = way.Of->Kind == "swim";
    PathGenerator path(bot);
    Walk const own = WalkOf(path, here, to);
    bool chained = false, chainHere = false;
    if (!own.Normal && !chase && !swim)
    {
        Chain chain;
        chained = PlanChain(controller, member, bot, links, to, now, chain);
        chainHere = chained && chain.First.Of == way.Of && std::fabs(chain.First.Near.X - way.Near.X) < 0.01f
            && std::fabs(chain.First.Near.Y - way.Near.Y) < 0.01f && std::fabs(chain.First.Near.Z - way.Near.Z) < 0.01f;
        if (chainHere)
            trail = chain.Trail;
    }
    float const startGap = Gap(here, to);
    float const endGap = Gap(own.End, to);
    switch (BotCrossRules::TakeOf(swim, chained, chainHere, own, way.Of->UseType != 0, startGap, endGap))
    {
        case BotCrossRules::Take::No:
            return false;
        case BotCrossRules::Take::Yes:
            return true;
        case BotCrossRules::Take::AskFarSide:
        {
            PathGenerator farPath(bot);
            Walk const farSide = WalkOf(farPath, way.Far, to);
            return BotCrossRules::FarSideTakes(farSide.NoPath || farSide.FarFromPoly ? BotCrossRules::NO_WAY : Gap(farSide.End, to), startGap);
        }
        case BotCrossRules::Take::AskMesh:
        {
            PathGenerator meshPath(bot);
            if (BotCrossRules::MeshCrosses(WalkOf(meshPath, here, way.Far), way.Far, way.Of->Radius))
                return false;
            PathGenerator farPath(bot);
            Walk const farSide = WalkOf(farPath, way.Far, to);
            return BotCrossRules::FarSideTakes(farSide.NoPath || farSide.FarStart ? BotCrossRules::NO_WAY : Gap(farSide.End, to), endGap);
        }
    }
    return false;
}

bool BotCrossOrders::HopAllowed(BotInstanceController& controller, Member& member, Player* bot, Way const& way, bool viaMouth,
    char const* asker, uint32 now)
{
    // A jump hop is a straight spline: its line must clear geometry at knee and head height. A `walk` is judged by the client's
    // ground rules like any walked leg, a `drop` as a walk that drops on purpose, the way dev-tools/nav-links validates the link:
    // judged as one straight jump line, its knee ray hits the lip of the edge.
    BotWalkValidator::Mode const mode = BotWalkValidator::CurrentMode();
    if (way.Of->UseType || mode == BotWalkValidator::Mode::Off || bot->GetTransport() || bot->GetVehicle())
        return true;
    Point const here = At(bot);
    Movement::PointsArray line = { Vec(here), Vec(way.Far) };
    if (viaMouth)
        line.insert(line.begin() + 1, Vec(way.Near));
    BotWalkValidator::Options options;
    options.DeliberateDrop = way.Of->Kind == "drop";
    options.Jump = way.Of->Kind != "walk" && !options.DeliberateDrop;
    BotWalkValidator::Result const verdict = BotWalkValidator::Validate(bot, line, options);
    if (verdict.Ok())
        return true;

    bool const enforced = mode == BotWalkValidator::Mode::Enforce;
    BotEvent("Travel", "navlink", "cross").Bot(bot).Str("via", "dungeon").UInt("link", way.Of->Id).Str("kind", way.Of->Kind)
        .Str("result", enforced ? "refused" : "would_refuse").Str("reason", asker ? asker : "")
        .Real("from_x", here.X).Real("from_y", here.Y).Real("from_z", here.Z)
        .Real("near_x", way.Near.X).Real("near_y", way.Near.Y).Real("near_z", way.Near.Z)
        .Real("far_x", way.Far.X).Real("far_y", way.Far.Y).Real("far_z", way.Far.Z)
        .UInt("segment", verdict.Segment).Real("at_x", verdict.X).Real("at_y", verdict.Y)
        .Real("ground_z", verdict.GroundZ).Real("line_z", verdict.LineZ).Real("detail", verdict.Detail)
        .Str("why", BotWalkValidator::ReasonName(verdict.Why)).Emit();
    if (!enforced)
        return true;

    member.Cooldowns[way.Of->Id] = now + std::max(CooldownMs(), REFUSED_COOLDOWN_MS);
    // An approach that led into this mouth ends here, not at the next ask's in_mouth row.
    BotOrder::Board& board = controller.OrderBoard();
    if (Order const* const held = OrderOf(board, member.Approach); held && held->Cross.LinkId == way.Of->Id)
    {
        ApproachRow(bot, way.Of->Id, "refused").Str("reason", asker ? asker : "")
            .Real("to_mouth", bot->GetExactDist(held->Cross.NearX, held->Cross.NearY, held->Cross.NearZ)).Emit();
        Close(board, member.Approach, OrderState::Missed, Reason::NoOutcome, now);
    }
    return false;
}

bool BotCrossOrders::TryCross(Player* bot, float tx, float ty, float tz, char const* asker)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || !sBotConfig->Travel.NavLink.Enabled)
        return false;
    // A crossing is the run's business: without one there is no march to hand the far mouth back to.
    BotRunRef const runRef = BotRunRef::OfBot(bot->GetGUID());
    if (!runRef)
        return false;
    std::shared_ptr<BotNavLinks::Links const> const links = BotNavLinks::Of(bot->GetMapId());
    if (links->empty())
        return false;
    BotInstanceController& controller = *runRef.Controller();
    Member& member = controller.CrossState().Members[bot->GetGUID()];
    if (member.Hop)
        return false;

    uint32 const now = getMSTime();
    Way way = MouthOf(member, bot, *links, now);
    if (!way.Of)
        return false;
    Link const& link = *way.Of;
    bool const useLink = link.UseType != 0;
    bool const isTank = runRef->Tank == bot->GetGUID();
    // A recovery's run-back is each member's own walk to the regroup point (the tank may be a runner itself): neither the tank's
    // mouth nor its party gather applies to it.
    bool const runBack = Asks(asker, "run_back");
    // The tank's own use of this link is under way: the member uses it beside it, as a player party does, instead of waiting
    // for the tank to be across.
    bool const withTank = useLink && !runBack && !isTank && TankUses(controller, *runRef) == link.Id;
    if (useLink && !runBack && !isTank && !withTank)
        if (Player const* const tank = ObjectAccessor::FindConnectedPlayer(runRef->Tank))
            if (tank->IsInWorld() && tank->IsAlive() && tank->GetMap() == bot->GetMap()
                && BotCrossRules::TankHoldsMouth(Yd(tank, way.Near), link.Radius))
                return false;

    uint32& probeMs = runBack ? member.RunBackProbeMs : member.ProbeMs;
    if (!withTank && probeMs && getMSTimeDiff(probeMs, now) < REPROBE_MS)
        return false;
    probeMs = Stamp(now);

    std::string chainTrail;
    if (!withTank && !NeedsCrossing(controller, member, bot, *links, way, { tx, ty, tz }, Asks(asker, "chase"), now, chainTrail))
        return false;

    if (useLink && !isTank && !withTank && !runBack)
        if (Player const* const tank = ObjectAccessor::FindConnectedPlayer(runRef->Tank); tank && tank->IsInWorld() && tank->IsAlive()
            && tank->GetMap() == bot->GetMap() && BotCrossRules::WaitsForTank(isTank, withTank, runBack,
                !NeedsLink(bot, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ()), TankComesTo(controller, *runRef, At(bot))))
        {
            uint32& waitMs = member.TankWaitMs;
            if (!waitMs || getMSTimeDiff(waitMs, now) >= TANK_WAIT_ROW_MS)
            {
                waitMs = Stamp(now);
                BotEvent("Travel", "navlink", "cross").Bot(bot).Str("via", "dungeon").UInt("link", link.Id).Str("result", "waits_for_tank").Str("reason", asker ? asker : "")
                    .Real("tank_yd", bot->GetExactDist(tank)).Emit();
            }
            return false;
        }

    // The run's tank does not use a link ahead of its party: in the near mouth it stands until every living bot member passes the
    // walk's question, with the gather hold's bound and rows (hold = use_link). The probe is not spent while it holds, so the hop
    // goes the tick the party has closed up.
    if (useLink && !runBack && isTank
        && BotPrepOrders::GatherHolds(controller, bot, *runRef, BotPrepOrders::Gather::UseLink, now, /*movementOverridden=*/false)
            == BotPrepOrders::Decision::Hold)
    {
        member.ProbeMs = 0;
        return true;
    }

    Point const here = At(bot);
    bool const swim = link.Kind == "swim";
    // A swimmer rises to the surface above the near mouth, which lies on the bed: its x/y at the shore's height.
    if (swim && !useLink)
        way.Near.Z = way.Far.Z;
    bool const viaMouth = BotCrossRules::ViaMouth(useLink, link.Kind == "walk" || link.Kind == "drop", swim,
        std::hypot(here.X - way.Near.X, here.Y - way.Near.Y));
    if (!HopAllowed(controller, member, bot, way, viaMouth, asker, now))
        return false;
    member.Cooldowns[link.Id] = now + CooldownMs();

    // The tank using a use link: its members on the near side walk into that mouth (`FollowUseLink`).
    if (useLink && isTank)
        controller.CrossState().Parties[runRef->Group] = { link.Id, Stamp(now) };

    BotOrder::Board& board = controller.OrderBoard();
    // A near-mouth approach that led here ends with the hop.
    if (Order const* const held = OrderOf(board, member.Approach))
    {
        bool const sameLink = held->Cross.LinkId == link.Id;
        ApproachRow(bot, held->Cross.LinkId, sameLink ? "crossing" : "crossing_other").Str("reason", asker ? asker : "")
            .Real("to_mouth", bot->GetExactDist(held->Cross.NearX, held->Cross.NearY, held->Cross.NearZ)).Emit();
        Close(board, member.Approach, sameLink ? OrderState::Landed : OrderState::Cancelled, sameLink ? Reason::None : Reason::OtherOrder, now);
    }

    Order order;
    order.Kind = OrderKind::Cross;
    order.Bot = bot->GetGUID();
    order.BotName = bot->GetName();
    order.Party = runRef->Group;
    order.TargetEntry = link.UseEntry;
    CrossFields& hop = order.Cross;
    hop.Step = CrossStep::Hop;
    hop.LinkId = link.Id;
    hop.LinkKind = link.Kind;
    hop.Asker = asker ? asker : "";
    hop.UseType = link.UseType;
    hop.NearX = way.Near.X; hop.NearY = way.Near.Y; hop.NearZ = way.Near.Z;
    hop.FarX = way.Far.X; hop.FarY = way.Far.Y; hop.FarZ = way.Far.Z;
    hop.UntilMs = now + (useLink ? BotCrossRules::USE_HOP_MS : BotCrossRules::HOP_MS);
    hop.FromX = here.X; hop.FromY = here.Y; hop.FromZ = here.Z;
    hop.ViaMouth = viaMouth;
    hop.Swim = swim;
    hop.ReemitMs = Stamp(now);
    hop.HasGossip = link.HasGossip;
    hop.GossipMenu = link.GossipMenu;
    hop.GossipOption = link.GossipOption;
    Give(board, member.Hop, std::move(order), now);

    {
        BotEvent row("Travel", "navlink", "cross");
        row.Bot(bot).Str("via", "dungeon").UInt("link", link.Id).Str("kind", link.Kind).Str("result", "hop").Str("reason", asker ? asker : "")
            .Real("from_x", here.X).Real("from_y", here.Y).Real("from_z", here.Z)
            .Real("far_x", way.Far.X).Real("far_y", way.Far.Y).Real("far_z", way.Far.Z).Bool("via_mouth", viaMouth);
        if (!chainTrail.empty())
            row.Str("chain", chainTrail);
        if (useLink)
            row.Str("use_type", UseTypeName(link.UseType)).UInt("use_entry", link.UseEntry).UInt("gossip_menu", link.GossipMenu)
                .UInt("gossip_option", link.GossipOption);
        row.Emit();
    }
    if (swim)
        TC_LOG_INFO("bots", "Bot '{}' swim link {} ({}): rises from ({:.1f}, {:.1f}, {:.1f}) to ({:.1f}, {:.1f}, {:.1f}), then to ({:.1f}, {:.1f}, {:.1f})",
            bot->GetName(), link.Id, asker ? asker : "", here.X, here.Y, here.Z, way.Near.X, way.Near.Y, way.Near.Z, way.Far.X, way.Far.Y, way.Far.Z);

    // A use link is crossed by using its object (`ExecuteUse`). Any other hop is the straight spline without a path that
    // `PointMovementGenerator` falls back to on its own when it finds none, sent on purpose here.
    if (!useLink)
    {
        Point const& leg = viaMouth ? way.Near : way.Far;
        MoveHop(bot, leg.X, leg.Y, leg.Z);
    }
    return true;
}

// ---- the hop ----------------------------------------------------------------------------------------------------------

bool BotCrossOrders::Execute(BotInstanceController& controller, Player* bot, Run const& run, uint32 now, bool movementOverridden)
{
    if (!HopsLive.load(std::memory_order_relaxed))
        return false;
    std::map<ObjectGuid, Member>& members = controller.CrossState().Members;
    auto const it = members.find(bot->GetGUID());
    BotOrder::Board& board = controller.OrderBoard();
    Order* const order = it == members.end() ? nullptr : OrderOf(board, it->second.Hop);
    if (!order)
        return false;
    Member& member = it->second;
    CrossFields const& hop = order->Cross;

    // The escape's spline is not overwritten by the hop's; the link's cooldown keeps the crossing from being given again at once.
    if (BotCrossRules::HopYields(movementOverridden, run.Wipe, run.Recovery.Holds.count(bot->GetGUID()) != 0))
    {
        char const* const why = movementOverridden ? "hazard" : "wipe";
        HopRow(bot, *order, "dropped").Str("why", why).Emit();
        // A swim hop cut short leaves the bot in the pool: its link is free again for the next probe.
        if (hop.Swim)
        {
            member.Cooldowns.erase(hop.LinkId);
            TC_LOG_INFO("bots", "Bot '{}' swim link {} dropped ({}) at ({:.1f}, {:.1f}, {:.1f})", bot->GetName(), hop.LinkId, why,
                bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        }
        Close(board, member.Hop, OrderState::Cancelled, movementOverridden ? Reason::Hazard : Reason::WindowClosed, now);
        return false;
    }

    float const toFar = Yd(bot, { hop.FarX, hop.FarY, hop.FarZ });
    bool const swim = hop.Swim && !hop.UseType;
    switch (BotCrossRules::HopEndOf(toFar, now >= hop.UntilMs))
    {
        case BotCrossRules::HopEnd::Crossed:
            HopRow(bot, *order, "crossed").Real("distance", toFar).Emit();
            if (swim)
                TC_LOG_INFO("bots", "Bot '{}' swim link {} out of the pool: reached ({:.1f}, {:.1f}, {:.1f}) from ({:.1f}, {:.1f}, {:.1f}) in {:.1f} s",
                    bot->GetName(), hop.LinkId, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), hop.FromX, hop.FromY, hop.FromZ,
                    getMSTimeDiff(order->IssuedMs, now) / 1000.0f);
            Close(board, member.Hop, OrderState::Landed, Reason::None, now);
            return true;
        case BotCrossRules::HopEnd::TimedOut:
            HopRow(bot, *order, "timed_out").Real("distance", toFar)
                .UInt("after_s", (hop.UseType ? BotCrossRules::USE_HOP_MS : BotCrossRules::HOP_MS) / 1000).Emit();
            if (swim)
                TC_LOG_INFO("bots", "Bot '{}' swim link {} timed out at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd short",
                    bot->GetName(), hop.LinkId, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), toFar);
            Close(board, member.Hop, hop.Used ? OrderState::Missed : OrderState::Expired, hop.Used ? Reason::NoOutcome : Reason::Deadline, now);
            return true;
        case BotCrossRules::HopEnd::Open:
            break;
    }

    if (float const toNear = Yd(bot, { hop.NearX, hop.NearY, hop.NearZ });
        BotCrossRules::TakenElsewhere(hop.Used, toNear, toFar, BotCrossRules::Gap({ hop.NearX, hop.NearY, hop.NearZ }, { hop.FarX, hop.FarY, hop.FarZ })))
    {
        HopRow(bot, *order, "dropped").Str("why", "elsewhere").Real("to_mouth", toNear).Real("distance", toFar).Emit();
        Close(board, member.Hop, OrderState::Cancelled, Reason::NeedGone, now);
        return false;
    }

    if (hop.UseType)
        ExecuteUse(controller, member, bot, now);
    else
        ExecuteSpline(*order, bot, now);
    return true;
}

void BotCrossOrders::ExecuteUse(BotInstanceController& controller, Member& member, Player* bot, uint32 now)
{
    BotOrder::Board& board = controller.OrderBoard();
    uint64 const orderId = member.Hop.Id();
    BotTravelMgr::PlanHop plan;
    {
        // The bot walks to the object, uses it through the core's own handlers and then only waits: nothing here moves it while
        // the server's script does.
        Order const& order = *board.Find(orderId);
        CrossFields const& hop = order.Cross;
        if (hop.Used || bot->IsBeingTeleported() || (hop.NextTryMs && now < hop.NextTryMs))
            return;
        plan.Kind = hop.HasGossip ? 4 : (hop.UseType == 1 ? 1 : 2);
        plan.HasSrc = true;
        plan.Src = WorldLocation(bot->GetMapId(), hop.NearX, hop.NearY, hop.NearZ, 0.0f);
        plan.RefType = hop.UseType == 1 ? 2 : 1;
        plan.RefId = order.TargetEntry;
        plan.HasGossip = hop.HasGossip;
        plan.GossipMenuId = hop.GossipMenu;
        plan.GossipOptionId = hop.GossipOption;
        plan.Title = "dungeon nav link use";
    }
    // A member parted from its party uses the object while its combat is elsewhere.
    if (bot->IsInCombat())
    {
        std::vector<float> enemyYds;
        for (auto const& [guid, reference] : bot->GetCombatManager().GetPvECombatRefs())
            if (Unit const* const enemy = reference->GetOther(bot); enemy && enemy->IsAlive())
                enemyYds.push_back(bot->GetExactDist(enemy));
        plan.InCombat = BotHealerReach::UseLinkInCombat(!bot->getAttackers().empty(), enemyYds);
    }
    WorldLocation walkTo;
    float walkArrive = 0.0f;
    std::string summary;
    BotTravelMgr::HopFailReason reason = BotTravelMgr::HopFailReason::None;
    BotTravelMgr::HopOutcome const outcome = sBotTravelMgr->ExecutePlanHop(bot, plan, walkTo, walkArrive, summary, reason);
    if (outcome == BotTravelMgr::HopOutcome::Walk)
    {
        if (DungeonMoveNeedsIssue(bot) && BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_navlink_use"))
            BotSteer::MoveTo(bot, walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ(), "dungeon_navlink_use");
        return;
    }
    // The use's scripts may add orders: the record is looked up again after it.
    Order* const order = board.Find(orderId);
    if (!order)
        return;
    CrossFields& hop = order->Cross;
    if (outcome == BotTravelMgr::HopOutcome::Wait)
        hop.LastSummary = summary;
    else if (outcome == BotTravelMgr::HopOutcome::Executed)
    {
        hop.Used = true;
        hop.LastSummary = summary;
        BotEvent("Travel", "navlink", "use").Bot(bot).Str("via", "dungeon").UInt("link", hop.LinkId)
            .Str("use_type", UseTypeName(hop.UseType)).UInt("use_entry", order->TargetEntry)
            .UInt("gossip_menu", hop.GossipMenu).UInt("gossip_option", hop.GossipOption).Str("summary", summary).Emit();
        if (BotOrder::IsUnfired(order->State))
            board.SetState(*order, OrderState::Fired, Reason::None, now);
    }
    else
    {
        hop.LastFail = std::string(BotTravelMgr::HopFailReasonName(reason)) + ": " + summary;
        hop.NextTryMs = now + USE_RETRY_MS;
    }
}

void BotCrossOrders::ExecuteSpline(Order& order, Player* bot, uint32 now)
{
    CrossFields& hop = order.Cross;
    bool legSwitched = false;
    if (hop.ViaMouth && BotCrossRules::FirstLegDone(hop.Swim, Yd(bot, { hop.NearX, hop.NearY, hop.NearZ }),
        std::hypot(bot->GetPositionX() - hop.NearX, bot->GetPositionY() - hop.NearY),
        std::hypot(bot->GetPositionX() - hop.FarX, bot->GetPositionY() - hop.FarY), std::hypot(hop.NearX - hop.FarX, hop.NearY - hop.FarY)))
    {
        hop.ViaMouth = false;
        legSwitched = true;
    }

    // The point move is emitted again on the cadence, and at once when the leg changed, when another move took the slot (a follow
    // or a chase) or when it ended short of the mouth. The hop's deadline bounds it.
    bool const moves = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
    bool const finalized = bot->movespline && bot->movespline->Finalized();
    if (!legSwitched && hop.ReemitMs && getMSTimeDiff(hop.ReemitMs, now) < REEMIT_MS && moves && !finalized)
        return;
    hop.ReemitMs = Stamp(now);
    if (hop.ViaMouth)
        MoveHop(bot, hop.NearX, hop.NearY, hop.NearZ);
    else
        MoveHop(bot, hop.FarX, hop.FarY, hop.FarZ);
}

// ---- the stall probe --------------------------------------------------------------------------------------------------

bool BotCrossOrders::StallProbe(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    Member& member = controller.CrossState().Members[bot->GetGUID()];
    Point const here = At(bot);
    auto const sample = [&]
    {
        member.StoodAt = here;
        member.MovedMs = Stamp(now);
    };

    // A bot in a `swim` link's near mouth (a pool's bed, where no fight is fought) asks at once: a player who falls into the pool
    // swims out without waiting.
    bool inSwimMouth = false;
    {
        std::shared_ptr<BotNavLinks::Links const> const links = BotNavLinks::Of(bot->GetMapId());
        for (Link const& link : *links)
            if (link.Kind == "swim" && BotCrossRules::SunkBelow(here.Z, link.Bz) && bot->GetExactDist(link.Ax, link.Ay, link.Az) <= link.Radius)
            {
                inSwimMouth = true;
                break;
            }
    }
    if (!inSwimMouth)
    {
        float const dx = here.X - member.StoodAt.X, dy = here.Y - member.StoodAt.Y, dz = here.Z - member.StoodAt.Z;
        switch (BotCrossRules::StallOf(member.MovedMs != 0, dx * dx + dy * dy + dz * dz, getMSTimeDiff(member.MovedMs, now)))
        {
            case BotCrossRules::Stall::Moved:
                sample();
                return false;
            case BotCrossRules::Stall::Waits:
                return false;
            case BotCrossRules::Stall::Asks:
                break;
        }
    }

    // A wiping run owns its members' movement, and a hazard's escape this tick's.
    if (run.Wipe || movementOverridden)
        return false;

    Point to;
    if (Unit const* const victim = bot->GetVictim())
        to = At(victim);
    else if (BotGuideStep const* const step = BotGuideWalkOrders::CurrentGuideStep(run); step && step->HasWorldCoordinate && step->InstanceMap == run.MapId)
    {
        // The row the guide walk heads for (the step's next `path` waypoint, else its point, moved onto the named creature's live
        // spawn) on its floor: the guide's own point of a raid boss's kill step can lie elsewhere on the map.
        BotGuideStep const& walkTarget = BotGuideWalkOrders::GuideWalkTarget(run, BotGuideWalkOrders::SpawnAnchoredStep(bot, run, *step));
        to.X = walkTarget.WorldX;
        to.Y = walkTarget.WorldY;
        BotGuideWalkOrders::GuideStepZ(bot, run, walkTarget, to.Z);
    }
    else
        return false;

    if (!TryCross(bot, to.X, to.Y, to.Z, "stalled"))
        return false;
    sample();
    return true;
}
