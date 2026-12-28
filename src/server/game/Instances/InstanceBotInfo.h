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

#ifndef TRINITY_INSTANCE_BOT_INFO_H
#define TRINITY_INSTANCE_BOT_INFO_H

#include "InstanceScript.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include "Position.h"
#include <limits>
#include <vector>

class Creature;

// A timed environmental hazard that players avoid by standing inside shelter zones, as an instance script reports it
// to the bot framework. The shelters are ellipses on the ground (centre and radii; the caller takes the ground height).
struct BotShelterEllipse
{
    float X = 0.0f;
    float Y = 0.0f;
    float RadiusX = 0.0f;
    float RadiusY = 0.0f;
    uint32 Order = 0; // the shelter's place along the instance's path; ellipses of one shelter share it
    ObjectGuid Effect; // the area effect (an areatrigger) this shelter consists of, empty for plain ground: no hazard to a member sheltering here
    ObjectGuid Opener; // the creature whose fight opens this shelter, while it is not there yet; empty for one that is
};

/// The edge of the part of an area an instance hazard reaches: a line with its unit normal (\a NormalX, \a NormalY) pointing into the reach. Without
/// one the hazard reaches the whole area.
struct BotShelterEdge
{
    float NormalX = 0.0f;
    float NormalY = 0.0f;
    float At = -std::numeric_limits<float>::infinity();

    /// The yards (x, y) lies past the edge, below 0 before it.
    float PastYd(float x, float y) const { return NormalX * x + NormalY * y - At; }
};

struct BotShelterState
{
    enum class Phase : uint8
    {
        Calm,    // between two hazards
        Warning, // the hazard is announced and starts in msUntilWind
        Wind     // the hazard is active until msUntilCalm
    };

    Phase phase = Phase::Calm;
    bool running = true;    // false: the cycle waits for the first player to enter the area
    uint32 msUntilWind = 0; // until the next hazard starts; 0 while it is active
    uint32 msUntilCalm = 0; // until the coming or current hazard ends
    uint32 windMs = 0;      // how long one hazard lasts
    uint32 periodMs = 0;    // from one hazard's start to the next one's
    uint32 areaId = 0;      // the area the hazard reaches; players outside it are not affected
    BotShelterEdge edge;    // the hazard reaches only the part of the area past this line
    uint32 cycle = 0;       // the number of the current cycle since the hazard started
    ObjectGuid ender;       // the creature whose death ends the hazard for good, empty when none does
    std::vector<BotShelterEllipse> shelters; // the ones with an Opener last

    bool Reaches(uint32 area, float x, float y) const { return area == areaId && edge.PastYd(x, y) >= 0.0f; }
    bool Reaches(uint32 area, Position const& at) const { return Reaches(area, at.GetPositionX(), at.GetPositionY()); }
};

// Creatures a script summons into the fight, each of which strikes the whole party with a periodic aura of its own until it is dead.
struct BotComingBurners
{
    uint32 entry = 0;
    uint32 count = 0;
    uint32 aura = 0;        // the periodic aura they strike with
    uint32 inMs = 0;        // until they are summoned
};

// What an instance script tells the bot framework of its instance. A script that has something to tell implements this class and returns itself, or
// an object that lives as long as it does, from InstanceScript::GetBotInfo. No precompiled header holds this file.
class InstanceBotInfo
{
    public:
        virtual ~InstanceBotInfo() = default;

        // What \a script tells; the defaults below for a script that tells nothing and for none.
        static InstanceBotInfo const& Of(InstanceScript const* script)
        {
            static InstanceBotInfo const nothing;
            InstanceBotInfo const* const info = script ? script->GetBotInfo() : nullptr;
            return info ? *info : nothing;
        }

        // The instance's sheltered hazard: true with \a out filled while the hazard's cycle runs, false when the instance has none, it has not
        // started or it has ended for good.
        virtual bool GetShelterState(BotShelterState& /*out*/) const { return false; }
        // The milliseconds until the instance's script makes \a boss attackable; 0 when it is attackable or the script knows no moment.
        virtual uint32 GetBossAttackableInMs(Creature const* /*boss*/) const { return 0; }
        // The milliseconds until \a creature's script summons creatures into its fight; below 0 when it summons none or no moment is known.
        virtual int32 GetNextSummonInMs(Creature const* /*creature*/) const { return -1; }
        // The next creatures that strike the whole party \a creature's script summons: true with \a out filled, false when it summons none, no moment is
        // known or the fight is over before.
        virtual bool GetComingBurners(Creature const* /*creature*/, BotComingBurners& /*out*/) const { return false; }
        // The milliseconds until the channel a player holds at \a spawn gives what it is for; while nobody channels there the shortest it can take.
        // Nothing when the script knows no moment.
        virtual Optional<uint32> GetUseLeftMs(Creature const* /*spawn*/) const { return {}; }
};

#endif
