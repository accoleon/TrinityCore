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

#ifndef TRINITYCORE_ENCOUNTER_TIMELINE_H
#define TRINITYCORE_ENCOUNTER_TIMELINE_H

#include "Define.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include <vector>

class Creature;
class InstanceMap;
class Player;
struct EncounterEventEntry;
namespace WorldPackets::Instance { struct TimelineEvent; }

/// The 12.x client's boss timeline of one instance map, driven from the EventMap schedule of the boss scripts
/// (BossAI / WorldBossAI) of the encounter in progress: each pending event whose spell has an EncounterEvent row of
/// that encounter is a timeline entry. Added entries are sent with EVENT_APPEND, an entry that leaves the schedule
/// before it is due (cancel, reschedule, phase) with an EVENT_SEQUENCE of the remaining set, and the end of the
/// encounter with an empty EVENT_SEQUENCE.
class EncounterTimeline
{
public:
    explicit EncounterTimeline(InstanceMap* map) : _map(map) { }

    void Update(uint32 diff);

    /// An EVENT_SEQUENCE of the current set to one player (the reply to CMSG_REQUEST_INSTANCE_ENCOUNTER_EVENT_SYNC).
    void SendSequence(Player* player) const;

private:
    struct Entry
    {
        ObjectGuid Boss;
        uint32 BossEntry = 0;
        uint32 EventId = 0;
        int64 DueMs = 0;                // absolute on _clockMs
        uint32 InstanceId = 0;
        uint32 SpellId = 0;
        EncounterEventEntry const* Row = nullptr;
    };

    void Tick();
    WorldPackets::Instance::TimelineEvent MakeEvent(Entry const& entry) const;
    void SendToMap(WorldPacket const* packet) const;
    void SendSequenceToMap() const;

    InstanceMap* _map;
    // The spawned creatures of the map that have a script, in the order of its store, and the count of creature changes they were read at.
    std::vector<Creature*> _scripted;
    Optional<uint32> _scriptedChanges;
    int64 _clockMs = 0;
    uint32 _sinceTickMs = 0;
    uint32 _nextInstanceId = 1;
    std::vector<Entry> _entries;
};

#endif
