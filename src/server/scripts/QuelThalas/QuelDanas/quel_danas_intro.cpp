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

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Containers.h"
#include "Creature.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Log.h"
#include "Map.h"
#include "MapReference.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <mutex>
#include <unordered_set>

// Isle of Quel'Danas (map 2858) Midnight introduction, stage C: Luminous Wings (86806); stage D: Wrath Unleashed
// (86849), Broken Sun (86850), Light's Last Stand (86852).
namespace Scripts::QuelThalas::QuelDanas
{
namespace Quests
{
    static constexpr uint32 DistressedCivilianCredit = 241823;

    static constexpr uint32 WrathUnleashed = 86849;
    static constexpr uint32 ObjectiveAidTuralyon = 461107;
    static constexpr uint32 ObjectiveChannelTheLight = 462948;

    static constexpr uint32 BrokenSun = 86850;
    static constexpr uint32 LadyLiadrinLeavesCredit = 243175;

    static constexpr uint32 LightsLastStand = 86852;
    static constexpr uint32 ObjectiveSpeakWithLiadrin = 460172;
    static constexpr uint32 ObjectiveVoidForcesRepelled = 465289; // the progress bar
    static constexpr uint32 ObjectiveImperatusSlain = 460174;
    static constexpr uint32 ObjectiveRtcDone = 460184;
    static constexpr uint32 SpeakWithLiadrinCredit = 241575;
    static constexpr uint32 SunsEmberCredit = 252627;
    static constexpr uint32 ObjectiveEmpoweredBySunsEmber = 465382;
}
namespace Spells
{
    static constexpr uint32 SummonSunwellDragonhawk = 1224696; // linked summon aura on the rider, summons the vehicle 240226
    static constexpr uint32 SummonSunwellDragonhawkVehicle = 1224705; // summons 240226 and puts an aura-4 dummy on the caster

    // 86849
    static constexpr uint32 ChannelLightOverride = 1243706;     // OVERRIDE_SPELLS 3389: the extra action button, Channel Light 1243718
    static constexpr uint32 ChannelLightChannel = 1243714;      // forced by 1243718: root + pacify 10 s, triggers 1243735 after 4 s
    static constexpr uint32 BehemothRetreatScene = 1227168;     // PLAY_SCENE 3634
    static constexpr uint32 DriveBackVorasiusCredit = 1227170;  // KILL_CREDIT 241382

    // 86850
    static constexpr uint32 ArriveAtTheSunwell = 1240346;       // SEND_EVENT 98282 + KILL_CREDIT 241610
    static constexpr uint32 TeleportToTheSunwell = 1240328;     // TELEPORT_UNITS, spell_target_position

    // 86852
    static constexpr uint32 SunwellScene = 1227608;             // PLAY_SCENE 3641
    static constexpr uint32 SceneCompleteTeleport = 1261257;    // KILL_CREDIT 241622 + TELEPORT_UNITS to map 0
    static constexpr uint32 SunsEmberBuff = 1256271;            // the player's buff: 1 min, -20% damage taken, 20% heal, Fire procs
    static constexpr uint32 SunsEmberVisual = 1256237;          // the ember's own fiery ring (no duration, not on players)
}
namespace Creatures
{
    static constexpr uint32 Imperatus = 244088;
    static constexpr uint32 VoidbornIntruder = 241615;
    static constexpr uint32 VoidmarkedIntruder = 244053;
}

// 240226 - Empowered Dragonhawk: the player-controlled vehicle summoned by spell 1224705. It flies (Vehicle row 8831 has
// no gravity); the creature has to carry the fly movement flag for the controlling client to move it in the air.
//
// The ride ends when the rider leaves the seat, the vehicle dies or it despawns. Its summoner (the rider) then loses the
// linked summon aura 1224696 and the 1224705 dummy: a 1224696 left on the player makes the next Empowered Dragonhawk
// click a refresh, which never runs the real apply (AuraEffect::HandleLinkedSummon), so nothing is summoned or seated.
// The seat has VEHICLE_SEAT_FLAG_CAN_CONTROL, so the rider charms the vehicle. The default OnCharmed schedules an AI
// change and Unit::UpdateCharmAI makes PossessedAI the creature's AI for the whole ride, so Unit::Kill (JustDied),
// Vehicle::RemovePassenger (PassengerBoarded) and Unit::RemoveFromWorld (OnDespawn) never reached this script. Like
// VehicleAI, this AI keeps itself while charmed. The vehicle's death alone does not unseat the rider: Ride Vehicle 173426
// carries SPELL_ATTR3_ALLOW_AURA_WHILE_DEAD, so Unit::RemoveAllAurasOnDeath keeps the control aura; removing 1224696 on
// JustDied unsummons the vehicle (AuraEffect::HandleLinkedSummon), whose removal unseats the rider.
struct npc_quel_danas_empowered_dragonhawk : public ScriptedAI
{
    npc_quel_danas_empowered_dragonhawk(Creature* creature) : ScriptedAI(creature), _rideEnded(false) { }

    void JustAppeared() override
    {
        _rideEnded = false;
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeedRate(MOVE_FLIGHT, 2.5f);
        me->SetSpeedRate(MOVE_RUN, 2.5f);
    }

    // keep this AI while the rider controls the vehicle (no PossessedAI): the ride-end hooks below must reach it
    void OnCharmed(bool /*isNew*/) override { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (apply)
            return;

        EndRide("passenger left the seat", passenger);
    }

    void JustDied(Unit* /*killer*/) override
    {
        EndRide("died");
    }

    void OnDespawn() override
    {
        EndRide("despawn");
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    void EndRide(char const* reason, Unit* passenger = nullptr)
    {
        bool const first = !_rideEnded;
        _rideEnded = true;

        Unit* summoner = nullptr;
        if (TempSummon* summon = me->ToTempSummon())
            summoner = summon->GetSummonerUnit();

        TC_LOG_DEBUG("scripts.quel_danas", "Empowered Dragonhawk {}: ride end ({}), summoner {}, first {}, summoner has 1224696 {} / 1224705 {}",
            me->GetGUID().ToString(), reason, summoner ? summoner->GetGUID().ToString() : "none", first,
            summoner && summoner->HasAura(Spells::SummonSunwellDragonhawk), summoner && summoner->HasAura(Spells::SummonSunwellDragonhawkVehicle));

        // a second hook of the same ride (the despawn after the death, say) must not strip a ride started since
        if (!first)
            return;

        // The riders drop the auras on their own next update, never inside these hooks: removing 1224696 makes
        // AuraEffect::HandleLinkedSummon unsummon the dragonhawk at once, and its removal frees the vehicle kit while
        // Vehicle::RemovePassenger (PassengerBoarded) still reads it, while Unit::Kill (JustDied) still runs on the
        // creature, or unsummons it a second time from Unit::RemoveFromWorld (OnDespawn).
        for (Unit* rider : { summoner, passenger != summoner ? passenger : nullptr })
        {
            if (!rider)
                continue;

            rider->m_Events.AddEventAtOffset([rider]()
            {
                rider->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawk);
                rider->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawkVehicle);
            }, 0ms);
        }

        if (me->IsInWorld() && !me->IsDuringRemoveFromWorld())
            me->DespawnOrUnsummon(100ms);
    }

    bool _rideEnded;
};

// A character that logs in outside the vehicle does not keep a stale ride aura.
class player_quel_danas_dragonhawk_cleanup : public PlayerScript
{
public:
    player_quel_danas_dragonhawk_cleanup() : PlayerScript("player_quel_danas_dragonhawk_cleanup") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (!player->GetVehicle())
        {
            player->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawk);
            player->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawkVehicle);
        }
    }
};

// A character that logs in at the Sunwell after Imperatus' death, with the quest not turned in, leaves it as the end of
// the scene does: the logout dropped the scene and its fallback.
class player_quel_danas_sunwell_exit : public PlayerScript
{
public:
    player_quel_danas_sunwell_exit() : PlayerScript("player_quel_danas_sunwell_exit") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->GetMapId() != 2858 || player->GetQuestStatus(Quests::LightsLastStand) == QUEST_STATUS_NONE
            || player->IsQuestRewarded(Quests::LightsLastStand)
            || !player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveImperatusSlain)
            || player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveRtcDone))
            return;

        player->m_Events.AddEventAtOffset([player]()
        {
            if (player->GetMapId() == 2858 && !player->IsQuestRewarded(Quests::LightsLastStand)
                && !player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveRtcDone))
            {
                TC_LOG_INFO("scripts.quel_danas", "Sunwell exit for {} on login: Imperatus slain, the exit teleport", player->GetGUID().ToString());
                player->CastSpell(player, Spells::SceneCompleteTeleport, true);
            }
        }, 2s);
    }
};

// Sun's Ember 1256237 is the ember's own visual: a hidden dummy aura with no duration and SPELL_ATTR5_NOT_ON_PLAYER whose
// state kit draws a large fiery ring. A player who carries it (cast by an earlier version of the ember, saved with the
// character) loses it at login and on every map change.
class player_quel_danas_suns_ember_cleanup : public PlayerScript
{
public:
    player_quel_danas_suns_ember_cleanup() : PlayerScript("player_quel_danas_suns_ember_cleanup") { }

    static void Clear(Player* player)
    {
        if (player->HasAura(Spells::SunsEmberVisual))
        {
            TC_LOG_INFO("scripts.quel_danas", "Sun's Ember visual 1256237 removed from player {} (map {})", player->GetGUID().ToString(), player->GetMapId());
            player->RemoveAurasDueToSpell(Spells::SunsEmberVisual);
        }
    }

    void OnLogin(Player* player, bool /*firstLogin*/) override { Clear(player); }
    void OnMapChanged(Player* player) override { Clear(player); }
};

// 1227927 - Grappling Rope: the vehicle's Dummy spell on a Distressed civilian in range rescues it for the rider.
class spell_quel_danas_grappling_rope : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* civilian = GetHitCreature();
        Unit* caster = GetCaster();
        if (!civilian || !caster)
            return;

        Player* rider = caster->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!rider)
            return;

        rider->KilledMonsterCredit(Quests::DistressedCivilianCredit);
        rider->KilledMonsterCredit(civilian->GetEntry());
        civilian->DespawnOrUnsummon(1s, 60s);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_quel_danas_grappling_rope::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// ---------------------------------------------------------------- stage C bonus, Light Show (90849)

// 553747 Luminescent Ward (spellcaster, Activating 1240767): the use gives Luminescent Wards activated (credit 244520)
// once per player per ward while 90849 needs it; a second use of the same ward by the same player gives nothing. The
// wards a player used are kept per player and forgotten when the objective is back at 0 (the quest abandoned or re-added
// fresh), so a new take of the quest can use every ward again.
struct go_quel_danas_luminescent_ward : public GameObjectAI
{
    static constexpr uint32 LightShow = 90849;
    static constexpr uint32 ObjectiveWardsActivated = 461669;
    static constexpr uint32 WardActivatedCredit = 244520;

    static std::mutex& Lock() { static std::mutex lock; return lock; }
    static std::unordered_map<ObjectGuid, std::unordered_set<ObjectGuid::LowType>>& UsedWards()
    {
        static std::unordered_map<ObjectGuid, std::unordered_set<ObjectGuid::LowType>> used;
        return used;
    }

    go_quel_danas_luminescent_ward(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(LightShow) != QUEST_STATUS_INCOMPLETE)
            return true;

        if (player->IsQuestObjectiveComplete(LightShow, ObjectiveWardsActivated))
        {
            TC_LOG_INFO("server.taskquest", "Luminescent Ward {}: {} has all wards activated, no credit", me->GetSpawnId(), player->GetName());
            return true;
        }

        {
            std::lock_guard<std::mutex> lock(Lock());
            std::unordered_set<ObjectGuid::LowType>& used = UsedWards()[player->GetGUID()];
            if (!player->GetQuestObjectiveData(LightShow, ObjectiveWardsActivated))
                used.clear();

            if (!used.insert(me->GetSpawnId()).second)
            {
                TC_LOG_INFO("server.taskquest", "Luminescent Ward {}: {} already activated it, no credit", me->GetSpawnId(), player->GetName());
                return true;
            }
        }

        player->KilledMonsterCredit(WardActivatedCredit);
        TC_LOG_INFO("server.taskquest", "Luminescent Ward {}: {} activated it, credit {}", me->GetSpawnId(), player->GetName(), WardActivatedCredit);
        return false;
    }
};

// ---------------------------------------------------------------- stage D, Wrath Unleashed (86849)

// areatrigger 99401103 - the circle of light at the harbor (bunny 247619 with its circle aura 1243724). A player who
// stands in it after aiding Turalyon (objective 461107) and before channelling (462948) holds the override 1243706:
// the client shows Channel Light 1243718 on the extra action button. The circle is re-read every half second, so a
// player already standing in it when Turalyon's credit lands gets the button without leaving and re-entering.
struct at_quel_danas_light_circle : AreaTriggerAI
{
    at_quel_danas_light_circle(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger), _timer(0) { }

    static bool CanChannel(Player const* player)
    {
        return player->GetQuestStatus(Quests::WrathUnleashed) == QUEST_STATUS_INCOMPLETE
            && player->IsQuestObjectiveComplete(Quests::WrathUnleashed, Quests::ObjectiveAidTuralyon)
            && !player->IsQuestObjectiveComplete(Quests::WrathUnleashed, Quests::ObjectiveChannelTheLight);
    }

    static void Refresh(Player* player)
    {
        bool const can = CanChannel(player);
        bool const has = player->HasAura(Spells::ChannelLightOverride);
        if (can && !has)
        {
            player->CastSpell(player, Spells::ChannelLightOverride, true);
            TC_LOG_INFO("scripts.quel_danas", "Light circle: {} gets the Channel Light button", player->GetGUID().ToString());
        }
        else if (!can && has)
            player->RemoveAurasDueToSpell(Spells::ChannelLightOverride);
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Player* player = unit->ToPlayer())
            Refresh(player);
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        if (Player* player = unit->ToPlayer())
            player->RemoveAurasDueToSpell(Spells::ChannelLightOverride);
    }

    void OnUpdate(uint32 diff) override
    {
        _timer += diff;
        if (_timer < 500)
            return;
        _timer = 0;

        for (ObjectGuid const& guid : at->GetInsideUnits())
            if (guid.IsPlayer())
                if (Player* player = ObjectAccessor::GetPlayer(*at, guid))
                    Refresh(player);
    }

private:
    uint32 _timer;
};

// 1243735 - Play the Scene (credit 247613, triggered 4 s into Channel Light): the Voidwake Behemoth's retreat, scene 3634.
class spell_quel_danas_channel_light_scene : public SpellScript
{
    void HandleAfterCast()
    {
        if (Player* player = GetCaster()->ToPlayer())
            if (player->GetQuestStatus(Quests::WrathUnleashed) == QUEST_STATUS_INCOMPLETE)
                player->CastSpell(player, Spells::BehemothRetreatScene, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_quel_danas_channel_light_scene::HandleAfterCast);
    }
};

// scene 3634 (package 4581 Behemoth_Retreat_IGC): Vorasius is driven back (credit 241382); the channel ends.
class scene_quel_danas_behemoth_retreat : public SceneScript
{
public:
    scene_quel_danas_behemoth_retreat() : SceneScript("scene_quel_danas_behemoth_retreat") { }

    static void Finish(Player* player)
    {
        TC_LOG_INFO("scripts.quel_danas", "Behemoth retreat scene 3634 ended for {}: credit 241382", player->GetGUID().ToString());
        player->RemoveAurasDueToSpell(Spells::ChannelLightOverride);
        player->RemoveAurasDueToSpell(Spells::ChannelLightChannel);
        if (player->GetQuestStatus(Quests::WrathUnleashed) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(player, Spells::DriveBackVorasiusCredit, true);
    }

    void OnSceneComplete(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override { Finish(player); }
    void OnSceneCancel(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override { Finish(player); }
};

// ---------------------------------------------------------------- stage D, Broken Sun (86850)

// scene 3704 (package 4629 Intro_Flyaway_Timeline_STM, played by 1240327 from the Empowered Dragonhawk 237388 click):
// Liadrin leaves (243175), the flight arrives at the Sunwell (1240346, credit 241610) and lands the player there (1240328).
class scene_quel_danas_flyaway : public SceneScript
{
public:
    scene_quel_danas_flyaway() : SceneScript("scene_quel_danas_flyaway") { }

    static void Finish(Player* player)
    {
        if (player->GetQuestStatus(Quests::BrokenSun) != QUEST_STATUS_INCOMPLETE)
            return;
        TC_LOG_INFO("scripts.quel_danas", "Flyaway scene 3704 ended for {}: credits 243175 241610, teleport to the Sunwell", player->GetGUID().ToString());
        player->KilledMonsterCredit(Quests::LadyLiadrinLeavesCredit);
        player->CastSpell(player, Spells::ArriveAtTheSunwell, true);
        player->CastSpell(player, Spells::TeleportToTheSunwell, true);
    }

    void OnSceneComplete(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override { Finish(player); }
    void OnSceneCancel(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override { Finish(player); }
};

// ---------------------------------------------------------------- stage D, Light's Last Stand (86852)

namespace Ritual
{
    // The Void comes out of the Sunwell plaza (east) toward the entrance Liadrin holds (west).
    static Position const WaveSpawns[] =
    {
        { 11030.0f, -4606.0f, 34.00f, 3.14f },
        { 11030.0f, -4630.0f, 34.00f, 3.14f },
        { 11040.0f, -4618.0f, 34.12f, 3.14f },
    };
    static Position const ImperatusSpawn = { 11084.90f, -4618.64f, 34.12f, 3.238f };
    static constexpr float ParticipantRange = 250.0f;    // a player farther than this from Liadrin has left the Sunwell
    static constexpr float CreditRange = 150.0f;         // Imperatus' death counts for participants this close to him
    static constexpr uint32 WaveIntervalMs = 20000;
    static constexpr uint32 MaxWaveAlive = 9;
    static constexpr uint32 WaveSize = 3;                // wave mobs alive per participant
    static constexpr uint32 EmptyResetMs = 30000;
    static constexpr uint32 ImperatusRespawnMs = 15000;
    // Imperatus' health is sized to the participants: a lone player faces this share of it, each further participant
    // adds ImperatusHealthPctPerParticipant, up to the full health.
    static constexpr uint32 ImperatusHealthPctAlone = 40;
    static constexpr uint32 ImperatusHealthPctPerParticipant = 20;
    // A player empowered by Sun's Ember deals this share of its damage to Imperatus and takes this share of his.
    static constexpr uint32 EmberDamageToImperatusPct = 200;
    static constexpr uint32 EmberDamageFromImperatusPct = 50;
    static constexpr uint32 SceneFallbackMs = 60000;     // the teleport when no client completes the Sunwell scene
    static constexpr uint32 LiadrinGossipMenu = 38691;   // option 0 (132924) 'Nothing will get past me!'
}

// 237278 - Lady Liadrin at the Sunwell: the ritual controller. Gossip 132924 ('Nothing will get past me!') credits
// 241575 and joins the player to the ritual (starting it when nobody holds it): waves of Voidborn Intruders 241615 come
// at the entrance; the quest's progress bar (465289) fills from the four Void entries' kills (the core's
// PART_OF_PROGRESS_BAR objectives). When a participant's bar is full Imperatus 244088 is summoned; his death credits
// each participant with a full bar near him and plays the Sunwell scene (3641), whose end credits 241622 and
// teleports the player to the open-world Sunwell entrance (1261257). The ritual resets once no participant is left.
struct npc_quel_danas_liadrin_sunwell : public ScriptedAI
{
    npc_quel_danas_liadrin_sunwell(Creature* creature) : ScriptedAI(creature), _summons(creature) { ResetRitual(); }

    void JustAppeared() override
    {
        me->SetImmuneToNPC(true);
        ResetRitual();
    }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        if (menuId != Ritual::LiadrinGossipMenu || gossipListId != 0)
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::LightsLastStand) != QUEST_STATUS_INCOMPLETE)
            return true;

        if (!player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveSpeakWithLiadrin))
            player->KilledMonsterCredit(Quests::SpeakWithLiadrinCredit);
        _participants.insert(player->GetGUID());
        TC_LOG_INFO("scripts.quel_danas", "Sunwell ritual: {} joins ({} participants, running {})", player->GetGUID().ToString(),
            _participants.size(), _running);
        if (!_running)
        {
            _running = true;
            _waveTimer = 3000;
            _checkTimer = 0;
            _emptyTimer = 0;
            _imperatusTimer = 0;
        }
        return true;
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
        if (summon->GetGUID() == _imperatus)
            _imperatus.Clear();
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != Creatures::Imperatus)
            return;

        _imperatus.Clear();
        _imperatusTimer = Ritual::ImperatusRespawnMs;

        for (ObjectGuid const& guid : _participants)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, guid);
            if (!player || player->GetMap() != me->GetMap() || !player->IsWithinDist(summon, Ritual::CreditRange))
                continue;
            if (player->GetQuestStatus(Quests::LightsLastStand) == QUEST_STATUS_NONE
                || !player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveVoidForcesRepelled))
                continue;

            player->KilledMonsterCredit(Creatures::Imperatus);
            TC_LOG_INFO("scripts.quel_danas", "Sunwell ritual: Imperatus slain, {} gets the Sunwell scene", player->GetGUID().ToString());
            player->m_Events.AddEventAtOffset([player]()
            {
                player->CastSpell(player, Spells::SunwellScene, true);
            }, 3s);
            // a client that never completes the scene still leaves the Sunwell
            player->m_Events.AddEventAtOffset([player]()
            {
                if (player->GetMapId() == 2858 && player->GetQuestStatus(Quests::LightsLastStand) != QUEST_STATUS_NONE
                    && !player->IsQuestRewarded(Quests::LightsLastStand)
                    && !player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveRtcDone))
                {
                    TC_LOG_INFO("scripts.quel_danas", "Sunwell ritual: no Sunwell scene end for {} after {} s, the exit teleport", player->GetGUID().ToString(), Ritual::SceneFallbackMs / 1000);
                    player->CastSpell(player, Spells::SceneCompleteTeleport, true);
                }
            }, Milliseconds(Ritual::SceneFallbackMs));
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _checkTimer += diff;
        if (_checkTimer >= 1000)
        {
            _checkTimer = 0;
            AdoptSpokenPlayers();
            if (!_running)
                return;
            CheckParticipants();
            if (!_running)
                return;
        }
        if (!_running)
            return;

        if (_waveTimer <= diff)
        {
            _waveTimer = Ritual::WaveIntervalMs;
            SendWave();
        }
        else
            _waveTimer -= diff;

        if (_imperatusTimer > diff)
            _imperatusTimer -= diff;
        else
            _imperatusTimer = 0;
    }

private:
    // A player who spoke with Liadrin before the ritual last reset (a relog, a server restart, the reset after everyone
    // left) has the gossip's credit already and no option to pick: being at the Sunwell with the ritual's objectives
    // open joins the ritual again.
    void AdoptSpokenPlayers()
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (!player || _participants.contains(player->GetGUID()) || !player->IsWithinDist(me, Ritual::ParticipantRange)
                || player->GetQuestStatus(Quests::LightsLastStand) != QUEST_STATUS_INCOMPLETE
                || !player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveSpeakWithLiadrin)
                || player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveImperatusSlain))
                continue;
            _participants.insert(player->GetGUID());
            TC_LOG_INFO("scripts.quel_danas", "Sunwell ritual: {} rejoins (spoke with Liadrin earlier), {} participants",
                player->GetGUID().ToString(), _participants.size());
            if (!_running)
            {
                _running = true;
                _waveTimer = 3000;
                _emptyTimer = 0;
                _imperatusTimer = 0;
            }
        }
    }

    /// A living participant within \a range of \a pos whose progress bar is not full yet, at random; null when none is.
    Player* RandomParticipantNear(Position const& pos, float range) const
    {
        std::vector<Player*> near;
        for (ObjectGuid const& guid : _participants)
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                if (player->GetMap() == me->GetMap() && player->IsAlive() && player->GetExactDist(pos) <= range
                    && !player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveVoidForcesRepelled))
                    near.push_back(player);
        return near.empty() ? nullptr : Trinity::Containers::SelectRandomContainerElement(near);
    }

    void CheckParticipants()
    {
        bool imperatusWanted = false;
        for (auto itr = _participants.begin(); itr != _participants.end();)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, *itr);
            if (!player || player->GetMap() != me->GetMap() || !player->IsWithinDist(me, Ritual::ParticipantRange)
                || player->GetQuestStatus(Quests::LightsLastStand) != QUEST_STATUS_INCOMPLETE)
            {
                itr = _participants.erase(itr);
                continue;
            }
            if (player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveVoidForcesRepelled)
                && !player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveImperatusSlain))
                imperatusWanted = true;
            ++itr;
        }

        if (_participants.empty())
        {
            _emptyTimer += 1000;
            if (_emptyTimer >= Ritual::EmptyResetMs)
            {
                TC_LOG_INFO("scripts.quel_danas", "Sunwell ritual: nobody left at the Sunwell, reset");
                ResetRitual();
            }
            return;
        }
        _emptyTimer = 0;

        if (imperatusWanted && _imperatus.IsEmpty() && !_imperatusTimer)
        {
            if (TempSummon* imperatus = me->SummonCreature(Creatures::Imperatus, Ritual::ImperatusSpawn, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 30s))
            {
                _imperatus = imperatus->GetGUID();
                uint32 const healthPct = std::min<uint32>(100, Ritual::ImperatusHealthPctAlone
                    + Ritual::ImperatusHealthPctPerParticipant * uint32(_participants.size() - 1));
                imperatus->SetStatPctModifier(UNIT_MOD_HEALTH, TOTAL_PCT, healthPct / 100.0f);
                imperatus->UpdateMaxHealth();
                imperatus->SetFullHealth();
                TC_LOG_INFO("scripts.quel_danas", "Sunwell ritual: the bar is full, Imperatus {} appears ({} participants, {}% health = {})",
                    _imperatus.ToString(), _participants.size(), healthPct, imperatus->GetMaxHealth());
            }
        }
    }

    void SendWave()
    {
        uint32 alive = 0;
        for (ObjectGuid const& guid : _summons)
            if (Creature* summon = ObjectAccessor::GetCreature(*me, guid))
                if (summon->IsAlive() && summon->GetEntry() != Creatures::Imperatus)
                    ++alive;
        // The wave cap scales with the participants: a lone player faces one wave at a time.
        uint32 const cap = std::min<uint32>(Ritual::MaxWaveAlive, Ritual::WaveSize * _participants.size());
        if (alive >= cap)
            return;
        // The waves are the bar: they come for a participant whose bar is still filling. Once every participant's bar is
        // full nothing more comes, and a player walking to Imperatus is not held at the entrance by a new wave every
        // 20 s (a bot with a full bar fought them for minutes and never reached him).
        if (!RandomParticipantNear(*me, Ritual::ParticipantRange))
            return;

        for (Position const& pos : Ritual::WaveSpawns)
        {
            if (alive >= cap)
                break;
            uint32 const entry = urand(0, 3) ? Creatures::VoidbornIntruder : Creatures::VoidmarkedIntruder;
            TempSummon* attacker = me->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 90s);
            if (!attacker)
                continue;
            ++alive;
            attacker->SetHomePosition(*me);
            if (Player* target = RandomParticipantNear(*me, 120.0f))
                attacker->AI()->AttackStart(target);
            else
                attacker->GetMotionMaster()->MovePoint(0, me->GetPositionX() + 15.0f, me->GetPositionY(), me->GetPositionZ());
        }
    }

    void ResetRitual()
    {
        _summons.DespawnAll();
        _participants.clear();
        _imperatus.Clear();
        _running = false;
        _waveTimer = 0;
        _checkTimer = 0;
        _emptyTimer = 0;
        _imperatusTimer = 0;
    }

    SummonList _summons;
    GuidUnorderedSet _participants;
    ObjectGuid _imperatus;
    bool _running = false;
    uint32 _waveTimer = 0;
    uint32 _checkTimer = 0;
    uint32 _emptyTimer = 0;
    uint32 _imperatusTimer = 0;
};

// Imperatus: summoned by the ritual, his health sized to its participants; his aggro line. Sun's Ember's
// empowerment is the fight's: a player whose quest counts the empowerment, or who wears the ember's buff, its pets
// included, deals Imperatus more damage and takes less from him.
struct npc_quel_danas_imperatus : public ScriptedAI
{
    npc_quel_danas_imperatus(Creature* creature) : ScriptedAI(creature) { }

    static bool IsEmpowered(Unit* unit)
    {
        Player* player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player)
            return false;
        return player->HasAura(Spells::SunsEmberBuff)
            || (player->GetQuestStatus(Quests::LightsLastStand) == QUEST_STATUS_INCOMPLETE
                && player->IsQuestObjectiveComplete(Quests::LightsLastStand, Quests::ObjectiveEmpoweredBySunsEmber));
    }

    void JustEngagedWith(Unit* who) override
    {
        Talk(0);
        TC_LOG_INFO("scripts.quel_danas", "Sunwell ritual: Imperatus engages {} (health {}, empowered by Sun's Ember {})",
            who ? who->GetGUID().ToString() : "nobody", me->GetMaxHealth(), IsEmpowered(who));
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (IsEmpowered(attacker))
            damage = uint32(uint64(damage) * Ritual::EmberDamageToImperatusPct / 100);
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*damageType*/) override
    {
        if (IsEmpowered(victim))
            damage = uint32(uint64(damage) * Ritual::EmberDamageFromImperatusPct / 100);
    }
};

// 252627 - Sun's Ember: a player on Light's Last Stand who steps on it gains the ember's buff 1256271 and the
// quest's 'Empowered by Sun's Ember' credit 252627.
struct npc_quel_danas_suns_ember : public ScriptedAI
{
    npc_quel_danas_suns_ember(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player || !player->IsAlive() || !me->IsWithinDist(player, 3.0f)
            || player->GetQuestStatus(Quests::LightsLastStand) != QUEST_STATUS_INCOMPLETE)
            return;

        player->CastSpell(player, Spells::SunsEmberBuff, true);
        player->KilledMonsterCredit(Quests::SunsEmberCredit);
        me->DespawnOrUnsummon(0s, 30s);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// scene 3641 (package 4582 'IGC SUN - The Sunwell'), played by 1227608 after Imperatus' death: its end credits 241622
// and teleports the player to the open-world Sunwell entrance (1261257).
class scene_quel_danas_sunwell : public SceneScript
{
public:
    scene_quel_danas_sunwell() : SceneScript("scene_quel_danas_sunwell") { }

    static void Finish(Player* player)
    {
        if (player->GetMapId() == 2858 && player->GetQuestStatus(Quests::LightsLastStand) != QUEST_STATUS_NONE
            && !player->IsQuestRewarded(Quests::LightsLastStand))
        {
            TC_LOG_INFO("scripts.quel_danas", "Sunwell scene 3641 ended for {}: credit 241622, teleport to map 0", player->GetGUID().ToString());
            player->CastSpell(player, Spells::SceneCompleteTeleport, true);
        }
    }

    void OnSceneComplete(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override { Finish(player); }
    void OnSceneCancel(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override { Finish(player); }
};
}

void AddSC_quel_danas_intro()
{
    using namespace Scripts::QuelThalas::QuelDanas;
    RegisterCreatureAI(npc_quel_danas_empowered_dragonhawk);
    RegisterSpellScript(spell_quel_danas_grappling_rope);
    new player_quel_danas_dragonhawk_cleanup();
    new player_quel_danas_sunwell_exit();
    new player_quel_danas_suns_ember_cleanup();

    RegisterGameObjectAI(go_quel_danas_luminescent_ward);
    RegisterAreaTriggerAI(at_quel_danas_light_circle);
    RegisterSpellScript(spell_quel_danas_channel_light_scene);
    new scene_quel_danas_behemoth_retreat();
    new scene_quel_danas_flyaway();
    RegisterCreatureAI(npc_quel_danas_liadrin_sunwell);
    RegisterCreatureAI(npc_quel_danas_imperatus);
    RegisterCreatureAI(npc_quel_danas_suns_ember);
    new scene_quel_danas_sunwell();
}
