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

#include "ScriptMgr.h"
#include "BotRbac.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "DB2Stores.h"
#include "Player.h"
#include "StringFormat.h"
#include "WeeklyRewards.h"
#include <fmt/ranges.h>

using namespace Trinity::ChatCommands;

class vault_commandscript : public CommandScript
{
public:
    vault_commandscript() : CommandScript("vault_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable vaultCreditCommandTable =
        {
            { "raid",  HandleVaultCreditRaidCommand,  rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "world", HandleVaultCreditWorldCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
        };
        static ChatCommandTable vaultCommandTable =
        {
            { "info",   HandleVaultInfoCommand,  rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "reset",  HandleVaultResetCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "credit", vaultCreditCommandTable },
        };
        static ChatCommandTable commandTable =
        {
            { "vault", vaultCommandTable },
        };
        return commandTable;
    }

    static Player* GetTarget(ChatHandler* handler, Optional<PlayerIdentifier>& target)
    {
        if (!target)
            target = PlayerIdentifier::FromTargetOrSelf(handler);

        Player* player = target ? target->GetConnectedPlayer() : nullptr;
        if (!player)
        {
            handler->SendSysMessage("No online player given or selected.");
            handler->SetSentErrorMessage(true);
        }
        return player;
    }

    static void ShowVault(ChatHandler* handler, Player* player)
    {
        PlayerWeeklyRewards const* weeklyRewards = player->GetWeeklyRewards();
        uint32 currentPeriod = sWeeklyRewardMgr->GetCurrentPeriod();
        handler->SendSysMessage(Trinity::StringFormat("Great Vault of {}: DisplaySeason {}, period {}, {} activities recorded, rewards {}",
            player->GetName(), sWeeklyRewardMgr->GetDisplaySeasonId(), currentPeriod, weeklyRewards->GetActivities().size(),
            weeklyRewards->HasUnclaimedRewards() ? "unclaimed" : (weeklyRewards->HasGeneratedRewards() ? "claimed" : "none")));

        for (WeeklyRewardActivityRecord const& activity : weeklyRewards->GetActivities())
            handler->SendSysMessage(Trinity::StringFormat("  activity run {} period {}: type {} tier {} (difficulty {}) level {} map {} encounter {}",
                activity.RunId, activity.Period, uint32(activity.ThresholdType), activity.ActivityTierId,
                sWeeklyRewardMgr->GetActivityTierDifficulty(activity.ActivityTierId), activity.Level, activity.MapId, activity.EncounterId));

        for (WeeklyRewardChestThresholdEntry const* threshold : sWeeklyRewardMgr->GetSeasonThresholds())
        {
            std::vector<WeeklyRewardActivityRecord const*> activities;
            for (WeeklyRewardActivityRecord const& activity : weeklyRewards->GetActivities())
                if (activity.ThresholdType == uint8(threshold->Type) && activity.Period == currentPeriod)
                    activities.push_back(&activity);
            activities = PlayerWeeklyRewards::SortActivities(std::move(activities));

            bool unlocked = threshold->Threshold > 0 && activities.size() >= std::size_t(threshold->Threshold);
            WeeklyRewardActivityRecord const* source = unlocked ? activities[threshold->Threshold - 1] : nullptr;
            handler->SendSysMessage(Trinity::StringFormat("  slot {} (type {} threshold {}): progress {}, {}", threshold->ID, int32(threshold->Type),
                threshold->Threshold, activities.size(), source
                    ? Trinity::StringFormat("unlocked at tier {} level {} -> item level {}", source->ActivityTierId, source->Level,
                        sWeeklyRewardMgr->GetRewardItemLevel(source->ActivityTierId, source->Level))
                    : std::string("locked")));
        }

        for (WeeklyRewardChoice const& choice : weeklyRewards->GetChoices())
            handler->SendSysMessage(Trinity::StringFormat("  choice slot {}: {} {} x{} item level {} (tier {} level {} map {}, period {}) bonus lists [{}]{}",
                choice.ThresholdId, choice.RewardType == WeeklyRewardType::Currency ? "currency" : "item", choice.RewardId, choice.Quantity, choice.ItemLevel, choice.ActivityTierId, choice.Level, choice.MapId, choice.Period,
                fmt::join(choice.BonusListIDs, " "), choice.Claimed ? " CLAIMED" : ""));
    }

    // .vault info [player]: the week's activities, the slots and the generated rewards
    static bool HandleVaultInfoCommand(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        ShowVault(handler, player);
        return true;
    }

    // .vault reset [player]: runs the weekly generation for the character now, the current week's activities included
    static bool HandleVaultResetCommand(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        uint32 generated = player->GetWeeklyRewards()->GenerateRewards(true);
        handler->SendSysMessage(Trinity::StringFormat("Great Vault of {}: {} rewards generated.", player->GetName(), generated));
        ShowVault(handler, player);
        return true;
    }

    // .vault credit raid <DungeonEncounterID> <DifficultyID> [player]: the raid kill credit a boss kill gives (InstanceScript::SetBossState DONE)
    static bool HandleVaultCreditRaidCommand(ChatHandler* handler, uint32 dungeonEncounterId, uint32 difficultyId, Optional<PlayerIdentifier> target)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        DungeonEncounterEntry const* dungeonEncounter = sDungeonEncounterStore.LookupEntry(dungeonEncounterId);
        if (!dungeonEncounter)
        {
            handler->SendSysMessage(Trinity::StringFormat("DungeonEncounter {} is not in DungeonEncounter.db2.", dungeonEncounterId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (!sWeeklyRewardMgr->CreditRaidEncounter(player, dungeonEncounter, Difficulty(difficultyId)))
        {
            handler->SendSysMessage(Trinity::StringFormat("No vault credit for DungeonEncounter {} (map {}) on difficulty {}.", dungeonEncounterId,
                dungeonEncounter->MapID, difficultyId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        ShowVault(handler, player);
        return true;
    }

    // .vault credit world <delve tier> [player]: the World row credit a delve completed at that tier gives
    static bool HandleVaultCreditWorldCommand(ChatHandler* handler, uint32 tier, Optional<PlayerIdentifier> target)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        if (!sWeeklyRewardMgr->CreditWorldActivity(player, WeeklyRewardWorldSource::Delve, int32(tier), 0))
        {
            handler->SendSysMessage(Trinity::StringFormat("No vault credit for a tier {} delve.", tier));
            handler->SetSentErrorMessage(true);
            return false;
        }

        ShowVault(handler, player);
        return true;
    }
};

void AddSC_vault_commandscript()
{
    new vault_commandscript();
}
