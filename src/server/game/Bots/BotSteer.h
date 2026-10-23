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

#ifndef TRINITY_BOT_STEER_H
#define TRINITY_BOT_STEER_H

#include "Define.h"

class Player;
class Unit;

/**
 * Every bot walk steers within a visible horizon. Planning (the Router, the guide, a dungeon route, a
 * vendor or a dig site) gives the target point; the movement toward it is a navmesh path to a point at
 * most `STEER_HORIZON_YD` (2D) ahead, re-planned from the bot's new position when that leg ends. A
 * target inside the horizon is pathed directly. TrinityCore is therefore never asked for a path whose
 * destination lies in an unloaded mmap tile, which it would answer with a straight-line shortcut
 * (`PATHFIND_NOT_USING_PATH`).
 *
 * A leg beyond the horizon goes along the 2D bearing bot -> target, and when the navmesh has no path to
 * that point, along bearings +30, -30, +60, -60 degrees. When none is pathable nothing new is issued and
 * the caller's own stall/deadline logic decides. Arrival is always the caller's range check: a leg point
 * is never an arrival.
 *
 * Events: `Travel.steer.leg` per issued leg, `Travel.steer.blocked` when every bearing fails
 * (docs/bot-events.md).
 */
namespace BotSteer
{
    constexpr float STEER_HORIZON_YD = 80.0f;   // the longest leg, 2D
    constexpr float LEG_REPLAN_YD = 10.0f;      // a leg point this close takes the next leg

    struct Issue
    {
        bool Issued = false;        // a MovePoint was sent this call
        float X = 0.0f, Y = 0.0f, Z = 0.0f; // where it was sent (the target or a leg point)
        bool Leg = false;           // the point is a horizon leg, not the target
        char const* DstShortcut = "none"; // PathGenerator's shortcut cause for the direct path to the target
    };

    /// Steers `bot` toward (x, y, z). Returns true when a new point movement was issued. The same target
    /// (within `sameTargetYd`) is not re-issued while its point movement runs, except to take the next leg
    /// when the bot is within LEG_REPLAN_YD of the current leg point. `caller` is a static string tag.
    TC_GAME_API bool MoveTo(Player* bot, float x, float y, float z, char const* caller, Issue* issue = nullptr, float sameTargetYd = 0.5f);

    /// Chase/follow beyond the horizon: when `target` is more than STEER_HORIZON_YD (2D) away the bot steers to
    /// its current position through MoveTo and this returns true, so the caller skips its MoveChase/MoveFollow.
    /// Inside the horizon it returns false and the caller's chase/follow runs unchanged.
    TC_GAME_API bool SteerBeyondHorizon(Player* bot, Unit const* target, char const* caller);
}

#endif
