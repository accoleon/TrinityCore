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

#ifndef TRINITYCORE_BOT_PULL_WAIT_H
#define TRINITYCORE_BOT_PULL_WAIT_H

#include "Define.h"

/// Why a pull waits.
namespace BotPullJail
{
    enum class Wait : uint8
    {
        None,       // the leg goes on
        Hazard,     // an instance hazard would come before the party stands together at the jailer: each member shelters where it is
        Party,      // too few damage dealers are near
        Prison,     // a prison is about to land or holds a member: it is broken with the party together
        Leave,      // the further creature is left to a later pull
        Cover,      // an instance hazard interrupts the draw: the puller waits it out with what it drew (`BotShelterPlan::PausesDraw`); no answer of `Decide`
        Healer,     // the healer is out of reach behind: the puller stands until it closed up (`BotPullLead::Waits`); no answer of `Decide`
        Member,     // a member is held away from the party: the puller goes no farther until it is back (`BotHeldMember::Waits`); no answer of `Decide`
        Trail,      // a drawn creature far behind would cut past creatures nobody has pulled (`BotTrailWait::Waits`); no answer of `Decide`
        Health,     // the puller's health is low: it stands until it is back (`BotPullApproach::WaitsForHealth`); no answer of `Decide`
        Passing     // a patrol passes the next pack, which would call it to its fight: the puller draws once it is by; no answer of `Decide`
    };
}

#endif
