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

#include "WeeklyRewardsPackets.h"
#include "PacketOperators.h"

namespace WorldPackets::WeeklyRewards
{
void ClaimWeeklyReward::Read()
{
    _worldPacket >> ThresholdID;
}

static ByteBuffer& operator<<(ByteBuffer& data, WeeklyRewardActivity const& activity)
{
    data << uint32(activity.ThresholdID);
    data << uint32(activity.Progress);
    data << uint32(activity.ActivityTierID);
    data << uint32(activity.Level);
    data << Size<uint32>(activity.Encounters);
    for (WeeklyRewardEncounterProgress const& encounter : activity.Encounters)
    {
        data << uint32(encounter.EncounterID);
        data << int16(encounter.DifficultyID);
    }

    data << Bits<1>(activity.Unlocked);
    data << OptionalInit(activity.ExampleReward);
    data << OptionalInit(activity.UpgradeExampleReward);
    data.FlushBits();

    if (activity.ExampleReward)
        data << *activity.ExampleReward;

    if (activity.UpgradeExampleReward)
        data << *activity.UpgradeExampleReward;

    return data;
}

static ByteBuffer& operator<<(ByteBuffer& data, WeeklyRewardTierProgress const& tierProgress)
{
    data << uint32(tierProgress.ActivityTierID);
    data << int32(tierProgress.Difficulty);
    data << uint32(tierProgress.NumPoints);
    data << uint8(tierProgress.ThresholdType);

    return data;
}

WorldPacket const* WeeklyRewardsProgressResult::Write()
{
    _worldPacket << uint8(Result);
    _worldPacket << Size<uint32>(Activities);
    _worldPacket << Size<uint32>(TierProgress);
    _worldPacket << uint32(DisplaySeasonID);
    for (WeeklyRewardActivity const& activity : Activities)
        _worldPacket << activity;

    for (WeeklyRewardTierProgress const& tierProgress : TierProgress)
        _worldPacket << tierProgress;

    return &_worldPacket;
}

static ByteBuffer& operator<<(ByteBuffer& data, WeeklyReward const& reward)
{
    data << uint32(reward.Type);
    data << uint32(reward.Quantity);
    data << OptionalInit(reward.ItemDBID);
    data << OptionalInit(reward.Unknown);
    data << OptionalInit(reward.CurrencyID);
    data << OptionalInit(reward.Item);
    data.FlushBits();

    if (reward.ItemDBID)
        data << uint64(*reward.ItemDBID);

    if (reward.Unknown)
        data << uint64(*reward.Unknown);

    if (reward.CurrencyID)
        data << uint32(*reward.CurrencyID);

    if (reward.Item)
        data << *reward.Item;

    return data;
}

WorldPacket const* WeeklyRewardsResult::Write()
{
    _worldPacket << Size<uint32>(Slots);
    _worldPacket << uint32(DisplaySeasonID);
    for (WeeklyRewardSlot const& slot : Slots)
    {
        _worldPacket << uint32(slot.ThresholdID);
        _worldPacket << Size<uint32>(slot.Rewards);
        for (WeeklyReward const& reward : slot.Rewards)
            _worldPacket << reward;
    }

    return &_worldPacket;
}

WorldPacket const* WeeklyRewardClaimResult::Write()
{
    _worldPacket << uint8(Result);

    return &_worldPacket;
}
}
