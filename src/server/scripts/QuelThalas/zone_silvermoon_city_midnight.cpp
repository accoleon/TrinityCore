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

#include "ConditionMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

namespace Scripts::QuelThalas::SilvermoonCityMidnight
{
namespace Quests
{
    static constexpr uint32 CompleteMidnightCampaign = 90806;
    static constexpr uint32 NoFearOfTheDark = 86549;
}

// 1278767 - [DNT] Skip Midnight Intro - Flag Campaign
class spell_silvermoon_skip_midnight_intro : public SpellScript
{
    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        // HACK: This should be rewarded after completing the Intro which is nyi atm.
        if (Player* player = GetCaster()->ToPlayer())
            player->CompleteQuest(Quests::CompleteMidnightCampaign);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_silvermoon_skip_midnight_intro::HandleHitTarget, EFFECT_0, SPELL_EFFECT_COMPLETE_CAMPAIGN);
    }
};

namespace PlayerConditions
{
    // No Fear of the Dark completed, Domus Penumbra and the campaign not
    static constexpr uint32 VoidstormPortalLeadsToIngress = 152700;
}

namespace Creatures
{
    static constexpr uint32 PortalEnteredKillCredit = 239600;   // of No Fear of the Dark
}

// 1214506 - Portal Effect: Voidstorm
class spell_silvermoon_portal_effect_voidstorm : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && ValidateSpellInfo({ spellInfo->GetEffect(EFFECT_0).TriggerSpell, spellInfo->GetEffect(EFFECT_1).TriggerSpell });
    }

    // Effect 0 names the portal to The Ingress, effect 1 the one to Howling Ridge: a player takes one of them.
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetHitPlayer();
        if (!player)
            return;

        // The quest that opens the portal ends beyond it, at The Ingress
        bool questPortal = false;
        QuestStatus const status = player->GetQuestStatus(Quests::NoFearOfTheDark);
        if (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
        {
            player->KilledMonsterCredit(Creatures::PortalEnteredKillCredit);
            if (player->GetQuestStatus(Quests::NoFearOfTheDark) != QUEST_STATUS_COMPLETE)
                return;
            questPortal = true;
        }

        bool const toIngress = questPortal || ConditionMgr::IsPlayerMeetingCondition(player, PlayerConditions::VoidstormPortalLeadsToIngress);
        player->CastSpell(player, GetEffectInfo(toIngress ? EFFECT_0 : EFFECT_1).TriggerSpell, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_silvermoon_portal_effect_voidstorm::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_silvermoon_city_midnight()
{
    using namespace Scripts::QuelThalas::SilvermoonCityMidnight;

    // Spells
    RegisterSpellScript(spell_silvermoon_skip_midnight_intro);
    RegisterSpellScript(spell_silvermoon_portal_effect_voidstorm);
}
