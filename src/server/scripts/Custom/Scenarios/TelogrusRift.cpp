/*
 * Telogrus Rift (Void Elf allied race unlock scenario) - map 1622, scenario 1410, LFGDungeons 1616.
 * Item 529. Steps (ScenarioStep OrderIndex): 0 Speak with Umbric, 1 Walk with Umbric and Alleria,
 * 2 Use the void portal, 3..9 not built yet (see docs/evidence/telogrus529/NOTES.md).
 * Positions: Zygor 'Void Elf Scenario' (UiMap 972) converted with tools/guide-compiler uimap_world; Z comes from the terrain grid.
 */

#include "Chat.h"
#include "Conversation.h"
#include "ConversationAI.h"
#include "ChatCommand.h"
#include "RBAC.h"
#include "ScriptMgr.h"
#include "Creature.h"
#include "EventMap.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScenario.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"

namespace TelogrusRift
{
enum Data
{
    MAP_TELOGRUS_RIFT   = 1622,

    NPC_UMBRIC          = 126646,
    NPC_ALLERIA         = 126602,   // void-form Alleria (display 78869) without the questgiver flags of 126321; see NOTES
    NPC_DURZAAN         = 126470,   // the scenario kill target of criteria 37284 (Zygor); 130151 is the other template
    NPC_TRANSMOGRIFIER  = 126493,   // Netherguard Transmogrifier
    NPC_PHASEBLADE      = 126491,   // Netherguard Phaseblade
    GO_VOID_RIFT        = 415210,
    GO_CUBE             = 409025,   // 'Void Storage Cube' - best name match for the cube, unverified

    CONVO_APPROACH      = 905291,
    CONVO_MEETING       = 905292,
    CONVO_DURZAAN       = 905293,

    DATA_STEP           = 0,

    // Scenario steps (OrderIndex)
    STEP_SPEAK          = 0,
    STEP_WALK           = 1,
    STEP_PORTAL_1       = 2,
    STEP_REPEL          = 3,
    STEP_PORTAL_2       = 4,

    NPC_ADEPT           = 126492,   // Netherguard Adept
    FACTION_HOSTILE     = 14,
    FACTION_ALLERIA_FIGHT = 1733,   // friendly-to-player faction of the questgiver Alleria 126321 (engages hostiles)
    DATA_HOSTILE_DIED   = 200,
    REPEL_KILLS         = 6,

    EVENT_WALK_TICK     = 1,
    EVENT_ALLERIA_TO_UMBRIC,
    EVENT_APPROACH_TALK,
    EVENT_ASSIST_TICK,
};

struct Pt { float x, y; };
// Zygor path points of 'Walk with Umbric and Alleria' (p1..p3; p3 is the cube / goal).
static constexpr Pt WalkPath[] = { { 1373.012f, 2850.792f }, { 1349.872f, 2843.672f }, { 1331.627f, 2856.577f } };
static constexpr uint32 WALK_COUNT = 3;
static constexpr Pt CubePos = { 1328.0f, 2860.0f };
static constexpr Pt PortalPos = { 1387.252f, 2864.587f };       // Zygor 48.97,72.91 (already open at stage 3)
static constexpr Pt Portal1Dest = { 1576.970f, 3035.245f };     // 41.30,60.12 after the first void portal
static constexpr Pt Portal2Pos = { 1738.060f, 3123.800f };      // 37.32,49.26 (stage 5 'The Rift': use the void portal)
static constexpr Pt Portal2Dest = { 1870.373f, 3310.700f };     // 28.92,40.34 (stage 6 start)
static constexpr Pt RepelWave[] = { { 1596.0f, 3046.0f }, { 1610.0f, 3056.0f }, { 1624.0f, 3064.0f }, { 1636.0f, 3052.0f }, { 1650.0f, 3072.0f }, { 1662.0f, 3082.0f } };  // 39.30,54.49 is the goal
static constexpr Pt Hostiles[] = { { 1360.0f, 2842.0f }, { 1366.0f, 2848.0f }, { 1356.0f, 2850.0f } };

class instance_telogrus_rift : public InstanceMapScript
{
public:
    instance_telogrus_rift() : InstanceMapScript("instance_telogrus_rift", MAP_TELOGRUS_RIFT) { }

    struct instance_telogrus_rift_InstanceMapScript : public InstanceScript
    {
        instance_telogrus_rift_InstanceMapScript(InstanceMap* map) : InstanceScript(map) { }

        float GroundZ(float x, float y) const
        {
            float z = instance->GetGridHeight(PhasingHandler::GetEmptyPhaseShift(), x, y);
            return z > -100000.0f ? z : 0.0f;
        }

        void OnPlayerEnter(Player* player) override
        {
            InstanceScript::OnPlayerEnter(player);
            TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: player {} entered map {} instance {} difficulty {} scenario {}",
                player->GetName(), instance->GetId(), instance->GetInstanceId(), uint32(instance->GetDifficultyID()),
                instance->ToInstanceMap()->GetInstanceScenario() ? "yes" : "NO");

            if (_umbric.IsEmpty())
            {
                if (Creature* umbric = SummonNpc(NPC_UMBRIC, 1372.864f, 2889.952f, 1.5708f))
                    _umbric = umbric->GetGUID();
                if (Creature* alleria = SummonNpc(NPC_ALLERIA, 1368.0f, 2914.0f, 4.712f))
                    _alleria = alleria->GetGUID();
                _events.ScheduleEvent(EVENT_ALLERIA_TO_UMBRIC, 3s);
                _events.ScheduleEvent(EVENT_APPROACH_TALK, 4s);
                _events.ScheduleEvent(EVENT_ASSIST_TICK, 5s);
            }
        }

        Creature* SummonNpc(uint32 entry, float x, float y, float o)
        {
            Position pos(x, y, GroundZ(x, y) + 0.5f, o);
            TempSummon* s = instance->SummonCreature(entry, pos);
            if (s)
                TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: summoned {} at {} {} {}", entry, x, y, pos.GetPositionZ());
            return s;
        }

        void Complete(uint32 stepIndex)
        {
            InstanceScenario* scenario = instance->ToInstanceMap()->GetInstanceScenario();
            if (!scenario)
                return;
            ScenarioStepEntry const* step = scenario->GetStep();
            if (!step || step->OrderIndex != stepIndex)
            {
                TC_LOG_ERROR("scripts.telogrus", "Complete({}) but current step is {}", stepIndex, step ? int32(step->OrderIndex) : -1);
                return;
            }
            scenario->SetStepState(step, SCENARIO_STEP_DONE);
            scenario->CompleteStep(step);
            TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: scenario step {} (id {}) completed", stepIndex, step->ID);
        }

        void SetData(uint32 type, uint32 data) override
        {
            if (type == DATA_STEP && data == STEP_SPEAK && !_sceneStarted)
            {
                // Gossip 'What is this place?': stage 1 completes at once, the meeting conversation starts and the escort walks.
                _sceneStarted = true;
                Complete(STEP_SPEAK);
                if (Player* player = AnyPlayer())
                    Conversation::CreateConversation(CONVO_MEETING, player, *player, player->GetGUID(), nullptr, true);
                _walkIndex = 0;
                _walking = true;
                _events.ScheduleEvent(EVENT_WALK_TICK, 1s);
            }
            else if (type == DATA_STEP && data == DATA_HOSTILE_DIED)
            {
                if (_stage == 3)
                {
                    ++_stage3Kills;   // retail: combat between arrival and the open portal (no step of its own)
                }
                else if (_stage == 4 && ++_stage4Kills >= REPEL_KILLS)
                {
                    _stage = 5;
                    Complete(STEP_REPEL);
                    if (Creature* u = instance->GetCreature(_umbric))
                        u->SummonGameObject(GO_VOID_RIFT, Portal2Pos.x, Portal2Pos.y, GroundZ(Portal2Pos.x, Portal2Pos.y) + 0.2f,
                            0.0f, QuaternionData::fromEulerAnglesZYX(0.0f, 0.0f, 0.0f), 0s);
                    TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: stage 4 repelled ({} kills), void portal 2 open", _stage4Kills);
                }
            }
            else if (type == DATA_STEP && data == 100)
            {
                _meetingDone = true;   // the meeting conversation ended
                TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: meeting conversation ended (atCube {})", _atCube);
                TryStage3();
            }
        }

        ObjectGuid GetGuidData(uint32 index) const override
        {
            return index == 0 ? _alleria : index == 1 ? _umbric : _durzaan;
        }

        Player* AnyPlayer() const
        {
            for (auto const& ref : instance->GetPlayers())
                if (Player* p = ref.GetSource())
                    return p;
            return nullptr;
        }

        void MoveNpc(ObjectGuid guid, Pt p, uint32 id)
        {
            if (Creature* c = instance->GetCreature(guid))
            {
                c->SetWalk(true);
                c->GetMotionMaster()->MovePoint(id, p.x, p.y, GroundZ(p.x, p.y) + 0.3f);
            }
        }

        void Update(uint32 diff) override
        {
            InstanceScript::Update(diff);
            _events.Update(diff);
            while (uint32 id = _events.ExecuteEvent())
            {
                switch (id)
                {
                    case EVENT_ALLERIA_TO_UMBRIC:
                        MoveNpc(_alleria, { 1366.0f, 2896.0f }, 100);   // retail: Alleria walks to Umbric (no voice line here)
                        break;
                    case EVENT_APPROACH_TALK:
                        // 143640 'There, up ahead' - only if the player has not already taken the gossip (the meeting supersedes it)
                        if (!_sceneStarted)
                            if (Player* player = AnyPlayer())
                                Conversation::CreateConversation(CONVO_APPROACH, player, *player, player->GetGUID(), nullptr, true);
                        break;
                    case EVENT_ASSIST_TICK:
                        AlleriaAssist();
                        _events.ScheduleEvent(EVENT_ASSIST_TICK, 2s);
                        break;
                    case EVENT_WALK_TICK:
                        WalkTick();
                        if (_walking)
                            _events.ScheduleEvent(EVENT_WALK_TICK, 1s);
                        break;
                }
            }
        }

        // Umbric leads; each leg starts when the player is close to Umbric (so the escort waits for the player).
        void WalkTick()
        {
            Creature* umbric = instance->GetCreature(_umbric);
            Player* player = AnyPlayer();
            if (!umbric || !player)
                return;

            if (_legStarted)
            {
                Pt t = WalkPath[_walkIndex];
                if (umbric->GetExactDist2d(t.x, t.y) > 2.5f)
                    return;
                _legStarted = false;
                TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: escort reached path point {}", _walkIndex);
                ++_walkIndex;
                if (_walkIndex >= WALK_COUNT)
                {
                    _walking = false;
                    _atCube = true;
                    if (!_cube)
                        if (GameObject* cube = umbric->SummonGameObject(GO_CUBE, CubePos.x, CubePos.y, GroundZ(CubePos.x, CubePos.y) + 0.5f,
                            0.0f, QuaternionData::fromEulerAnglesZYX(0.0f, 0.0f, 0.0f), 0s))
                            _cube = cube->GetGUID();
                    TryStage3();
                    return;
                }
            }

            if (umbric->GetExactDist(player) < 22.0f)
            {
                _legStarted = true;
                MoveNpc(_umbric, WalkPath[_walkIndex], _walkIndex);
                MoveNpc(_alleria, WalkPath[_walkIndex], _walkIndex);
            }
        }

        // Stage 2 ends when the escort is at the cube AND the 'Look out!' conversation has ended: the cube explodes, stage 3 begins.
        void TryStage3()
        {
            if (!_atCube || !_meetingDone || _stage3)
                return;
            _stage3 = true;
            Creature* umbric = instance->GetCreature(_umbric);
            if (!umbric)
                return;
            if (GameObject* cube = instance->GetGameObject(_cube))
                cube->DespawnOrUnsummon();   // TODO void-wave visual from the cube (spell visual not identified yet)
            Complete(STEP_WALK);

            // Stage 3 (3490 'Revelations'): the portal is already open, 3 Netherguard hostiles between the player and it.
            umbric->SummonGameObject(GO_VOID_RIFT, PortalPos.x, PortalPos.y, GroundZ(PortalPos.x, PortalPos.y) + 0.2f,
                0.0f, QuaternionData::fromEulerAnglesZYX(0.0f, 0.0f, 0.0f), 0s);
            if (Creature* durzaan = SummonNpc(NPC_DURZAAN, PortalPos.x + 6.0f, PortalPos.y + 6.0f, 3.9f))
                _durzaan = durzaan->GetGUID();
            _stage = 3;
            for (uint32 i = 0; i < 3; ++i)
                if (Creature* h = SummonNpc(i < 2 ? NPC_TRANSMOGRIFIER : NPC_PHASEBLADE, Hostiles[i].x, Hostiles[i].y, 0.5f))
                    h->SetFaction(FACTION_HOSTILE);
            if (Player* player = AnyPlayer())
                Conversation::CreateConversation(CONVO_DURZAAN, player, *player, player->GetGUID(), nullptr, true);
            TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: stage 3 started (cube exploded, portal open, durzaan conversation)");
        }

        void UsePortal(Player* player)
        {
            if (_stage == 3)
            {
                Complete(STEP_PORTAL_1);
                _stage = 4;
                _stage4Kills = 0;
                float z = GroundZ(Portal1Dest.x, Portal1Dest.y) + 0.5f;
                Teleport(player, Portal1Dest, z);
                if (Creature* d = instance->GetCreature(_durzaan))
                    d->DespawnOrUnsummon();
                // Stage 4 'The Void' (3662): Netherguard waves between the arrival and the goal (Zygor: kill enemies, avoid dark orbs).
                for (uint32 i = 0; i < REPEL_KILLS; ++i)
                    if (Creature* h = SummonNpc(i % 2 ? NPC_ADEPT : NPC_TRANSMOGRIFIER, RepelWave[i].x, RepelWave[i].y, 3.9f))
                        h->SetFaction(FACTION_HOSTILE);
            }
            else if (_stage == 5)
            {
                Complete(STEP_PORTAL_2);
                _stage = 6;
                Teleport(player, Portal2Dest, GroundZ(Portal2Dest.x, Portal2Dest.y) + 0.5f);
            }
        }

        void Teleport(Player* player, Pt dest, float z)
        {
            player->NearTeleportTo(dest.x, dest.y, z, 0.0f);
            for (ObjectGuid g : { _umbric, _alleria })
                if (Creature* c = instance->GetCreature(g))
                    c->NearTeleportTo(dest.x + 3.0f, dest.y + (g == _umbric ? 2.0f : -2.0f), z, 0.0f);
        }

        // Alleria fights alongside: the nearest living hostile Netherguard within 30 yd.
        void AlleriaAssist()
        {
            Creature* alleria = instance->GetCreature(_alleria);
            if (!alleria || alleria->IsInCombat() || (_stage != 3 && _stage != 4))
                return;
            for (uint32 entry : { NPC_TRANSMOGRIFIER, NPC_PHASEBLADE, NPC_ADEPT })
                if (Creature* t = alleria->FindNearestCreature(entry, 30.0f, true))
                {
                    alleria->SetFaction(FACTION_ALLERIA_FIGHT);
                    alleria->AI()->AttackStart(t);
                    return;
                }
        }

    private:
        EventMap _events;
        ObjectGuid _umbric, _alleria, _durzaan, _cube;
        bool _sceneStarted = false, _walking = false, _legStarted = false, _meetingDone = false, _atCube = false, _stage3 = false;
        uint32 _walkIndex = 0, _stage = 0, _stage3Kills = 0, _stage4Kills = 0;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_telogrus_rift_InstanceMapScript(map);
    }
};

// Conversations: speakers are attached by actor index (0 Alleria, 1 Umbric, 2 Durzaan) from the instance.
template<bool NotifyEnd>
class conversation_telogrus : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    void OnCreate(Unit* creator) override
    {
        InstanceScript* instance = creator->GetInstanceScript();
        if (!instance)
            return;
        for (uint32 idx = 0; idx < 3; ++idx)
        {
            ObjectGuid guid = instance->GetGuidData(idx);
            if (!guid.IsEmpty())
                conversation->AddActor(905290 + idx, idx, guid);
        }
        // CreateConversation(..., autoStart = true) starts it after OnCreate
    }

    void OnStart() override
    {
        if (!NotifyEnd)
            return;
        conversation->m_Events.AddEvent([conversation = conversation]()
        {
            Player* player = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner());
            if (player && player->GetInstanceScript())
                player->GetInstanceScript()->SetData(DATA_STEP, 100);
        }, conversation->GetLastLineEndTime(conversation->GetPrivateObjectOwnerLocale()));
    }
};
using conversation_telogrus_meeting = conversation_telogrus<true>;
using conversation_telogrus_durzaan = conversation_telogrus<false>;
using conversation_telogrus_approach = conversation_telogrus<false>;

struct npc_telogrus_umbric : public ScriptedAI
{
    npc_telogrus_umbric(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 /*gossipListId*/) override
    {
        CloseGossipMenuFor(player);
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_STEP, STEP_SPEAK);
        return true;
    }
};

struct npc_telogrus_alleria : public ScriptedAI
{
    npc_telogrus_alleria(Creature* creature) : ScriptedAI(creature) { }
};

struct npc_telogrus_netherguard : public ScriptedAI
{
    npc_telogrus_netherguard(Creature* creature) : ScriptedAI(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (urand(0, 2) == 0)
            Talk(0);   // creature_text: 130987 'The Dark Ones demand your end.' / 130997 'I serve the end of all things.'
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_STEP, DATA_HOSTILE_DIED);
    }
};

struct go_telogrus_void_rift : public GameObjectAI
{
    go_telogrus_void_rift(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        if (auto* script = dynamic_cast<instance_telogrus_rift::instance_telogrus_rift_InstanceMapScript*>(player->GetInstanceScript()))
        {
            me->DespawnOrUnsummon();
            script->UsePortal(player);
        }
        return true;
    }
};

// Test hook for slices without a client: `.telogrus enter <player>` casts the spellclick spell (250798) on a player.
class telogrus_commandscript : public CommandScript
{
public:
    telogrus_commandscript() : CommandScript("telogrus_commandscript") { }

    std::span<Trinity::ChatCommands::ChatCommandBuilder const> GetCommands() const override
    {
        using namespace Trinity::ChatCommands;
        static ChatCommandTable sub =
        {
            { "enter", HandleEnter, rbac::RBAC_PERM_COMMAND_GM, Console::Yes },
            { "speak", HandleSpeak, rbac::RBAC_PERM_COMMAND_GM, Console::Yes },
            { "use", HandleUse, rbac::RBAC_PERM_COMMAND_GM, Console::Yes },
        };
        static ChatCommandTable table = { { "telogrus", sub } };
        return table;
    }

    // Same effect as choosing 'What is this place?' on Umbric.
    static bool HandleSpeak(ChatHandler* handler, std::string const& name)
    {
        Player* player = ObjectAccessor::FindPlayerByName(name);
        if (!player || !player->GetInstanceScript())
            return false;
        player->GetInstanceScript()->SetData(DATA_STEP, STEP_SPEAK);
        handler->SendSysMessage("speak ok");
        return true;
    }

    // Same effect as clicking the nearest Void Rift.
    static bool HandleUse(ChatHandler* handler, std::string const& name)
    {
        Player* player = ObjectAccessor::FindPlayerByName(name);
        if (!player)
            return false;
        GameObject* go = player->FindNearestGameObject(GO_VOID_RIFT, 200.0f);
        if (!go || !go->AI())
        {
            handler->SendSysMessage("no void rift near");
            return false;
        }
        go->AI()->OnGossipHello(player);
        handler->SendSysMessage("use ok");
        return true;
    }

    static bool HandleEnter(ChatHandler* handler, std::string const& name)
    {
        Player* player = ObjectAccessor::FindPlayerByName(name);
        if (!player)
        {
            handler->SendSysMessage("player not online");
            return false;
        }
        SpellCastResult r = player->CastSpell(player, 250798, true);
        handler->PSendSysMessage("cast 250798 on %s -> SpellCastResult %u", player->GetName().c_str(), uint32(r));
        return true;
    }
};
}

void AddSC_instance_telogrus_rift()
{
    using namespace TelogrusRift;
    new instance_telogrus_rift();
    new telogrus_commandscript();
    RegisterConversationAI(conversation_telogrus_meeting);
    RegisterConversationAI(conversation_telogrus_durzaan);
    RegisterConversationAI(conversation_telogrus_approach);
    RegisterCreatureAI(npc_telogrus_umbric);
    RegisterCreatureAI(npc_telogrus_alleria);
    RegisterCreatureAI(npc_telogrus_netherguard);
    RegisterGameObjectAI(go_telogrus_void_rift);
}
