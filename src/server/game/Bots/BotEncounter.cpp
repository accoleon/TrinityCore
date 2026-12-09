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
#include "Player.h"
#include <algorithm>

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
            // at six). The spell casters break the walking Restless Amani's barriers while she is not tethered.
            {
                3004, 3470, { 259927 },
                { 263050, 261509 },
                1289696,
                { { 263050, 1289855, 10.0f, 10 } },
                { 1284109, 6 },
                { },
                { 261509 }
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
}
