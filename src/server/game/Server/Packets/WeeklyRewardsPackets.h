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
#ifndef TRINITYCORE_WEEKLY_REWARDS_PACKETS_H
#define TRINITYCORE_WEEKLY_REWARDS_PACKETS_H

#include "Packet.h"
#include "ItemPacketsCommon.h"
#include "Optional.h"

namespace WorldPackets
{
    namespace WeeklyRewards
    {
        class RequestWeeklyRewards final : public ClientPacket
        {
        public:
            explicit RequestWeeklyRewards(WorldPacket&& packet) : ClientPacket(CMSG_REQUEST_WEEKLY_REWARDS, std::move(packet)) { }

            void Read() override { }
        };

        class ClaimWeeklyReward final : public ClientPacket
        {
        public:
            explicit ClaimWeeklyReward(WorldPacket&& packet) : ClientPacket(CMSG_CLAIM_WEEKLY_REWARD, std::move(packet)) { }

            void Read() override;

            uint32 ThresholdID = 0;
        };

        struct WeeklyRewardEncounterProgress
        {
            uint32 EncounterID = 0;
            int16 DifficultyID = 0;
        };

        struct WeeklyRewardActivity
        {
            uint32 ThresholdID = 0;
            uint32 Progress = 0;
            uint32 ActivityTierID = 0;
            uint32 Level = 0;
            std::vector<WeeklyRewardEncounterProgress> Encounters;
            bool Unlocked = false;
            Optional<Item::ItemInstance> ExampleReward;
            Optional<Item::ItemInstance> UpgradeExampleReward;
        };

        struct WeeklyRewardTierProgress
        {
            uint32 ActivityTierID = 0;
            int32 Difficulty = 0;
            uint32 NumPoints = 0;
            uint8 ThresholdType = 0;
        };

        class WeeklyRewardsProgressResult final : public ServerPacket
        {
        public:
            explicit WeeklyRewardsProgressResult() : ServerPacket(SMSG_WEEKLY_REWARDS_PROGRESS_RESULT, 1 + 4 + 4 + 4) { }

            WorldPacket const* Write() override;

            uint8 Result = 0;
            int32 SeasonNumber = 0;                                 // DisplaySeason.db2 Season, not its ID
            std::vector<WeeklyRewardActivity> Activities;
            std::vector<WeeklyRewardTierProgress> TierProgress;
        };

        struct WeeklyReward
        {
            uint32 Type = 0;
            uint32 Quantity = 0;
            Optional<uint64> ItemDBID;
            Optional<uint64> Unknown;
            Optional<uint32> CurrencyID;
            Optional<Item::ItemInstance> Item;
        };

        struct WeeklyRewardSlot
        {
            uint32 ThresholdID = 0;
            std::vector<WeeklyReward> Rewards;
        };

        class WeeklyRewardsResult final : public ServerPacket
        {
        public:
            explicit WeeklyRewardsResult() : ServerPacket(SMSG_WEEKLY_REWARDS_RESULT, 4 + 4) { }

            WorldPacket const* Write() override;

            int32 SeasonNumber = 0;                                 // DisplaySeason.db2 Season, not its ID
            std::vector<WeeklyRewardSlot> Slots;
        };

        class WeeklyRewardClaimResult final : public ServerPacket
        {
        public:
            explicit WeeklyRewardClaimResult() : ServerPacket(SMSG_WEEKLY_REWARD_CLAIM_RESULT, 1) { }

            WorldPacket const* Write() override;

            uint8 Result = 0;
        };
    }
}

#endif // TRINITYCORE_WEEKLY_REWARDS_PACKETS_H
