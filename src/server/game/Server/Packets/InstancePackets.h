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

#ifndef TRINITYCORE_INSTANCE_PACKETS_H
#define TRINITYCORE_INSTANCE_PACKETS_H

#include "Packet.h"
#include "ObjectGuid.h"
#include <vector>

namespace WorldPackets
{
    namespace Instance
    {
        class UpdateLastInstance final : public ServerPacket
        {
        public:
            explicit UpdateLastInstance() : ServerPacket(SMSG_UPDATE_LAST_INSTANCE, 4) { }

            WorldPacket const* Write() override;

            uint32 MapID = 0;
        };

        // This packet is no longer sent - it is only here for documentation purposes
        class UpdateInstanceOwnership final : public ServerPacket
        {
        public:
            explicit UpdateInstanceOwnership() : ServerPacket(SMSG_UPDATE_INSTANCE_OWNERSHIP, 4) { }

            WorldPacket const* Write() override;

            int32 IOwnInstance = 0; // Used to control whether "Reset all instances" button appears on the UI - Script_CanShowResetInstances()
                                    // but it has been deperecated in favor of simply checking group leader, being inside an instance or using dungeon finder
        };

        struct InstanceLock
        {
            uint32 MapID = 0u;
            int16 DifficultyID = 0;
            uint64 InstanceID = 0u;
            int32 TimeRemaining = 0;
            uint32 CompletedMask = 0u;

            bool Locked = false;
            bool Extended = false;
        };

        class InstanceInfo final : public ServerPacket
        {
        public:
            explicit InstanceInfo() : ServerPacket(SMSG_INSTANCE_INFO, 4) { }

            WorldPacket const* Write() override;

            std::vector<InstanceLock> LockList;
        };

        class ResetInstances final : public ClientPacket
        {
        public:
            explicit ResetInstances(WorldPacket&& packet) : ClientPacket(CMSG_RESET_INSTANCES, std::move(packet)) { }

            void Read() override { }
        };

        class InstanceReset final : public ServerPacket
        {
        public:
            explicit InstanceReset() : ServerPacket(SMSG_INSTANCE_RESET, 4) { }

            WorldPacket const* Write() override;

            uint32 MapID = 0;
        };

        class InstanceResetFailed final : public ServerPacket
        {
        public:
            explicit InstanceResetFailed() : ServerPacket(SMSG_INSTANCE_RESET_FAILED, 4 + 1) { }

            WorldPacket const* Write() override;

            uint32 MapID = 0;
            uint8 ResetFailedReason = 0;
        };

        class ResetFailedNotify final : public ServerPacket
        {
        public:
            explicit ResetFailedNotify() : ServerPacket(SMSG_RESET_FAILED_NOTIFY, 0) { }

            WorldPacket const* Write() override { return &_worldPacket; }
        };

        class InstanceSaveCreated final : public ServerPacket
        {
        public:
            explicit InstanceSaveCreated() : ServerPacket(SMSG_INSTANCE_SAVE_CREATED, 1) { }

            WorldPacket const* Write() override;

            bool Gm = false;
        };

        class InstanceLockResponse final : public ClientPacket
        {
        public:
            explicit InstanceLockResponse(WorldPacket&& packet) : ClientPacket(CMSG_INSTANCE_LOCK_RESPONSE, std::move(packet)) { }

            void Read() override;

            bool AcceptLock = false;
        };

        class RaidGroupOnly final : public ServerPacket
        {
        public:
            explicit RaidGroupOnly() : ServerPacket(SMSG_RAID_GROUP_ONLY, 4 + 4) { }

            WorldPacket const* Write() override;

            int32 Delay = 0;
            uint32 Reason = 0;
        };

        class PendingRaidLock final : public ServerPacket
        {
        public:
            explicit PendingRaidLock() : ServerPacket(SMSG_PENDING_RAID_LOCK, 4 + 4) { }

            WorldPacket const* Write() override;

            int32 TimeUntilLock = 0;
            uint32 CompletedMask = 0;
            bool Extending = false;
            bool WarningOnly = false;
        };

        class InstanceGroupSizeChanged final : public ServerPacket
        {
        public:
            explicit InstanceGroupSizeChanged() : ServerPacket(SMSG_INSTANCE_GROUP_SIZE_CHANGED, 4) { }

            WorldPacket const* Write() override;

            uint32 GroupSize = 0;
        };

        class RaidInstanceMessage final : public ServerPacket
        {
        public:
            explicit RaidInstanceMessage() : ServerPacket(SMSG_RAID_INSTANCE_MESSAGE, 1 + 4 + 4 + 4 + 1) { }

            WorldPacket const* Write() override;

            int32 Type = 0;
            uint32 MapID = 0;
            int16 DifficultyID = 0;
            int32 TimeLeft = 0;
            std::string_view WarningMessage;    // GlobalStrings tag
            bool Locked = false;
            bool Extended = false;
        };

        class InstanceEncounterEngageUnit final : public ServerPacket
        {
        public:
            explicit InstanceEncounterEngageUnit() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_ENGAGE_UNIT, 16 + 1) { }

            WorldPacket const* Write() override;

            ObjectGuid Unit;
            uint8 TargetFramePriority = 0; // used to set the initial position of the frame if multiple frames are sent
        };

        class InstanceEncounterDisengageUnit final : public ServerPacket
        {
        public:
            explicit InstanceEncounterDisengageUnit() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_DISENGAGE_UNIT, 16) { }

            WorldPacket const* Write() override;

            ObjectGuid Unit;
        };

        class InstanceEncounterChangePriority final : public ServerPacket
        {
        public:
            explicit InstanceEncounterChangePriority() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_CHANGE_PRIORITY, 16 + 1) { }

            WorldPacket const* Write() override;

            ObjectGuid Unit;
            uint8 TargetFramePriority = 0; // used to update the position of the unit's current frame
        };

        class InstanceEncounterTimerStart final : public ServerPacket
        {
        public:
            explicit InstanceEncounterTimerStart() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_TIMER_START, 4) { }

            WorldPacket const* Write() override;

            int32 TimeRemaining = 0;
        };

        class InstanceEncounterObjectiveStart final : public ServerPacket
        {
        public:
            explicit InstanceEncounterObjectiveStart() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_OBJECTIVE_START, 4) { }

            WorldPacket const* Write() override;

            int32 ObjectiveID = 0;
        };

        class InstanceEncounterObjectiveUpdate final : public ServerPacket
        {
        public:
            explicit InstanceEncounterObjectiveUpdate() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_OBJECTIVE_UPDATE, 4 + 4) { }

            WorldPacket const* Write() override;

            int32 ObjectiveID = 0;
            int32 ProgressAmount = 0;
        };

        class InstanceEncounterObjectiveComplete final : public ServerPacket
        {
        public:
            explicit InstanceEncounterObjectiveComplete() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_OBJECTIVE_COMPLETE, 4) { }

            WorldPacket const* Write() override;

            int32 ObjectiveID = 0;
        };

        class InstanceEncounterPhaseShiftChanged final : public ServerPacket
        {
        public:
            explicit InstanceEncounterPhaseShiftChanged() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_PHASE_SHIFT_CHANGED, 0) { }

            WorldPacket const* Write() override { return &_worldPacket; }
        };

        class InstanceEncounterStart final : public ServerPacket
        {
        public:
            explicit InstanceEncounterStart() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_START, 16) { }

            WorldPacket const* Write() override;

            uint32 InCombatResCount = 0; // amount of usable battle ressurections
            uint32 MaxInCombatResCount = 0;
            uint32 CombatResChargeRecovery = 0;
            uint32 NextCombatResChargeTime = 0;
            bool InProgress = true;
        };

        class EncounterStart final : public ServerPacket
        {
        public:
            explicit EncounterStart() : ServerPacket(SMSG_ENCOUNTER_START, 14) { }

            WorldPacket const* Write() override;

            int32 DungeonEncounterID = 0;
            int16 DifficultyID = 0;
            int32 GroupSize = 0;
        };

        class EncounterEnd final : public ServerPacket
        {
        public:
            explicit EncounterEnd() : ServerPacket(SMSG_ENCOUNTER_END, 15) { }

            WorldPacket const* Write() override;

            int32 DungeonEncounterID = 0;
            int16 DifficultyID = 0;
            int32 GroupSize = 0;
            uint32 Time = 0;
            bool Success = false;
        };

        class InstanceEncounterEnd final : public ServerPacket
        {
        public:
            explicit InstanceEncounterEnd() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_END, 0) { }

            WorldPacket const* Write() override { return &_worldPacket; }
        };

        class InstanceEncounterInCombatResurrection final : public ServerPacket
        {
        public:
            explicit InstanceEncounterInCombatResurrection() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_IN_COMBAT_RESURRECTION, 0) { }

            WorldPacket const* Write() override { return &_worldPacket; }
        };

        class InstanceEncounterGainCombatResurrectionCharge final : public ServerPacket
        {
        public:
            explicit InstanceEncounterGainCombatResurrectionCharge() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_GAIN_COMBAT_RESURRECTION_CHARGE, 4 + 4) { }

            WorldPacket const* Write() override;

            int32 InCombatResCount = 0;
            uint32 CombatResChargeRecovery = 0;
        };

        class BossKill final : public ServerPacket
        {
        public:
            explicit BossKill() : ServerPacket(SMSG_BOSS_KILL, 4) { }

            WorldPacket const* Write() override;
            uint32 DungeonEncounterID = 0;
        };

        /// One boss timeline entry of the 12.x client (the layout of the client's TimelineEvent reader).
        struct TimelineEvent
        {
            struct Occurrence
            {
                uint32 DurationMs = 0;
                bool IsApproximate = false;
            };

            uint8 Severity = 0;
            uint32 EventInstanceID = 0;
            uint32 SequenceKey = 0;
            uint32 SpellID = 0;
            uint32 Flags = 0;           // bit 0 set: the client skips the event
            uint32 IconFileID = 0;
            ObjectGuid Unit;
            uint32 Icons = 0;
            int32 QueueHoldMs = 0;
            std::vector<Occurrence> Occurrences;
            bool Paused = false;
            bool Blocked = false;
        };

        ByteBuffer& operator<<(ByteBuffer& data, TimelineEvent const& event);

        /// Replaces the client's timeline set: stored ids not in the list are removed (an empty list clears it).
        class InstanceEncounterEventSequence final : public ServerPacket
        {
        public:
            explicit InstanceEncounterEventSequence() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_EVENT_SEQUENCE, 4 + 80) { }

            WorldPacket const* Write() override;

            std::vector<TimelineEvent> Events;
        };

        /// TIMELINE_SYNC: occurrence times are absolute client times; the client ignores a guid that is not the player's.
        class InstanceEncounterTimelineSync final : public ServerPacket
        {
        public:
            explicit InstanceEncounterTimelineSync() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_TIMELINE_SYNC, 4 + 18 + 4 + 80) { }

            WorldPacket const* Write() override;

            ObjectGuid Player;
            uint32 Unknown = 0;
            std::vector<TimelineEvent> Events;
        };

        /// Adds (or updates) timeline entries, never removes.
        class InstanceEncounterEventAppend final : public ServerPacket
        {
        public:
            explicit InstanceEncounterEventAppend() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_EVENT_APPEND, 4 + 80) { }

            WorldPacket const* Write() override;

            std::vector<TimelineEvent> Events;
        };

        class InstanceEncounterEventRespawn final : public ServerPacket
        {
        public:
            explicit InstanceEncounterEventRespawn() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_EVENT_RESPAWN, 8 + 80) { }

            WorldPacket const* Write() override;

            uint32 Unknown = 0;
            std::vector<TimelineEvent> Events;
        };

        class InstanceEncounterEventBlockedChanged final : public ServerPacket
        {
        public:
            explicit InstanceEncounterEventBlockedChanged() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_EVENT_BLOCKED_CHANGED, 80) { }

            WorldPacket const* Write() override;

            TimelineEvent Event;
        };

        class InstanceEncounterEventCastUpdate final : public ServerPacket
        {
        public:
            explicit InstanceEncounterEventCastUpdate() : ServerPacket(SMSG_INSTANCE_ENCOUNTER_EVENT_CAST_UPDATE, 48) { }

            WorldPacket const* Write() override;

            uint32 EventInstanceID = 0;
            uint32 Unknown1 = 0;
            ObjectGuid Unit;
            uint32 Unknown2 = 0;
            uint8 State = 0;            // 1: cast started on that occurrence, other: finished
            int8 OccurrenceIndex = 0;
            uint32 Unknown3 = 0;
            uint32 Unknown4 = 0;
            bool RemoveWholeEvent = false;
            bool Paused = false;
            bool Blocked = false;
        };

        class RequestInstanceEncounterEventSync final : public ClientPacket
        {
        public:
            explicit RequestInstanceEncounterEventSync(WorldPacket&& packet) : ClientPacket(CMSG_REQUEST_INSTANCE_ENCOUNTER_EVENT_SYNC, std::move(packet)) { }

            void Read() override;

            ObjectGuid Player;
        };
    }
}

#endif // TRINITYCORE_INSTANCE_PACKETS_H
