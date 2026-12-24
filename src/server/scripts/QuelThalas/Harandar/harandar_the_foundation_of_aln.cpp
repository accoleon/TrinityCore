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
#include "Conversation.h"
#include "ConversationAI.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include <list>

namespace Scripts::QuelThalas::Harandar::FoundationOfAln
{
// 1226916 - Placing
// 1226993, 1226996 - Syncing
// 1236150 - Culling
// These spells hit only their caster, so the clicked creature's script never sees them. The nearest creature that offers the caster
// this spell on a click is the clicked one: its script gets the spell's hit. This runs before the spell's own kill credit, after which
// the creature offers the click no longer.
class spell_harandar_click_object : public SpellScript
{
    static constexpr float SearchRange = 10.0f;

    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    Creature* FindClickedCreature() const
    {
        Player* player = GetCaster()->ToPlayer();
        std::list<Creature*> creatures;
        player->GetCreatureListWithOptionsInGrid(creatures, SearchRange, FindCreatureOptions());

        Creature* nearest = nullptr;
        for (Creature* creature : creatures)
        {
            if (!creature->IsAlive() || !creature->IsAIEnabled() || !creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !player->CanSeeOrDetect(creature))
                continue;

            if (nearest && player->GetExactDist(nearest) <= player->GetExactDist(creature))
                continue;

            for (auto const& [entry, click] : sObjectMgr->GetSpellClickInfoMapBounds(creature->GetEntry()))
                if (click.spellId == GetSpellInfo()->Id && click.IsFitToRequirements(player, creature)
                    && sConditionMgr->IsObjectMeetingSpellClickConditions(creature->GetEntry(), click.spellId, player, creature))
                    nearest = creature;
        }

        return nearest;
    }

    void HandleCast()
    {
        if (Creature* creature = FindClickedCreature())
            creature->AI()->SpellHit(GetCaster(), GetSpellInfo());
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_harandar_click_object::HandleCast);
    }
};

// 979557, 979583, 979586, 979607, 979608, 979855, 979870, 979871, 979935, 979942, 979960, 979961, 979966, 979968, 980270, 980399, 980682,
// 980739, 981741, 981746, 981759, 982020, 982096, 982147, 982591, 985571, 985615, 985636, 985673 - Conversation
// The nearest creature the player sees that looks like an actor speaks that actor's lines itself. An actor nobody stands for keeps
// its creature template from the database.
class conversation_harandar_foundation_of_aln : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    static constexpr float SearchRange = 100.0f;

    void OnCreate(Unit* creator) override
    {
        Player* player = creator->ToPlayer();
        if (!player)
            return;

        // The quest that starts a conversation can also be what makes its speaker visible or summons it.
        player->UpdateVisibilityForPlayer();

        std::list<Creature*> creatures;
        player->GetCreatureListWithOptionsInGrid(creatures, SearchRange, FindCreatureOptions());

        for (uint32 index = 0; index < conversation->m_conversationData->Actors.size(); ++index)
        {
            uint32 const displayId = conversation->m_conversationData->Actors[index].CreatureDisplayInfoID;
            if (!displayId)
                continue;

            Creature* speaker = nullptr;
            for (Creature* creature : creatures)
                if (creature->IsAlive() && creature->GetNativeDisplayId() == displayId && player->HaveAtClient(creature)
                    && (!speaker || player->GetExactDist(creature) < player->GetExactDist(speaker)))
                    speaker = creature;

            if (speaker)
                conversation->AddActor(0, index, speaker->GetGUID());
        }
    }
};

// 985637 - Conversation: Hannan and Orweyna at Har'alnor
// The player who hears it to its last line has stayed and listened.
class conversation_harandar_listen_to_hannan : public conversation_harandar_foundation_of_aln
{
public:
    using conversation_harandar_foundation_of_aln::conversation_harandar_foundation_of_aln;

    static constexpr uint32 KillCreditTalkToHannan = 259101;

    void OnStart() override
    {
        _scheduler.Schedule(conversation->GetLastLineEndTime(conversation->GetPrivateObjectOwnerLocale()), [this](TaskContext const& /*task*/)
        {
            if (Player* listener = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner()))
                listener->KilledMonsterCredit(KillCreditTalkToHannan);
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

void AddSC_harandar_the_foundation_of_aln()
{
    using namespace Scripts::QuelThalas::Harandar::FoundationOfAln;

    RegisterConversationAI(conversation_harandar_foundation_of_aln);
    RegisterConversationAI(conversation_harandar_listen_to_hannan);
    RegisterSpellScript(spell_harandar_click_object);
}
