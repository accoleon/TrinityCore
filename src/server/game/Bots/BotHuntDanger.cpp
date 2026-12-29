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
#include "BotHuntDanger.h"
#include "BotAggroMap.h"
#include "BotConfig.h"
#include "BotDungeonMgrInternal.h"
#include "BotNavLinks.h"
#include "BotQuestMgrInternal.h"
#include "BotSteer.h"
#include "CellImpl.h"
#include "CreatureData.h"
#include "CreatureGroups.h"
#include "DB2Stores.h"
#include "GridNotifiersImpl.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "World.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <set>

namespace BotHunt
{
namespace
{
    constexpr float TRACK_SEC = 60.0f;          // how far ahead a patrol's walk is read
    constexpr float WANDER_CHANCE = 0.5f;       // a wanderer whose area, not whose place, reaches the spot
    constexpr float SPAWN_NEIGHBOUR_YD = 20.0f; // an equal-level creature's reach, for creatures known by their spawn only
    constexpr float FLOOR_DZ_YD = 12.0f;

    float Flat(Position const& a, G3D::Vector3 const& p) { return std::hypot(a.GetPositionX() - p.x, a.GetPositionY() - p.y); }

    bool CoversNow(Player* bot, Threat const& t, G3D::Vector3 const& p, float margin)
    {
        if (Flat(t.At, p) > t.Reach + margin)
            return false;
        float yd = 0.0f;
        return BotAggroMap::CoversSegmentFrom(t.C, t.At, bot, p, p, yd, nullptr, margin);
    }

    bool CoversWandering(Threat const& t, G3D::Vector3 const& p, float margin)
    {
        return t.Wander > 0.0f && Flat(t.Home, p) <= t.Reach + margin + t.Wander && std::fabs(t.Home.GetPositionZ() - p.z) <= CREATURE_Z_ATTACK_RANGE * 2.0f;
    }

    bool CoversOnTrack(Threat& t, G3D::Vector3 const& p, float margin, float seconds)
    {
        if (!t.TrackRead)
        {
            t.TrackRead = true;
            if (uint32 const path = BotDungeonDetail::PatrolPathOf(t.C))
                t.Track = BotDungeonDetail::PatrolTrackOf(t.C, path, TRACK_SEC);
        }
        return !t.Track.empty() && std::fabs(t.At.GetPositionZ() - p.z) <= CREATURE_Z_ATTACK_RANGE * 4.0f
            && BotHuntRules::TrackComesWithin(t.Track, p.x, p.y, t.Reach + margin, std::min(seconds, TRACK_SEC));
    }

    BotHuntRules::Fighter FighterOf(Player* bot, Creature* c, float damagePerSec, float chance)
    {
        BotHuntRules::Fighter f;
        f.Chance = chance;
        f.KillSec = damagePerSec > 0.0f ? float(HealthForBot(bot, c) / damagePerSec) : sBotConfig->Target.Hunt.DefaultKillSec;
        float const swing = (c->GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE) + c->GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE)) * 0.5f
            * c->GetDamageMultiplierForTarget(bot);
        float const landed = float(Unit::CalcArmorReducedDamage(c, bot, uint32(std::max(0.0f, swing)), nullptr, BASE_ATTACK));
        float const sec = std::max(0.5f, float(c->GetBaseAttackTime(BASE_ATTACK)) / 1000.0f);
        f.LossPerSec = landed / sec / float(std::max<uint64>(1, bot->GetMaxHealth()));
        return f;
    }

    bool FormationHelps(Creature* target, Creature* other)
    {
        CreatureGroup const* const group = target->GetFormation();
        if (!group || group != other->GetFormation() || !target->GetSpawnId())
            return false;
        FormationInfo const* const info = sFormationMgr->GetFormationInfo(target->GetSpawnId());
        if (!info)
            return false;
        if (group->GetLeader() == target)
            return (info->GroupAI & FLAG_MEMBERS_ASSIST_LEADER) != 0;
        return (info->GroupAI & FLAG_LEADER_ASSISTS_MEMBER) != 0
            && (other == group->GetLeader() || (info->GroupAI & FLAG_MEMBERS_ASSIST_LEADER) != 0);
    }

    void Read(Player* bot, std::vector<Creature*> const& found, Surroundings& out)
    {
        int32 const above = sBotConfig->Target.MaxLevelAbove;
        for (Creature* c : found)
        {
            if (!c->IsAlive())
                continue;
            out.All.push_back(c);
            if (!BotAggroMap::IsThreat(c, bot, /*evading*/ true))
                continue;
            Threat t;
            t.C = c;
            t.Home = c->GetHomePosition();
            t.At = c->IsInEvadeMode() ? t.Home : c->GetPosition();
            t.Reach = BotAggroMap::Reach(c, bot);
            if (c->GetDefaultMovementType() == RANDOM_MOTION_TYPE)
                t.Wander = c->GetWanderDistance();
            t.Avoid = BotAggroMap::Classify(c, bot, above, t.Why) == BotAggroMap::Kind::Avoid;
            out.Threats.push_back(std::move(t));
        }
    }

    struct AnyLiving
    {
        bool operator()(Creature* c) const { return c && c->IsAlive() && !c->IsTotem() && !c->IsPet(); }
    };
}

double HealthForBot(Player* bot, Creature* c)
{
    return double(c->GetMaxHealth()) * c->GetHealthMultiplierForTarget(bot);
}

Surroundings Look(Player* bot, float radius)
{
    std::vector<Creature*> found;
    AnyLiving check;
    Trinity::CreatureListSearcher searcher(bot, found, check);
    Cell::VisitAllObjects(bot, searcher, radius);
    Surroundings out;
    Read(bot, found, out);
    return out;
}

Surroundings LookAt(Player* bot, float x, float y, float radius)
{
    std::vector<Creature*> found;
    AnyLiving check;
    Trinity::CreatureListSearcher searcher(bot, found, check);
    Cell::VisitGridObjects(x, y, bot->GetMap(), searcher, radius);
    Surroundings out;
    Read(bot, found, out);
    return out;
}

Danger Of(Player* bot, Surroundings& around, Creature* target, G3D::Vector3 const& spot, float damagePerSec, float untilSec)
{
    float const margin = sBotConfig->Target.Hunt.MarginYd;
    float const assist = sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS);
    int32 const above = sBotConfig->Target.MaxLevelAbove;

    Danger out;
    std::vector<BotHuntRules::Fighter> fighters{ FighterOf(bot, target, damagePerSec, 1.0f) };
    out.KillSec = fighters[0].KillSec;
    std::set<Creature const*> joined{ target };
    auto join = [&](Creature* c, bool avoid, char const* why, float chance)
    {
        if (!joined.insert(c).second)
            return;
        fighters.push_back(FighterOf(bot, c, damagePerSec, chance));
        out.Members.push_back(c);
        out.Blocked |= avoid;
        ++out.Joins;
        if (out.Joins <= 4)
            out.Who += Trinity::StringFormat("{}{}:{}@{:.0f}", out.Who.empty() ? "" : ",", c->GetEntry(), why,
                std::hypot(c->GetPositionX() - spot.x, c->GetPositionY() - spot.y));
    };
    // The target's own helpers first: those near it answer its call, its formation fights with it.
    for (Creature* c : around.All)
    {
        if (c == target)
            continue;
        bool const near = target->CallsOthers() && c->GetExactDist(target) <= assist + c->GetCombatReach();
        bool const helps = near && c->CanAssistTo(target, bot);
        if (!helps && !FormationHelps(target, c))
            continue;
        char const* why = "";
        join(c, BotAggroMap::Classify(c, bot, above, why) == BotAggroMap::Kind::Avoid, helps ? "helps" : "formation", 1.0f);
    }
    float const until = untilSec + out.KillSec;
    for (Threat& t : around.Threats)
    {
        if (joined.count(t.C))
            continue;
        if (CoversNow(bot, t, spot, margin))
            join(t.C, t.Avoid, "reach", 1.0f);
        else if (CoversOnTrack(t, spot, margin, until))
            join(t.C, t.Avoid, "patrol", 1.0f);
        else if (CoversWandering(t, spot, margin))
            join(t.C, t.Avoid, "wanders", WANDER_CHANCE);
    }
    out.Loss = BotHuntRules::LossShare(std::move(fighters));
    return out;
}

Threat const* Covering(Player* bot, Surroundings& around, G3D::Vector3 const& p, float margin, float trackSec, Creature const* except, bool nowOnly)
{
    for (Threat& t : around.Threats)
        if (t.C != except && (CoversNow(bot, t, p, margin)
            || (!nowOnly && (CoversWandering(t, p, margin) || CoversOnTrack(t, p, margin, trackSec)))))
            return &t;
    return nullptr;
}

uint32 CoveringPath(Player* bot, Surroundings const& around, std::vector<G3D::Vector3> const& path, float margin, Creature const* except,
    uint32& avoid)
{
    avoid = 0;
    if (path.empty())
        return 0;
    float x0 = path[0].x, x1 = x0, y0 = path[0].y, y1 = y0;
    for (G3D::Vector3 const& p : path)
    {
        x0 = std::min(x0, p.x);
        x1 = std::max(x1, p.x);
        y0 = std::min(y0, p.y);
        y1 = std::max(y1, p.y);
    }
    uint32 count = 0;
    for (Threat const& t : around.Threats)
    {
        float const r = t.Reach + margin;
        float const x = t.At.GetPositionX(), y = t.At.GetPositionY();
        if (t.C == except || x < x0 - r || x > x1 + r || y < y0 - r || y > y1 + r)
            continue;
        float line = 0.0f;
        if (!BotAggroMap::CoversPath(t.C, bot, path, 0, line, nullptr, margin))
            continue;
        ++count;
        avoid += t.Avoid ? 1 : 0;
    }
    return count;
}

Danger OfSpawn(Player* bot, SpawnPicture& picture, G3D::Vector3 const& p)
{
    Map* const map = bot->GetMap();
    uint32 const grid = Trinity::ComputeGridCoord(p.x, p.y).GetId();
    auto itr = picture.ByGrid.find(grid);
    if (itr == picture.ByGrid.end())
    {
        itr = picture.ByGrid.emplace(grid, std::vector<SpawnPicture::Spawn>()).first;
        if (GridObjectGuidsMap const* const guids = sObjectMgr->GetMapObjectGuids(map->GetId(), map->GetDifficultyID()))
            if (auto const cell = guids->find(grid); cell != guids->end())
                for (ObjectGuid::LowType spawnId : cell->second.creatures)
                {
                    CreatureData const* const data = sObjectMgr->GetCreatureData(spawnId);
                    CreatureTemplate const* const info = data ? sObjectMgr->GetCreatureTemplate(data->id) : nullptr;
                    if (!info || info->type == CREATURE_TYPE_CRITTER || (info->flags_extra & (CREATURE_FLAG_EXTRA_CIVILIAN | CREATURE_FLAG_EXTRA_TRIGGER))
                        || (data->phaseId && !bot->GetPhaseShift().HasPhase(data->phaseId)))
                        continue;
                    FactionTemplateEntry const* const theirs = sFactionTemplateStore.LookupEntry(info->faction);
                    FactionTemplateEntry const* const mine = bot->GetFactionTemplateEntry();
                    if (!theirs || !mine || !theirs->IsHostileTo(mine))
                        continue;
                    itr->second.push_back({ data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY(), data->spawnPoint.GetPositionZ(),
                        info->Classification != CreatureClassifications::Normal && !bot->GetGroup() });
                }
    }
    Danger out;
    // Each neighbour is taken for a fight like the target's: its own numbers are read once its grid is loaded.
    BotHuntRules::Fighter const one{ sBotConfig->Target.Hunt.DefaultKillSec, sBotConfig->Target.Hunt.DefaultLoss / std::max(1.0f, sBotConfig->Target.Hunt.DefaultKillSec), 1.0f };
    std::vector<BotHuntRules::Fighter> fighters{ one };
    out.KillSec = one.KillSec;
    for (SpawnPicture::Spawn const& s : itr->second)
    {
        float const d = std::hypot(s.X - p.x, s.Y - p.y);
        if (d < 0.5f || d > SPAWN_NEIGHBOUR_YD || std::fabs(s.Z - p.z) > CREATURE_Z_ATTACK_RANGE * 2.0f)
            continue;
        fighters.push_back(one);
        ++out.Joins;
        out.Blocked |= s.Avoid;
    }
    out.Loss = BotHuntRules::LossShare(std::move(fighters));
    return out;
}

bool Joinable(Creature const* c)
{
    if (c->GetTapList().size() >= CREATURE_TAPPERS_SOFT_CAP)
        return false;
    return c->IsElite() || std::ranges::count(BotQuestDetail::GetCreatureSpawnPoints(c->GetEntry()), c->GetMapId(),
        &BotQuestDetail::BotCreatureSpawnPoint::Map) == 1;
}

bool Walk(Player* bot, G3D::Vector3 const& from, G3D::Vector3 const& to, std::vector<G3D::Vector3>& path)
{
    PathGenerator generator(bot);
    generator.CalculatePath(from.x, from.y, from.z, to.x, to.y, to.z, false);
    Movement::PointsArray const& points = generator.GetPath();
    if (points.size() < 2 || (generator.GetPathType() & (PATHFIND_NOPATH | PATHFIND_SHORTCUT | PATHFIND_INCOMPLETE | PATHFIND_NOT_USING_PATH)))
        return false;
    path.assign(points.begin(), points.end());
    return (path.back() - to).length() <= 4.0f;
}

bool LongWalk(Player* bot, G3D::Vector3 const& from, G3D::Vector3 const& to, std::vector<G3D::Vector3>& path)
{
    constexpr uint32 SEARCH_NODES = 8192;
    constexpr uint32 SEARCH_POLYS = 2048;
    constexpr float MOUTH_YD = 200.0f;
    PathGenerator const generator(bot);
    auto const search = [&](G3D::Vector3 const& start, G3D::Vector3 const& end, Movement::PointsArray& way)
    {
        way.clear();
        return generator.SearchLongPath(start, end, SEARCH_NODES, SEARCH_POLYS, nullptr, 0, &way).Reached
            && way.size() >= 2 && (way.back() - end).length() <= 4.0f;
    };
    Movement::PointsArray way;
    if (search(from, to, way))
    {
        path.assign(way.begin(), way.end());
        return true;
    }
    if (bot->GetMap()->Instanceable())
        return false;
    auto const over = [&](G3D::Vector3 const& nearMouth, G3D::Vector3 const& farMouth)
    {
        Movement::PointsArray rest;
        if ((nearMouth - from).length() > MOUTH_YD || (farMouth - to).length() > MOUTH_YD
            || !search(from, nearMouth, way) || !search(farMouth, to, rest))
            return false;
        path.assign(way.begin(), way.end());
        path.insert(path.end(), rest.begin(), rest.end());
        return true;
    };
    std::shared_ptr<BotNavLinks::Links const> const links = BotNavLinks::Of(bot->GetMapId());
    return std::ranges::any_of(*links, [&](BotNavLinks::Link const& link)
    {
        if (link.Kind != "walk" && link.Kind != "drop")
            return false;
        G3D::Vector3 const a(link.Ax, link.Ay, link.Az), b(link.Bx, link.By, link.Bz);
        return over(a, b) || (link.Bidirectional && link.Kind == "walk" && over(b, a));
    });
}

namespace
{
    float LengthOf(std::vector<G3D::Vector3> const& path)
    {
        float yd = 0.0f;
        for (std::size_t i = 1; i < path.size(); ++i)
            yd += (path[i] - path[i - 1]).length();
        return yd;
    }

    constexpr float OPEN_ABOVE_YD = 40.0f;      // a cave's ceiling this high leaves room to land under it

    /// Dry floor near \a z at (\a x, \a y); \a openSky: nothing within OPEN_ABOVE_YD above it.
    bool FloorAt(Player* bot, float x, float y, float z, bool openSky, G3D::Vector3& out)
    {
        Map* const map = bot->GetMap();
        PhaseShift const& ps = bot->GetPhaseShift();
        float const floor = map->GetHeight(ps, x, y, z + FLOOR_DZ_YD, true, FLOOR_DZ_YD * 2.0f);
        if (floor <= INVALID_HEIGHT || std::fabs(floor - z) > FLOOR_DZ_YD)
            return false;
        if (map->GetLiquidStatus(ps, x, y, floor, {}, nullptr, bot->GetCollisionHeight()) & (LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER))
            return false;
        if (openSky && std::fabs(BotSteer::TopSurface(map, ps, x, y, floor) - floor) > 1.5f
            && !bot->GetMap()->isInLineOfSight(ps, x, y, floor + 2.0f, x, y, floor + OPEN_ABOVE_YD, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
            return false;
        out = G3D::Vector3(x, y, floor);
        return true;
    }
}

bool FindLanding(Player* bot, Surroundings& around, Creature* target, float standOff, float trackSec, bool openSky, G3D::Vector3& out,
    std::string& why)
{
    constexpr uint32 HEADINGS = 16;
    constexpr uint32 MAX_PATHS = 10;
    float const margin = sBotConfig->Target.Hunt.MarginYd;
    float const own = target->IsHostileTo(bot) ? BotAggroMap::Reach(target, bot) : 0.0f;
    // A ranged bot opens from where it lands; a melee bot lands just outside the target's own reach and walks in.
    std::vector<float> rings;
    if (standOff > 0.0f)
        rings = { standOff - 3.0f, standOff - 8.0f, standOff - 14.0f };
    else
        rings = { std::max(own + 3.0f, 12.0f), std::max(own + 9.0f, 18.0f), 14.0f, 9.0f };
    uint32 noFloor = 0, covered = 0, noSight = 0, noWalk = 0, paths = 0;
    float const tx = target->GetPositionX(), ty = target->GetPositionY(), tz = target->GetPositionZ();
    float const base = std::atan2(bot->GetPositionY() - ty, bot->GetPositionX() - tx);
    // A ranged bot that flew in needs no walk to a creature standing off the navmesh: it fights from where it sees it.
    bool sightOnly = false;
    G3D::Vector3 sight;
    for (float const ring : rings)
    {
        if (ring < 5.0f)
            continue;
        for (uint32 k = 0; k < HEADINGS; ++k)
        {
            // The bot's own side of the target first.
            float const side = float((k + 1) / 2) * (k % 2 ? 1.0f : -1.0f);
            float const a = base + side * 2.0f * float(M_PI) / float(HEADINGS);
            G3D::Vector3 p(tx + std::cos(a) * ring, ty + std::sin(a) * ring, tz);
            // The reach is tested at the floor's own height: a creature on another level does not cover it.
            if (!FloorAt(bot, p.x, p.y, tz, openSky, p))
            {
                ++noFloor;
                continue;
            }
            if (Covering(bot, around, p, margin, trackSec, target))
            {
                ++covered;
                continue;
            }
            if (standOff > 0.0f && !target->IsWithinLOS(p.x, p.y, p.z + 2.0f))
            {
                ++noSight;
                continue;
            }
            if (++paths > MAX_PATHS)
            {
                if (sightOnly)
                {
                    out = sight;
                    return true;
                }
                why = Trinity::StringFormat("no landing: {} covered, {} without floor, {} without sight, {} without a clear walk", covered, noFloor, noSight, noWalk);
                return false;
            }
            std::vector<G3D::Vector3> path;
            uint32 avoid = 0;
            bool const walks = Walk(bot, p, G3D::Vector3(tx, ty, tz), path);
            if (!walks && standOff > 0.0f && openSky && !sightOnly)
            {
                sightOnly = true;
                sight = p;
            }
            if (!walks || LengthOf(path) > ring * 1.6f + 8.0f
                || (standOff <= 0.0f && CoveringPath(bot, around, path, 0.0f, target, avoid)))
            {
                ++noWalk;
                continue;
            }
            out = p;
            return true;
        }
    }
    if (sightOnly)
    {
        out = sight;
        return true;
    }
    why = Trinity::StringFormat("no landing: {} covered, {} without floor, {} without sight, {} without a clear walk", covered, noFloor, noSight, noWalk);
    return false;
}

bool FindSafePoint(Player* bot, Surroundings& around, G3D::Vector3 const& from, float trackSec, G3D::Vector3& out, bool& crosses)
{
    constexpr uint32 HEADINGS = 16;
    constexpr uint32 MAX_PATHS = 12;
    float const margin = sBotConfig->Target.Hunt.MarginYd;
    uint32 paths = 0;
    bool found = false;
    crosses = true;
    for (float const ring : { 10.0f, 18.0f, 28.0f, 40.0f, 55.0f, 75.0f })
        for (uint32 k = 0; k < HEADINGS && paths < MAX_PATHS; ++k)
        {
            float const a = float(k) * 2.0f * float(M_PI) / float(HEADINGS);
            G3D::Vector3 p(from.x + std::cos(a) * ring, from.y + std::sin(a) * ring, from.z);
            if (!FloorAt(bot, p.x, p.y, from.z, false, p) || Covering(bot, around, p, margin, trackSec, nullptr))
                continue;
            ++paths;
            std::vector<G3D::Vector3> path;
            if (!Walk(bot, from, p, path) || LengthOf(path) > ring * 2.0f + 10.0f)
                continue;
            // The creatures that cover the start are left behind; the walk must not enter another's reach.
            uint32 avoid = 0;
            uint32 const start = CoveringPath(bot, around, { from }, 0.0f, nullptr, avoid);
            if (CoveringPath(bot, around, path, 0.0f, nullptr, avoid) <= start)
            {
                out = p;
                crosses = false;
                return true;
            }
            if (!found)
            {
                out = p;
                found = true;
            }
        }
    return found;
}
}
