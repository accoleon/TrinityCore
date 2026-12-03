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

#ifndef TRINITYCORE_MYTHIC_PLUS_PACKETS_H
#define TRINITYCORE_MYTHIC_PLUS_PACKETS_H

#include "Packet.h"
#include "MythicPlusPacketsCommon.h"

namespace WorldPackets
{
    namespace MythicPlus
    {
        class RequestMythicPlusSeasonData final : public ClientPacket
        {
        public:
            explicit RequestMythicPlusSeasonData(WorldPacket&& packet) : ClientPacket(CMSG_REQUEST_MYTHIC_PLUS_SEASON_DATA, std::move(packet)) { }

            void Read() override { }
        };

        class MythicPlusSeasonData final : public ServerPacket
        {
        public:
            explicit MythicPlusSeasonData() : ServerPacket(SMSG_MYTHIC_PLUS_SEASON_DATA, 1) { }

            WorldPacket const* Write() override;

            bool IsMythicPlusActive = false;
        };

        class RequestMythicPlusAffixes final : public ClientPacket
        {
        public:
            explicit RequestMythicPlusAffixes(WorldPacket&& packet) : ClientPacket(CMSG_REQUEST_MYTHIC_PLUS_AFFIXES, std::move(packet)) { }

            void Read() override { }
        };

        struct MythicPlusCurrentAffix
        {
            int32 KeystoneAffixID = 0;
            int32 RequiredSeason = 0;
        };

        class MythicPlusCurrentAffixes final : public ServerPacket
        {
        public:
            explicit MythicPlusCurrentAffixes() : ServerPacket(SMSG_MYTHIC_PLUS_CURRENT_AFFIXES, 4 + 4 * 8) { }

            WorldPacket const* Write() override;

            std::vector<MythicPlusCurrentAffix> Affixes;
        };

        class MythicPlusRequestMapStats final : public ClientPacket
        {
        public:
            explicit MythicPlusRequestMapStats(WorldPacket&& packet) : ClientPacket(CMSG_MYTHIC_PLUS_REQUEST_MAP_STATS, std::move(packet)) { }

            void Read() override;

            ObjectGuid BnetAccountGUID;
            uint64 GuildClubMemberID = 0;
        };

        struct MythicPlusReward
        {
            int32 Unknown1 = 0;
            int32 Unknown2 = 0;
            int64 Unknown3 = 0;
            int64 Unknown4 = 0;
            int64 Unknown5 = 0;
            bool Unknown6 = false;
        };

        class MythicPlusAllMapStats final : public ServerPacket
        {
        public:
            explicit MythicPlusAllMapStats() : ServerPacket(SMSG_MYTHIC_PLUS_ALL_MAP_STATS, 4 + 4 + 4 + 4) { }

            WorldPacket const* Write() override;

            std::vector<MythicPlusRun> Runs;
            std::vector<MythicPlusReward> Rewards;
            int32 Season = 0;
            int32 Subseason = 0;
        };

        class ChallengeModeRequestLeaders final : public ClientPacket
        {
        public:
            explicit ChallengeModeRequestLeaders(WorldPacket&& packet) : ClientPacket(CMSG_CHALLENGE_MODE_REQUEST_LEADERS, std::move(packet)) { }

            void Read() override;

            int32 MapID = 0;
            int32 ChallengeID = 0;
        };

        class ChallengeModeRequestLeadersResult final : public ServerPacket
        {
        public:
            explicit ChallengeModeRequestLeadersResult() : ServerPacket(SMSG_CHALLENGE_MODE_REQUEST_LEADERS_RESULT, 4 + 4 + 8 + 8 + 4 + 4) { }

            WorldPacket const* Write() override;

            int32 MapID = 0;
            int32 ChallengeID = 0;
            Timestamp<> LastGuildUpdate;
            Timestamp<> LastRealmUpdate;
        };

        class StartChallengeMode final : public ClientPacket
        {
        public:
            explicit StartChallengeMode(WorldPacket&& packet) : ClientPacket(CMSG_START_CHALLENGE_MODE, std::move(packet)) { }

            void Read() override;

            uint8 Bag = 0;
            int32 Slot = 0;
            ObjectGuid GameObjectGUID;
        };

        class ResetChallengeMode final : public ClientPacket
        {
        public:
            explicit ResetChallengeMode(WorldPacket&& packet) : ClientPacket(CMSG_RESET_CHALLENGE_MODE, std::move(packet)) { }

            void Read() override { }
        };

        class ChallengeModeStart final : public ServerPacket
        {
        public:
            explicit ChallengeModeStart() : ServerPacket(SMSG_CHALLENGE_MODE_START, 4 + 4 + 4 + 4 * 4 + 4 + 4 + 1) { }

            WorldPacket const* Write() override;

            int32 MapID = 0;
            int32 ChallengeID = 0;
            int32 ChallengeLevel = 0;
            std::array<int32, 4> Affixes = { };
            int32 DeathCount = 0;
            bool WasActiveKeystoneCharged = false;
        };

        class ChallengeModeUpdateDeathCount final : public ServerPacket
        {
        public:
            explicit ChallengeModeUpdateDeathCount() : ServerPacket(SMSG_CHALLENGE_MODE_UPDATE_DEATH_COUNT, 4) { }

            WorldPacket const* Write() override;

            int32 NewDeathCount = 0;
        };

        class ChallengeModeReset final : public ServerPacket
        {
        public:
            explicit ChallengeModeReset() : ServerPacket(SMSG_CHALLENGE_MODE_RESET, 4) { }

            WorldPacket const* Write() override;

            int32 MapID = 0;
        };

        struct ChallengeModeCompletionMember
        {
            ObjectGuid GUID;
            std::string Name;
            bool IsEligibleForScore = true;
        };

        class ChallengeModeComplete final : public ServerPacket
        {
        public:
            explicit ChallengeModeComplete() : ServerPacket(SMSG_CHALLENGE_MODE_COMPLETE, 200) { }

            WorldPacket const* Write() override;

            MythicPlusRun Run;
            float NewDungeonScore = 0.0f;
            std::vector<ChallengeModeCompletionMember> Members;
            bool IsPracticeRun = false;
            bool IsAffixRecord = false;
            bool IsMapRecord = false;
        };

        class StartElapsedTimer final : public ServerPacket
        {
        public:
            explicit StartElapsedTimer() : ServerPacket(SMSG_START_ELAPSED_TIMER, 4 + 4) { }

            WorldPacket const* Write() override;

            int32 TimerID = 0;
            int32 CurrentDuration = 0;                      // seconds
        };

        class StopElapsedTimer final : public ServerPacket
        {
        public:
            explicit StopElapsedTimer() : ServerPacket(SMSG_STOP_ELAPSED_TIMER, 4 + 1) { }

            WorldPacket const* Write() override;

            int32 TimerID = 0;
            bool KeepTimer = false;
        };
    }
}

#endif // TRINITYCORE_MYTHIC_PLUS_PACKETS_H
