/*
 * Telogrus Rift (Void Elf allied race unlock scenario) - map 1622, scenario 1410, LFGDungeons 1616.
 * Item 529. Steps (ScenarioStep OrderIndex): 0 Speak with Umbric, 1 Walk with Umbric and Alleria,
 * 2 Use the void portal, 3..9 not built yet (see docs/evidence/telogrus529/NOTES.md).
 * Positions: Zygor 'Void Elf Scenario' (UiMap 972) converted with tools/guide-compiler uimap_world; Z comes from the terrain grid.
 */

#include "Chat.h"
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
    NPC_ALLERIA         = 126602,   // guess among 126302/126321/126602/127619 (see NOTES)
    GO_VOID_RIFT        = 415210,

    DATA_STEP           = 0,

    // Scenario steps (OrderIndex)
    STEP_SPEAK          = 0,
    STEP_WALK           = 1,
    STEP_PORTAL_1       = 2,

    // creature_text groups
    UMBRIC_TEXT_ALLERIA_HONOR   = 0,    // BroadcastText 143642
    UMBRIC_TEXT_ARGUS           = 1,    // 143643
    UMBRIC_TEXT_INDEED          = 2,    // 143645
    UMBRIC_TEXT_CUBE            = 3,    // 143646
    ALLERIA_TEXT_UP_AHEAD       = 0,
    ALLERIA_TEXT_I_AM           = 1,
    ALLERIA_TEXT_ANOTHER_TIME   = 2,
    ALLERIA_TEXT_CAREFUL        = 3,

    EVENT_ARRIVAL_TALK = 1,
    EVENT_SCENE_1, EVENT_SCENE_2, EVENT_SCENE_3, EVENT_SCENE_4, EVENT_SCENE_5, EVENT_SCENE_6,
    EVENT_WALK_TICK,
};

struct Pt { float x, y; };
// Zygor path points after 'Speak with Umbric' (47.83,73.88), then the portal.
static constexpr Pt WalkPath[] = { { 1373.012f, 2850.792f }, { 1349.872f, 2843.672f }, { 1331.627f, 2856.577f }, { 1357.585f, 2838.332f } };
static constexpr uint32 WALK_COUNT = 4;
static constexpr Pt PortalPos = { 1387.252f, 2864.587f };
static constexpr Pt Portal1Dest = { 1576.970f, 3035.245f };   // 'Follow the path' 41.30,60.12 after the first void portal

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

            if (!_umbric)
            {
                if (Creature* umbric = SummonNpc(NPC_UMBRIC, 1372.864f, 2889.952f, 1.5708f))
                    _umbric = umbric->GetGUID();
                if (Creature* alleria = SummonNpc(NPC_ALLERIA, 1368.0f, 2914.0f, 4.712f))
                    _alleria = alleria->GetGUID();
                _events.ScheduleEvent(EVENT_ARRIVAL_TALK, 3s);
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
                _sceneStarted = true;
                Complete(STEP_SPEAK);
                Say(_alleria, ALLERIA_TEXT_I_AM);
                _events.ScheduleEvent(EVENT_SCENE_1, 3s);
                _events.ScheduleEvent(EVENT_SCENE_2, 9s);
                _events.ScheduleEvent(EVENT_SCENE_3, 15s);
                _events.ScheduleEvent(EVENT_SCENE_4, 22s);
                _events.ScheduleEvent(EVENT_SCENE_5, 29s);
                _events.ScheduleEvent(EVENT_SCENE_6, 35s);
                _walkIndex = 0;
                _walking = true;
                _events.ScheduleEvent(EVENT_WALK_TICK, 1s);
            }
        }

        void Say(ObjectGuid guid, uint8 group)
        {
            if (Creature* c = instance->GetCreature(guid))
                if (c->IsAIEnabled())
                    c->AI()->Talk(group);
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
                    case EVENT_ARRIVAL_TALK:
                        Say(_alleria, ALLERIA_TEXT_UP_AHEAD);
                        MoveNpc(_alleria, { 1366.0f, 2896.0f }, 100);   // retail: Alleria walks to Umbric
                        break;
                    case EVENT_SCENE_1: Say(_umbric, UMBRIC_TEXT_ALLERIA_HONOR); break;
                    case EVENT_SCENE_2: Say(_umbric, UMBRIC_TEXT_ARGUS); break;
                    case EVENT_SCENE_3: Say(_alleria, ALLERIA_TEXT_ANOTHER_TIME); break;
                    case EVENT_SCENE_4: Say(_umbric, UMBRIC_TEXT_INDEED); break;
                    case EVENT_SCENE_5: Say(_umbric, UMBRIC_TEXT_CUBE); break;
                    case EVENT_SCENE_6: Say(_alleria, ALLERIA_TEXT_CAREFUL); break;
                    case EVENT_WALK_TICK:
                        WalkTick();
                        _events.ScheduleEvent(EVENT_WALK_TICK, 1s);
                        break;
                }
            }
        }

        // Umbric leads; each leg starts when the player is close to Umbric (so the escort waits).
        void WalkTick()
        {
            if (!_walking)
                return;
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
                if (_walkIndex == 3)
                    Complete(STEP_WALK);    // 'Walk with Umbric and Alleria' ends at the third point (Zygor 49.33,76.66)
                if (_walkIndex >= WALK_COUNT)
                {
                    _walking = false;
                    if (Creature* a = instance->GetCreature(_alleria))
                    {
                        GameObject* portal = umbric->SummonGameObject(GO_VOID_RIFT, PortalPos.x, PortalPos.y, GroundZ(PortalPos.x, PortalPos.y) + 0.2f,
                            0.0f, QuaternionData::fromEulerAnglesZYX(0.0f, 0.0f, 0.0f), 0s);
                        TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: void portal 1 {} (alleria {})", portal ? "spawned" : "FAILED", a->GetEntry());
                    }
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

        void UsePortal1(Player* player)
        {
            Complete(STEP_PORTAL_1);
            float z = GroundZ(Portal1Dest.x, Portal1Dest.y) + 0.5f;
            player->NearTeleportTo(Portal1Dest.x, Portal1Dest.y, z, 0.0f);
            for (ObjectGuid g : { _umbric, _alleria })
                if (Creature* c = instance->GetCreature(g))
                    c->NearTeleportTo(Portal1Dest.x + 3.0f, Portal1Dest.y + (g == _umbric ? 2.0f : -2.0f), z, 0.0f);
        }

    private:
        EventMap _events;
        ObjectGuid _umbric, _alleria;
        bool _sceneStarted = false, _walking = false, _legStarted = false;
        uint32 _walkIndex = 0;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_telogrus_rift_InstanceMapScript(map);
    }
};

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

struct go_telogrus_void_rift : public GameObjectAI
{
    go_telogrus_void_rift(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        if (auto* script = dynamic_cast<instance_telogrus_rift::instance_telogrus_rift_InstanceMapScript*>(player->GetInstanceScript()))
        {
            me->DespawnOrUnsummon();
            script->UsePortal1(player);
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
    RegisterCreatureAI(npc_telogrus_umbric);
    RegisterCreatureAI(npc_telogrus_alleria);
    RegisterGameObjectAI(go_telogrus_void_rift);
}
