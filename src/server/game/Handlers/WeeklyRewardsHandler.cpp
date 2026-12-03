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

#include "WorldSession.h"
#include "Log.h"
#include "Player.h"
#include "WeeklyRewards.h"
#include "WeeklyRewardsPackets.h"

void WorldSession::HandleRequestWeeklyRewards(WorldPackets::WeeklyRewards::RequestWeeklyRewards& /*requestWeeklyRewards*/)
{
    PlayerWeeklyRewards* weeklyRewards = GetPlayer()->GetWeeklyRewards();
    weeklyRewards->SendProgress();
    weeklyRewards->SendRewards();

    TC_LOG_DEBUG("server.weeklyrewards", "CMSG_REQUEST_WEEKLY_REWARDS from {}: {} activities this week, {} rewards{}", GetPlayer()->GetName(),
        weeklyRewards->GetActivities().size(), weeklyRewards->GetChoices().size(), weeklyRewards->HasUnclaimedRewards() ? " unclaimed" : "");
}

void WorldSession::HandleClaimWeeklyReward(WorldPackets::WeeklyRewards::ClaimWeeklyReward& claimWeeklyReward)
{
    WeeklyRewardClaimResult result = GetPlayer()->GetWeeklyRewards()->Claim(claimWeeklyReward.ThresholdID);

    WorldPackets::WeeklyRewards::WeeklyRewardClaimResult claimResult;
    claimResult.Result = uint8(result);
    SendPacket(claimResult.Write());

    TC_LOG_INFO("server.weeklyrewards", "CMSG_CLAIM_WEEKLY_REWARD from {}: threshold {}, result {}", GetPlayer()->GetName(),
        claimWeeklyReward.ThresholdID, uint32(result));
}
