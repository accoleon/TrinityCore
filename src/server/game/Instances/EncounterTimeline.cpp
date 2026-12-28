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

#include "EncounterTimeline.h"
#include "BotEncounter.h"
#include "BotHealPredict.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "InstancePackets.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include <algorithm>

namespace
{
    constexpr uint32 TickMs = 200;
    // An event whose due time moved by less than this between two ticks is the same event; one due within it of
    // the tick that last saw it has run.
    constexpr int64 MatchMs = 350;
}

void EncounterTimeline::Update(uint32 diff)
{
    _clockMs += diff;
    _sinceTickMs += diff;
    if (_sinceTickMs < TickMs)
        return;
    _sinceTickMs = 0;
    Tick();
}

WorldPackets::Instance::TimelineEvent EncounterTimeline::MakeEvent(Entry const& entry) const
{
    WorldPackets::Instance::TimelineEvent event;
    event.Severity = uint8(entry.Row->Severity);
    event.EventInstanceID = entry.InstanceId;
    event.SequenceKey = entry.Row->ID;
    event.SpellID = entry.Row->SpellID;
    event.Flags = 0;
    event.IconFileID = uint32(entry.Row->IconFileDataID);
    if (!event.IconFileID)
        if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(entry.SpellId, _map->GetDifficultyID()))
            event.IconFileID = uint32(spellInfo->IconFileDataId);
    event.Unit = entry.Boss;
    event.Icons = 0;
    event.QueueHoldMs = 0;
    event.Occurrences.push_back({ uint32(std::max<int64>(0, entry.DueMs - _clockMs)), false });
    return event;
}

void EncounterTimeline::SendToMap(WorldPacket const* packet) const
{
    for (MapReference const& ref : _map->GetPlayers())
        if (Player* player = ref.GetSource())
            player->SendDirectMessage(packet);
}

void EncounterTimeline::SendSequenceToMap() const
{
    WorldPackets::Instance::InstanceEncounterEventSequence sequence;
    for (Entry const& entry : _entries)
        sequence.Events.push_back(MakeEvent(entry));
    sequence.Write();
    SendToMap(sequence.GetRawPacket());
}

void EncounterTimeline::SendSequence(Player* player) const
{
    WorldPackets::Instance::InstanceEncounterEventSequence sequence;
    for (Entry const& entry : _entries)
        sequence.Events.push_back(MakeEvent(entry));
    player->SendDirectMessage(sequence.Write());
    TC_LOG_INFO("encounter.timeline", "SEQUENCE map {} to {} ({} events, requested)", _map->GetId(), player->GetName(), _entries.size());
}

void EncounterTimeline::Tick()
{
    InstanceScript* const script = _map->GetInstanceScript();
    DungeonEncounterEntry const* active = nullptr;
    if (script)
        for (uint32 id = 0; id < script->GetEncounterCount(); ++id)
            if (script->GetBossState(id) == IN_PROGRESS)
            {
                active = script->GetBossDungeonEncounter(id);
                if (active)
                    break;
            }

    if (!active)
    {
        if (!_entries.empty())
        {
            _entries.clear();
            SendSequenceToMap();
            TC_LOG_INFO("encounter.timeline", "CLEAR map {} (encounter left IN_PROGRESS)", _map->GetId());
        }
        return;
    }

    // The schedule right now: (boss, event) -> spell with an EncounterEvent row of the active encounter.
    std::vector<Entry> current;
    // The casts of a boss are listed by its script's name: a creature without one adds nothing.
    if (uint32 const changes = BotEncounter::CreatureChangesOn(_map); _scriptedChanges != changes)
    {
        _scripted.clear();
        for (auto const& [spawnId, creature] : _map->GetCreatureBySpawnIdStore())
            if (creature->GetScriptId())
                _scripted.push_back(creature);
        _scriptedChanges = changes;
    }
    for (Creature* const creature : _scripted)
    {
        if (!creature->IsInWorld() || !creature->IsAlive())
            continue;
        EventMap const* events = nullptr;
        CreatureAI* const ai = creature->AI();
        if (BossAI const* bossAI = dynamic_cast<BossAI const*>(ai))
            events = &bossAI->GetBossEvents();
        else if (WorldBossAI const* worldBossAI = dynamic_cast<WorldBossAI const*>(ai))
            events = &worldBossAI->GetBossEvents();
        if (!events)
            continue;
        // A boss of another encounter is not on this timeline; a creature with no encounter of its own (Nibbles
        // beside Kystia Manaheart) belongs to the one in progress.
        if (DungeonEncounterEntry const* own = script->GetBossDungeonEncounter(creature))
            if (own != active)
                continue;
        std::string const scriptName = creature->GetScriptName();
        if (scriptName.empty())
            continue;
        for (EventMap::PendingEvent const& pending : events->GetPendingEvents())
        {
            if (!events->IsPhaseActive(pending.Phase))
                continue;
            auto const* const casts = sBotHealPredict->BossEventCasts(scriptName, pending.Id);
            if (!casts)
                continue;
            for (BotHealPredict::BossCast const& cast : *casts)
            {
                EncounterEventEntry const* row = sDB2Manager.GetEncounterEvent(active->ID, cast.SpellId);
                if (!row)
                    continue;
                Entry entry;
                entry.Boss = creature->GetGUID();
                entry.BossEntry = creature->GetEntry();
                entry.EventId = pending.Id;
                entry.DueMs = _clockMs + pending.Due.count();
                entry.SpellId = cast.SpellId;
                entry.Row = row;
                current.push_back(entry);
                break;
            }
        }
    }

    // Match against the tracked entries: the same (boss, event) due within MatchMs of the tracked time.
    std::vector<bool> seen(_entries.size(), false);
    WorldPackets::Instance::InstanceEncounterEventAppend append;
    std::vector<Entry> added;
    for (Entry& entry : current)
    {
        bool matched = false;
        for (size_t i = 0; i < _entries.size(); ++i)
        {
            Entry& tracked = _entries[i];
            if (seen[i] || tracked.Boss != entry.Boss || tracked.EventId != entry.EventId || std::abs(tracked.DueMs - entry.DueMs) > MatchMs)
                continue;
            seen[i] = true;
            matched = true;
            tracked.DueMs = entry.DueMs;
            break;
        }
        if (!matched)
        {
            entry.InstanceId = _nextInstanceId++;
            added.push_back(entry);
        }
    }

    // A tracked entry that is gone: ran (due within MatchMs) or left the schedule early.
    bool removedEarly = false;
    std::vector<Entry> kept;
    for (size_t i = 0; i < _entries.size(); ++i)
    {
        if (seen[i])
            kept.push_back(_entries[i]);
        else if (_entries[i].DueMs - _clockMs > MatchMs)
        {
            removedEarly = true;
            TC_LOG_INFO("encounter.timeline", "REMOVE map {} boss {} event {} spell {} ee {} id {} (left the schedule {}ms before due)",
                _map->GetId(), _entries[i].BossEntry, _entries[i].EventId, _entries[i].SpellId, _entries[i].Row->ID, _entries[i].InstanceId,
                _entries[i].DueMs - _clockMs);
        }
    }
    _entries = std::move(kept);
    for (Entry const& entry : added)
        _entries.push_back(entry);

    if (removedEarly)
    {
        SendSequenceToMap();
        TC_LOG_INFO("encounter.timeline", "SEQUENCE map {} ({} events)", _map->GetId(), _entries.size());
        return;
    }

    if (added.empty())
        return;
    for (Entry const& entry : added)
    {
        append.Events.push_back(MakeEvent(entry));
        TC_LOG_INFO("encounter.timeline", "APPEND map {} boss {} event {} spell {} ee {} id {} dur {}ms",
            _map->GetId(), entry.BossEntry, entry.EventId, entry.SpellId, entry.Row->ID, entry.InstanceId, std::max<int64>(0, entry.DueMs - _clockMs));
    }
    SendToMap(append.Write());
}
