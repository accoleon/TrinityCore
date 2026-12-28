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

#ifndef TRINITYCORE_BOT_LEAP_LANDING_H
#define TRINITYCORE_BOT_LEAP_LANDING_H

#include "Define.h"

class Player;
class SpellInfo;
class Unit;
struct Position;

/// The landing of a spell that throws its caster a fixed distance along or against its facing and takes no target (Vengeful Retreat,
/// Fel Rush): where the bot comes down is known only from its facing, so the cast is judged, and the bot turned, before it is pressed.
namespace BotLeapLanding
{
    struct Carry
    {
        float Yd = 0.0f;        // over level ground; 0: the spell carries its caster nowhere, or to a target
        bool Back = false;      // against the facing
        float SpeedXY = 0.0f;   // of a throw against it: the yards a second along the ground, and up as it begins
        float SpeedZ = 0.0f;
    };
    TC_GAME_API Carry CarryOf(SpellInfo const* info);

    struct Ask
    {
        Unit const* Victim = nullptr;       // a rush goes at it; it is seen from where a retreat lands
        Position const* Goal = nullptr;     // the place the bot is on its way to: the landing is no farther from it than the bot is now
        bool Escapes = false;               // the cast is part of an ordered walk, which holds the bot's movement itself
    };
    /// Why \a bot does not press \a info, null when it does, with \a facing the facing it presses it in. A retreat whose way straight
    /// back is refused takes the nearest free side.
    TC_GAME_API char const* Refused(Player* bot, SpellInfo const* info, Ask const& ask, float& facing);
    /// Whether a mechanic of the encounter keeps \a bot on a place of its own (a soak, a cover, a walk-out, an interception, the arena's safe
    /// ground): no charge or leap at a target takes it off there.
    TC_GAME_API bool PlaceHeld(Player const* bot);
    /// Stops \a bot and turns it to \a facing for the cast that follows at once.
    TC_GAME_API void Turn(Player* bot, float facing);
}

#endif // TRINITYCORE_BOT_LEAP_LANDING_H
