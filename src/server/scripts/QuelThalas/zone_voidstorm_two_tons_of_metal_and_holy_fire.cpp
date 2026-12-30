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
#include "DB2Stores.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SceneMgr.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "WorldSession.h"
#include <array>
#include <vector>

// Two Tons of Metal and Holy Fire (88700)
//
// The rider steers the Assault Warframe. Everything the rider fights is the client's own: the client scene of spell 1243313
// spawns the defenders of the ramparts, puts Light Dart, Purifying Blast and Leave Warframe on the action bar, decides what a
// shot hits and reports each kill with the trigger "credit".
//
// A bot has no client to run the scene. Its warframe does the scene's part: it summons the same creatures at the scene's own
// points, seen by that bot alone, and a shot of the bot kills those within the scene's radius of its point.
namespace Scripts::QuelThalas::Voidstorm::TwoTonsOfMetalAndHolyFire
{
namespace Spells
{
    static constexpr uint32 PilotingWarframe    = 1243465; // linked summon of the Assault Warframe, on the rider
    static constexpr uint32 RidingTheWarframe   = 1243467; // seats the rider and credits "Warframe mounted"
    static constexpr uint32 BombingRunScene     = 1243313;
    static constexpr uint32 CancelRideAndScene  = 1243481;
}

namespace Creatures
{
    static constexpr uint32 AssaultWarframe      = 240124;
    static constexpr uint32 DefenderKilled      = 247673;

    static constexpr uint32 AbyssalCaller        = 240548;
    static constexpr uint32 Darkspawn            = 240857;
    static constexpr uint32 DomanaarCaster       = 248423;
    static constexpr uint32 VoidboundObliterator = 248431;
}

static constexpr uint32 MapVoidstorm = 2771;
static constexpr uint32 BombingRunSpells = 3390; // OverrideSpellData of the scene
static constexpr float FlightSpeedRate = 4.0f;

// Beside the parked warframe, where the ride began
static constexpr Position SetDownPosition = { 1366.0f, 208.0f, -266.0f, 5.2f };

// The scene's groups on the middle of the ramparts: the creature and the client path whose nodes are its spawn points
struct SceneGroup { uint32 Entry; uint32 PathId; };
static constexpr std::array<SceneGroup, 4> SceneGroups =
{{
    { Creatures::Darkspawn,            62729 },
    { Creatures::AbyssalCaller,        62494 },
    { Creatures::VoidboundObliterator, 62731 },
    { Creatures::DomanaarCaster,       62447 }
}};

static constexpr Position RampartsCenter = { 1692.1f, -249.9f, -253.1f };
static constexpr float RampartsRadius = 300.0f; // one node of path 62729 lies 900 yd away

// The spells of the scene's action bar are known to the server for the ride, so that it accepts their casts.
void SetBombingRunSpells(Player* player, bool apply)
{
    OverrideSpellDataEntry const* spells = sOverrideSpellDataStore.LookupEntry(BombingRunSpells);
    if (!spells)
        return;

    for (int32 spellId : spells->Spells)
    {
        if (!spellId)
            continue;

        if (apply)
            player->AddTemporarySpell(spellId);
        else
            player->RemoveTemporarySpell(spellId);
    }
}

// The end of the ride, however it ended: a player left in the air stands beside the parked warframe.
void EndRide(Player* player)
{
    SetBombingRunSpells(player, false);
    if (player->GetSession()->IsBotSession())
        player->SetOverrideSpellsId(0);

    player->CastSpell(player, Spells::CancelRideAndScene, true);

    if (!player->IsAlive() || player->GetMapId() != MapVoidstorm || player->GetVehicle() || player->IsBeingTeleported())
        return;

    float const floor = player->GetMapHeight(player->GetPositionX(), player->GetPositionY(), player->GetPositionZ());
    if (player->GetPositionZ() - floor > 8.0f)
        player->NearTeleportTo(SetDownPosition);
}

// 240124 - Assault Warframe (vehicle)
struct npc_voidstorm_assault_warframe : public ScriptedAI
{
    npc_voidstorm_assault_warframe(Creature* creature) : ScriptedAI(creature), _summons(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToNPC(true);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeedRate(MOVE_FLIGHT, FlightSpeedRate);
        me->SetSpeedRate(MOVE_RUN, FlightSpeedRate);

        // Nobody came aboard
        _scheduler.Schedule(10s, [this](TaskContext const& /*task*/)
        {
            if (_rider.IsEmpty())
                me->DespawnOrUnsummon();
        });
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Player* player = summoner->ToPlayer())
            player->CastSpell(me, Spells::RidingTheWarframe, true);
    }

    // This AI stays while the rider controls the vehicle: PossessedAI has no part in the ride's end.
    void OnCharmed(bool /*isNew*/) override { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        Player* player = passenger->ToPlayer();
        if (!player)
            return;

        if (!apply)
        {
            _summons.DespawnAll();
            // The player has left the seat only after this call, and the ride's aura takes the vehicle with it.
            player->m_Events.AddEventAtOffset([player] { EndRide(player); }, 1ms);
            me->DespawnOrUnsummon(1s);
            return;
        }

        _rider = player->GetGUID();
        SetBombingRunSpells(player, true);

        if (!player->GetSession()->IsBotSession())
        {
            player->CastSpell(player, Spells::BombingRunScene, true);
            return;
        }

        player->SetOverrideSpellsId(BombingRunSpells);
        for (SceneGroup const& group : SceneGroups)
            if (PathDb2 const* path = sDB2Manager.GetPath(group.PathId))
                for (DBCPosition3D const& node : path->Locations)
                    if (Position const at(node.X, node.Y, node.Z); RampartsCenter.GetExactDist2d(at) < RampartsRadius)
                        SummonDefender(group.Entry, at);
    }

    // A bot's shot, as the scene decides it: every defender within the radius of the point dies a second after the cast.
    void ShotFired(Position const& at, float radius)
    {
        _scheduler.Schedule(1s, [this, at, radius](TaskContext const& /*task*/)
        {
            Player* rider = ObjectAccessor::GetPlayer(*me, _rider);
            if (!rider)
                return;

            std::vector<Creature*> hit;
            for (ObjectGuid const& guid : _summons)
                if (Creature* defender = ObjectAccessor::GetCreature(*me, guid))
                    if (defender->IsAlive() && defender->GetExactDist2d(at) <= radius)
                        hit.push_back(defender);

            for (Creature* defender : hit)
            {
                Unit::Kill(rider, defender);
                rider->KilledMonsterCredit(Creatures::DefenderKilled, defender->GetGUID());
                defender->DespawnOrUnsummon(3s);
                _scheduler.Schedule(13s, [this, entry = defender->GetEntry(), home = defender->GetPosition()](TaskContext const& /*task*/)
                {
                    SummonDefender(entry, home);
                });
            }
        });
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void OnDespawn() override
    {
        _summons.DespawnAll();
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    void SummonDefender(uint32 entry, Position const& at)
    {
        if (Creature* defender = me->SummonCreature(entry, at, TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, _rider))
        {
            defender->SetReactState(REACT_PASSIVE);
            _summons.Summon(defender);
        }
    }

    TaskScheduler _scheduler;
    SummonList _summons;
    ObjectGuid _rider;
};

// 1243733 - Light Dart
// 1247922 - Purifying Blast
// The missile's own damage would hit the creatures of the ramparts, which the rider does not see.
class spell_voidstorm_warframe_shot : public SpellScript
{
public:
    explicit spell_voidstorm_warframe_shot(float radius) : _radius(radius) { }

private:
    void HandleLaunch(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Player* player = GetCaster()->ToPlayer();
        WorldLocation const* dest = GetExplTargetDest();
        if (!player || !dest || !player->GetSession()->IsBotSession())
            return;

        if (Creature* warframe = player->GetVehicleCreatureBase())
            if (npc_voidstorm_assault_warframe* ai = CAST_AI(npc_voidstorm_assault_warframe, warframe->AI()))
                ai->ShotFired(*dest, _radius);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_voidstorm_warframe_shot::HandleLaunch, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }

    float _radius;
};

// 1243816 - Leave Warframe
class spell_voidstorm_leave_warframe : public SpellScript
{
    void HandleCast()
    {
        if (Player* player = GetCaster()->ToPlayer())
            if (Creature const* warframe = player->GetVehicleCreatureBase(); warframe && warframe->GetEntry() == Creatures::AssaultWarframe)
                player->ExitVehicle();
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_voidstorm_leave_warframe::HandleCast);
    }
};

// 3716 - Bombing Run
class scene_voidstorm_bombing_run : public SceneScript
{
public:
    scene_voidstorm_bombing_run() : SceneScript("scene_voidstorm_bombing_run") { }

    void OnSceneTriggerEvent(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/, std::string const& triggerName) override
    {
        if (triggerName == "credit")
            player->KilledMonsterCredit(Creatures::DefenderKilled);
    }

    void OnSceneCancel(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override
    {
        LeaveWarframe(player);
    }

    void OnSceneComplete(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override
    {
        LeaveWarframe(player);
    }

private:
    static void LeaveWarframe(Player* player)
    {
        if (Creature const* warframe = player->GetVehicleCreatureBase(); warframe && warframe->GetEntry() == Creatures::AssaultWarframe)
            player->ExitVehicle();
    }
};

// A player who logs out in the air is saved on the ground.
class player_voidstorm_warframe_logout : public PlayerScript
{
public:
    player_voidstorm_warframe_logout() : PlayerScript("player_voidstorm_warframe_logout") { }

    void OnSave(Player* player) override
    {
        if (!player->GetSession()->PlayerLogout() || !player->HasAura(Spells::PilotingWarframe))
            return;

        player->ExitVehicle();
        EndRide(player);
    }
};
}

void AddSC_zone_voidstorm_two_tons_of_metal_and_holy_fire()
{
    using namespace Scripts::QuelThalas::Voidstorm::TwoTonsOfMetalAndHolyFire;

    RegisterCreatureAI(npc_voidstorm_assault_warframe);
    // The radii of the client scene
    RegisterSpellScriptWithArgs(spell_voidstorm_warframe_shot, "spell_voidstorm_light_dart", 4.0f);
    RegisterSpellScriptWithArgs(spell_voidstorm_warframe_shot, "spell_voidstorm_purifying_blast", 12.0f);
    RegisterSpellScript(spell_voidstorm_leave_warframe);
    new scene_voidstorm_bombing_run();
    new player_voidstorm_warframe_logout();
}
