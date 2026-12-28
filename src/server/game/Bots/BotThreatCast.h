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

#ifndef TRINITYCORE_BOT_THREAT_CAST_H
#define TRINITYCORE_BOT_THREAT_CAST_H

#include "Define.h"
#include "ObjectGuid.h"

/// The hits of a member's last casts, summed until each is learned (`BotThreatPictures::NoteHit`).
struct BotThreatCast
{
    uint32 Spec = 0;
    uint32 Spell = 0;
    ObjectGuid Target;
    uint32 LandMs = 0;                  // when it lands
    float Power = 1.0f;                 // the member's attack or spell power, the higher
    float OnTarget = 0.0f;
    float Beside = 0.0f;                // the most one other creature took
    ObjectGuid BesideGuid;
    float BesideNow = 0.0f;
    float BesideYd = 0.0f;              // how far from the target the farthest other creature stood
};

/// The strikes of a member that no cast of the moment set off: ground it laid, a weapon's proc, an effect that still runs.
struct BotThreatRunning
{
    float Most = 0.0f;                  // the hardest of the last ones
    uint32 AtMs = 0;                    // the last one (0: none)
    // The swing of the moment: both weapons, a second blow and the procs they set off strike its target at once.
    ObjectGuid SwingAt;
    float Swing = 0.0f;
    uint32 SwingMs = 0;
};

#endif
