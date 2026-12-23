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

#include "Conversation.h"
#include "ConversationAI.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "TaskScheduler.h"

namespace Scripts::QuelThalas::Voidstorm
{

namespace Creatures
{
    static constexpr uint32 ListenToLothraxionKillCredit = 240880;  // of First, The Shells
}

// 978343 - Conversation: Lothraxion and Decimus at the Ethereum Refinery overlook
class conversation_voidstorm_lothraxion_and_decimus : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    void OnStart() override
    {
        LocaleConstant privateOwnerLocale = conversation->GetPrivateObjectOwnerLocale();

        _scheduler.Schedule(conversation->GetLastLineEndTime(privateOwnerLocale), [this](TaskContext const& /*task*/)
        {
            if (Player* listener = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner()))
                listener->KilledMonsterCredit(Creatures::ListenToLothraxionKillCredit);
        });
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

}

void AddSC_zone_voidstorm()
{
    using namespace Scripts::QuelThalas::Voidstorm;

    RegisterConversationAI(conversation_voidstorm_lothraxion_and_decimus);
}
