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
#include "GameTime.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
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
    NPC_ADEPT           = 126492,   // Netherguard Adept
    NPC_DARK_MANIFEST   = 126559,
    NPC_NHRGHESH        = 126589,
    GO_VOID_RIFT        = 415210,   // 'Void Rift' goober: the void portals
    GO_FORGE            = 415220,   // stand-in for the Voidforge (no 'Voidforge' gameobject template exists)
    GO_EXIT             = 415223,   // stand-in for 'Rift to Stormwind' 279607 (spell caster type) - leaves for Stormwind
    NPC_PUZZLE_BOX      = 126354,   // the cube of the stage-2 scene (video: box on a pedestal)
    NPC_VOID_MAGE       = 126630,   // two of them channel a void beam into the Puzzle Box
    NPC_VOID_RIFT       = 127018,   // 'Void Rift' creature: every portal (spellclick -> SPELL_TELEPORT)
    SPELL_TELEPORT      = 1325707,  // fork-owned hotfix spell 'Teleport', 1.5 s cast (hotfixes migration); the script teleports on hit
    SPELL_VOID_BEAM     = 259307,   // 'Alleria Rift Beam': infinite dummy aura carrying the beam visual 72950

    CONVO_APPROACH      = 905291,
    CONVO_MEETING       = 905292,
    CONVO_DURZAAN       = 905293,
    CONVO_STAGE5        = 905294,   // 14253 chain: 141059 D, 141060 A, 142688 A
    CONVO_STAGE6        = 905295,   // 14255 chain: 141061 A, 141062 D
    CONVO_STAGE7        = 905296,   // 15162: 142659 D
    CONVO_STAGE8        = 905297,   // 15164: 142660 D, 142689 A
    CONVO_STAGE9        = 905298,   // 15166: 142666 D, 141065 A
    CONVO_FORGE2        = 905299,   // 15168: 142667 D, 142668 D, 141063 A, 142670 D
    CONVO_BOSS_START    = 905300,   // 15172: 142691 D, 142692 A
    CONVO_BOSS_LOW      = 905301,   // 15174: 142696 D, 142697 A
    CONVO_LANDING1      = 905310,   // 15160: 142674 D, 142686 A (portal 1 landing, item 564)
    CONVO_LANDING3      = 905311,   // 15165: 142689 A 'There! Durzaan is using those forges' (portal 3 landing, item 564)
    CONVO_ENDING        = 905303,   // 15177 chain: Umbric/Alleria pledge 141066 .. 143614

    DATA_STEP           = 0,
    DATA_HOSTILE_DIED   = 200,      // data = creature entry
    DATA_HOSTILE_ENGAGED = 210,     // data = creature entry
    DATA_MEETING_DONE   = 100,
    DATA_DURZAAN_DONE   = 101,      // CONVO_DURZAAN (stage 3) ended: portal 1 may be used (item 564)

    // Scenario steps (OrderIndex)
    STEP_SPEAK          = 0,
    STEP_WALK           = 1,
    STEP_PORTAL_1       = 2,
    STEP_REPEL          = 3,
    STEP_PORTAL_2       = 4,
    STEP_CLOSE_RIFT     = 5,
    STEP_NHRGHESH       = 6,
    STEP_PORTAL_3       = 7,
    STEP_FORGES         = 8,
    STEP_DURZAAN        = 9,

    // Criteria assets (GameEvent ids of the type-92 criteria): 59981 void repelled (tree 60700, 30 units), 60000 rift sealed (60719, 12), 60002 Nhr'ghesh (60721),
    // 60173 voidforges (60802, 3), 59982 Nether-Walker defeated (60702)
    EVT_REPEL           = 59981,
    EVT_RIFT            = 60000,
    EVT_NHRGHESH        = 60002,
    EVT_FORGE           = 60173,
    EVT_DURZAAN         = 59982,
    EVT_SPEAK           = 60172,    // step 0 criteria 37328
    EVT_WALK            = 59980,    // step 1 criteria 37282
    EVT_PORTAL_1        = 60584,    // step 2 criteria 38503
    EVT_PORTAL_2        = 60587,    // step 4 criteria 38971
    EVT_PORTAL_3        = 60588,    // step 7 criteria 38972

    FACTION_HOSTILE     = 14,
    FACTION_ALLERIA_FIGHT = 1733,   // friendly-to-player faction of the questgiver Alleria 126321 (engages hostiles)
    REPEL_KILLS         = 6,        // x5 events = the 30 units of tree 60700
    RIFT_KILLS          = 12,       // tree 60719

    EVENT_WALK_TICK     = 1,
    EVENT_ALLERIA_TO_UMBRIC,
    EVENT_APPROACH_TALK,
    EVENT_ASSIST_TICK,
    EVENT_OVER_HERE,
    EVENT_RIFT_WAVE,
    EVENT_CUBE_BEAM,
    EVENT_CUBE_DONE,
    EVENT_LANDING_LINE,
    EVENT_RESUME,
};

static constexpr float ENTRY_Z = 58.2f;   // item 564: measured with .gps at the entry
static constexpr float STORMWIND_EXIT_Z = 73.97f;   // item 564: measured with .gps
struct Pt { float x, y; };
// Zygor path points of 'Walk with Umbric and Alleria' (p1..p3; p3 is the cube / goal).
static constexpr Pt WalkPath[] = { { 1373.012f, 2850.792f }, { 1349.872f, 2843.672f }, { 1331.627f, 2856.577f } };
static constexpr uint32 WALK_COUNT = 3;
static constexpr float AlleriaOffset = 2.5f;      // item 553 fix 5: side by side, Alleria to Umbric's left
static constexpr Pt CubePos = { 1328.0f, 2860.0f };
static constexpr Pt Portal1Pos = { 1387.252f, 2864.587f };      // Zygor 48.97,72.91 (already open at stage 3)
static constexpr Pt Portal1Dest = { 1530.520f, 2981.640f };     // item 553 fix 13 (z 16.4996, o 0.778456 in Teleport)
static constexpr float Portal1DestZ = 16.4996f, Portal1DestO = 0.778456f;
static constexpr Pt Portal2Pos = { 1738.060f, 3123.800f };      // 37.32,49.26
static constexpr Pt Portal2Dest = { 1824.4f, 3291.3f };         // item 564 (video 2): retail landing 29.79,43.44
static constexpr Pt Portal3Pos = { 1900.633f, 3311.367f };      // 28.89,38.30
static constexpr Pt Portal3Dest = { 2044.5f, 3337.6f };         // item 564 (video 2): retail landing 27.71,28.60
static constexpr Pt Forges[] = { { 2056.235f, 3308.920f }, { 2146.867f, 3320.267f }, { 2105.927f, 3370.997f } };
static constexpr Pt DurzaanPos = { 2111.415f, 3333.395f };
static constexpr Pt ExitPos = { 2105.333f, 3332.282f };
static constexpr Pt RepelWave[] = { { 1596.0f, 3046.0f }, { 1610.0f, 3056.0f }, { 1624.0f, 3064.0f }, { 1636.0f, 3052.0f }, { 1650.0f, 3072.0f }, { 1662.0f, 3082.0f } };
static constexpr Pt Hostiles[] = { { 1360.0f, 2842.0f }, { 1366.0f, 2848.0f }, { 1356.0f, 2850.0f } };
static constexpr Position StormwindExit = { -8178.5f, 791.3f, STORMWIND_EXIT_Z, 0.7826f };   // item 564 (video 2): retail landing, facing Aysa 126332 (-8151.03, 818.554)
static constexpr Pt EntryPos = { 1385.3f, 2859.2f };   // item 564 (video 2): retail arrival; sql lfg_dungeon_template 1616 + graveyard 90555 carry the same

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
            TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: player {} entered map {} instance {} difficulty {} scenario {} (t={} ms)",
                player->GetName(), instance->GetId(), instance->GetInstanceId(), uint32(instance->GetDifficultyID()),
                instance->ToInstanceMap()->GetInstanceScenario() ? "yes" : "NO", GameTime::GetGameTimeMS());

            if (_umbric.IsEmpty())
            {
                if (Creature* umbric = SummonNpc(NPC_UMBRIC, 1372.864f, 2889.952f, 1.5708f))
                    _umbric = umbric->GetGUID();
                // item 553 fix 2: Alleria arrives beside the player (2 yd to his left) and walks to Umbric's east side
                float const side = player->GetOrientation() + float(M_PI) / 2.0f;
                if (Creature* alleria = SummonNpc(NPC_ALLERIA, player->GetPositionX() + 2.0f * std::cos(side), player->GetPositionY() + 2.0f * std::sin(side), player->GetOrientation()))
                    _alleria = alleria->GetGUID();
                _events.ScheduleEvent(EVENT_ALLERIA_TO_UMBRIC, 3s);
                _events.ScheduleEvent(EVENT_APPROACH_TALK, 8s);   // item 564: 143640 plays on arrival (video 2: 8 s after entry)
                _events.ScheduleEvent(EVENT_ASSIST_TICK, 5s);
            }
            else
            {
                Creature* u = instance->GetCreature(_umbric);
                InstanceScenario* sc = GetScenario();
                ScenarioStepEntry const* st = sc ? sc->GetStep() : nullptr;
                TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: RE-ENTRY same script state (instance {}), umbric {} alleria {} scenario step {} script stage {}",
                    instance->GetInstanceId(), u ? "present" : "GONE", instance->GetCreature(_alleria) ? "present" : "GONE", st ? int32(st->OrderIndex) : -1, _stage);
                // item 555 bug 8: the player always lands at the entry point; Umbric/Alleria and the step's NPCs stay where the scenario left them
                if (_stage >= STEP_REPEL || _finished || (!u && _stage >= STEP_PORTAL_1))
                {
                    _rebuild = !u;
                    if (!u)
                    {
                    // Umbric/Alleria are summons: rebuild them beside the player, then the step content once the player is in the map
                    float const side = player->GetOrientation() + float(M_PI) / 2.0f;
                    if (Creature* umbric = SummonNpc(NPC_UMBRIC, player->GetPositionX() + 3.0f, player->GetPositionY() + 2.0f, 0.0f))
                        _umbric = umbric->GetGUID();
                    if (Creature* alleria = SummonNpc(NPC_ALLERIA, player->GetPositionX() + 2.0f * std::cos(side), player->GetPositionY() + 2.0f * std::sin(side), player->GetOrientation()))
                        _alleria = alleria->GetGUID();
                    }
                    _events.ScheduleEvent(EVENT_RESUME, 1500ms);
                }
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

        // Hostile Netherguard etc.: faction 14 (template faction is 35); health scaled to the player so a solo character can finish the scenario.
        Creature* SummonHostile(uint32 entry, float x, float y, float healthFactor)
        {
            Creature* c = SummonNpc(entry, x, y, 0.5f);
            if (!c)
                return nullptr;
            c->SetFaction(FACTION_HOSTILE);
            (void)healthFactor;   // retail scaling via creature_template_difficulty 12 (ContentTuning 293): no hand-tuned HP
            return c;
        }

        InstanceScenario* GetScenario() const { return instance->ToInstanceMap()->GetInstanceScenario(); }

        // Criteria-driven step: the real server path (CriteriaHandler -> Scenario::CompletedCriteriaTree) should already have advanced the step after Feed();
        // if it did not, that is logged as an error (the run-4/5 force-complete fallback was removed in run 7).
        bool CompleteFed(uint32 stepIndex)
        {
            InstanceScenario* scenario = GetScenario();
            if (!scenario)
                return false;
            ScenarioStepEntry const* step = scenario->GetStep();
            if (!step || step->OrderIndex != stepIndex)
            {
                TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: step {} COMPLETED BY CRITERIA (current step now {})", stepIndex, step ? int32(step->OrderIndex) : -1);
                return true;
            }
            // no force-complete: CriteriaHandler::IsCompletedCriteria now handles the game-event criteria (item 529 run 7), so a miss is a data/feed bug worth seeing
            TC_LOG_ERROR("scripts.telogrus", "instance_telogrus_rift: step {} NOT completed by criteria (feed incomplete?)", stepIndex);
            return false;
        }

        // Progress objectives are fed through the type-92 (AnyoneTriggerGameEventScenario) criteria; the scenario completes the step itself.
        void Feed(uint32 gameEvent, uint32 times)
        {
            InstanceScenario* scenario = GetScenario();
            Player* player = AnyPlayer();
            if (!scenario || !player)
                return;
            for (uint32 i = 0; i < times; ++i)
                scenario->UpdateCriteria(CriteriaType::AnyoneTriggerGameEventScenario, gameEvent, 0, 0, nullptr, player);
            ScenarioStepEntry const* step = scenario->GetStep();
            TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: fed event {} x{}, current step now {}", gameEvent, times, step ? int32(step->OrderIndex) : -1);
        }

        void Convo(uint32 id)
        {
            if (Player* player = AnyPlayer())
            {
                TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: conversation {} started for {} at {:.1f},{:.1f},{:.1f} (t={} ms)", id, player->GetName(), player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), GameTime::GetGameTimeMS());
                Conversation::CreateConversation(id, player, *player, player->GetGUID(), nullptr, true);
            }
        }

        void SetData(uint32 type, uint32 data) override
        {
            if (type == DATA_STEP && data == STEP_SPEAK && !_sceneStarted)
            {
                // Gossip 'What is this place?': stage 1 completes at once, the meeting conversation starts and the escort walks.
                _sceneStarted = true;
                SpawnCube();
                Feed(EVT_SPEAK, 1);
                CompleteFed(STEP_SPEAK);
                Convo(CONVO_MEETING);
                _walkIndex = 0;
                _walking = true;
                _events.ScheduleEvent(EVENT_WALK_TICK, 1s);
            }
            else if (type == DATA_STEP && data == DATA_DURZAAN_DONE)
            {
                _durzaanTalkDone = true;
                TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: stage 3 conversation ended, portal 1 usable");
            }
            else if (type == DATA_STEP && data == DATA_MEETING_DONE)
            {
                _meetingDone = true;   // the meeting conversation ended
                TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: meeting conversation ended (atCube {})", _atCube);
                TryStage3();
            }
            else if (type == DATA_HOSTILE_ENGAGED)
            {
                if (data == NPC_DURZAAN && _stage == STEP_DURZAAN)
                    Convo(CONVO_BOSS_START);
            }
            else if (type == DATA_HOSTILE_DIED)
                HostileDied(data);
        }

        // item 553 fix 3: Puzzle Box creature with a Void Mage on each side; the mages beam into it once Umbric points at it.
        void SpawnCube()
        {
            if (Creature* box = SummonNpc(NPC_PUZZLE_BOX, CubePos.x, CubePos.y, 0.0f))
                _cube = box->GetGUID();
            for (int i = 0; i < 2; ++i)
            {
                float const sgn = i ? -1.0f : 1.0f;
                float const x = CubePos.x + sgn * 3.0f * 0.69f, y = CubePos.y + sgn * 3.0f * 0.73f;
                float const o = std::atan2(CubePos.y - y, CubePos.x - x);
                if (Creature* mage = SummonNpc(NPC_VOID_MAGE, x, y, o))
                    _mages[i] = mage->GetGUID();
            }
        }

        void StartCubeBeams()
        {
            Creature* box = instance->GetCreature(_cube);
            if (!box)
                return;
            if (Creature* umbric = instance->GetCreature(_umbric))
            {
                umbric->SetFacingToObject(box);
                umbric->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
            }
            for (ObjectGuid g : _mages)
                if (Creature* mage = instance->GetCreature(g))
                {
                    mage->SetFacingToObject(box);
                    SpellCastResult const res = mage->CastSpell(box, SPELL_VOID_BEAM, false);   // not triggered: a triggered channel shows no beam on the client
                    TC_LOG_DEBUG("scripts.telogrus", "instance_telogrus_rift: mage {} cast {} on box -> result {} channeling {}", mage->GetGUID().ToString(), uint32(SPELL_VOID_BEAM), uint32(res),
                        mage->GetCurrentSpell(CURRENT_CHANNELED_SPELL) ? 1 : 0);
                }
            TC_LOG_DEBUG("scripts.telogrus", "instance_telogrus_rift: cube beams started (spell {})", uint32(SPELL_VOID_BEAM));
        }

        void HostileDied(uint32 entry)
        {
            switch (_stage)
            {
                case STEP_PORTAL_1:   // stage 3 combat (no progress objective)
                    break;
                case STEP_REPEL:
                    if (entry == NPC_TRANSMOGRIFIER || entry == NPC_ADEPT || entry == NPC_PHASEBLADE)
                    {
                        Feed(EVT_REPEL, 5);
                        if (++_kills >= REPEL_KILLS && CompleteFed(STEP_REPEL))
                        {
                            _stage = STEP_PORTAL_2;
                            SpawnPortal(Portal2Pos);
                            Convo(CONVO_STAGE5);
                            TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: stage 4 repelled ({} kills), void portal 2 open", _kills);
                        }
                    }
                    break;
                case STEP_CLOSE_RIFT:
                    if (entry == NPC_DARK_MANIFEST)
                    {
                        Feed(EVT_RIFT, 1);
                        --_alive;
                        if (++_kills >= RIFT_KILLS && CompleteFed(STEP_CLOSE_RIFT))
                        {
                            _stage = STEP_NHRGHESH;
                            _events.CancelEvent(EVENT_RIFT_WAVE);
                            Convo(CONVO_STAGE7);
                            SummonHostile(NPC_NHRGHESH, Portal2Dest.x + 14.0f, Portal2Dest.y, 2.5f);
                            TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: rift sealed, Nhr'ghesh summoned");
                        }
                    }
                    break;
                case STEP_NHRGHESH:
                    if (entry == NPC_NHRGHESH)
                    {
                        Feed(EVT_NHRGHESH, 1);
                        if (!CompleteFed(STEP_NHRGHESH))
                            break;
                        _stage = STEP_PORTAL_3;
                        SpawnPortal(Portal3Pos);
                        Convo(CONVO_STAGE8);
                    }
                    break;
                case STEP_DURZAAN:
                    if (entry == NPC_DURZAAN)
                        Finish();
                    break;
                default:
                    break;
            }
        }

        // item 553 fix 11: the portal is the creature 127018 'Void Rift' (spellclick -> 'Teleport' cast -> UseObject)
        void SpawnPortal(Pt p)
        {
            SummonNpc(NPC_VOID_RIFT, p.x, p.y, 0.0f);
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
                        MoveNpc(_alleria, { 1372.864f + AlleriaOffset, 2889.952f }, 100);   // Alleria walks to Umbric's east (left, he faces south on the walk) side
                        break;
                    case EVENT_APPROACH_TALK:
                        // 143640 'There, up ahead' - only if the player has not already taken the gossip (the meeting supersedes it)
                        if (!_sceneStarted)
                            Convo(CONVO_APPROACH);
                        break;
                    case EVENT_LANDING_LINE:
                        if (_landingConvo)
                            Convo(_landingConvo);
                        _landingConvo = 0;
                        break;
                    case EVENT_RESUME:
                        ResumeStep();
                        break;
                    case EVENT_ASSIST_TICK:
                        AlleriaAssist();
                        _events.ScheduleEvent(EVENT_ASSIST_TICK, 2s);
                        break;
                    case EVENT_OVER_HERE:
                        if (Creature* a = instance->GetCreature(_alleria))
                            a->AI()->Talk(0);   // creature_text 126602 group 0: 'Over here!' 135513 (sound 87490)
                        break;
                    case EVENT_CUBE_BEAM:
                        StartCubeBeams();
                        break;
                    case EVENT_CUBE_DONE:
                        _beamsDone = true;
                        TryStage3();
                        break;
                    case EVENT_RIFT_WAVE:
                        RiftWave();
                        _events.ScheduleEvent(EVENT_RIFT_WAVE, 6s);
                        break;
                    case EVENT_WALK_TICK:
                        WalkTick();
                        if (_walking)
                            _events.ScheduleEvent(EVENT_WALK_TICK, 1s);
                        break;
                }
            }
        }

        // Stage 6: keep up to 4 Dark Manifestations alive around the rift until 12 died.
        void RiftWave()
        {
            if (_stage != STEP_CLOSE_RIFT)
                return;
            uint32 spawned = _kills + _alive;
            while (_alive < 4 && spawned < RIFT_KILLS)
            {
                float a = frand(0.0f, float(M_PI) * 2.0f);
                if (SummonHostile(NPC_DARK_MANIFEST, Portal2Dest.x + 10.0f * std::cos(a), Portal2Dest.y + 10.0f * std::sin(a), 0.25f))
                {
                    ++_alive;
                    ++spawned;
                }
                else
                    break;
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
                if (Creature* al = instance->GetCreature(_alleria))
                    TC_LOG_DEBUG("scripts.telogrus", "instance_telogrus_rift: escort leg {} umbric {:.1f},{:.1f} alleria {:.1f},{:.1f} apart {:.2f} yd", _walkIndex,
                        umbric->GetPositionX(), umbric->GetPositionY(), al->GetPositionX(), al->GetPositionY(), umbric->GetExactDist2d(al));
                if (umbric->GetExactDist2d(t.x, t.y) > 2.5f)
                    return;
                _legStarted = false;
                TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: escort reached path point {}", _walkIndex);
                ++_walkIndex;
                if (_walkIndex >= WALK_COUNT)
                {
                    _walking = false;
                    _atCube = true;
                    _events.ScheduleEvent(EVENT_CUBE_BEAM, 500ms);
                    _events.ScheduleEvent(EVENT_CUBE_DONE, 8s);   // the mages channel for 8 s, then the box 'opens' (stage 3)
                    TryStage3();
                    return;
                }
            }

            if (umbric->GetExactDist(player) < 22.0f)
            {
                _legStarted = true;
                Pt const t = WalkPath[_walkIndex];
                // item 553 fix 5: Alleria walks parallel, AlleriaOffset to Umbric's left (heading = start -> goal), at his speed
                float const ang = std::atan2(t.y - umbric->GetPositionY(), t.x - umbric->GetPositionX());
                MoveNpc(_umbric, t, _walkIndex);
                Pt const at = { t.x - std::sin(ang) * AlleriaOffset, t.y + std::cos(ang) * AlleriaOffset };
                if (Creature* alleria = instance->GetCreature(_alleria))
                {
                    // same walk speed, trimmed by the path-length ratio (<= 25%) so both arrive together and the gap stays ~2.5 yd after a corner
                    float const ratio = std::clamp(alleria->GetExactDist2d(at.x, at.y) / std::max(umbric->GetExactDist2d(t.x, t.y), 1.0f), 0.8f, 1.25f);
                    alleria->SetSpeedRate(MOVE_WALK, umbric->GetSpeedRate(MOVE_WALK) * ratio);
                }
                MoveNpc(_alleria, at, _walkIndex);
            }
        }

        // Stage 2 ends when the escort is at the cube AND the 'Look out!' conversation has ended: the cube explodes, stage 3 begins.
        void TryStage3()
        {
            if (!_atCube || !_meetingDone || !_beamsDone || _stage3)
                return;
            _stage3 = true;
            Creature* umbric = instance->GetCreature(_umbric);
            if (!umbric)
                return;
            if (Creature* cube = instance->GetCreature(_cube))
                cube->DespawnOrUnsummon();   // TODO void-wave visual from the cube (spell visual not identified yet)
            for (ObjectGuid g : _mages)
                if (Creature* mage = instance->GetCreature(g))
                    mage->DespawnOrUnsummon();
            Feed(EVT_WALK, 1);
            CompleteFed(STEP_WALK);
            _stage = STEP_PORTAL_1;

            // Stage 3 (3490 'Revelations'): the portal is already open, 3 Netherguard hostiles between the player and it.
            SpawnPortal(Portal1Pos);
            // item 553 fix 10: no Durzaan creature here - his lines play as a talking head (conversation_actors idx 2); 126470 spawns in StartBoss
            for (uint32 i = 0; i < 3; ++i)
                SummonHostile(i < 2 ? NPC_TRANSMOGRIFIER : NPC_PHASEBLADE, Hostiles[i].x, Hostiles[i].y, 0.3f);
            _durzaanTalkDone = false;
            Convo(CONVO_DURZAAN);
            _events.ScheduleEvent(EVENT_OVER_HERE, 36s);   // timeline 9:53 ('Over here!') relative to 9:17
            TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: stage 3 started (cube gone, portal open, durzaan talking-head conversation)");
        }

        // The void portal GOs and the forge/exit stand-ins call in here.
        void UseObject(Player* player, Creature* go)
        {
            if (_finished)
            {
                go->DespawnOrUnsummon();
                player->TeleportTo(0, StormwindExit.GetPositionX(), StormwindExit.GetPositionY(), StormwindExit.GetPositionZ(), StormwindExit.GetOrientation());
                return;
            }
            // item 555 bug 14: GM mode drops every scenario criterion (CriteriaHandler), so refuse before anything is consumed
            if (player->IsGameMaster())
            {
                ChatHandler(player->GetSession()).SendSysMessage("Step not complete - is GM mode on? (.gm off and try again)");
                TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: use REFUSED for {} (GM mode), stage {} kept", player->GetName(), _stage);
                return;
            }
            if (_stage == STEP_FORGES)
            {
                Feed(EVT_FORGE, 1);
                go->DespawnOrUnsummon();
                if (++_forges == 1)
                    Convo(CONVO_STAGE9);   // 'The void will transform you' at 1/3 forges (video 2)
                if (_forges == 2)
                    Convo(CONVO_FORGE2);
                if (_forges >= 3)
                {
                    if (!CompleteFed(STEP_FORGES))
                        return;
                    _stage = STEP_DURZAAN;
                    StartBoss();
                }
                return;
            }

            uint32 const stage = _stage;
            if (stage != STEP_PORTAL_1 && stage != STEP_PORTAL_2 && stage != STEP_PORTAL_3)
                return;
            // item 564: retail uses portal 1 only after the stage 3 conversation ended; refuse before any criterion is consumed
            if (stage == STEP_PORTAL_1 && !_durzaanTalkDone)
            {
                ChatHandler(player->GetSession()).SendSysMessage("The portal is not ready - wait for the conversation to finish.");
                TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: portal 1 use REFUSED for {} (stage 3 conversation still running)", player->GetName());
                return;
            }
            Feed(stage == STEP_PORTAL_1 ? EVT_PORTAL_1 : stage == STEP_PORTAL_2 ? EVT_PORTAL_2 : EVT_PORTAL_3, 1);
            if (!CompleteFed(stage))
            {
                ChatHandler(player->GetSession()).SendSysMessage("Step not complete - is GM mode on?");
                return;
            }
            go->DespawnOrUnsummon();
            if (stage == STEP_PORTAL_1)
            {
                _stage = STEP_REPEL;
                _kills = 0;
                Teleport(player, Portal1Dest, Portal1DestZ, Portal1DestO);
                LandingLine(CONVO_LANDING1, 1s);
                // Stage 4 'The Void' (3662): Netherguard waves between the arrival and the goal (Zygor: kill enemies, avoid dark orbs).
                for (uint32 i = 0; i < REPEL_KILLS; ++i)
                    SummonHostile(i % 2 ? NPC_ADEPT : NPC_TRANSMOGRIFIER, RepelWave[i].x, RepelWave[i].y, 0.3f);
            }
            else if (stage == STEP_PORTAL_2)
            {
                _stage = STEP_CLOSE_RIFT;
                _kills = 0;
                _alive = 0;
                Teleport(player, Portal2Dest);
                LandingLine(CONVO_STAGE6, 1s);   // 'This void storm is a conduit...' (item 564: after the landing)
                _events.ScheduleEvent(EVENT_RIFT_WAVE, 2s);
            }
            else
            {
                _stage = STEP_FORGES;
                _forges = 0;
                Teleport(player, Portal3Dest);
                LandingLine(CONVO_LANDING3, 9s);   // 'There! Durzaan is using those forges' (video 2: 9 s after the landing)
                for (Pt const& f : Forges)
                    SpawnPortal(f);
            }
        }

        // item 555 bug 8: re-entry after the summons are gone (instance kept, creatures despawned): rebuild the CURRENT step instead of an empty rift.
        void ResumeStep()
        {
            InstanceScenario* scenario = GetScenario();
            Player* player = AnyPlayer();
            if (!scenario || !player)
                return;
            ScenarioStepEntry const* step = scenario->GetStep();
            uint32 const idx = step ? step->OrderIndex : (_finished ? STEP_DURZAAN : 0);
            TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: RESUME scenario step {} (script stage {} kills {} forges {} finished {})", idx, _stage, _kills, _forges, _finished);
            _stage = idx;
            bool const rebuild = _rebuild;
            if (rebuild)
                _alive = 0;
            Pt dest = Portal1Dest;
            float destZ = 0.0f, destO = 0.0f;
            if (_finished)
            {
                dest = ExitPos;
                if (rebuild)
                    SpawnPortal(ExitPos);
            }
            else switch (idx)
            {
                case STEP_PORTAL_1:
                    if (rebuild)
                    {
                        SpawnPortal(Portal1Pos);
                        for (uint32 i = 0; i < 3; ++i)
                            SummonHostile(i < 2 ? NPC_TRANSMOGRIFIER : NPC_PHASEBLADE, Hostiles[i].x, Hostiles[i].y, 0.3f);
                    }
                    _durzaanTalkDone = true;   // re-entry long after the conversation
                    dest = EntryPos;
                    destZ = ENTRY_Z;
                    break;
                case STEP_REPEL:
                    dest = Portal1Dest; destZ = Portal1DestZ; destO = Portal1DestO;
                    for (uint32 i = _kills; rebuild && i < REPEL_KILLS; ++i)
                        SummonHostile(i % 2 ? NPC_ADEPT : NPC_TRANSMOGRIFIER, RepelWave[i].x, RepelWave[i].y, 0.3f);
                    break;
                case STEP_PORTAL_2:
                    dest = { Portal2Pos.x - 10.0f, Portal2Pos.y - 10.0f };
                    if (rebuild)
                        SpawnPortal(Portal2Pos);
                    break;
                case STEP_CLOSE_RIFT:
                    dest = Portal2Dest;
                    if (rebuild)
                        _events.ScheduleEvent(EVENT_RIFT_WAVE, 2s);
                    break;
                case STEP_NHRGHESH:
                    dest = Portal2Dest;
                    if (rebuild)
                        SummonHostile(NPC_NHRGHESH, Portal2Dest.x + 14.0f, Portal2Dest.y, 2.5f);
                    break;
                case STEP_PORTAL_3:
                    dest = { Portal3Pos.x - 8.0f, Portal3Pos.y };
                    if (rebuild)
                        SpawnPortal(Portal3Pos);
                    break;
                case STEP_FORGES:
                    dest = Portal3Dest;
                    for (uint32 i = _forges; rebuild && i < 3; ++i)
                        SpawnPortal(Forges[i]);
                    break;
                case STEP_DURZAAN:
                    dest = Portal3Dest;
                    if (rebuild)
                        StartBoss();
                    break;
                default:
                    return;   // steps 0/1 keep the opening scene flow (nothing to rebuild beyond Umbric/Alleria, done by the caller)
            }
            Teleport(player, dest, destZ, destO);
        }

        void StartBoss()
        {
            Creature* d = instance->GetCreature(_durzaan);
            if (!d || !d->IsAlive())
            {
                // he was lost on the way (evade/despawn): summon a fresh one at the forge
                d = SummonNpc(NPC_DURZAAN, DurzaanPos.x, DurzaanPos.y, 3.9f);
                if (d)
                    _durzaan = d->GetGUID();
            }
            if (!d)
            {
                TC_LOG_ERROR("scripts.telogrus", "instance_telogrus_rift: stage 10: no Durzaan to fight");
                return;
            }
            d->NearTeleportTo(DurzaanPos.x, DurzaanPos.y, GroundZ(DurzaanPos.x, DurzaanPos.y) + 0.5f, 3.9f);
            d->SetFaction(FACTION_HOSTILE);
            d->SetImmuneToAll(false);
            d->RemoveUnitFlag(UnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC));
            d->SetReactState(REACT_AGGRESSIVE);
            if (Player* p = AnyPlayer())
                d->AI()->AttackStart(p);
            TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: stage 10: Nether-Prince Durzaan hostile at the forge (hp {} level {} flags {})",
                d->GetMaxHealth(), d->GetLevel(), d->HasUnitFlag(UNIT_FLAG_IMMUNE_TO_PC));
        }

        // Durzaan dead: the criteria complete the scenario; ending conversation, the exit rift and the quest objective.
        void Finish()
        {
            Feed(EVT_DURZAAN, 1);
            if (!CompleteFed(STEP_DURZAAN))   // last step: the scenario completes
                return;
            Convo(CONVO_ENDING);
            _finished = true;
            SpawnPortal(ExitPos);
            // Quest objective 'Secure Telogrus Rift' (tree 61129 -> criteria 37485, type CompleteScenario asset 1410)
            for (auto const& ref : instance->GetPlayers())
                if (Player* p = ref.GetSource())
                    p->UpdateCriteria(CriteriaType::CompleteScenario, 1410);
            TC_LOG_INFO("scripts.telogrus", "instance_telogrus_rift: Durzaan defeated, scenario complete, exit rift open");
        }

        void LandingLine(uint32 convo, Milliseconds delay)
        {
            _landingConvo = convo;
            _events.RescheduleEvent(EVENT_LANDING_LINE, delay);
        }

        void Teleport(Player* player, Pt dest, float destZ = 0.0f, float o = 0.0f)
        {
            float z = destZ != 0.0f ? destZ : GroundZ(dest.x, dest.y) + 0.5f;
            player->NearTeleportTo(dest.x, dest.y, z, o);
            TC_LOG_DEBUG("scripts.telogrus", "instance_telogrus_rift: teleport {} to {:.2f},{:.2f},{:.4f} o {:.6f} (stage {})", player->GetName(), dest.x, dest.y, z, o, _stage);
            uint32 i = 0;
            for (ObjectGuid g : { _umbric, _alleria, _durzaan })
                if (Creature* c = instance->GetCreature(g))
                    c->NearTeleportTo(dest.x + 3.0f + 3.0f * i, dest.y + (i % 2 ? -2.0f : 2.0f), z, 0.0f), ++i;
        }

        // Alleria fights alongside: the nearest living hostile within 30 yd.
        void AlleriaAssist()
        {
            Creature* alleria = instance->GetCreature(_alleria);
            if (!alleria || alleria->IsInCombat() || _stage < STEP_PORTAL_1)
                return;
            for (uint32 entry : { NPC_TRANSMOGRIFIER, NPC_PHASEBLADE, NPC_ADEPT, NPC_DARK_MANIFEST, NPC_NHRGHESH, NPC_DURZAAN })
                if (Creature* t = alleria->FindNearestCreature(entry, 30.0f, true))
                    if (t->GetFaction() == FACTION_HOSTILE)
                    {
                        alleria->SetFaction(FACTION_ALLERIA_FIGHT);
                        alleria->AI()->AttackStart(t);
                        return;
                    }
        }

        ObjectGuid GetGuidData(uint32 index) const override
        {
            return index == 0 ? _alleria : index == 1 ? _umbric : _durzaan;
        }

    private:
        EventMap _events;
        ObjectGuid _umbric, _alleria, _durzaan, _cube, _mages[2];
        bool _sceneStarted = false, _walking = false, _legStarted = false, _meetingDone = false, _atCube = false, _beamsDone = false, _stage3 = false, _finished = false;
        bool _rebuild = false;
        bool _durzaanTalkDone = false;
        uint32 _landingConvo = 0;
        uint32 _walkIndex = 0, _stage = 0, _kills = 0, _alive = 0, _forges = 0;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_telogrus_rift_InstanceMapScript(map);
    }
};

// Conversations: speakers are attached by actor index (0 Alleria, 1 Umbric, 2 Durzaan) from the instance.
template<uint32 EndData>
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
        if (!EndData)
            return;
        conversation->m_Events.AddEvent([conversation = conversation]()
        {
            Player* player = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner());
            if (player && player->GetInstanceScript())
                player->GetInstanceScript()->SetData(DATA_STEP, EndData);
        }, conversation->GetLastLineEndTime(conversation->GetPrivateObjectOwnerLocale()));
    }
};
using conversation_telogrus_meeting = conversation_telogrus<DATA_MEETING_DONE>;
using conversation_telogrus_durzaan = conversation_telogrus<DATA_DURZAAN_DONE>;
using conversation_telogrus_plain = conversation_telogrus<0>;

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

// Netherguard (126491/2/3), Dark Manifestation 126559, Nhr'ghesh 126589 and Durzaan 126470 report engage/death to the instance.
struct npc_telogrus_netherguard : public ScriptedAI
{
    npc_telogrus_netherguard(Creature* creature) : ScriptedAI(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_HOSTILE_ENGAGED, me->GetEntry());
        if (urand(0, 2) == 0 && (me->GetEntry() == NPC_TRANSMOGRIFIER || me->GetEntry() == NPC_ADEPT))
            Talk(0);   // creature_text: 130987 'The Dark Ones demand your end.' / 130997 'I serve the end of all things.'
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_HOSTILE_DIED, me->GetEntry());
    }
};

struct go_telogrus_void_rift : public GameObjectAI
{
    go_telogrus_void_rift(GameObject* go) : GameObjectAI(go) { }

    // item 553 fix 11: the portals are creatures 127018 now (spellclick -> spell_telogrus_teleport); GO 415210 is no longer spawned.
    bool OnGossipHello(Player* /*player*/) override { return false; }
};

// item 553 fix 12: 'Teleport' (1325707, 1.5 s cast bar, hotfix spell): when the cast finishes, the nearest Void Rift creature is 'used'.
// item 553 fix 11/12: the Void Rift creature. Its spellclick spell is an instant dummy (259544); the 1.5 s 'Teleport' is then cast on the clicker from here,
// because the client draws no cast bar for the spell that the spellclick itself casts (measured: .cast self 1325707 shows the bar, a clicked 1325707 does not).
struct npc_telogrus_void_rift : public ScriptedAI
{
    npc_telogrus_void_rift(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        if (clicker->IsPlayer() && !clicker->HasUnitState(UNIT_STATE_CASTING))
            clicker->CastSpell(clicker, SPELL_TELEPORT, false);
    }
};

class spell_telogrus_teleport : public SpellScript
{
    void LogStart()
    {
        TC_LOG_DEBUG("scripts.telogrus", "spell_telogrus_teleport: cast start at {} ms, cast time {} ms", uint32(GameTime::GetGameTimeMS()), GetSpell()->GetCastTime());
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;
        auto* script = dynamic_cast<instance_telogrus_rift::instance_telogrus_rift_InstanceMapScript*>(player->GetInstanceScript());
        Creature* rift = player->FindNearestCreature(NPC_VOID_RIFT, 40.0f, true);
        if (!script || !rift)
        {
            TC_LOG_INFO("scripts.telogrus", "spell_telogrus_teleport: no script/rift for {}", player->GetName());
            return;
        }
        TC_LOG_DEBUG("scripts.telogrus", "spell_telogrus_teleport: cast finished at {} ms for {}, using rift {}", uint32(GameTime::GetGameTimeMS()), player->GetName(), rift->GetGUID().ToString());
        script->UseObject(player, rift);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_telogrus_teleport::LogStart);
        OnEffectHit += SpellEffectFn(spell_telogrus_teleport::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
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
            { "kill", HandleKill, rbac::RBAC_PERM_COMMAND_GM, Console::Yes },
            { "tp", HandleTp, rbac::RBAC_PERM_COMMAND_GM, Console::Yes },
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

    // Test hook: kills every hostile (faction 14) creature within 300 yd of the player (as the player).
    static bool HandleKill(ChatHandler* handler, std::string const& name)
    {
        Player* player = ObjectAccessor::FindPlayerByName(name);
        if (!player)
            return false;
        std::list<Creature*> list;
        for (auto const& [spawnId, cr] : player->GetMap()->GetCreatureBySpawnIdStore()) { (void)spawnId; (void)cr; }
        for (uint32 entry : { 126491u, 126492u, 126493u, 126559u, 126589u, 126470u })
            player->GetCreatureListWithEntryInGrid(list, entry, 300.0f);
        uint32 n = 0;
        for (Creature* c : list)
            if (c->IsAlive() && c->GetMapId() == 1622 && c->GetFaction() != 1733)
            {
                Unit::Kill(player, c);
                ++n;
            }
        handler->PSendSysMessage("killed %u", n);
        return true;
    }

    // Test hook: teleport a player within the scenario map.
    static bool HandleTp(ChatHandler* handler, std::string const& name, float x, float y, float z, Optional<float> o)
    {
        Player* player = ObjectAccessor::FindPlayerByName(name);
        if (!player)
            return false;
        if (z < -1000.0f)   // z = -20000: stand on the terrain grid height
        {
            z = player->GetMap()->GetGridHeight(player->GetPhaseShift(), x, y) + 0.5f;
            handler->PSendSysMessage("ground z %.2f", z);
        }
        player->NearTeleportTo(x, y, z, o.value_or(0.0f));
        handler->SendSysMessage("tp ok");
        return true;
    }

    // Same effect as clicking the nearest Void Rift.
    static bool HandleUse(ChatHandler* handler, std::string const& name)
    {
        Player* player = ObjectAccessor::FindPlayerByName(name);
        if (!player)
            return false;
        Creature* rift = player->FindNearestCreature(NPC_VOID_RIFT, 400.0f, true);
        auto* script = dynamic_cast<instance_telogrus_rift::instance_telogrus_rift_InstanceMapScript*>(player->GetInstanceScript());
        if (!rift || !script)
        {
            handler->SendSysMessage("no void rift near");
            return false;
        }
        script->UseObject(player, rift);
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

// 48962 'Telogrus Rift': on accept the player hears Alleria's line 142599 as conversation 905304 (ConversationLine 14646).
// The conversation script (conversation_high_elf_ranger_to_ghostlands) attaches the follower 130919 as actor and starts it, so autoStart is false.
class quest_telogrus_rift_accept : public QuestScript
{
public:
    quest_telogrus_rift_accept() : QuestScript("quest_telogrus_rift_accept") { }

    static constexpr uint32 CONVERSATION_ACCEPT = 905304;

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus oldStatus, QuestStatus newStatus) override
    {
        // the accept transition only (login/quest load does not go through here)
        if (oldStatus == QUEST_STATUS_NONE && newStatus == QUEST_STATUS_INCOMPLETE)
            Conversation::CreateConversation(CONVERSATION_ACCEPT, player, *player, player->GetGUID(), nullptr, false);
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
    RegisterConversationAI(conversation_telogrus_plain);
    RegisterCreatureAI(npc_telogrus_umbric);
    RegisterCreatureAI(npc_telogrus_alleria);
    RegisterCreatureAI(npc_telogrus_netherguard);
    RegisterCreatureAI(npc_telogrus_void_rift);
    RegisterGameObjectAI(go_telogrus_void_rift);
    RegisterSpellScript(spell_telogrus_teleport);
    new quest_telogrus_rift_accept();
}
