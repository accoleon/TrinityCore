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
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"

enum Partygoer_Pather
{
    EVENT_PATH                    = 1,
    EVENT_RANDOM_ACTION_PATHER,
    EVENT_REMOVE_EQUIPMENT_PATHER,
    EVENT_STOP_DANCING_PATHER,
};

static constexpr std::array<uint32, 5> PARTYGOER_PATHS = { 4755520, 4755528, 4755536, 4755544, 4755552 };

struct npc_partygoer_pather : public ScriptedAI
{
    npc_partygoer_pather(Creature* creature) : ScriptedAI(creature), _path(PARTYGOER_PATHS.begin()) { }

    void JustAppeared() override
    {
        _path = PARTYGOER_PATHS.begin();
        _events.ScheduleEvent(EVENT_RANDOM_ACTION_PATHER, 11s, 14s);
    }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 /*pathId*/) override
    {
        ++_path;
        if (_path == PARTYGOER_PATHS.end())
            _path = PARTYGOER_PATHS.begin();

        _events.ScheduleEvent(EVENT_RANDOM_ACTION_PATHER, 11s, 14s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_PATH:
                    me->GetMotionMaster()->MovePath(*_path, false);
                    break;
                case EVENT_RANDOM_ACTION_PATHER:
                {
                    int8 action = urand(1, 5);

                    switch (action)
                    {
                        case 1:
                            me->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
                            _events.ScheduleEvent(EVENT_PATH, 11s);
                            break;
                        case 2:
                            me->HandleEmoteCommand(EMOTE_ONESHOT_EXCLAMATION);
                            _events.ScheduleEvent(EVENT_PATH, 11s);
                            break;
                        case 3:
                            me->HandleEmoteCommand(EMOTE_ONESHOT_LAUGH);
                            _events.ScheduleEvent(EVENT_PATH, 11s);
                            break;
                        case 4:
                            me->LoadEquipment(urand(1, 2));
                            me->HandleEmoteCommand(EMOTE_ONESHOT_EAT_NO_SHEATHE);
                            _events.ScheduleEvent(EVENT_REMOVE_EQUIPMENT_PATHER, 4s);
                            break;
                        case 5:
                            me->SetEmoteState(EMOTE_STATE_DANCE);
                            _events.ScheduleEvent(EVENT_STOP_DANCING_PATHER, 6s);
                            break;
                    }
                    break;
                }
                case EVENT_REMOVE_EQUIPMENT_PATHER:
                    me->LoadEquipment(0, true);
                    _events.ScheduleEvent(EVENT_PATH, 8s);
                    break;
                case EVENT_STOP_DANCING_PATHER:
                    me->SetEmoteState(EMOTE_ONESHOT_NONE);
                    _events.ScheduleEvent(EVENT_PATH, 5s);
                    break;
            }
        }

        if (!UpdateVictim())
            return;
    }

private:
    EventMap _events;
    std::array<uint32, 5>::const_iterator _path;
};

enum Partygoer
{
    EVENT_RANDOM_ACTION     = 1,
    EVENT_REMOVE_EQUIPMENT,
    EVENT_STOP_DANCING,
    EVENT_THROW_FIREWORKS,
    EVENT_RESET_FACING,

    GO_FIREWORKS_LAUNCHER   = 180771,

    SPELL_SMALL_YELLOW_ROCKET = 26295
};

struct npc_partygoer : public ScriptedAI
{
    npc_partygoer(Creature* creature) : ScriptedAI(creature), _facing(0.0f) { }

    void JustAppeared() override
    {
        _facing = me->GetOrientation();
        _events.ScheduleEvent(EVENT_RANDOM_ACTION, 1s, 20s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_RANDOM_ACTION:
                {
                    int8 action = urand(1, 6);

                    switch (action)
                    {
                        case 1:
                            me->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
                            _events.ScheduleEvent(EVENT_RANDOM_ACTION, 13s, 20s);
                            break;
                        case 2:
                            me->HandleEmoteCommand(EMOTE_ONESHOT_EXCLAMATION);
                            _events.ScheduleEvent(EVENT_RANDOM_ACTION, 13s, 20s);
                            break;
                        case 3:
                            me->HandleEmoteCommand(EMOTE_ONESHOT_LAUGH);
                            _events.ScheduleEvent(EVENT_RANDOM_ACTION, 13s, 20s);
                            break;
                        case 4:
                            me->LoadEquipment(urand(1, 2));
                            me->HandleEmoteCommand(EMOTE_ONESHOT_EAT_NO_SHEATHE);
                            _events.ScheduleEvent(EVENT_REMOVE_EQUIPMENT, 4s);
                            break;
                        case 5:
                            me->SetEmoteState(EMOTE_STATE_DANCE);
                            _events.ScheduleEvent(EVENT_STOP_DANCING, 8s, 16s);
                            break;
                        case 6:
                            if (GameObject* launcher = me->FindNearestGameObject(GO_FIREWORKS_LAUNCHER, 20.0f))
                                me->SetFacingToObject(launcher);
                            _events.ScheduleEvent(EVENT_THROW_FIREWORKS, 1s);
                            break;
                    }
                    break;
                }
                case EVENT_REMOVE_EQUIPMENT:
                    me->LoadEquipment(0, true);
                    _events.ScheduleEvent(EVENT_RANDOM_ACTION, 10s, 20s);
                    break;
                case EVENT_STOP_DANCING:
                    me->SetEmoteState(EMOTE_ONESHOT_NONE);
                    _events.ScheduleEvent(EVENT_RANDOM_ACTION, 10s, 20s);
                    break;
                case EVENT_THROW_FIREWORKS:
                    me->CastSpell(me, SPELL_SMALL_YELLOW_ROCKET);
                    _events.ScheduleEvent(EVENT_RESET_FACING, 3s);
                    break;
                case EVENT_RESET_FACING:
                    me->SetFacingTo(_facing);
                    _events.ScheduleEvent(EVENT_RANDOM_ACTION, 12s, 20s);
                    break;
            }
        }

        if (!UpdateVictim())
            return;
    }

private:
    EventMap _events;
    float _facing;
};

/*
 * A gossip option starts a personal copy of the quest giver for the selecting player: it goes to the ritual point and
 * faces waves of attackers there. Summoned creature and attackers are visible to that player and the group only, so
 * that several players do not disturb each other. A script instead of SmartAI: the attackers of the later waves are
 * sent from death events, where SmartAI's summon action can only attack the event invoker, not the player.
 */
namespace SeekingTruth
{
enum Data
{
    NPC_QUEST_GIVER         = 236903,
    NPC_TALK_CREDIT         = 240928,
    NPC_DEFENDER_FIRST      = 240983,
    NPC_DEFENDER_SECOND     = 240991,
    NPC_LEAFMANCER          = 240981,

    GOSSIP_MENU             = 38606,
    GOSSIP_OPTION_READY     = 0,

    SAY_ON_THE_WAY          = 0,
    SAY_AT_RITUAL           = 1,

    EVENT_DEPART            = 1,
    EVENT_FIRST_WAVE,

    POINT_RITUAL            = 1,
    ACTION_END              = 1
};

static Position const RitualPosition = { 6706.72f, -4218.65f, 105.657f, 4.86795f };
static constexpr Milliseconds Lifetime = 5min;

struct npc_orweyna_seeking_truth : public ScriptedAI
{
    npc_orweyna_seeking_truth(Creature* creature) : ScriptedAI(creature), _summons(creature) { }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        if (me->IsPrivateObject() || menuId != GOSSIP_MENU || gossipListId != GOSSIP_OPTION_READY)
            return false;

        CloseGossipMenuFor(player);
        player->KilledMonsterCredit(NPC_TALK_CREDIT, me->GetGUID());

        // a new start replaces the player's earlier sequence
        ObjectGuid& running = _sequences[player->GetGUID()];
        if (Creature* previous = ObjectAccessor::GetCreature(*me, running))
            previous->AI()->DoAction(ACTION_END);

        running.Clear();
        if (TempSummon* copy = player->SummonCreature(NPC_QUEST_GIVER, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, Lifetime, 0, 0, player->GetGUID()))
            running = copy->GetGUID();

        return true;
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (!me->IsPrivateObject() || !summoner->IsPlayer())
            return;

        _playerGuid = summoner->GetGUID();
        me->ReplaceAllNpcFlags(UNIT_NPC_FLAG_NONE);
        me->ReplaceAllNpcFlags2(UNIT_NPC_FLAG_2_NONE);
        _events.ScheduleEvent(EVENT_DEPART, 1s);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_END)
            return;

        _summons.DespawnAll();
        me->DespawnOrUnsummon();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (!_playerGuid || type != POINT_MOTION_TYPE || id != POINT_RITUAL)
            return;

        me->SetFacingTo(RitualPosition.GetOrientation());
        Talk(SAY_AT_RITUAL, ObjectAccessor::GetPlayer(*me, _playerGuid));
        _events.ScheduleEvent(EVENT_FIRST_WAVE, 3s);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        _summons.Despawn(summon);
        switch (summon->GetEntry())
        {
            case NPC_DEFENDER_FIRST:
                SummonAttacker(NPC_DEFENDER_SECOND, -0.3f);
                SummonAttacker(NPC_DEFENDER_SECOND, 0.3f);
                break;
            case NPC_DEFENDER_SECOND:
                if (!--_secondWave)
                    SummonAttacker(NPC_LEAFMANCER, 0.0f);
                break;
            case NPC_LEAFMANCER:
                me->DespawnOrUnsummon(10s);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _elapsed += Milliseconds(diff);
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_DEPART:
                    Talk(SAY_ON_THE_WAY, ObjectAccessor::GetPlayer(*me, _playerGuid));
                    me->SetWalk(false);
                    me->GetMotionMaster()->MovePoint(POINT_RITUAL, RitualPosition, true);
                    break;
                case EVENT_FIRST_WAVE:
                    SummonAttacker(NPC_DEFENDER_FIRST, 0.0f);
                    break;
                default:
                    break;
            }
        }
    }

private:
    // attackers appear in front of the ritual point, close enough to stand on walkable ground, and last as long as the
    // sequence, through the player's death
    void SummonAttacker(uint32 entry, float spread)
    {
        Position position = me->GetNearPosition(6.0f, Position::NormalizeOrientation(RitualPosition.GetOrientation() + spread - me->GetOrientation()));
        Milliseconds remaining = std::max<Milliseconds>(Lifetime - _elapsed, 1s);
        TempSummon* attacker = me->SummonCreature(entry, position, TEMPSUMMON_TIMED_DESPAWN, remaining, 0, 0, me->GetPrivateObjectOwner());
        if (!attacker)
            return;

        _summons.Summon(attacker);
        if (entry == NPC_DEFENDER_SECOND)
            ++_secondWave;

        if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
            if (player->IsAlive() && attacker->IsWithinDistInMap(player, 60.0f))
                attacker->AI()->AttackStart(player);
    }

    std::unordered_map<ObjectGuid, ObjectGuid> _sequences;
    SummonList _summons;
    EventMap _events;
    ObjectGuid _playerGuid;
    Milliseconds _elapsed = 0ms;
    uint32 _secondWave = 0;
};
}

void AddSC_eversong_woods()
{
    using SeekingTruth::npc_orweyna_seeking_truth;

    RegisterCreatureAI(npc_orweyna_seeking_truth);
    RegisterCreatureAI(npc_partygoer_pather);
    RegisterCreatureAI(npc_partygoer);
}
