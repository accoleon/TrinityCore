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

#include "BotEncounter.h"
#include "Creature.h"
#include "Map.h"
#include "MoveSpline.h"
#include "Group.h"
#include "Player.h"
#include <algorithm>
#include <cmath>

namespace BotEncounter
{
namespace
{
    // How far from the bot an engaged boss is searched for.
    constexpr float BossSearchYards = 150.0f;

    std::vector<Policy> const& Policies()
    {
        static std::vector<Policy> const policies =
        {
            // Nek'zali the Soulcoiler (The Venomous Abyss): the Echoes of Jawae (Tether of Awakening shields her
            // until both die) before the Restless Amani walking to the Soulcoil Well; the Echo's Hungering Pyre is
            // split between the players within 10 yd (ten soak it); Hollowing Strikes stacks on her tank (the other tank takes her
            // at six, once Possession Barrage has resolved). The spell casters break the walking Restless Amani's barriers
            // while she is not tethered. The Soulcoil Well at her home hurts within 10 yd: she is tanked 13 yd from its
            // centre on the entrance side (west), the ranged stand 28 yd and the healers 23 yd from it on her side. An
            // Essence Rend bearer drops its Latent Cultist 30 yd or more from the well, and is dispelled only there and
            // clear of the raid. The target of Possession Barrage walks 30 yd from the raid for the cast.
            {
                3004, 3470, { 259927 },
                { 263050, 261509 },
                1289696,
                { { 263050, 1289855, 10.0f, 10 } },
                { 1284109, 6, { 1284103 } },
                { },
                { 261509 },
                10.0f,
                { 13.0f, float(M_PI), 28.0f, 23.0f, 1.22f, 0.87f },
                { 1287434, 30.0f, 30.0f, 8.0f },
                { { 259927, 1284103, 30.0f } }
            },
            // The Twin Fangs (The Venomous Abyss): Vexhul and Ithraz. The three Spawn of Vexhul that Venomous Emergence
            // calls spit Corrosive Spit lines at players until they die. Ithraz's Stone Breaker slams its tank three
            // times a set, each slam a 90 s stack of its vulnerability (1289092, +33% Stone Breaker damage taken): the
            // other tank takes Ithraz after one set's three slams.
            {
                3004, 3421, { 257361, 257368 },
                { 264023 },
                0,
                { },
                { 1289092, 3 }
            },
            // The Coiled Altar (The Venomous Abyss): Zul'jan and Hex Lord Malacrass. During Soulbinding the fragments of
            // Malacrass creep back to Zul'jan and heal him when they reach him; a player stepping on one erases it.
            {
                3004, 3429, { 257911, 259854 },
                { },
                0,
                { },
                { },
                { 261763 }
            },
            // Ula'tek (The Venomous Abyss): Ula'tek and Gore Rattle. Each Spectral Coil crashes down 6 s after it rises
            // and its damage to the raid falls with every player within 10 yd of it: half the raid stands under each.
            {
                3004, 3492, { 268956, 259555 },
                { },
                0,
                { { 267679, 1299010, 10.0f, 11, true } },
                { },
                { }
            },
        };
        return policies;
    }
}

std::vector<Creature*> EngagedBosses(Player const* bot, Policy const& policy)
{
    std::vector<Creature*> bosses;
    if (!bot || !bot->IsInWorld() || policy.MapId != bot->GetMapId())
        return bosses;
    for (uint32 entry : policy.BossEntries)
        if (Creature* const boss = bot->FindNearestCreature(entry, BossSearchYards, true))
            if (boss->IsInCombat())
                bosses.push_back(boss);
    return bosses;
}

Policy const* ActivePolicy(Player const* bot, Creature** bossOut)
{
    if (bossOut)
        *bossOut = nullptr;
    if (!bot || !bot->IsInWorld() || !bot->GetMap()->IsDungeon())
        return nullptr;

    for (Policy const& policy : Policies())
    {
        std::vector<Creature*> const bosses = EngagedBosses(bot, policy);
        if (bosses.empty())
            continue;
        if (bossOut)
            *bossOut = *std::min_element(bosses.begin(), bosses.end(), [bot](Creature const* a, Creature const* b)
            {
                return bot->GetExactDistSq(a) < bot->GetExactDistSq(b);
            });
        return &policy;
    }
    return nullptr;
}

int PriorityRank(uint32 mapId, uint32 entry)
{
    for (Policy const& policy : Policies())
    {
        if (policy.MapId != mapId)
            continue;
        for (std::size_t i = 0; i < policy.PriorityAdds.size(); ++i)
            if (policy.PriorityAdds[i] == entry)
                return int(i);
    }
    return -1;
}

bool IsWalkingSpreadAdd(Unit const* unit)
{
    Creature const* const creature = unit ? unit->ToCreature() : nullptr;
    if (!creature || !creature->IsAlive() || !creature->GetMap() || creature->movespline->Finalized())
        return false;
    for (Policy const& policy : Policies())
        if (policy.MapId == creature->GetMapId()
            && std::find(policy.SpreadAdds.begin(), policy.SpreadAdds.end(), creature->GetEntry()) != policy.SpreadAdds.end())
            return true;
    return false;
}

bool IsPriorityAddInCombat(Unit const* unit)
{
    Creature const* const creature = unit ? unit->ToCreature() : nullptr;
    return creature && creature->IsAlive() && creature->IsInCombat() && creature->GetMap()
        && PriorityRank(creature->GetMapId(), creature->GetEntry()) >= 0;
}

bool ActiveNoGo(Player const* bot, NoGo& noGo)
{
    noGo = NoGo();
    Creature* boss = nullptr;
    Policy const* const policy = ActivePolicy(bot, &boss);
    if (!policy || policy->NoGoRadius <= 0.0f || !boss)
        return false;
    noGo.Rule = policy;
    noGo.Boss = boss;
    noGo.X = boss->GetHomePosition().GetPositionX();
    noGo.Y = boss->GetHomePosition().GetPositionY();
    noGo.Radius = policy->NoGoRadius;
    return true;
}

bool InsideNoGo(NoGo const& noGo, float x, float y, float clearance)
{
    return noGo.Rule && std::hypot(x - noGo.X, y - noGo.Y) < noGo.Radius + clearance;
}

bool NoGoDetour(NoGo const& noGo, float clearance, float fromX, float fromY, float toX, float toY, float& wx, float& wy)
{
    if (!noGo.Rule)
        return false;
    float const radius = noGo.Radius + clearance;
    // A walker already inside leaves by the straight line.
    if (std::hypot(fromX - noGo.X, fromY - noGo.Y) < radius)
        return false;
    // The segment's nearest point to the centre.
    float const dx = toX - fromX;
    float const dy = toY - fromY;
    float const lengthSq = dx * dx + dy * dy;
    float t = lengthSq > 0.0f ? ((noGo.X - fromX) * dx + (noGo.Y - fromY) * dy) / lengthSq : 0.0f;
    t = std::clamp(t, 0.0f, 1.0f);
    float const nearX = fromX + t * dx;
    float const nearY = fromY + t * dy;
    if (std::hypot(nearX - noGo.X, nearY - noGo.Y) >= radius)
        return false;

    // Round the rim on the shorter side, by the rim points every 30 degrees: the next one ahead of the walker's own
    // bearing (a fixed point, so a walk re-planned every tick keeps its waypoint until it gets there).
    constexpr float RimStep = float(M_PI) / 6.0f;
    float const fromAngle = std::atan2(fromY - noGo.Y, fromX - noGo.X);
    float const toAngle = std::atan2(toY - noGo.Y, toX - noGo.X);
    float const diff = std::remainder(toAngle - fromAngle, float(2.0 * M_PI));
    float const sign = diff < 0.0f ? -1.0f : 1.0f;
    // The next rim point at least 10 degrees ahead, but never past the destination's own bearing.
    float const ahead = fromAngle + sign * 0.17f;
    float next = sign > 0.0f ? std::ceil(ahead / RimStep) * RimStep : std::floor(ahead / RimStep) * RimStep;
    if (std::fabs(std::remainder(next - fromAngle, float(2.0 * M_PI))) > std::fabs(diff))
        next = toAngle;
    float const ring = radius / std::cos(RimStep / 2.0f) + 1.0f;
    wx = noGo.X + std::cos(next) * ring;
    wy = noGo.Y + std::sin(next) * ring;
    return true;
}

bool DispelHeld(Unit const* unit, uint32 auraId)
{
    Player const* const bearer = unit ? unit->ToPlayer() : nullptr;
    if (!bearer || !auraId || !bearer->IsInWorld())
        return false;
    bool listed = false;
    for (Policy const& policy : Policies())
        if (policy.Carried.Aura == auraId && policy.MapId == bearer->GetMapId())
            listed = true;
    if (!listed)
        return false;

    NoGo noGo;
    if (!ActiveNoGo(bearer, noGo) || noGo.Rule->Carried.Aura != auraId)
        return false;
    if (std::hypot(bearer->GetPositionX() - noGo.X, bearer->GetPositionY() - noGo.Y) < noGo.Rule->Carried.DispelMinYd)
        return true;
    if (Group const* const group = bearer->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const member = reference.GetSource();
            if (member && member != bearer && member->IsAlive() && member->IsInMap(bearer)
                && bearer->GetExactDist2d(member) < noGo.Rule->Carried.DispelClearYd)
                return true;
        }
    return false;
}

bool DetourFor(Player const* bot, float& x, float& y, float& z)
{
    NoGo noGo;
    if (!bot || !ActiveNoGo(bot, noGo))
        return false;
    float const clearance = bot->GetCombatReach() + 1.0f;
    bool rewritten = false;
    // A walk from outside the disk to a point inside it (a chase after a unit in the well) stops at the rim on that
    // point's bearing.
    if (InsideNoGo(noGo, x, y, clearance) && !InsideNoGo(noGo, bot->GetPositionX(), bot->GetPositionY(), clearance))
    {
        float const dx = x - noGo.X;
        float const dy = y - noGo.Y;
        float const angle = std::hypot(dx, dy) > 0.5f ? std::atan2(dy, dx)
            : std::atan2(bot->GetPositionY() - noGo.Y, bot->GetPositionX() - noGo.X);
        x = noGo.X + std::cos(angle) * (noGo.Radius + clearance + 0.5f);
        y = noGo.Y + std::sin(angle) * (noGo.Radius + clearance + 0.5f);
        z = bot->GetPositionZ();
        bot->UpdateAllowedPositionZ(x, y, z);
        rewritten = true;
    }
    float wx = 0.0f;
    float wy = 0.0f;
    if (!NoGoDetour(noGo, clearance, bot->GetPositionX(), bot->GetPositionY(), x, y, wx, wy))
        return rewritten;
    x = wx;
    y = wy;
    z = bot->GetPositionZ();
    bot->UpdateAllowedPositionZ(x, y, z);
    return true;
}
}
