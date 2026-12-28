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


#include "Creature.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <list>
#include <unordered_set>
#include <vector>

// Quest 90832 - As Her Voice Goes Silent
// En'liahn's gossip option casts 1237351 on the player, which summons for that player alone the ritual's vehicle, an unconscious En'liahn
// and fifteen manifestations of the rift. The player throws Shul'ka Warding from the vehicle at the manifestations that come for En'liahn.
// The ritual is completed when all of them have fallen. It ends without credit when the player leaves the vehicle or dies, or when En'liahn dies.
namespace Scripts::QuelThalas::Harandar::RitualOfSevering
{
namespace Quests
{
    static constexpr uint32 AsHerVoiceGoesSilent = 90832;
}

namespace Objectives
{
    static constexpr uint32 WardsPlaced = 461937;
}

namespace Spells
{
    static constexpr uint32 RitualOfSevering          = 1237351; // kill credit, vehicle and summons
    static constexpr uint32 RitualOfSeveringCompleted = 1237626; // the label's credit
    static constexpr uint32 EnliahnRitualAura         = 1238056;
    static constexpr uint32 EnliahnPeriodicStun       = 1241933;
}

namespace Creatures
{
    static constexpr uint32 ShulkaWard = 245168;
    static constexpr uint32 Enliahn    = 245251;
}

namespace Data
{
    static constexpr int32 GuidRitual      = 1; // manifestation: its ritual, the assault begins
    static constexpr int32 GuidForgetWards = 2; // ward: a player who starts to place them anew
}

static constexpr int32 ActionManifestationFell = 1;

static constexpr uint32 PointEnliahn = 1;

// The second half comes once the first has fallen (the quest's hidden objectives count 8 and 15).
static constexpr std::size_t FirstHalf = 8;

static constexpr float SearchRange = 100.0f;

// The player's ritual this summon belongs to is still going on.
bool IsRitualActive(Creature const* summon)
{
    TempSummon const* tempSummon = summon->ToTempSummon();
    if (!tempSummon)
        return false;

    Player const* player = ObjectAccessor::GetPlayer(*summon, tempSummon->GetSummonerGUID());
    return player && player->HasAura(Spells::RitualOfSevering);
}

void EndRitual(Player* player)
{
    // Outside the vehicle's and the aura's own updates: the aura's removal despawns the vehicle.
    player->m_Events.AddEventAtOffset([player]
    {
        player->RemoveAurasDueToSpell(Spells::RitualOfSevering);
    }, 1ms);
}

// 245168 - Shul'ka Ward (the two at the ritual site)
struct npc_harandar_ritual_shulka_ward : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void OnSpellClick(Unit* clicker, bool spellClickHandled) override
    {
        Player* player = clicker->ToPlayer();
        if (!player || !spellClickHandled)
            return;

        // The quest was accepted since the player last placed them.
        if (!player->GetQuestObjectiveData(Quests::AsHerVoiceGoesSilent, Objectives::WardsPlaced))
        {
            std::list<Creature*> wards;
            me->GetCreatureListWithEntryInGrid(wards, Creatures::ShulkaWard, SearchRange);
            for (Creature* ward : wards)
                if (ward->IsAIEnabled())
                    ward->AI()->SetGUID(player->GetGUID(), Data::GuidForgetWards);
        }

        if (_placedBy.insert(player->GetGUID()).second)
            player->KilledMonsterCredit(Creatures::ShulkaWard, me->GetGUID());
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == Data::GuidForgetWards)
            _placedBy.erase(guid);
    }

private:
    std::unordered_set<ObjectGuid> _placedBy;
};

// 245189 - Ritual of Severing (vehicle)
struct npc_harandar_ritual_of_severing : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);

        _scheduler.Schedule(2s, [this](TaskContext task)
        {
            if (IsRitualActive(me))
                task.Repeat(1s);
            else
                me->DespawnOrUnsummon();
        });
    }

    // Shul'ka Warding hits only creatures with its caster's creator: the summons of one player's ritual.
    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetCreatorGUID(summoner->GetGUID());
    }

    // The seat charms the vehicle for its rider: the ritual goes on under this AI, not the possessed one.
    void OnCharmed(bool /*isNew*/) override { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        Player* player = passenger->ToPlayer();
        if (!player)
            return;

        if (!apply)
        {
            EndRitual(player);
            return;
        }

        _rider = player->GetGUID();

        _scheduler.Schedule(2s, [this](TaskContext const& /*task*/)
        {
            GatherManifestations();
        });
        _scheduler.Schedule(3s, [this](TaskContext task)
        {
            SendNextManifestation();
            task.Repeat(3s);
        });
        _scheduler.Schedule(2s, [this](TaskContext task)
        {
            // Completed or abandoned
            Player* rider = ObjectAccessor::GetPlayer(*me, _rider);
            if (rider && rider->GetQuestStatus(Quests::AsHerVoiceGoesSilent) != QUEST_STATUS_INCOMPLETE)
                EndRitual(rider);
            else
                task.Repeat(2s);
        });
    }

    void DoAction(int32 action) override
    {
        if (action != ActionManifestationFell)
            return;

        if (++_fallen != _manifestations.size())
            return;

        if (Player* rider = ObjectAccessor::GetPlayer(*me, _rider))
            rider->CastSpell(rider, Spells::RitualOfSeveringCompleted, true);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    void GatherManifestations()
    {
        std::vector<Creature*> manifestations;
        FindCreatureOptions options;
        options.PrivateObjectOwnerGuid = _rider;
        me->GetCreatureListWithOptionsInGrid(manifestations, SearchRange, options);
        std::erase_if(manifestations, [](Creature const* creature)
        {
            return creature->GetScriptName() != "npc_harandar_ritual_manifestation";
        });

        // In the order of the spells that summoned them
        std::ranges::sort(manifestations, {}, [](Creature const* creature) { return int32(creature->m_unitData->CreatedBySpell); });
        for (Creature const* manifestation : manifestations)
            _manifestations.push_back(manifestation->GetGUID());

        if (_manifestations.empty())
            if (Player* rider = ObjectAccessor::GetPlayer(*me, _rider))
                EndRitual(rider);
    }

    void SendNextManifestation()
    {
        if (_sent >= _manifestations.size() || (_sent == FirstHalf && _fallen < FirstHalf))
            return;

        if (Creature* manifestation = ObjectAccessor::GetCreature(*me, _manifestations[_sent]))
            manifestation->AI()->SetGUID(me->GetGUID(), Data::GuidRitual);

        ++_sent;
    }

    TaskScheduler _scheduler;
    ObjectGuid _rider;
    std::vector<ObjectGuid> _manifestations;
    std::size_t _sent = 0;
    std::size_t _fallen = 0;
};

// 245251 - En'liahn (enduring the ritual)
struct npc_harandar_ritual_enliahn : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetCanMelee(false);
        me->SetRegenerateHealth(false);
        me->SetStandState(UNIT_STAND_STATE_SLEEP);
    }

    void JustAppeared() override
    {
        DoCastSelf(Spells::EnliahnRitualAura, true);
        DoCastSelf(Spells::EnliahnPeriodicStun, true);

        _scheduler.Schedule(2s, [this](TaskContext task)
        {
            if (IsRitualActive(me))
                task.Repeat(1s);
            else
                me->DespawnOrUnsummon();
        });
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (TempSummon const* summon = me->ToTempSummon())
            if (Player* player = ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()))
                EndRitual(player);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 245206 - Coalesced Spirit, 245209 - Decaying Essence, 245212 - Aln Oozeling, 245213 - Rift Shade
struct npc_harandar_ritual_manifestation : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void InitializeAI() override
    {
        // Out of sight and out of reach until its turn comes
        me->SetReactState(REACT_PASSIVE);
        me->SetVisible(false);
        me->SetUninteractible(true);
    }

    // Shul'ka Warding hits only creatures with its caster's creator: the summons of one player's ritual.
    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetCreatorGUID(summoner->GetGUID());
    }

    void JustAppeared() override
    {
        _scheduler.Schedule(2s, [this](TaskContext task)
        {
            if (IsRitualActive(me))
                task.Repeat(1s);
            else
                me->DespawnOrUnsummon();
        });
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != Data::GuidRitual)
            return;

        _ritual = guid;
        me->SetVisible(true);
        me->SetUninteractible(false);
        me->SetWalk(true);

        if (Creature* enliahn = FindEnliahn())
        {
            Position const destination = enliahn->GetNearPosition(2.0f, enliahn->GetRelativeAngle(me));
            me->GetMotionMaster()->MovePoint(PointEnliahn, destination);
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != PointEnliahn)
            return;

        me->SetHomePosition(me->GetPosition());
        if (Creature* enliahn = FindEnliahn())
            AttackStart(enliahn);
    }

    bool CanAIAttack(Unit const* who) const override
    {
        return who->GetEntry() == Creatures::Enliahn;
    }

    // A manifestation that a thrown ward wounds goes on to En'liahn.
    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void JustDied(Unit* /*killer*/) override
    {
        if (Creature* ritual = ObjectAccessor::GetCreature(*me, _ritual))
            ritual->AI()->DoAction(ActionManifestationFell);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    Creature* FindEnliahn() const
    {
        FindCreatureOptions options;
        options.CreatureId = Creatures::Enliahn;
        options.PrivateObjectOwnerGuid = me->GetPrivateObjectOwner();
        return me->FindNearestCreatureWithOptions(SearchRange, options);
    }

    TaskScheduler _scheduler;
    ObjectGuid _ritual;
};
}

void AddSC_harandar_ritual_of_severing()
{
    using namespace Scripts::QuelThalas::Harandar::RitualOfSevering;

    RegisterCreatureAI(npc_harandar_ritual_shulka_ward);
    RegisterCreatureAI(npc_harandar_ritual_of_severing);
    RegisterCreatureAI(npc_harandar_ritual_enliahn);
    RegisterCreatureAI(npc_harandar_ritual_manifestation);
}
