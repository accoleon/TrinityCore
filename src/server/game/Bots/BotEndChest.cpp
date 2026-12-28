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

#include "BotEndChest.h"
#include "BotAI.h"
#include "BotEventLog.h"
#include "BotLootMgr.h"
#include "BotSteer.h"
#include "ChallengeModeRun.h"
#include "GameObject.h"
#include "Group.h"
#include "Loot.h"
#include "Map.h"
#include "Player.h"
#include "WorldSession.h"

namespace
{
    // The walk to the chest: from anywhere in the last boss's arena, with room for a ground effect that outlasts the boss.
    constexpr uint32 LOOT_BOUND_MS = 30000;
    constexpr uint32 CLAIM_MS = 1000;

    /// The end chest that still holds an item of \a member, or null.
    GameObject* ChestOf(Player const* member, Map* map)
    {
        InstanceMap* const instance = map->ToInstanceMap();
        ChallengeModeRun const* const run = instance ? instance->GetChallengeModeRun() : nullptr;
        if (!run || run->GetEndChest().IsEmpty() || run->GetMsSinceCompletion() > LOOT_BOUND_MS || !member->IsAlive())
            return nullptr;
        GameObject* const chest = map->GetGameObject(run->GetEndChest());
        Loot const* const loot = chest ? chest->GetLootForPlayer(member) : nullptr;
        return loot && !loot->isLooted() ? chest : nullptr;
    }
}

bool BotEndChest::Execute(Player* bot, bool movementOverridden)
{
    GameObject* const chest = ChestOf(bot, bot->GetMap());
    if (!chest || movementOverridden || bot->IsInCombat() || !BotLootMgr::ChestOpenableBy(bot, chest))
        return false;

    if (!bot->GetGameObjectIfCanInteractWith(chest->GetGUID()))
    {
        if (!BotAI::MayMoveBot(bot, MoveOwner::Run, "end_chest"))
            return false;
        if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
            ai->ClaimMove(MoveOwner::Run, "end_chest", getMSTime() + CLAIM_MS);
        BotSteer::MoveTo(bot, chest->GetPositionX(), chest->GetPositionY(), chest->GetPositionZ(), "end_chest");
        return true;
    }

    bot->StopMoving();
    bot->SetFacingToObject(chest);
    std::string why;
    bool const looted = sBotLootMgr->LootGameObject(bot, chest, &why);
    BotEvent("Items", "loot", "looted").Bot(bot).Str("from", "end_chest").UInt("entry", chest->GetEntry())
        .UInt("guid", chest->GetGUID().GetCounter()).Str("name", chest->GetName()).Bool("done", looted).Str("why", why).Emit();

    // What it has no room for.
    if (ChallengeModeRun* const run = bot->GetMap()->ToInstanceMap()->GetChallengeModeRun())
        run->MailEndChestLoot(bot);
    return true;
}

bool BotEndChest::PartyLoots(Group const* group, Map* map)
{
    for (GroupReference const& reference : group->GetMembers())
        if (Player const* const member = reference.GetSource())
            if (member->IsInWorld() && member->GetMap() == map && member->GetSession()->IsBotSession() && ChestOf(member, map))
                return true;
    return false;
}
