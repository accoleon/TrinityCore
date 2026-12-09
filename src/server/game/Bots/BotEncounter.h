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

#ifndef TRINITYCORE_BOT_ENCOUNTER_H
#define TRINITYCORE_BOT_ENCOUNTER_H

#include "Define.h"
#include <vector>

class Creature;
class Player;
class Unit;

/// Per-encounter rules for a bot raid or party: one row per encounter, keyed by its DungeonEncounter and the boss
/// creature entries (an encounter of several bosses lists each). The rules feed the existing party layers instead of a parallel path:
///   * priority adds: the party's marking tank puts Skull, then Cross, on the living adds of the listed entries
///     (in list order), and the assist's raid-marker step (`BotAI::PickMarkedTarget`) sends the damage there. An
///     add of the list is the party's fight while it is in combat, also when it is passive and targets nobody;
///   * shield aura: while the boss carries it, the tanks fight the marked adds too (the boss takes no damage);
///   * soak: a creature of `CasterEntry` casting `CastSpell` at a party member is answered by the `Soakers` alive
///     non-tank members nearest that member, who stand within `Radius` of it until the cast ends; an `AtCaster` rule
///     is a circle around the casting creature itself (a marker on the floor), answered by the `Soakers` alive
///     non-tank members nearest it;
///   * intercept adds: each living creature of the listed entries is stepped on by the nearest alive member that is
///     neither a tank nor a healer and is not already sent to another one (a fragment that must not reach its boss);
///   * spread adds: while the boss carries no shield aura, the damage dealers split over the living adds of these
///     entries, the add nearest the boss's home first (walking adds that must not reach it).
///   * tank swap: a party tank taunts a boss off another party tank that carries `Stacks` or more of `Aura`
///     while its own stacks are below half of that (each engaged boss of the encounter is looked at).
namespace BotEncounter
{
    struct SoakRule
    {
        uint32 CasterEntry = 0;
        uint32 CastSpell = 0;
        float Radius = 0.0f;
        uint8 Soakers = 0;
        bool AtCaster = false;
    };

    struct TankSwapRule
    {
        uint32 Aura = 0;
        uint8 Stacks = 0;
    };

    struct Policy
    {
        uint32 MapId = 0;
        uint32 DungeonEncounterId = 0;
        std::vector<uint32> BossEntries;
        std::vector<uint32> PriorityAdds;
        uint32 BossShieldAura = 0;
        std::vector<SoakRule> Soaks;
        TankSwapRule TankSwap;
        std::vector<uint32> InterceptAdds;
        std::vector<uint32> SpreadAdds;
    };

    /// The policy whose boss is engaged (alive and in combat) near `bot` on its map, and the nearest such boss;
    /// nullptr when none.
    Policy const* ActivePolicy(Player const* bot, Creature** bossOut = nullptr);
    /// Every engaged boss of `policy` near `bot`.
    std::vector<Creature*> EngagedBosses(Player const* bot, Policy const& policy);
    /// The rank of `entry` in a policy's priority adds on `mapId` (0 = first), -1 when it is no priority add.
    int PriorityRank(uint32 mapId, uint32 entry);
    /// Whether `unit` is a priority add of a policy of its map and is in combat (the party's fight while it lives).
    bool IsPriorityAddInCombat(Unit const* unit);
    /// Whether `unit` is an encounter's walking add (a spread add of a policy of its map), alive and on the move.
    bool IsWalkingSpreadAdd(Unit const* unit);
}

#endif
