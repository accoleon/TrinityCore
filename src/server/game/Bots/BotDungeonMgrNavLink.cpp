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

#include "BotCarryOrders.h"
#include "BotDungeonMgrInternal.h"

namespace
{
    /// The farthest a member's own point in a nav link's mouth lies from the mouth coordinate.
    constexpr float BOT_DUNGEON_NAV_APPROACH_SPREAD_YD = 2.5f;
    /// The tank stands "in" a use link's mouth for its members within the link's radius plus this (the tank's
    /// use_link hold stood 6.0 yd from the snow pyre's mouth point, the radius).
    constexpr float BOT_DUNGEON_USE_TANK_MOUTH_SLACK_YD = 3.0f;

    /// The nav-link crossing. The authored traversal links of
    /// `characters.bot_nav_link` (the SFK courtyard stairs are the first) let a
    /// party cross a geometric split the navmesh cannot route. Four clocks:
    ///
    ///   * how long one hop may stay in flight before it is given up (a straight
    ///     spline the bot cannot finish in twelve seconds is not crossing);
    ///   * how close to the far mouth counts as *crossed*;
    ///   * how often a bot already standing in a mouth re-asks the pathfinder
    ///     (the march's emit sites run every tick, and a path is not free);
    ///   * how often the straight spline is re-emitted while the hop lasts.
    constexpr uint32 BOT_DUNGEON_NAV_CROSS_DEADLINE_MS = 12000;
    /// A link whose crossing the walk validator refused from inside its mouth is neither crossed nor approached by that
    /// bot again for this long: its geometry does not change, and a shorter cooldown walked a follower round the
    /// mouths of a ledge's drop links, refused at each, without end.
    constexpr uint32 BOT_DUNGEON_NAV_REFUSED_COOLDOWN_MS = 120000;
    // A `use` crossing walks to the object, uses it and waits out the server's script (Den of Nalorakk: the
    // meditation is 3 s, then the teleport): 45 s from the commit.
    constexpr uint32 BOT_DUNGEON_NAV_USE_DEADLINE_MS = 45000;
    constexpr uint32 BOT_DUNGEON_NAV_USE_RETRY_MS = 1000;
    constexpr float BOT_DUNGEON_NAV_ARRIVE_YARDS = 3.0f;
    constexpr uint32 BOT_DUNGEON_NAV_REPROBE_MS = 1000;
    constexpr uint32 BOT_DUNGEON_NAV_REEMIT_MS = 250;
    /// The near-mouth approach (`TryNavLinkApproach`): how often a bot outside every mouth probes for one,
    /// how far (3D) a near mouth may be, how short of the target the bot's own path must stop, how much nearer the far
    /// side's path must end (PlanNavLink's NAV_LINK_GAIN_YD), how long one approach may last, and how near the
    /// target of a held approach must stay.
    constexpr uint32 BOT_DUNGEON_NAV_APPROACH_PROBE_MS = 2000;
    constexpr float BOT_DUNGEON_NAV_APPROACH_YARDS = 40.0f;
    // A `use` link's object is where the server's script puts it (the Den's pyre is 70+ yd from the entrance
    // landing): its mouth is approached from this far. The Den's snow Ethereal Pyre is 352 yd (3D) from the
    // Hoardmonger respawn (4251.6, -5283.6, 109.5) and 326 yd from the dream wing's ledge (4369.3, -4942.1, 109.4) where
    // followers whose anchor stood in the hub were left: the reach covers the whole dream wing.
    constexpr float BOT_DUNGEON_NAV_USE_APPROACH_YARDS = 400.0f;
    // ... and the walk there is allowed 2 minutes (a fight on the way holds it), and is not put on cooldown when it ends.
    constexpr uint32 BOT_DUNGEON_NAV_USE_APPROACH_MS = 120000;
    // A walk to a `use` link's mouth whose corridor is cut at the polygon cap (the Den's dream wing to the snow
    // pyre: about 600 yd round the south valley and the tunnel) is allowed 5 minutes; the wider corridor search
    // (PathGenerator::SearchLongPath, BotSteer's CappedWayReaches budget) must reach the mouth's polygon from the bot.
    constexpr uint32 BOT_DUNGEON_NAV_USE_LONG_APPROACH_MS = 300000;
    // A held `use` approach is released when the bot's z moved this far from where it began.
    constexpr float BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_YD = 10.0f;
    constexpr uint32 BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_MS = 1000;   // ... within one z sample this far apart
    constexpr uint32 BOT_DUNGEON_NAV_LONG_SEARCH_NODES = 8192;
    constexpr uint32 BOT_DUNGEON_NAV_LONG_SEARCH_POLYS = 2048;
    constexpr float BOT_DUNGEON_NAV_APPROACH_SHORT_YARDS = 5.0f;
    constexpr float BOT_DUNGEON_NAV_APPROACH_GAIN_YARDS = 2.0f;
    constexpr uint32 BOT_DUNGEON_NAV_APPROACH_MS = 20000;
    /// A held approach to a walk, drop or jump link that has not cut its distance to the near mouth by
    /// BOT_DUNGEON_NAV_APPROACH_STUCK_GAIN_YD within BOT_DUNGEON_NAV_APPROACH_STUCK_MS is released.
    constexpr uint32 BOT_DUNGEON_NAV_APPROACH_STUCK_MS = 6000;
    constexpr float BOT_DUNGEON_NAV_APPROACH_STUCK_GAIN_YD = 1.0f;
    constexpr float BOT_DUNGEON_NAV_APPROACH_TARGET_YARDS = 2.0f;
    // The link chain planner's navmesh islands (PlanNavChain): a flood visits at most this many polygons, and a map's
    // islands are flooded again after this long.
    constexpr uint32 BOT_DUNGEON_NAV_ISLAND_POLYS = 32768;
    constexpr uint32 BOT_DUNGEON_NAV_ISLAND_TTL_MS = 60000;
    // A chain approach is allowed this long when the walk to its near mouth is not cut at the polygon cap.
    constexpr uint32 BOT_DUNGEON_NAV_CHAIN_APPROACH_MS = 120000;
    /// Phase 2b (the dead-end probe): how long a bot may stand
    /// within a yard of where it was before it is treated as *stuck* and the
    /// crossing is asked against the target it cannot close on. Four seconds is
    /// well past a melee re-position and well under any of the run's own hold
    /// clocks, so it only ever names a genuine freeze.
    constexpr uint32 BOT_DUNGEON_NAV_STALL_MS = 4000;
    // A bot this far below a swim link's far mouth (the shore) is in the pool's depth, where the link's mouth holds it.
    constexpr float BOT_DUNGEON_NAV_SWIM_BELOW_SHORE_YD = 5.0f;
}


bool BotDungeonMgr::IsCrossing(Player* bot) const
{
    if (!_navHopsCount.load(std::memory_order_relaxed))
        return false;
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    return bot && _navHops.find(bot->GetGUID()) != _navHops.end();
}

bool BotDungeonMgr::PlanNavChain(Player* bot, std::vector<NavLink> const& links, float tx, float ty, float tz, NavChainHop& first,
    uint32& hops, std::string& trail)
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (!bot || links.empty())
        return false;
    uint32 const now = getMSTime();
    NavIslands& cache = _navIslands[bot->GetMapId()];
    if (!cache.BuiltMs || getMSTimeDiff(cache.BuiltMs, now) >= BOT_DUNGEON_NAV_ISLAND_TTL_MS)
    {
        cache.ByPoly.clear();
        cache.Complete.clear();
        cache.BuiltMs = now ? now : 1;
    }

    PathGenerator gen(bot);
    // The island of a point: its polygon's, flooded the first time a polygon off every known island is asked for.
    // A flood that reaches a known island's polygon (a flood bounded by an unloaded tile, now loaded) takes that
    // island's polygons over.
    auto islandOf = [&](float x, float y, float z) -> int32
    {
        uint64 const poly = gen.PolyOf(G3D::Vector3(x, y, z));
        if (!poly)
            return -1;
        if (auto const it = cache.ByPoly.find(poly); it != cache.ByPoly.end())
            return int32(it->second);
        PathGenerator::IslandFlood const flood = gen.FloodIsland(G3D::Vector3(x, y, z), BOT_DUNGEON_NAV_ISLAND_POLYS);
        if (!flood.Ran)
            return -1;
        uint32 const idx = uint32(cache.Complete.size());
        cache.Complete.push_back(flood.Complete);
        for (uint64 const p : flood.Polys)
            cache.ByPoly[p] = idx;
        cache.ByPoly[poly] = idx;
        return int32(idx);
    };

    int32 const start = islandOf(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    int32 const goal = islandOf(tx, ty, tz);
    if (start < 0 || goal < 0 || start == goal)
        return false;

    // Every crossing direction whose two mouths lie on two known islands.
    struct Dir
    {
        NavLink const* Link;
        G3D::Vector3 N, F;
        int32 Ni, Fi;
    };
    std::vector<Dir> dirs;
    for (NavLink const& link : links)
    {
        auto add = [&](G3D::Vector3 const& n, G3D::Vector3 const& f)
        {
            int32 const ni = islandOf(n.x, n.y, n.z);
            int32 const fi = islandOf(f.x, f.y, f.z);
            if (ni >= 0 && fi >= 0 && ni != fi)
                dirs.push_back({ &link, n, f, ni, fi });
        };
        add(G3D::Vector3(link.Ax, link.Ay, link.Az), G3D::Vector3(link.Bx, link.By, link.Bz));
        if (link.Bidirectional && link.Kind != "drop")
            add(G3D::Vector3(link.Bx, link.By, link.Bz), G3D::Vector3(link.Ax, link.Ay, link.Az));
    }
    if (dirs.empty())
        return false;

    // Shortest chain over the crossings (a handful per map): dist[d] is the straight-leg length from the bot to
    // crossing d's far mouth.
    std::map<uint32, uint32> const& cooldowns = _navLinkCooldown[bot->GetGUID()];
    G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    G3D::Vector3 const to(tx, ty, tz);
    std::vector<float> dist(dirs.size(), std::numeric_limits<float>::max());
    std::vector<int32> parent(dirs.size(), -1);
    std::vector<bool> done(dirs.size(), false);
    for (std::size_t i = 0; i < dirs.size(); ++i)
    {
        if (dirs[i].Ni != start)
            continue;
        if (auto const cd = cooldowns.find(dirs[i].Link->Id); cd != cooldowns.end() && now < cd->second)
            continue;
        dist[i] = (dirs[i].N - from).length() + (dirs[i].F - dirs[i].N).length();
    }
    int32 best = -1;
    float bestTotal = std::numeric_limits<float>::max();
    for (;;)
    {
        int32 u = -1;
        for (std::size_t i = 0; i < dirs.size(); ++i)
            if (!done[i] && dist[i] < std::numeric_limits<float>::max() && (u < 0 || dist[i] < dist[u]))
                u = int32(i);
        if (u < 0)
            break;
        done[u] = true;
        if (dirs[u].Fi == goal)
        {
            float const total = dist[u] + (to - dirs[u].F).length();
            if (total < bestTotal)
            {
                bestTotal = total;
                best = u;
            }
            continue;
        }
        for (std::size_t v = 0; v < dirs.size(); ++v)
        {
            if (done[v] || dirs[v].Ni != dirs[u].Fi || dirs[v].Fi == start)
                continue;
            float const d = dist[u] + (dirs[v].N - dirs[u].F).length() + (dirs[v].F - dirs[v].N).length();
            if (d < dist[v])
            {
                dist[v] = d;
                parent[v] = u;
            }
        }
    }
    if (best < 0)
        return false;

    std::vector<int32> chain;
    for (int32 c = best; c >= 0; c = parent[c])
        chain.push_back(c);
    std::reverse(chain.begin(), chain.end());
    Dir const& d0 = dirs[chain.front()];
    first.Link = d0.Link;
    first.Nx = d0.N.x; first.Ny = d0.N.y; first.Nz = d0.N.z;
    first.Fx = d0.F.x; first.Fy = d0.F.y; first.Fz = d0.F.z;
    hops = uint32(chain.size());
    trail.clear();
    for (int32 c : chain)
        trail += Trinity::StringFormat("{}{}", trail.empty() ? "" : ">", dirs[c].Link->Id);
    trail += Trinity::StringFormat(" islands:{}>{} len:{:.0f}", start, goal, bestTotal);
    return true;
}

bool BotDungeonMgr::TryNavLinkApproach(Player* bot, float tx, float ty, float tz, char const* reason, ObjectGuid targetGuid)
{
    // Lock order controller -> nav: the bot's run (and its controller's lock) first.
    BotRunRef const runRef = bot ? BotRunRef::OfBot(bot->GetGUID()) : BotRunRef();
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;
    if (!sBotConfig->Travel.NavLink.Enabled)
        return false;
    if (_navHops.find(bot->GetGUID()) != _navHops.end())
        return false;
    if (!runRef.Member())
        return false;

    std::map<uint32, std::vector<NavLink>>::const_iterator const map = _navLinks.find(bot->GetMapId());
    if (map == _navLinks.end() || map->second.empty())
        return false;

    uint32 const now = getMSTime();
    float const bx = bot->GetPositionX();
    float const by = bot->GetPositionY();
    float const bz = bot->GetPositionZ();
    auto gap = [](G3D::Vector3 const& end, float x, float y, float z)
    {
        return std::sqrt((end.x - x) * (end.x - x) + (end.y - y) * (end.y - y) + (end.z - z) * (end.z - z));
    };

    // An approach held for this target: walk on to the near mouth until the bot stands in it (TryNavLinkCross,
    // asked first at every emit site, takes the link there) or the approach's time is up.
    if (auto const held = _navApproach.find(bot->GetGUID()); held != _navApproach.end())
    {
        NavApproach const& a = held->second;
        // The point in 2D: the walk's floor read (GuideStepZ) of one guide point can change with where the bot stands.
        // The walk to a `use` link's mouth is held while the target moves (a follower's anchor stands on the far
        // side and walks on): the mouth is where the bot must go either way.
        // A chain approach is held for the walk's own callers; a chase ends it (the fight's target is another walk).
        bool approachUse = a.Chain && targetGuid.IsEmpty() && !(reason && std::string(reason) == "chase");
        for (NavLink const& l : map->second)
            if (l.Id == a.LinkId)
                approachUse = approachUse || l.UseType != 0;
        // A chase approach is held for its creature wherever it moves; another creature or another caller ends it.
        bool const chaseSame = !a.TargetGuid.IsEmpty() && a.TargetGuid == targetGuid;
        bool const chaseChanged = !approachUse && a.TargetGuid != targetGuid;
        bool const sameTarget = !chaseChanged && (approachUse || chaseSame || (std::fabs(a.Tx - tx) <= BOT_DUNGEON_NAV_APPROACH_TARGET_YARDS
            && std::fabs(a.Ty - ty) <= BOT_DUNGEON_NAV_APPROACH_TARGET_YARDS));
        float const toMouth = bot->GetExactDist(a.Nx, a.Ny, a.Nz);
        // A held `use` approach is checked again every BOT_DUNGEON_NAV_APPROACH_PROBE_MS and released when the
        // link stopped being the way: the bot's own path now reaches the target (or stops within
        // BOT_DUNGEON_NAV_APPROACH_SHORT_YARDS of it), the far mouth is no nearer the target than the bot, or the bot's z
        // moved more than BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_YD from where the approach began (a fall off the dream
        // wing ledge into the hub beside its anchor kept the snow pyre's approach for 360 s).
        if (sameTarget && (a.Use || a.Chain) && toMouth > a.Radius)
        {
            char const* release = nullptr;
            // A fall or a knockback: more than BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_YD of z within about a second (a walk
            // cannot climb or descend that fast; the dream wing's route to the snow pyre descends 57 yd over 600, and a
            // drift from the start z must not release a long approach).
            if (!a.ZMs || getMSTimeDiff(a.ZMs, now) >= BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_MS)
            {
                if (a.ZMs && std::fabs(bz - a.LastZ) > BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_YD)
                    release = "z_change";
                held->second.LastZ = bz;
                held->second.ZMs = now ? now : 1;
            }
            else if (!a.CheckMs || getMSTimeDiff(a.CheckMs, now) >= BOT_DUNGEON_NAV_APPROACH_PROBE_MS)
            {
                held->second.CheckMs = now ? now : 1;
                float const botGap = std::sqrt((bx - tx) * (bx - tx) + (by - ty) * (by - ty) + (bz - tz) * (bz - tz));
                float const farGap = std::sqrt((a.Fx - tx) * (a.Fx - tx) + (a.Fy - ty) * (a.Fy - ty) + (a.Fz - tz) * (a.Fz - tz));
                PathGenerator own(bot);
                bool const built = own.CalculatePath(bx, by, bz, tx, ty, tz);
                PathType const ownType = own.GetPathType();
                if (built && ownType == PATHFIND_NORMAL)
                    release = "own_path_normal";
                else if (!(ownType & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY)) && !(ownType & PATHFIND_INCOMPLETE && own.GetPolyLength() <= 1)
                    && gap(own.GetActualEndPosition(), tx, ty, tz) <= BOT_DUNGEON_NAV_APPROACH_SHORT_YARDS)
                    release = "own_path_short";
                else if (!a.Chain && farGap >= botGap)
                    release = "far_no_nearer";
            }
            if (release)
            {
                BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", a.LinkId)
                    .Str("result", "released").Str("why", release).Str("reason", reason ? reason : "").Real("to_mouth", toMouth)
                    .Real("start_z", a.StartZ).Real("target_x", tx).Real("target_y", ty).Real("target_z", tz).Emit();
                _navApproach.erase(held);
                _navApproachCount.store(_navApproach.size(), std::memory_order_relaxed);
                return false;
            }
        }
        // A walk to the mouth that gains no ground (the steer refuses every leg from a ledge off the navmesh) is given
        // up after BOT_DUNGEON_NAV_APPROACH_STUCK_MS: the link is left for BOT_DUNGEON_NAV_REFUSED_COOLDOWN_MS and the
        // follow layer's stall and cut recovery take the bot.
        bool linkUse = false;
        for (NavLink const& l : map->second)
            if (l.Id == a.LinkId)
                linkUse = l.UseType != 0;
        if (sameTarget && toMouth > a.Radius && !linkUse)
        {
            if (!a.MouthGainMs || toMouth < a.BestMouthYd - BOT_DUNGEON_NAV_APPROACH_STUCK_GAIN_YD)
            {
                held->second.BestMouthYd = toMouth;
                held->second.MouthGainMs = now ? now : 1;
            }
            else if (getMSTimeDiff(a.MouthGainMs, now) >= BOT_DUNGEON_NAV_APPROACH_STUCK_MS)
            {
                BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", a.LinkId)
                    .Str("result", "released").Str("why", "no_progress").Str("reason", reason ? reason : "").Real("to_mouth", toMouth)
                    .UInt("stuck_ms", getMSTimeDiff(a.MouthGainMs, now)).Real("x", bx).Real("y", by).Real("z", bz).Emit();
                _navLinkCooldown[bot->GetGUID()][a.LinkId] = now + BOT_DUNGEON_NAV_REFUSED_COOLDOWN_MS;
                _navApproach.erase(held);
                _navApproachCount.store(_navApproach.size(), std::memory_order_relaxed);
                return false;
            }
        }
        if (sameTarget && now < a.UntilMs && toMouth > a.Radius)
        {
            if (DungeonMoveNeedsIssue(bot))
                if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_navlink_approach"))
                {
                    // The carry lane's way round a creature that waits for its carry boss (`BotCarryOrders`).
                    float wx = a.Px, wy = a.Py, wz = a.Pz;
                    BotCarryOrders::WaypointRound(bot, a.Px, a.Py, a.Pz, wx, wy, wz, "dungeon_navlink_approach");
                    BotSteer::MoveTo(bot, wx, wy, wz, "dungeon_navlink_approach");
                }
            return true;
        }
        {
            BotEvent endRow("Travel", "navlink", "approach");
            endRow.Bot(bot).Str("via", "dungeon").UInt("link", a.LinkId)
                .Str("result", toMouth <= a.Radius ? "in_mouth" : !sameTarget ? "target_changed" : "timed_out")
                .Str("reason", reason ? reason : "").Real("to_mouth", toMouth);
            if (!a.TargetGuid.IsEmpty())
                endRow.UInt("target_guid", a.TargetGuid.GetCounter())
                    .Real("target_moved", std::sqrt((a.Tx - tx) * (a.Tx - tx) + (a.Ty - ty) * (a.Ty - ty)));
            endRow.Emit();
        }
        // A link reached or given up on is not approached again within the crossing's cooldown.
        uint32 const cooldownMs = uint32(std::max(0, sBotConfig->Travel.NavLink.CooldownSeconds)) * 1000;
        bool useLink = false;
        for (NavLink const& l : map->second)
            if (l.Id == a.LinkId)
                useLink = l.UseType != 0;
        // A changed target leaves the link open and is probed at once; so does a chain approach whose time ran
        // out (a fight on a long walk across the venom hall), which plans again from where the bot stands.
        if (chaseChanged || a.Chain)
            _navApproachProbeMs.erase(bot->GetGUID());
        else if (toMouth > a.Radius && !useLink)
            _navLinkCooldown[bot->GetGUID()][a.LinkId] = now + cooldownMs;
        _navApproach.erase(held);
        _navApproachCount.store(_navApproach.size(), std::memory_order_relaxed);
        return false;
    }

    uint32& probeMs = _navApproachProbeMs[bot->GetGUID()];
    if (probeMs && getMSTimeDiff(probeMs, now) < BOT_DUNGEON_NAV_APPROACH_PROBE_MS)
        return false;
    probeMs = now ? now : 1;

    // The bot's own walk: one that reaches the target, or stops within a few yards of it, needs no link; nor does a
    // corridor cut at PathGenerator's polygon cap (its end is only the first stretch of a long walk).
    PathGenerator own(bot);
    bool const built = own.CalculatePath(bx, by, bz, tx, ty, tz);
    PathType const ownType = own.GetPathType();
    if (built && ownType == PATHFIND_NORMAL)
        return false;
    // A corridor cut at the polygon cap is only the first stretch of a long walk, so it does not say the
    // walk is short - but a `use` link (an object the party uses to travel, the Den's snow Ethereal Pyre back to the
    // hub) may still be the way: the long walk around it is what the followers took instead. Such a walk is measured by the bot's straight-line gap to the target and only
    // `use` links are considered; the far-side check below still has to put the far mouth nearer the target.
    bool const capped = (ownType & PATHFIND_INCOMPLETE) && own.GetPolyLength() >= MAX_PATH_LENGTH;
    float ownGap = (capped || !built || (ownType & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY)))
        ? bot->GetExactDist(tx, ty, tz) : gap(own.GetActualEndPosition(), tx, ty, tz);
    // A walk that never leaves the bot's own polygon (the Den's entrance landing: the target is on another
    // island, the path is the one polygon) ends at the target in GetActualEndPosition; the bot's own gap to the target is
    // what the walk left.
    if ((ownType & PATHFIND_INCOMPLETE) && own.GetPolyLength() <= 1)
        ownGap = bot->GetExactDist(tx, ty, tz);
    if (ownGap <= BOT_DUNGEON_NAV_APPROACH_SHORT_YARDS)
        return false;

    std::map<uint32, uint32> const& cooldowns = _navLinkCooldown[bot->GetGUID()];

    // A target on another navmesh island is reached over the chain of links that joins the two islands, whatever
    // the straight-line gain of its first crossing: Mor'zahi's Tomb floor to Sszorak crosses the west bridge into the
    // venom hall and the causeway, while the east bridge's far side walks the navmesh toward the target and ends in the
    // entrance corridor. A chase keeps the near-mouth rule below.
    NavChainHop chainHop;
    uint32 chainHops = 0;
    std::string chainTrail;
    bool const chainAsk = targetGuid.IsEmpty() && !(reason && std::string(reason) == "chase");
    bool const chained = chainAsk && PlanNavChain(bot, map->second, tx, ty, tz, chainHop, chainHops, chainTrail);

    NavLink const* best = nullptr;
    bool bestLong = false;
    std::string useRefusal;   // Why the last `use` link considered was refused (the `stalled` ask's row)
    float bestFarGap = 0.0f, bestWalk = 0.0f;
    float nX = 0.0f, nY = 0.0f, nZ = 0.0f, fX = 0.0f, fY = 0.0f, fZ = 0.0f;
    uint32 considered = 0;

    auto consider = [&](NavLink const& link, float nx, float ny, float nz, float ox, float oy, float oz)
    {
        float const toNear = bot->GetExactDist(nx, ny, nz);
        // In the mouth the crossing decides; past the reach, the mouth serves another part of the map.
        if (toNear <= link.Radius || toNear > (link.UseType ? BOT_DUNGEON_NAV_USE_APPROACH_YARDS : BOT_DUNGEON_NAV_APPROACH_YARDS))
            return;
        // Past the polygon cap only a `use` link is a way (above), and only one whose far mouth itself
        // stands nearer the target than the bot does: a long walk that passes a use mouth whose far side merely
        // paths somewhere toward the target does not take it.
        if (capped && (!link.UseType
            || std::sqrt((ox - tx) * (ox - tx) + (oy - ty) * (oy - ty) + (oz - tz) * (oz - tz)) >= ownGap - BOT_DUNGEON_NAV_APPROACH_GAIN_YARDS))
            return;
        if (auto const cd = cooldowns.find(link.Id); cd != cooldowns.end() && now < cd->second)
            return;
        ++considered;

        // The far side must end nearer the target than the bot's own walk does.
        PathGenerator farSide(bot);
        farSide.CalculatePath(ox, oy, oz, tx, ty, tz);
        if (farSide.GetPathType() & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY_START | PATHFIND_NOT_USING_PATH))
            return;
        float const farGap = gap(farSide.GetActualEndPosition(), tx, ty, tz);
        if (farGap >= ownGap - BOT_DUNGEON_NAV_APPROACH_GAIN_YARDS || (best && farGap >= bestFarGap))
        {
            if (link.UseType)
                useRefusal = Trinity::StringFormat("link{}:far_gap:{:.0f}>=own_gap:{:.0f}", link.Id, farGap, ownGap);
            return;
        }

        // The walk to the near mouth: a NORMAL path on the bot's own part of the mesh, ending in the mouth.
        // For a `use` link, a corridor cut at the polygon cap (a walk longer than MAX_PATH_LENGTH polygons: the
        // Den's dream wing to the snow pyre) is the first stretch of the long walk to the mouth when the wider corridor
        // search reaches the mouth's polygon from the bot; the walk is then BotSteer's far leg (`capped_path`), leg after leg.
        PathGenerator toMouth(bot);
        toMouth.CalculatePath(bx, by, bz, nx, ny, nz);
        bool longWalk = false;
        if (toMouth.GetPathType() != PATHFIND_NORMAL || gap(toMouth.GetActualEndPosition(), nx, ny, nz) > link.Radius)
        {
            // Any INCOMPLETE answer: the production query's 1024-node search also runs out short of the cap and answers the
            // explored polygon nearest the mouth (the dream wing ledge's own polygon, anchor_path_polys 1).
            PathType const mouthType = toMouth.GetPathType();
            if (!link.UseType || !(mouthType & PATHFIND_INCOMPLETE) || (mouthType & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH)))
            {
                if (link.UseType)
                    useRefusal = Trinity::StringFormat("link{}:to_mouth_type:{}", link.Id, uint32(mouthType));
                return;
            }
            PathGenerator::LongPathResult const r = toMouth.SearchLongPath(G3D::Vector3(bx, by, bz), G3D::Vector3(nx, ny, nz),
                BOT_DUNGEON_NAV_LONG_SEARCH_NODES, BOT_DUNGEON_NAV_LONG_SEARCH_POLYS);
            if (!r.Reached)
            {
                useRefusal = Trinity::StringFormat("link{}:long_search_unreached:searched={}", link.Id, r.Searched);
                return;
            }
            longWalk = true;
        }

        best = &link;
        bestLong = longWalk;
        bestFarGap = farGap;
        bestWalk = toNear;
        nX = nx; nY = ny; nZ = nz;
        fX = ox; fY = oy; fZ = oz;
    };
    if (chained)
    {
        // The walk to the chain's near mouth: on the bot's own island, so a path that does not end in the mouth is
        // a walk cut at the polygon cap, walked leg after leg when the wider corridor search reaches the mouth.
        PathGenerator toMouth(bot);
        toMouth.CalculatePath(bx, by, bz, chainHop.Nx, chainHop.Ny, chainHop.Nz);
        bool reached = toMouth.GetPathType() == PATHFIND_NORMAL
            && gap(toMouth.GetActualEndPosition(), chainHop.Nx, chainHop.Ny, chainHop.Nz) <= chainHop.Link->Radius;
        bool longWalk = false;
        if (!reached)
        {
            PathGenerator::LongPathResult const r = toMouth.SearchLongPath(G3D::Vector3(bx, by, bz),
                G3D::Vector3(chainHop.Nx, chainHop.Ny, chainHop.Nz), BOT_DUNGEON_NAV_LONG_SEARCH_NODES, BOT_DUNGEON_NAV_LONG_SEARCH_POLYS);
            reached = r.Reached;
            longWalk = r.Reached;
        }
        if (reached)
        {
            best = chainHop.Link;
            bestLong = longWalk;
            bestFarGap = gap(G3D::Vector3(chainHop.Fx, chainHop.Fy, chainHop.Fz), tx, ty, tz);
            bestWalk = bot->GetExactDist(chainHop.Nx, chainHop.Ny, chainHop.Nz);
            nX = chainHop.Nx; nY = chainHop.Ny; nZ = chainHop.Nz;
            fX = chainHop.Fx; fY = chainHop.Fy; fZ = chainHop.Fz;
        }
        else
            useRefusal = Trinity::StringFormat("chain:{}:near_mouth_unreached", chainTrail);
    }
    if (!best)
        for (NavLink const& link : map->second)
        {
            consider(link, link.Ax, link.Ay, link.Az, link.Bx, link.By, link.Bz);
            if (link.Bidirectional && link.Kind != "drop")
                consider(link, link.Bx, link.By, link.Bz, link.Ax, link.Ay, link.Az);
        }

    if (!best)
    {
        if (reason && std::string(reason) == "stalled")
            BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").Str("result", "none").Str("reason", reason)
                .UInt("own_path_type", uint32(ownType)).Real("own_gap", ownGap).UInt("mouths", considered).Str("use_refusal", useRefusal)
                .Real("target_x", tx).Real("target_y", ty).Real("target_z", tz).Emit();
        return false;
    }

    NavApproach approach;
    approach.LinkId = best->Id;
    approach.Tx = tx;
    approach.Ty = ty;
    approach.Tz = tz;
    approach.TargetGuid = targetGuid;
    approach.Nx = nX;
    approach.Ny = nY;
    approach.Nz = nZ;
    approach.Radius = best->Radius;
    approach.Fx = fX;
    approach.Fy = fY;
    approach.Fz = fZ;
    approach.StartZ = bz;
    approach.LastZ = bz;
    approach.ZMs = now ? now : 1;
    approach.CheckMs = now ? now : 1;
    approach.Use = best->UseType != 0;
    approach.Chain = chained && best == chainHop.Link;
    approach.UntilMs = now + (bestLong ? BOT_DUNGEON_NAV_USE_LONG_APPROACH_MS
        : best->UseType ? BOT_DUNGEON_NAV_USE_APPROACH_MS : approach.Chain ? BOT_DUNGEON_NAV_CHAIN_APPROACH_MS : BOT_DUNGEON_NAV_APPROACH_MS);
    // Every member walks to a point of its own inside the mouth, not the mouth coordinate (members that all
    // walk to one mouth point stack under 0.1 yd, as at the Den's pyre mouths). A random
    // bearing and offset within half the radius (at most BOT_DUNGEON_NAV_APPROACH_SPREAD_YD), on the navmesh along a
    // straight walk from the mouth, away from the other members and their spots; the mouth itself when none passes.
    approach.Px = nX;
    approach.Py = nY;
    approach.Pz = nZ;
    {
        float const reach = std::min(BOT_DUNGEON_NAV_APPROACH_SPREAD_YD, best->Radius * 0.5f);
        for (uint32 draw = 0; draw < 8 && reach > 0.5f; ++draw)
        {
            float const a = frand(0.0f, float(2.0 * M_PI));
            float const r = frand(0.5f, reach);
            float px = nX + std::cos(a) * r, py = nY + std::sin(a) * r, pz = nZ;
            bool hit = false;
            if (!BotSteer::MeshRay(bot->GetMap(), bot->GetPhaseShift(), nX, nY, nZ, px, py, pz, hit) || hit
                || std::fabs(pz - nZ) > 2.0f || BotAI::SpotCrowded(bot, px, py, 0.5f))
                continue;
            approach.Px = px;
            approach.Py = py;
            approach.Pz = pz;
            break;
        }
        if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
            ai->ClaimSpot(approach.Px, approach.Py);
    }
    _navApproach[bot->GetGUID()] = approach;
    _navApproachCount.store(_navApproach.size(), std::memory_order_relaxed);

    BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", best->Id).Str("kind", best->Kind)
        .Str("result", "walking").Str("reason", reason ? reason : "")
        .Real("from_x", bx).Real("from_y", by).Real("from_z", bz)
        .Real("near_x", nX).Real("near_y", nY).Real("near_z", nZ)
        .Real("far_x", fX).Real("far_y", fY).Real("far_z", fZ)
        .Real("target_x", tx).Real("target_y", ty).Real("target_z", tz)
        .UInt("own_path_type", uint32(ownType)).Real("own_gap", ownGap).Real("far_gap", bestFarGap)
        .Real("to_mouth", bestWalk).UInt("mouths", considered).Bool("long_walk", bestLong)
        .Str("chain", approach.Chain ? chainTrail : std::string()).UInt("chain_hops", approach.Chain ? chainHops : 0u)
        .Real("point_x", approach.Px).Real("point_y", approach.Py).Real("point_z", approach.Pz).Emit();

    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_navlink_approach"))
    {
        float wx = approach.Px, wy = approach.Py, wz = approach.Pz;
        BotCarryOrders::WaypointRound(bot, approach.Px, approach.Py, approach.Pz, wx, wy, wz, "dungeon_navlink_approach");
        BotSteer::MoveTo(bot, wx, wy, wz, "dungeon_navlink_approach");
    }
    return true;
}

bool BotDungeonMgr::TryNavLinkCross(Player* bot, float tx, float ty, float tz, char const* reason)
{
    // Lock order controller -> nav (BotAI calls this outside UpdateBot too).
    BotRunRef const runRef = bot ? BotRunRef::OfBot(bot->GetGUID()) : BotRunRef();
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;

    // Config-gated (`Bot.Travel.NavLink.Enabled`): the key's off arm is the
    // control, every probe is skipped and the march behaves exactly as it did
    // without nav links.
    if (!sBotConfig->Travel.NavLink.Enabled)
        return false;

    // One hop at a time.
    if (_navHops.find(bot->GetGUID()) != _navHops.end())
        return false;

    // Links are the run's business: no run, no crossing (there is no march left
    // to hand the far mouth back to).
    if (!runRef.Member())
        return false;

    std::map<uint32, std::vector<NavLink>>::const_iterator const map = _navLinks.find(bot->GetMapId());
    if (map == _navLinks.end() || map->second.empty())
        return false;

    float const bx = bot->GetPositionX();
    float const by = bot->GetPositionY();
    float const bz = bot->GetPositionZ();

    uint32 const now = getMSTime();
    uint32 const cooldownMs = uint32(std::max(0, sBotConfig->Travel.NavLink.CooldownSeconds)) * 1000;
    std::map<uint32, uint32>& cooldowns = _navLinkCooldown[bot->GetGUID()];

    // The mouths the bot stands in right now, its cooldown clear. A mouth is the
    // near end A always, and B only when the link is bidirectional; the hop goes
    // to the *other* end. The pathfinder answer is the same whichever mouth
    // matched, so this pass only selects and the path is asked once below.
    NavLink const* chosen = nullptr;
    float farX = 0.0f, farY = 0.0f, farZ = 0.0f;
    float nearX = 0.0f, nearY = 0.0f, nearZ = 0.0f;

    // `swim` mouths overlap (they cover a pool's bed between them): of those the bot stands in, the nearest is taken.
    float chosenDistSq = 0.0f;
    auto inMouth = [&](NavLink const& link, float nx, float ny, float nz, float ox, float oy, float oz)
    {
        if (chosen && !(chosen->Kind == "swim" && link.Kind == "swim"))
            return;
        // A swim mouth holds a bot that has sunk below the shore (on the bed or on its way down), never one that
        // wades at the surface or stands on the shore.
        if (link.Kind == "swim" && bz > oz - BOT_DUNGEON_NAV_SWIM_BELOW_SHORE_YD)
            return;
        float const dx = bx - nx, dy = by - ny, dz = bz - nz;
        float const distSq = dx * dx + dy * dy + dz * dz;
        if (distSq > link.Radius * link.Radius || (chosen && distSq >= chosenDistSq))
            return;
        std::map<uint32, uint32>::const_iterator const cd = cooldowns.find(link.Id);
        if (cd != cooldowns.end() && now < cd->second)
            return;
        chosen = &link;
        chosenDistSq = distSq;
        farX = ox; farY = oy; farZ = oz;
        nearX = nx; nearY = ny; nearZ = nz;
    };

    for (NavLink const& link : map->second)
    {
        inMouth(link, link.Ax, link.Ay, link.Az, link.Bx, link.By, link.Bz);
        if (link.Bidirectional)
            inMouth(link, link.Bx, link.By, link.Bz, link.Ax, link.Ay, link.Az);
        if (chosen && chosen->Kind != "swim")
            break;
    }

    if (!chosen)
        return false;

    // A member does not use a `use` link while its run's tank stands in that link's near mouth: the tank's
    // use_link hold decides the hop and the members follow it across (FollowUseLink). A member that reaches the mouth
    // while the tank holds there would take the snow Ethereal Pyre toward the guide's next point (the stall probe), then the
    // hub pyre back toward the tank, and fight in the dream alone.
    // A recovery's run-back is each member's own walk to the regroup point (the tank may be a runner itself): neither the
    // tank's mouth nor its party gather applies to it.
    bool const runBack = reason && std::string(reason) == "run_back";
    if (chosen->UseType && !runBack)
    {
        if (runRef && runRef->Tank != bot->GetGUID())
            if (Player* const tank = ObjectAccessor::FindConnectedPlayer(runRef->Tank))
                if (tank->IsInWorld() && tank->IsAlive() && tank->GetMap() == bot->GetMap()
                    && tank->GetExactDist(nearX, nearY, nearZ) <= chosen->Radius + BOT_DUNGEON_USE_TANK_MOUTH_SLACK_YD)
                    return false;
    }

    // The re-probe cadence: the march reaches its emit sites every tick, and a
    // path is not free, so a bot that is *in* a mouth asks at most once a second.
    uint32& probeMs = _navProbeMs[bot->GetGUID()];
    if (probeMs && getMSTimeDiff(probeMs, now) < BOT_DUNGEON_NAV_REPROBE_MS)
        return false;
    probeMs = now ? now : 1;

    PathGenerator path(bot);
    bool const reachable = path.CalculatePath(bx, by, bz, tx, ty, tz);
    PathType const type = path.GetPathType();

    // NOPATH (and BLANK / FARFROMPOLY) commits outright; INCOMPLETE commits only
    // when the truncated path makes no net progress toward the target (the
    // reference's own rule); NORMAL never commits.
    bool commit = false;
    // A target on another navmesh island: the chain of links that joins the two islands (PlanNavChain) decides. The
    // link is taken when it is the chain's first crossing and its near mouth is the one the bot stands in, and never
    // otherwise: a bot that has just crossed the west bridge from Mor'zahi's Tomb floor stands in the bridge's far mouth,
    // its walk toward Sszorak ends no nearer, and the rules below would take the bridge back.
    std::string chainTrail;
    bool chainDecides = false;
    // Every swim link of a pool leads to its shore: the nearest mouth is the way out, whatever chain the islands make.
    if (type != PATHFIND_NORMAL && !(reason && std::string(reason) == "chase") && chosen->Kind != "swim")
    {
        NavChainHop hop;
        uint32 hops = 0;
        if (PlanNavChain(bot, map->second, tx, ty, tz, hop, hops, chainTrail))
        {
            chainDecides = true;
            commit = hop.Link == chosen && std::fabs(hop.Nx - nearX) < 0.01f && std::fabs(hop.Ny - nearY) < 0.01f
                && std::fabs(hop.Nz - nearZ) < 0.01f;
        }
        if (!commit)
            chainTrail.clear();
    }
    if (!chainDecides && (!reachable || (type & (PATHFIND_NOPATH | PATHFIND_BLANK | PATHFIND_FARFROMPOLY))))
    {
        commit = true;
        // A `use` link is not a free hop: with no path from here, the bot uses it only when the far mouth gets it
        // nearer the target than it stands (a NOPATH from the far side means no).
        if (chosen->UseType)
        {
            PathGenerator farSide(bot);
            farSide.CalculatePath(farX, farY, farZ, tx, ty, tz);
            G3D::Vector3 const& sideEnd = farSide.GetActualEndPosition();
            float const gx = sideEnd.x - tx, gy = sideEnd.y - ty, gz = sideEnd.z - tz;
            float const farGap = (farSide.GetPathType() & (PATHFIND_NOPATH | PATHFIND_BLANK | PATHFIND_FARFROMPOLY | PATHFIND_FARFROMPOLY_START))
                ? std::numeric_limits<float>::max() : std::sqrt(gx * gx + gy * gy + gz * gz);
            float const sx = bx - tx, sy = by - ty, sz = bz - tz;
            commit = farGap < std::sqrt(sx * sx + sy * sy + sz * sz) - 1.0f;
        }
    }
    else if (!chainDecides && (type & PATHFIND_INCOMPLETE))
    {
        G3D::Vector3 const& end = path.GetActualEndPosition();
        float const sx = bx - tx, sy = by - ty, sz = bz - tz;
        float const ex = end.x - tx, ey = end.y - ty, ez = end.z - tz;
        float const startDist = std::sqrt(sx * sx + sy * sy + sz * sz);
        float const endDist = std::sqrt(ex * ex + ey * ey + ez * ez);
        commit = endDist >= startDist - 1.0f;

        // A bot in a mouth whose navmesh walk to the far mouth stops short of it stands where the mesh does
        // not cross (Shadowfang Keep's loft ramp: the default navmesh splits the ramp, and the walk from the loft mouth to
        // the hallway mouth is INCOMPLETE). Its INCOMPLETE path toward the target can still end nearer the target (a
        // corridor elsewhere, cut about 10 yd on), which the rule above reads as progress, so the link was never taken.
        // The link is taken when the far side's walk to the target ends nearer the target than the bot's own path does.
        if (!commit)
        {
            PathGenerator toFar(bot);
            toFar.CalculatePath(bx, by, bz, farX, farY, farZ);
            G3D::Vector3 const& farEnd = toFar.GetActualEndPosition();
            float const fdx = farEnd.x - farX, fdy = farEnd.y - farY, fdz = farEnd.z - farZ;
            bool const meshCrosses = toFar.GetPathType() == PATHFIND_NORMAL
                && std::sqrt(fdx * fdx + fdy * fdy + fdz * fdz) <= chosen->Radius;
            if (!meshCrosses)
            {
                PathGenerator farSide(bot);
                farSide.CalculatePath(farX, farY, farZ, tx, ty, tz);
                G3D::Vector3 const& sideEnd = farSide.GetActualEndPosition();
                float const gx = sideEnd.x - tx, gy = sideEnd.y - ty, gz = sideEnd.z - tz;
                float const farGap = (farSide.GetPathType() & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY_START))
                    ? std::numeric_limits<float>::max() : std::sqrt(gx * gx + gy * gy + gz * gz);
                commit = farGap < endDist - 1.0f;
            }
        }
    }

    // A bot sunk below the shore in a swim mouth leaves the pool whatever its target's path says: the navmesh snaps a
    // target above the pool (a boss wading at the surface) onto the bed below it, and that walk is no way out.
    if (chosen->Kind == "swim")
        commit = true;

    if (!commit)
        return false;

    // The run's anchor does not start a `use` link's hop (the Den's hub and snow Ethereal Pyres) ahead of
    // its party: in the near mouth it stands until every living bot member passes the walk's question (within
    // `Bot.Dungeon.PartyGatherRadius`, none mid-hop), with the gather hold's bound and rows (hold = use_link). A party
    // left behind in a fight's last seconds crossed after it or not at all. The
    // probe cadence is not spent while it holds, so the hop goes the tick the party has closed up.
    if (chosen->UseType && !runBack)
    {
        if (runRef && runRef->Tank == bot->GetGUID()
            && GatherHold(bot, *runRef, runRef->Gather.LinkGather, now, /*beforeWalk=*/true, "use_link",
                /*movementOverridden=*/false) == PartyHoldDecision::Hold)
        {
            probeMs = 0;
            return true;
        }
    }

    // A `walk` link is a walk (a ramp, stairs): from where the bot stands in the mouth to the near mouth on
    // its own floor, then along the link to the far mouth, judged by the client's ground rules like any walked leg. The
    // jump line straight from the bot to the far mouth ran into the loft floor before the ramp's lip (a bot 3 yd behind
    // the near mouth on the level loft: the line's knee height falls below the floor within 1.5 yd, knee_hit).
    // A `drop` hop also walks to its near mouth first: the mouth is the edge, and the straight line from a bot standing
    // a few yards back on the ledge dives into a steep slope's face before the edge.
    bool const walkLink = chosen->Kind == "walk";
    bool const dropLink = chosen->Kind == "drop";
    // A `swim` link leaves a pool the way a swimmer does: it rises from wherever the bot stands on the bed to the
    // surface above the near mouth (the near mouth's x/y at the far mouth's height), then crosses to the far mouth on
    // the shore. The near mouth lies on the bed; its rise point is the first leg.
    bool const swimLink = chosen->Kind == "swim";
    if (swimLink && chosen->UseType == 0)
        nearZ = farZ;
    bool const viaMouth = chosen->UseType == 0 && (((walkLink || dropLink) && std::hypot(bx - nearX, by - nearY) > 0.5f)
        || swimLink);

    // A jump hop (a link neither `walk` nor `drop`) is a straight spline: its line must clear geometry at knee and head
    // height (BotWalkValidator, Jump). A refused link is not launched, and is not taken or approached by this bot again
    // for BOT_DUNGEON_NAV_REFUSED_COOLDOWN_MS.
    // A `drop` hop walks to the edge and falls off it: it is judged as a walk that drops on purpose (DeliberateDrop: the
    // ground rules and the rays of every walked step, a fall allowed), the way dev-tools/nav-links validates the link.
    // Judged as one straight jump line, its knee ray hits the lip of the edge within half a yard of the near mouth (every
    // drop link of the Soulcoil Well's outer ledge: knee_hit from its own mouth), so the link was never crossed and the
    // approach walked the follower from mouth to mouth.
    {
        BotWalkValidator::Mode const walkMode = BotWalkValidator::CurrentMode();
        if (chosen->UseType == 0 && walkMode != BotWalkValidator::Mode::Off && !bot->GetTransport() && !bot->GetVehicle())
        {
            Movement::PointsArray hopPath = { G3D::Vector3(bx, by, bz), G3D::Vector3(farX, farY, farZ) };
            if (viaMouth)
                hopPath.insert(hopPath.begin() + 1, G3D::Vector3(nearX, nearY, nearZ));
            BotWalkValidator::Options walkOptions;
            walkOptions.Jump = !walkLink && !dropLink;
            walkOptions.DeliberateDrop = dropLink;
            BotWalkValidator::Result const verdict = BotWalkValidator::Validate(bot, hopPath, walkOptions);
            if (!verdict.Ok())
            {
                BotEvent("Travel", "navlink", "cross").Bot(bot).Str("via", "dungeon").UInt("link", chosen->Id)
                    .Str("kind", chosen->Kind)
                    .Str("result", walkMode == BotWalkValidator::Mode::Enforce ? "refused" : "would_refuse")
                    .Str("reason", reason ? reason : "")
                    .Real("from_x", bx).Real("from_y", by).Real("from_z", bz)
                    .Real("near_x", nearX).Real("near_y", nearY).Real("near_z", nearZ)
                    .Real("far_x", farX).Real("far_y", farY).Real("far_z", farZ)
                    .UInt("segment", verdict.Segment).Real("at_x", verdict.X).Real("at_y", verdict.Y)
                    .Real("ground_z", verdict.GroundZ).Real("line_z", verdict.LineZ).Real("detail", verdict.Detail)
                    .Str("why", BotWalkValidator::ReasonName(verdict.Why)).Emit();
                if (walkMode == BotWalkValidator::Mode::Enforce)
                {
                    cooldowns[chosen->Id] = now + std::max(cooldownMs, BOT_DUNGEON_NAV_REFUSED_COOLDOWN_MS);
                    // An approach that led into this mouth ends here, not at the next ask's in_mouth row.
                    if (auto const held = _navApproach.find(bot->GetGUID()); held != _navApproach.end() && held->second.LinkId == chosen->Id)
                    {
                        BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", chosen->Id)
                            .Str("result", "refused").Str("reason", reason ? reason : "")
                            .Real("to_mouth", bot->GetExactDist(held->second.Nx, held->second.Ny, held->second.Nz)).Emit();
                        _navApproach.erase(held);
                        _navApproachCount.store(_navApproach.size(), std::memory_order_relaxed);
                    }
                    return false;
                }
            }
        }
    }

    cooldowns[chosen->Id] = now + cooldownMs;

    // The run's tank using a use link: its followers on the near side walk into that mouth (FollowUseLink).
    if (chosen->UseType)
    {
        if (runRef && runRef->Tank == bot->GetGUID())
        {
            runRef->Nav.TankUseLinkId = chosen->Id;
            runRef->Nav.TankUseLinkMs = now ? now : 1;
        }
    }

    NavHop hop;
    hop.Tx = farX;
    hop.Ty = farY;
    hop.Tz = farZ;
    hop.LinkId = chosen->Id;
    hop.UntilMs = now + (chosen->UseType ? BOT_DUNGEON_NAV_USE_DEADLINE_MS : BOT_DUNGEON_NAV_CROSS_DEADLINE_MS);
    hop.ReemitMs = now ? now : 1;
    hop.UseType = chosen->UseType;
    hop.UseEntry = chosen->UseEntry;
    hop.HasGossip = chosen->HasGossip;
    hop.GossipMenu = chosen->GossipMenu;
    hop.GossipOption = chosen->GossipOption;
    hop.Kind = chosen->Kind;
    hop.Reason = reason ? reason : "";
    hop.Fx = bx;
    hop.Fy = by;
    hop.Fz = bz;
    hop.ViaMouth = viaMouth;
    hop.Swim = swimLink;
    hop.StartMs = now ? now : 1;
    hop.Nx = nearX;
    hop.Ny = nearY;
    hop.Nz = nearZ;
    _navHops[bot->GetGUID()] = hop;
    _navHopsCount.store(_navHops.size(), std::memory_order_relaxed);

    // A near-mouth approach that led here ends with the hop.
    if (auto const held = _navApproach.find(bot->GetGUID()); held != _navApproach.end())
    {
        BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", held->second.LinkId)
            .Str("result", held->second.LinkId == chosen->Id ? "crossing" : "crossing_other").Str("reason", reason ? reason : "")
            .Real("to_mouth", bot->GetExactDist(held->second.Nx, held->second.Ny, held->second.Nz)).Emit();
        _navApproach.erase(held);
        _navApproachCount.store(_navApproach.size(), std::memory_order_relaxed);
    }

    {
        BotEvent ev("Travel", "navlink", "cross");
        ev.Bot(bot).Str("via", "dungeon").UInt("link", chosen->Id).Str("kind", chosen->Kind)
            .Str("result", "hop").Str("reason", hop.Reason)
            .Real("from_x", bx).Real("from_y", by).Real("from_z", bz)
            .Real("far_x", farX).Real("far_y", farY).Real("far_z", farZ).Bool("via_mouth", viaMouth);
        if (!chainTrail.empty())
            ev.Str("chain", chainTrail);
        if (chosen->UseType)
            ev.Str("use_type", chosen->UseType == 1 ? "gameobject" : "creature").UInt("use_entry", chosen->UseEntry)
                .UInt("gossip_menu", chosen->GossipMenu).UInt("gossip_option", chosen->GossipOption);
        ev.Emit();
    }

    if (swimLink)
        TC_LOG_INFO("bots", "Bot '{}' swim link {} ({}): rises from ({:.1f}, {:.1f}, {:.1f}) to ({:.1f}, {:.1f}, {:.1f}), then to ({:.1f}, {:.1f}, {:.1f})",
            bot->GetName(), chosen->Id, hop.Reason, bx, by, bz, nearX, nearY, nearZ, farX, farY, farZ);

    // A `use` link is crossed by using the object (UpdateCross drives it): no spline.
    if (chosen->UseType)
        return true;

    // The straight no-pathfind spline: `generatePath = false` is exactly the
    // fallback `PointMovementGenerator` takes on its own when a path is NOPATH,
    // sent deliberately here.
    // The hop ends before a closed door it would cross; a walk hop's first leg ends at the near mouth.
    float hx = viaMouth ? nearX : farX, hy = viaMouth ? nearY : farY, hz = viaMouth ? nearZ : farZ;
    if (BotDoorRows::CutBotPoint(bot, hx, hy, hz, "dungeon_nav_link") != 2)
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_nav_link"))
            bot->GetMotionMaster()->MovePoint(0, hx, hy, hz, false);
    return true;
}

bool BotDungeonMgr::UpdateCross(Player* bot, uint32 now, bool movementOverridden, Run const& run)
{
    if (!_navHopsCount.load(std::memory_order_relaxed))
        return false;
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    std::map<ObjectGuid, NavHop>::iterator const it = _navHops.find(bot->GetGUID());
    if (it == _navHops.end())
        return false;

    NavHop& hop = it->second;
    // The hop's end, one Travel.navlink.cross row.
    auto crossRow = [&](char const* result)
    {
        BotEvent ev("Travel", "navlink", "cross");
        ev.Bot(bot).Str("via", "dungeon").UInt("link", hop.LinkId).Str("kind", hop.Kind).Str("result", result)
            .Str("reason", hop.Reason)
            .Real("from_x", hop.Fx).Real("from_y", hop.Fy).Real("from_z", hop.Fz)
            .Real("far_x", hop.Tx).Real("far_y", hop.Ty).Real("far_z", hop.Tz);
        if (hop.UseType)
        {
            ev.Str("use_type", hop.UseType == 1 ? "gameobject" : "creature").UInt("use_entry", hop.UseEntry)
                .UInt("gossip_menu", hop.GossipMenu).UInt("gossip_option", hop.GossipOption).Bool("used", hop.Used)
                .Str("use_summary", hop.LastSummary).Str("use_fail", hop.LastFail);
        }
        return ev;
    };

    // A hop yields to a mechanic. A ground/front-arc hazard owns the bot's
    // movement and its escape spline must not be overwritten by the
    // hop's re-emit; a wipe owns it too, unless the member's own recovery order (`BotRecoveryOrders`, a run-back
    // or regroup) took the hop. Either way the hop is *dropped* (one line) and the tick handed
    // back - the per-link cooldown still keeps the crossing from re-committing at
    // once.
    if (movementOverridden || (run.Wipe && !run.Recovery.Holds.count(bot->GetGUID())))
    {
        crossRow("dropped").Str("why", movementOverridden ? "hazard" : "wipe").Emit();
        // A swim hop a mechanic cut short leaves the bot in the pool: its link is free again for the next probe.
        if (hop.Swim)
        {
            _navLinkCooldown[bot->GetGUID()].erase(hop.LinkId);
            TC_LOG_INFO("bots", "Bot '{}' swim link {} dropped ({}) at ({:.1f}, {:.1f}, {:.1f})", bot->GetName(), hop.LinkId,
                movementOverridden ? "hazard" : "wipe", bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        }
        _navHops.erase(it);
        _navHopsCount.store(_navHops.size(), std::memory_order_relaxed);
        return false;
    }

    float const dx = bot->GetPositionX() - hop.Tx;
    float const dy = bot->GetPositionY() - hop.Ty;
    float const dz = bot->GetPositionZ() - hop.Tz;
    float const distance = std::sqrt(dx * dx + dy * dy + dz * dz);

    // A `use` hop. The bot walks to the object, uses it through the core's own handlers and then only waits:
    // no spline, nothing that fights the server's teleport. Crossed = at the far mouth; timed_out = the deadline.
    if (hop.UseType)
    {
        if (distance <= BOT_DUNGEON_NAV_ARRIVE_YARDS)
        {
            crossRow("crossed").Real("distance", distance).Emit();
            _navHops.erase(it);
            _navHopsCount.store(_navHops.size(), std::memory_order_relaxed);
            return true;
        }
        if (now >= hop.UntilMs)
        {
            crossRow("timed_out").Real("distance", distance).UInt("after_s", BOT_DUNGEON_NAV_USE_DEADLINE_MS / 1000).Emit();
            _navHops.erase(it);
            _navHopsCount.store(_navHops.size(), std::memory_order_relaxed);
            return true;
        }
        if (hop.Used || bot->IsBeingTeleported() || (hop.NextTryMs && now < hop.NextTryMs))
            return true;

        BotTravelMgr::PlanHop plan;
        plan.Kind = hop.HasGossip ? 4 : (hop.UseType == 1 ? 1 : 2);
        plan.HasSrc = true;
        plan.Src = WorldLocation(bot->GetMapId(), hop.Nx, hop.Ny, hop.Nz, 0.0f);
        plan.RefType = hop.UseType == 1 ? 2 : 1;
        plan.RefId = hop.UseEntry;
        plan.HasGossip = hop.HasGossip;
        plan.GossipMenuId = hop.GossipMenu;
        plan.GossipOptionId = hop.GossipOption;
        plan.Title = "dungeon nav link use";
        WorldLocation walkTo;
        float walkArrive = 0.0f;
        std::string summary;
        BotTravelMgr::HopFailReason reason = BotTravelMgr::HopFailReason::None;
        BotTravelMgr::HopOutcome const outcome = sBotTravelMgr->ExecutePlanHop(bot, plan, walkTo, walkArrive, summary, reason);
        if (outcome == BotTravelMgr::HopOutcome::Walk)
        {
            if (DungeonMoveNeedsIssue(bot))
                if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_navlink_use"))
                    BotSteer::MoveTo(bot, walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ(), "dungeon_navlink_use");
        }
        else if (outcome == BotTravelMgr::HopOutcome::Wait)
            hop.LastSummary = summary;
        else if (outcome == BotTravelMgr::HopOutcome::Executed)
        {
            hop.Used = true;
            hop.LastSummary = summary;
            BotEvent("Travel", "navlink", "use").Bot(bot).Str("via", "dungeon").UInt("link", hop.LinkId)
                .Str("use_type", hop.UseType == 1 ? "gameobject" : "creature").UInt("use_entry", hop.UseEntry)
                .UInt("gossip_menu", hop.GossipMenu).UInt("gossip_option", hop.GossipOption).Str("summary", summary).Emit();
        }
        else
        {
            hop.LastFail = std::string(BotTravelMgr::HopFailReasonName(reason)) + ": " + summary;
            hop.NextTryMs = now + BOT_DUNGEON_NAV_USE_RETRY_MS;
        }
        return true;
    }

    if (distance <= BOT_DUNGEON_NAV_ARRIVE_YARDS)
    {
        crossRow("crossed").Real("distance", distance).Emit();
        if (hop.Swim)
            TC_LOG_INFO("bots", "Bot '{}' swim link {} out of the pool: reached ({:.1f}, {:.1f}, {:.1f}) from ({:.1f}, {:.1f}, {:.1f}) in {:.1f} s",
                bot->GetName(), hop.LinkId, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), hop.Fx, hop.Fy, hop.Fz,
                getMSTimeDiff(hop.StartMs, now) / 1000.0f);
        _navHops.erase(it);
        _navHopsCount.store(_navHops.size(), std::memory_order_relaxed);
        return true;
    }

    if (now >= hop.UntilMs)
    {
        crossRow("timed_out").Real("distance", distance).UInt("after_s", BOT_DUNGEON_NAV_CROSS_DEADLINE_MS / 1000).Emit();
        if (hop.Swim)
            TC_LOG_INFO("bots", "Bot '{}' swim link {} timed out at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd short",
                bot->GetName(), hop.LinkId, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), distance);
        _navHops.erase(it);
        _navHopsCount.store(_navHops.size(), std::memory_order_relaxed);
        return true;
    }

    // Re-emit the straight spline on the cadence, and whenever the movement slot
    // is no longer the point move this hop installed (a follow/chase stomped it)
    // or that move's spline has finished without reaching the mouth. The hop's
    // own deadline is what bounds the re-issuing.
    bool const pointsToHop = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
    bool const finalized = bot->movespline && bot->movespline->Finalized();

    // A walk hop's first leg ends at the near mouth (within half a yard, or once the bot stands no further
    // from the far mouth than the near mouth does); the next emit walks the link itself.
    bool legSwitched = false;
    if (hop.ViaMouth)
    {
        // A swim hop's first leg is the rise: it ends at the surface point (within a yard, in 3D), never on the
        // bed below it.
        float const mouthToFar = std::hypot(hop.Nx - hop.Tx, hop.Ny - hop.Ty);
        if (hop.Swim
            ? bot->GetExactDist(hop.Nx, hop.Ny, hop.Nz) <= 1.0f
            : (std::hypot(bot->GetPositionX() - hop.Nx, bot->GetPositionY() - hop.Ny) <= 0.5f
                || std::hypot(bot->GetPositionX() - hop.Tx, bot->GetPositionY() - hop.Ty) <= mouthToFar))
        {
            hop.ViaMouth = false;
            legSwitched = true;
        }
    }

    if (legSwitched || !hop.ReemitMs || getMSTimeDiff(hop.ReemitMs, now) >= BOT_DUNGEON_NAV_REEMIT_MS || !pointsToHop || finalized)
    {
        hop.ReemitMs = now ? now : 1;
        float hx = hop.ViaMouth ? hop.Nx : hop.Tx, hy = hop.ViaMouth ? hop.Ny : hop.Ty, hz = hop.ViaMouth ? hop.Nz : hop.Tz;
        if (BotDoorRows::CutBotPoint(bot, hx, hy, hz, "dungeon_nav_link") != 2)
            if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_nav_link"))
                bot->GetMotionMaster()->MovePoint(0, hx, hy, hz, false);
    }

    return true;
}

bool BotDungeonMgr::UpdateStallProbe(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    // A chase whose pathfinder returns NOPATH does
    // not fall back to a straight line the way a point move does - the chase
    // movement generator stops the owner where it stands - so an in-combat
    // close-in across a geometric split freezes the bot *before* any march emit
    // site is reached, `TryNavLinkCross` is never asked, and the crossing cannot
    // fire. This is that missing ask. It is sampled every tick and only probes a
    // bot that has stood within a yard of where it was four seconds ago.
    //
    // Sampled at `UpdateBot`'s top, after `UpdateCross`, so a hop in flight is
    // never fought with; the mouth gate, the once-a-second re-probe cadence
    // (`_navProbeMs`), the per-link cooldown and `Bot.Travel.NavLink.Enabled`
    // all still bound it, and a bot not standing in a mouth returns on the map
    // lookup before a probe.
    NavWatch& watch = _navStall[bot->GetGUID()];
    float const x = bot->GetPositionX();
    float const y = bot->GetPositionY();
    float const z = bot->GetPositionZ();

    // A bot in a `swim` link's near mouth (a pool's bed, where no fight is fought) asks at once: a player who falls
    // into the pool swims out without waiting.
    bool inSwimMouth = false;
    if (auto const links = _navLinks.find(bot->GetMapId()); links != _navLinks.end())
        for (NavLink const& link : links->second)
            if (link.Kind == "swim" && z <= link.Bz - BOT_DUNGEON_NAV_SWIM_BELOW_SHORE_YD
                && bot->GetExactDist(link.Ax, link.Ay, link.Az) <= link.Radius)
            {
                inSwimMouth = true;
                break;
            }

    if (!inSwimMouth)
    {
        if (!watch.LastMoveMs)
        {
            watch.X = x;
            watch.Y = y;
            watch.Z = z;
            watch.LastMoveMs = now ? now : 1;
            return false;
        }

        float const dx = x - watch.X;
        float const dy = y - watch.Y;
        float const dz = z - watch.Z;
        if (dx * dx + dy * dy + dz * dz > 1.0f)
        {
            watch.X = x;
            watch.Y = y;
            watch.Z = z;
            watch.LastMoveMs = now ? now : 1;
            return false;
        }

        if (getMSTimeDiff(watch.LastMoveMs, now) < BOT_DUNGEON_NAV_STALL_MS)
            return false;
    }

    // The same guards the run's own advance is subject to: a wiping run owns its
    // members' movement, and a tick whose movement belongs to a hazard is not
    // ours.
    if (run.Wipe || movementOverridden)
        return false;

    // The target: the creature it cannot close on, else the guide point it is
    // walking to. (The route fallback's own anchor is only reached when no guide
    // step and no pack are current, where nothing is stuck to probe.)
    float tx, ty, tz;
    if (Unit* const victim = bot->GetVictim())
    {
        tx = victim->GetPositionX();
        ty = victim->GetPositionY();
        tz = victim->GetPositionZ();
    }
    else if (BotGuideStep const* const step = CurrentGuideStep(run);
             step && step->HasWorldCoordinate && step->InstanceMap == run.MapId)
    {
        // The row the guide walk heads for (the step's next `path` waypoint, else its point, moved onto the named
        // creature's live spawn as WalkToGuideStep walks it) on its floor. The guide's own point of a raid boss's kill step
        // can lie elsewhere on the map (Sszorak's lies in the entrance hall).
        BotGuideStep const& walkTarget = GuideWalkTarget(run, SpawnAnchoredStep(bot, run, *step));
        tx = walkTarget.WorldX;
        ty = walkTarget.WorldY;
        // The floor the guide walk goes to (GuideStepZ).
        GuideStepZ(bot, run, walkTarget, tz);
    }
    else
        return false;

    if (TryNavLinkCross(bot, tx, ty, tz, "stalled"))
    {
        watch.X = x;
        watch.Y = y;
        watch.Z = z;
        watch.LastMoveMs = now ? now : 1;
        return true;
    }

    return false;
}
