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

#ifndef TRINITY_BOT_WALK_GAUGE_H
#define TRINITY_BOT_WALK_GAUGE_H

#include "Define.h"

/// A walk watchdog's reading cache and bests (BotTravelMgr::ReadWalkProgress, NoteWalkProgress): the navmesh path left to
/// the target it was read for and when; the lowest 3D distance and the lowest path left at the watchdog's progress ticks
/// (BestD3 0 = not measured, BestPath -1 = no path reading yet).
struct BotWalkGauge
{
    bool HasPath = false;
    float X = 0.0f, Y = 0.0f, Z = 0.0f;
    float PathLeft = -1.0f;
    uint32 PathMs = 0;
    float BestD3 = 0.0f;
    float BestPath = -1.0f;
};

#endif // TRINITY_BOT_WALK_GAUGE_H
