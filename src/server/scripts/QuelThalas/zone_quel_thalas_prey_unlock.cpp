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

// The quests that unlock Prey: Astalor's study objects (92945) and the Bloodsworn Cage ambush (93043).

#include "Creature.h"
#include "CreatureAI.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

namespace Scripts::QuelThalas::PreyUnlock
{
enum Data : uint32
{
    QUEST_ASTALORS_INITIATIVE   = 92926,
    QUEST_POWER_OF_ANGUISH      = 92945,
    QUEST_PREDATOR_BECOMES_PREY = 93043,
    QUEST_TO_THE_SANCTUM        = 93086,

    OBJECTIVE_REMNANT_STUDIED   = 465851,

    NPC_ASTALOR                 = 253513,
    NPC_CAPTURED_GNARLDIN       = 253598,

    GO_CRYSTALLINE_VESSEL       = 602732,
    GO_TRAP_FIRST               = 587078,
    GO_TRAP_SECOND              = 584755,
    GO_REMNANT_OF_ANGUISH       = 584775,
    GO_BLOODSWORN_CAGE          = 584776,

    SAY_VESSEL                  = 0,
    SAY_TRAP_FIRST              = 1,
    SAY_TRAP_SECOND             = 2,
    SAY_GNARLDIN_DEAD           = 3
};

// Where the released Gnarldin stands to fight, on the floor by the cage.
static constexpr Position GnarldinPosition = { 9508.0f, -3892.3f, 57.07f, 4.71f };

static void AstalorSays(WorldObject const* source, Player const* player, uint8 group)
{
    if (Creature* astalor = source->FindNearestCreature(NPC_ASTALOR, 50.0f))
        astalor->AI()->Talk(group, player);
}

// The six objects of 92945 and 93043: a click counts only for a player on the object's quest.
struct go_prey_unlock_object : public GameObjectAI
{
    go_prey_unlock_object(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        uint32 const quest = me->GetEntry() == GO_BLOODSWORN_CAGE ? QUEST_PREDATOR_BECOMES_PREY : QUEST_POWER_OF_ANGUISH;
        if (player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE)
            return true;

        switch (me->GetEntry())
        {
            case GO_CRYSTALLINE_VESSEL:
                AstalorSays(me, player, SAY_VESSEL);
                // The template's gossip menu has no text, so the default use would open an empty gossip window.
                player->KillCreditGO(me->GetEntry(), me->GetGUID());
                return true;
            case GO_TRAP_FIRST:
                AstalorSays(me, player, SAY_TRAP_FIRST);
                break;
            case GO_TRAP_SECOND:
                AstalorSays(me, player, SAY_TRAP_SECOND);
                break;
            case GO_REMNANT_OF_ANGUISH:
                // The Coalescing Anguish appears after a short roleplay.
                player->m_Events.AddEventAtOffset([player] { player->UpdateObjectVisibility(); }, 7s);
                break;
            case GO_BLOODSWORN_CAGE:
                ReleaseGnarldin(player);
                break;
            default:
                break;
        }

        return false;
    }

private:
    // One private fight per player: several players use the cage at the same time, and a lost fight
    // (death, logout, despawn) is restarted by clicking the cage again.
    void ReleaseGnarldin(Player* player)
    {
        ObjectGuid& fight = _fights[player->GetGUID()];
        Creature* gnarldin = ObjectAccessor::GetCreature(*me, fight);
        if (!gnarldin || !gnarldin->IsAlive())
        {
            gnarldin = me->SummonCreature(NPC_CAPTURED_GNARLDIN, GnarldinPosition, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT,
                60s, 0, 0, player->GetGUID());
            if (!gnarldin)
                return;
            fight = gnarldin->GetGUID();
        }

        if (!gnarldin->IsInCombat())
            gnarldin->AI()->AttackStart(player);
    }

    std::unordered_map<ObjectGuid, ObjectGuid> _fights;
};

struct npc_prey_captured_gnarldin : public ScriptedAI
{
    npc_prey_captured_gnarldin(Creature* creature) : ScriptedAI(creature) { }

    void JustDied(Unit* /*killer*/) override
    {
        if (Player* player = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner()))
            AstalorSays(me, player, SAY_GNARLDIN_DEAD);
    }
};

// The study objects and the cage are shown by quest state, which a standing player's view does not re-check by itself.
class player_prey_unlock : public PlayerScript
{
public:
    player_prey_unlock() : PlayerScript("player_prey_unlock") { }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        if (questId >= QUEST_ASTALORS_INITIATIVE && questId <= QUEST_TO_THE_SANCTUM)
            player->UpdateObjectVisibility();
    }
};
}

void AddSC_quel_thalas_prey_unlock()
{
    using namespace Scripts::QuelThalas::PreyUnlock;

    new player_prey_unlock();
    RegisterGameObjectAI(go_prey_unlock_object);
    RegisterCreatureAI(npc_prey_captured_gnarldin);
}
