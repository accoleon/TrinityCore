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

#include "GossipDef.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <array>
#include <unordered_map>

enum CompetingCompany
{
    NPC_CLUE_FOUND_KILL_CREDIT = 191078
};

// 65895 - Competing Company
// Each of the four clue items (Map of Nelthazan Ruins, Shattered Ornament, Recruitment Roster, Orders from
// Sarkareth) counts one "Clue found" when it enters the quest's progress; DB2 has no item effect for it.
class quest_competing_company : public QuestScript
{
public:
    quest_competing_company() : QuestScript("quest_competing_company") { }

    void OnQuestObjectiveChange(Player* player, Quest const* /*quest*/, QuestObjective const& objective, int32 oldAmount, int32 newAmount) override
    {
        if (objective.Type != QUEST_OBJECTIVE_ITEM || oldAmount > 0 || newAmount <= 0)
            return;

        player->KilledMonsterCredit(NPC_CLUE_FOUND_KILL_CREDIT);
    }
};

enum OhNoOhnahra
{
    OBJECTIVE_KILL_CREDIT_A        = 428864,
    OBJECTIVE_KILL_CREDIT_B        = 428869,
    OBJECTIVE_KILL_CREDIT_C        = 428871,
    OBJECTIVE_OHNAHRA_FREED        = 430830,

    SPELL_KILL_CREDIT_DELAY        = 387268
};

// Oh No, Ohn'ahra!
// Ohn'ahra is freed once Boku has dispelled all three runes and the "Protect Boku from enemies" bar is full,
// whichever of the two comes last; the delayed kill credit spell grants "Ohn'ahra freed".
class quest_oh_no_ohnahra : public QuestScript
{
public:
    quest_oh_no_ohnahra() : QuestScript("quest_oh_no_ohnahra") { }

    void OnQuestObjectiveChange(Player* player, Quest const* quest, QuestObjective const& /*objective*/, int32 oldAmount, int32 newAmount) override
    {
        if (newAmount <= oldAmount)
            return;

        uint16 slot = player->FindQuestSlot(quest->GetQuestId());
        if (slot >= MAX_QUEST_LOG_SIZE || !player->IsQuestObjectiveProgressBarComplete(slot, quest))
            return;

        for (uint32 objectiveId : { OBJECTIVE_KILL_CREDIT_A, OBJECTIVE_KILL_CREDIT_B, OBJECTIVE_KILL_CREDIT_C })
            if (!player->IsQuestObjectiveComplete(quest->GetQuestId(), objectiveId))
                return;

        if (player->IsQuestObjectiveComplete(quest->GetQuestId(), OBJECTIVE_OHNAHRA_FREED) || player->HasAura(SPELL_KILL_CREDIT_DELAY))
            return;

        player->CastSpell(player, SPELL_KILL_CREDIT_DELAY, true);
    }
};

enum HonoringOurAncestors
{
    OBJECTIVE_JAR_PICKED_UP        = 423831,
    OBJECTIVE_JAR_APPLIED          = 428403,
    OBJECTIVE_BASKET_PICKED_UP     = 423832,
    OBJECTIVE_BASKET_APPLIED       = 428404,
    OBJECTIVE_POT_PICKED_UP        = 423833,
    OBJECTIVE_POT_APPLIED          = 428405,
    OBJECTIVE_SPICED_MEAT          = 430432,
    OBJECTIVE_MEAT_COOKED          = 423834,

    SPELL_BUTTON_JAR_OF_SPICES     = 375681,
    SPELL_BUTTON_BASKET_OF_SPICES  = 375766,
    SPELL_BUTTON_CAULDRON          = 375774,
    SPELL_BUTTON_ROASTING          = 375933
};

// 66019 - Honoring Our Ancestors
// Each spice and the spiced meat give the extra action button that uses them; the button goes with the credit it brings.
class quest_honoring_our_ancestors : public QuestScript
{
    struct Button
    {
        uint32 PickedUp;
        uint32 Used;
        uint32 Aura;
    };

    static constexpr std::array<Button, 4> Buttons =
    { {
        { OBJECTIVE_JAR_PICKED_UP, OBJECTIVE_JAR_APPLIED, SPELL_BUTTON_JAR_OF_SPICES },
        { OBJECTIVE_BASKET_PICKED_UP, OBJECTIVE_BASKET_APPLIED, SPELL_BUTTON_BASKET_OF_SPICES },
        { OBJECTIVE_POT_PICKED_UP, OBJECTIVE_POT_APPLIED, SPELL_BUTTON_CAULDRON },
        { OBJECTIVE_SPICED_MEAT, OBJECTIVE_MEAT_COOKED, SPELL_BUTTON_ROASTING }
    } };

public:
    quest_honoring_our_ancestors() : QuestScript("quest_honoring_our_ancestors") { }

    void OnQuestObjectiveChange(Player* player, Quest const* /*quest*/, QuestObjective const& objective, int32 oldAmount, int32 newAmount) override
    {
        if (newAmount <= oldAmount)
            return;

        for (Button const& button : Buttons)
        {
            if (objective.ID == button.PickedUp)
                player->CastSpell(player, button.Aura, true);
            else if (objective.ID == button.Used)
                player->RemoveAurasDueToSpell(button.Aura);
        }
    }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus == QUEST_STATUS_INCOMPLETE)
            return;

        for (Button const& button : Buttons)
            player->RemoveAurasDueToSpell(button.Aura);
    }
};

enum HimiaTheBlessed
{
    NPC_EARTH_ELEMENTAL            = 190173,
    NPC_PRIMAL_FIRE_ELEMENTAL      = 191110,
    NPC_WATER_FURY                 = 191111,
    NPC_ELEMENTARY_DROP            = 191113,

    SAY_FIRE                       = 0,
    SAY_WATER                      = 1,
    SAY_EARTH                      = 2,

    HIMIA_GOSSIP_OPTION_READY      = 0
};

// 190950 - Himia, The Blessed
// "I am ready." starts three waves for the player who picks it, each on a kill of the one before. A player's wave creatures are
// private to that player and the group, so every player has an event of their own beside the others'. A wave creature that
// leaves the fight ends its player's event, and the option starts it over.
struct npc_himia_the_blessed : public ScriptedAI
{
    struct WaveEvent
    {
        uint32 FireElementalsLeft = 0;
        GuidSet Alive;
    };

    npc_himia_the_blessed(Creature* creature) : ScriptedAI(creature) { }

    bool HasEvent(Player const* player) const
    {
        return std::ranges::any_of(_events, [player](std::pair<ObjectGuid const, WaveEvent> const& event)
            { return event.first == player->GetGUID() || player->IsInGroup(event.first); });
    }

    bool OnGossipHello(Player* player) override
    {
        if (!HasEvent(player))
            return false;

        player->PlayerTalkClass->ClearMenus();
        SendGossipMenuFor(player, player->GetGossipTextId(me), me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        if (gossipListId != HIMIA_GOSSIP_OPTION_READY)
            return false;

        CloseGossipMenuFor(player);
        if (HasEvent(player))
            return true;

        Talk(SAY_FIRE, player);
        _events[player->GetGUID()].FireElementalsLeft = 3;
        SummonWave(player, NPC_PRIMAL_FIRE_ELEMENTAL, { { 6.0f, 5.0f }, { -5.0f, 6.0f }, { 1.0f, -7.0f } });
        return true;
    }

    void SummonWave(Player* player, uint32 entry, std::initializer_list<std::pair<float, float>> offsets)
    {
        for (auto const& [x, y] : offsets)
        {
            Position position = player->GetPosition();
            position.m_positionX += x;
            position.m_positionY += y;
            player->UpdateAllowedPositionZ(position.GetPositionX(), position.GetPositionY(), position.m_positionZ);
            TempSummon* summon = me->SummonCreature(entry, position, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 2min, 0, 0, player->GetGUID());
            if (!summon)
                continue;

            auto event = _events.find(player->GetGUID());
            if (event == _events.end())
                return;

            event->second.Alive.insert(summon->GetGUID());
            summon->AI()->AttackStart(player);
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        auto event = _events.find(summon->GetPrivateObjectOwner());
        if (event == _events.end() || !event->second.Alive.erase(summon->GetGUID()))
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, event->first);
        if (!player)
        {
            EndEvent(event->first);
            return;
        }

        switch (summon->GetEntry())
        {
            case NPC_PRIMAL_FIRE_ELEMENTAL:
                if (--event->second.FireElementalsLeft)
                    break;
                Talk(SAY_WATER, player);
                SummonWave(player, NPC_WATER_FURY, { { 2.0f, -16.0f } });
                SummonWave(player, NPC_ELEMENTARY_DROP, { { -3.0f, -15.0f }, { 5.0f, -18.0f }, { 0.0f, -20.0f }, { 7.0f, -13.0f }, { -5.0f, -19.0f } });
                break;
            case NPC_WATER_FURY:
                Talk(SAY_EARTH, player);
                SummonWave(player, NPC_EARTH_ELEMENTAL, { { 8.0f, 8.0f } });
                break;
            case NPC_EARTH_ELEMENTAL:
                _events.erase(event);
                player->RewardPlayerAndGroupAtEvent(NPC_EARTH_ELEMENTAL, summon);
                break;
            default:
                break;
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        auto event = _events.find(summon->GetPrivateObjectOwner());
        if (event != _events.end() && event->second.Alive.contains(summon->GetGUID()))
            EndEvent(event->first);
    }

    void EndEvent(ObjectGuid owner)
    {
        auto event = _events.extract(owner);
        if (event.empty())
            return;

        for (ObjectGuid const& guid : event.mapped().Alive)
            if (Creature* creature = ObjectAccessor::GetCreature(*me, guid))
                creature->DespawnOrUnsummon();
    }

private:
    std::unordered_map<ObjectGuid, WaveEvent> _events;
};

void AddSC_zone_ohnahran_plains()
{
    new quest_honoring_our_ancestors();
    RegisterCreatureAI(npc_himia_the_blessed);
    new quest_competing_company();
    new quest_oh_no_ohnahra();
}
