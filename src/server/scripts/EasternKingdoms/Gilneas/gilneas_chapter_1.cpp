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

#include "BotEventLog.h"
#include "ScriptMgr.h"
#include "CreatureAIImpl.h"
#include "GameObject.h"
#include "Log.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "PassiveAI.h"
#include "Vehicle.h"
#include "WaypointDefines.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "PhasingHandler.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace Scripts::EasternKingdoms::Gilneas::Chapter1
{
    namespace Creatures
    {
        static constexpr uint32 EvacuationStalkerFirst = 35830;
        static constexpr uint32 EvacuationStalkerNear = 35010;
        static constexpr uint32 EvacuationStalkerFar = 35011;
    }

    namespace Events
    {
        namespace EvacuateTheMerchantSquare
        {
            static constexpr uint32 TalkFrightened = 1;
            static constexpr uint32 MoveToNearStalker = 2;
            static constexpr uint32 MoveToFarStalker = 3;
            static constexpr uint32 FrightenedDespawn = 4;
        }
    }

    namespace Texts
    {
        namespace FrightenedCitizen
        {
            static constexpr uint32 SayFrightenedCitizenRescue = 0;
        }
    }

    namespace Points
    {
        static constexpr uint32 PointStalkerFirst = 1;
        static constexpr uint32 PointStalkerNear = 2;
        static constexpr uint32 PointStalkerFar = 3;
    }

// 34981 - Frightened Citizen
// 35836 - Frightened Citizen
struct npc_frightened_citizen : public ScriptedAI
{
    npc_frightened_citizen(Creature* creature) : ScriptedAI(creature) {}

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);

        if (Creature* stalkerNear = me->FindNearestCreature(Creatures::EvacuationStalkerFirst, 20.0f))
            me->GetMotionMaster()->MovePoint(Points::PointStalkerFirst, stalkerNear->GetPosition(), true);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case Points::PointStalkerFirst:
                _events.ScheduleEvent(Events::EvacuateTheMerchantSquare::TalkFrightened, 1s);
                break;
            case Points::PointStalkerNear:
                _events.ScheduleEvent(Events::EvacuateTheMerchantSquare::MoveToFarStalker, 1ms);
                break;
            case Points::PointStalkerFar:
                _events.ScheduleEvent(Events::EvacuateTheMerchantSquare::FrightenedDespawn, 1ms);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case Events::EvacuateTheMerchantSquare::TalkFrightened:
                    if (TempSummon* summon = me->ToTempSummon())
                    {
                        if (Unit* summoner = summon->GetSummonerUnit())
                        {
                            if (Player* player = summoner->ToPlayer())
                            {
                                player->KilledMonsterCredit(Creatures::EvacuationStalkerFirst);
                                Talk(Texts::FrightenedCitizen::SayFrightenedCitizenRescue, summoner);
                            }
                        }
                    }
                    _events.ScheduleEvent(Events::EvacuateTheMerchantSquare::MoveToNearStalker, 2s);
                    break;
                case Events::EvacuateTheMerchantSquare::MoveToNearStalker:
                    if (Creature* stalker = me->FindNearestCreature(Creatures::EvacuationStalkerFar, 50.0f))
                        me->GetMotionMaster()->MovePoint(Points::PointStalkerFar, stalker->GetPosition(), true);
                    else if (Creature* stalker = me->FindNearestCreature(Creatures::EvacuationStalkerNear, 100.0f))
                        me->GetMotionMaster()->MovePoint(Points::PointStalkerNear, stalker->GetPosition(), true);
                    break;
                case Events::EvacuateTheMerchantSquare::MoveToFarStalker:
                    if (Creature* stalker = me->FindNearestCreature(Creatures::EvacuationStalkerFar, 500.0f))
                        me->GetMotionMaster()->MovePoint(Points::PointStalkerFar, stalker->GetPosition(), true);
                    break;
                case Events::EvacuateTheMerchantSquare::FrightenedDespawn:
                    me->DespawnOrUnsummon();
                    break;
                default:
                    break;
            }
        }
    }
private:
    EventMap _events;
};

// 67869 - Knocking
class spell_gilneas_knocking : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo(
        {
            uint32(spellInfo->GetEffect(EFFECT_1).CalcValueAsInt()),
            uint32(spellInfo->GetEffect(EFFECT_2).CalcValueAsInt())
        });
    }

    void HandleEffect()
    {
        GetCaster()->CastSpell(GetCaster(), GetEffectInfo(RAND(EFFECT_1, EFFECT_2)).CalcValueAsInt(), true);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_gilneas_knocking::HandleEffect);
    }
};

// Save Krennan Aranas (14293). Ported from RoleplayCore's zone_gilneas_city1.cpp
// (npc_king_genn_greymane_35550::OnQuestAccept, npc_king_greymanes_horse_35905,
// npc_krennan_aranas_35907, spell_rescue_krennan_68219), limited to what the quest needs.
//
// The spell chain is the client's: 68232 Forcecast Summon Greymane's Horse makes the
// player cast 68221, which summons the horse 35905 (SummonProperties 3552, vehicle) and
// seats the player with Ride Vehicle 43671. The horse's vehicle bar (creature_template_spell)
// carries 68219 Rescue Krennan, whose trigger 68228 summons Krennan-on-horse 35907 and
// KILL_CREDITs 35753, and whose second effect removes 49416.
namespace SaveKrennanAranas
{
    static constexpr uint32 QuestSaveKrennanAranas = 14293;

    static constexpr uint32 NpcKrennanAranasTree = 35753;
    static constexpr uint32 NpcGreymanesHorse = 35905;
    static constexpr uint32 NpcKrennanAranasRescued = 35907;

    static constexpr uint32 SpellForcecastSummonGreymanesHorse = 68232;
    static constexpr uint32 SpellRideBunnySeat2 = 84275;

    static constexpr uint32 EventJumpToKrennan = 1;
    static constexpr uint32 EventResumePath = 2;
    static constexpr uint32 EventStartPath = 3;

    static constexpr uint32 PointJumpToKrennan = 102;
    static constexpr uint32 PathToKrennan = 3590500;
    static constexpr uint32 PathBackToGodfrey = 3590501;

    static constexpr uint32 SayKrennanTree = 0;     // "Help!  Up here!"
    static constexpr uint32 SayKrennanRescued = 0;  // "Thank you!  I owe you my life."

    Position const KrennanJumpPos = { -1676.16f, 1346.19f, 15.1349f };

    WaypointPath const& GetPathToKrennan()
    {
        static WaypointPath const path(PathToKrennan, {
            { 0, -1800.89f, 1407.40f, 19.8611f },
            { 1, -1797.47f, 1396.97f, 20.0717f },
            { 2, -1788.72f, 1378.22f, 20.0717f },
            { 3, -1780.72f, 1368.97f, 20.0717f },
            { 4, -1767.47f, 1358.22f, 19.8217f },
            { 5, -1746.47f, 1358.72f, 20.0717f },
            { 6, -1726.22f, 1354.22f, 19.8217f },
            { 7, -1709.06f, 1348.53f, 19.7823f }
        }, WaypointMoveType::Run);
        return path;
    }

    WaypointPath const& GetPathBackToGodfrey()
    {
        static WaypointPath const path(PathBackToGodfrey, {
            { 8,  -1676.16f, 1346.19f, 15.1349f },
            { 9,  -1664.81f, 1345.01f, 15.4850f },
            { 10, -1662.81f, 1354.51f, 15.4850f },
            { 11, -1667.31f, 1362.51f, 15.4850f },
            { 12, -1674.31f, 1363.76f, 15.4850f },
            { 13, -1686.06f, 1355.01f, 15.4850f },
            { 14, -1691.06f, 1347.26f, 15.4850f },
            { 15, -1705.81f, 1350.01f, 19.9850f },
            { 16, -1731.31f, 1360.01f, 19.9850f },
            { 17, -1744.81f, 1370.51f, 20.2350f },
            { 18, -1758.81f, 1389.51f, 19.9850f },
            { 19, -1768.31f, 1410.01f, 19.9850f },
            { 20, -1771.56f, 1423.01f, 19.9850f },
            { 21, -1770.95f, 1430.33f, 19.8351f }
        }, WaypointMoveType::Run);
        return path;
    }
}

// 35550 - King Genn Greymane (Military District): the quest giver seats the player on his horse.
struct npc_king_genn_greymane_save_krennan : public ScriptedAI
{
    npc_king_genn_greymane_save_krennan(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        using namespace SaveKrennanAranas;
        if (quest->GetQuestId() != QuestSaveKrennanAranas)
            return;

        // 49416 comes from spell_area (14159..14293), not from here.
        DoCast(player, SpellForcecastSummonGreymanesHorse, true);
    }
};

// 35905 - King Greymane's Horse
struct npc_king_greymanes_horse : public NullCreatureAI
{
    npc_king_greymanes_horse(Creature* creature) : NullCreatureAI(creature) { }

    void WaypointReached(uint32 nodeId, uint32 /*pathId*/) override
    {
        using namespace SaveKrennanAranas;
        switch (nodeId)
        {
            case 6:
                if (_krennanGUID.IsEmpty())
                    if (Creature* krennan = me->FindNearestCreature(NpcKrennanAranasTree, 100.0f, true))
                        if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGUID))
                            krennan->AI()->Talk(SayKrennanTree, player);
                break;
            case 7:
                _events.ScheduleEvent(EventJumpToKrennan, 1ms);
                break;
            case 21:
                if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGUID))
                {
                    if (Creature* krennan = ObjectAccessor::GetCreature(*me, _krennanGUID))
                    {
                        krennan->AI()->Talk(SayKrennanRescued, player);
                        krennan->DespawnOrUnsummon(5s);
                    }
                    player->RemoveUnitFlag(UNIT_FLAG_IMMUNE_TO_NPC);
                    player->ExitVehicle();
                }
                me->DespawnOrUnsummon(5s);
                break;
            default:
                break;
        }
    }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        using namespace SaveKrennanAranas;
        if (!apply)
            return;

        if (Player* player = who->ToPlayer())
        {
            if (!_playerGUID.IsEmpty())
                return;

            _playerGUID = player->GetGUID();
            player->SetClientControl(me, false);
            player->SetUnitFlag(UNIT_FLAG_IMMUNE_TO_NPC);
            me->SetFaction(player->GetFaction());
            me->SetReactState(REACT_PASSIVE);
            _events.ScheduleEvent(EventStartPath, 500ms);
        }
        else if (who->GetEntry() == NpcKrennanAranasRescued && _krennanGUID.IsEmpty())
        {
            _krennanGUID = who->GetGUID();
            who->SetUnitFlag(UNIT_FLAG_IMMUNE_TO_NPC);
            _events.ScheduleEvent(EventResumePath, 1ms);
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        using namespace SaveKrennanAranas;
        if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGUID))
        {
            player->FailQuest(QuestSaveKrennanAranas);
            player->RemoveUnitFlag(UNIT_FLAG_IMMUNE_TO_NPC);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace SaveKrennanAranas;
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EventJumpToKrennan:
                    me->GetMotionMaster()->MoveJump(PointJumpToKrennan, KrennanJumpPos, 25.0f, 10.0f);
                    break;
                case EventResumePath:
                    me->GetMotionMaster()->MovePath(GetPathBackToGodfrey(), false);
                    break;
                case EventStartPath:
                    me->ClearUnitState(UNIT_STATE_ROOT);
                    me->RemoveUnitMovementFlag(MOVEMENTFLAG_ROOT);
                    me->GetMotionMaster()->MovePath(GetPathToKrennan(), false);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _playerGUID;
    ObjectGuid _krennanGUID;
};

// 35907 - Krennan Aranas (rescued): summoned by 68228, takes the horse's second seat.
struct npc_krennan_aranas_rescued : public ScriptedAI
{
    npc_krennan_aranas_rescued(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        using namespace SaveKrennanAranas;
        if (Creature* horse = me->FindNearestCreature(NpcGreymanesHorse, 20.0f))
            DoCast(horse, SpellRideBunnySeat2, true);
    }
};

// 68219 - Rescue Krennan: the spell data summons 35907 and credits 35753 (68228); the
// script adds the range rule (Krennan in the tree must be near) and despawns that Krennan.
class spell_gilneas_rescue_krennan : public SpellScript
{
    SpellCastResult CheckCast()
    {
        if (!GetCaster()->FindNearestCreature(SaveKrennanAranas::NpcKrennanAranasTree, 50.0f, true))
            return SPELL_FAILED_OUT_OF_RANGE;
        return SPELL_CAST_OK;
    }

    void HandleCast()
    {
        using namespace SaveKrennanAranas;
        Unit* caster = GetCaster();

        // The vehicle bar casts this as the horse, so 68228's KILL_CREDIT (target: caster)
        // lands on the horse, which EffectKillCredit ignores: the rider gets the credit here,
        // as the source script's AreaExploredOrEventHappens meant to.
        Player* player = caster->ToPlayer();
        if (!player)
            if (Vehicle* kit = caster->GetVehicleKit())
                if (Unit* rider = kit->GetPassenger(0))
                    player = rider->ToPlayer();

        if (player)
            player->KilledMonsterCredit(NpcKrennanAranasTree);

        if (Creature* krennanTree = caster->FindNearestCreature(NpcKrennanAranasTree, 50.0f, true))
            krennanTree->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_gilneas_rescue_krennan::CheckCast);
        OnCast += SpellCastFn(spell_gilneas_rescue_krennan::HandleCast);
    }
};

// Quest 14218 "By Blood and Ash": the gunner rides a Rebel Cannon (spellclick Ride Vehicle) and
// fires 67279, whose missile 67278 hits Bloodfang Stalkers 35229 (conditions) for the kill credit.
namespace ByBloodAndAsh
{
    static constexpr uint32 NpcBloodfangStalker = 35229;

    static constexpr uint32 EventBurnStalkers = 1;

    // A stalker that reaches a cannon is burned off (RoleplayCore npc_rebel_cannon_35317: 4 yd, every 1 s).
    static constexpr float StalkerBurnRange = 4.0f;
}

// 35317 - Rebel Cannon
struct npc_gilneas_rebel_cannon : public ScriptedAI
{
    npc_gilneas_rebel_cannon(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        // LoA-Pandaria SmartAI 35317 id 0: On Respawn - Set Rooted On.
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(ByBloodAndAsh::EventBurnStalkers, 1s);
    }

    void PassengerBoarded(Unit* /*passenger*/, int8 /*seatId*/, bool apply) override
    {
        // LoA-Pandaria SmartAI 35317 id 1: On Passenger Off - Evade.
        if (!apply)
            EnterEvadeMode(EvadeReason::Other);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != ByBloodAndAsh::EventBurnStalkers)
                continue;

            std::list<Creature*> stalkers;
            me->GetCreatureListWithEntryInGrid(stalkers, ByBloodAndAsh::NpcBloodfangStalker, ByBloodAndAsh::StalkerBurnRange);
            for (Creature* stalker : stalkers)
                stalker->DespawnOrUnsummon(25ms);
            _events.Repeat(1s);
        }
    }

private:
    EventMap _events;
};

// Quest 14222 "Last Stand" closes the city chapter: its turn-in sends the player to Duskhaven.
namespace LastStand
{
    static constexpr uint32 QuestLastStand = 14222;

    // Teleport to Duskhaven (72788, spell_target_position), bind there, learn the Worgen racials.
    static constexpr uint32 SpellLastStandComplete = 72799;
}

// 35566 - Lord Darius Crowley (cathedral, 14221/14222 ender)
struct npc_lord_darius_crowley_last_stand : public ScriptedAI
{
    npc_lord_darius_crowley_last_stand(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestReward(Player* player, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
    {
        using namespace LastStand;
        if (quest->GetQuestId() != QuestLastStand)
            return;

        // RoleplayCore npc_lord_darius_crowley_35566: the movie (the quest's RewardSpell 93477), then 72799.
        player->CastSpell(player, SpellLastStandComplete, true);
    }
};
// 14222 "Last Stand" at Light's Dawn Cathedral (phase 179): the Northgate Rebels 41015 stand against the walls, each
// holding the 2-3 Frenzied Stalkers 35627 beside its spawn; the player picks the stalkers off near Crowley.
// Creature damage to either is dropped (players and their pets still hit both), so the pairs hold with no
// player near, and a held stalker turns to the player on its first hit (the only threat it takes).
namespace LastStandCathedral
{
    static constexpr uint32 NpcFrenziedStalker = 35627;

    // A rebel engages only a stalker this close to its own spawn: the TDB rebels each have their stalkers
    // 1.8-8.9 yd away (world creature 377429/377437/377441/377442/377443 against the 35627 spawns).
    static constexpr float RebelHoldReach = 10.0f;

    // Ported from SAI 35627 id 0/1: below 30% health, once per engagement - Enrage 8599 and the emote.
    static constexpr uint32 SpellEnrage = 8599;
    static constexpr uint32 SayEnrage = 0;
    static constexpr uint32 EnragePct = 30;
}

// 35627 - Frenzied Stalker (cathedral, 14222's kill objective)
struct npc_frenzied_stalker_last_stand : public ScriptedAI
{
    npc_frenzied_stalker_last_stand(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _enraged = false;
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!attacker || !attacker->IsControlledByPlayer())
        {
            damage = 0;
            return;
        }

        using namespace LastStandCathedral;
        if (!_enraged && damage < me->GetHealth() && me->HealthBelowPctDamaged(EnragePct, damage))
        {
            _enraged = true;
            DoCastSelf(SpellEnrage);
            Talk(SayEnrage);
        }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    bool _enraged = false;
};

// 41015 - Northgate Rebel (cathedral)
struct npc_northgate_rebel_last_stand : public ScriptedAI
{
    npc_northgate_rebel_last_stand(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _scheduler.CancelAll();
        _scheduler.Schedule(2s, [this](TaskContext context)
        {
            // EngageWithTarget, not AttackStart: an un-engaged creature's UpdateVictim returns false.
            if (!me->IsEngaged())
                if (Creature* stalker = FindHeldStalker())
                    me->EngageWithTarget(stalker);
            context.Repeat(2s);
        });
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!attacker || !attacker->IsControlledByPlayer())
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    // The alive stalker nearest the rebel's spawn, within RebelHoldReach of it.
    Creature* FindHeldStalker() const
    {
        using namespace LastStandCathedral;
        Position const& home = me->GetHomePosition();
        std::list<Creature*> stalkers;
        me->GetCreatureListWithEntryInGrid(stalkers, NpcFrenziedStalker, RebelHoldReach + me->GetExactDist2d(home));
        Creature* best = nullptr;
        float bestDist = RebelHoldReach;
        for (Creature* stalker : stalkers)
        {
            if (!stalker->IsAlive() || !me->IsValidAttackTarget(stalker))
                continue;
            float dist = stalker->GetExactDist2d(home);
            if (dist <= bestDist)
            {
                best = stalker;
                bestDist = dist;
            }
        }
        return best;
    }

    TaskScheduler _scheduler;
};

// Quest 14336 "Kill or Be Killed" ends and 14347 "Hold the Line" starts and ends at Liam's Duskhaven post.
namespace HoldTheLine
{
    static constexpr uint32 NpcForsakenInvader = 34511;

    // Invaders this close to his post are his to engage (LoA npc_prince_liam_greymane_phase2: 16 yd).
    static constexpr float InvaderSeekRange = 16.0f;
}

// 36140 - Prince Liam Greymane (Duskhaven, 14336 ender, 14347 starter and ender)
// Without an AI the Forsaken Invaders around his post wore him down and he stayed dead for his 2 h respawn,
// so neither quest could be turned in. Retail: he stands at full health holding the invaders' aggro.
// Creature damage to him is dropped (players and their pets still hit him); the template also carries
// CREATURE_STATIC_FLAG_UNKILLABLE.
struct npc_prince_liam_greymane_duskhaven : public ScriptedAI
{
    npc_prince_liam_greymane_duskhaven(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _scheduler.CancelAll();
        _scheduler.Schedule(2s, 5s, [this](TaskContext context)
        {
            // EngageWithTarget, not AttackStart: an un-engaged creature's UpdateVictim returns false, so AttackStart
            // alone chases the invader without ever swinging.
            if (!me->IsEngaged())
                if (Creature* invader = me->FindNearestCreature(HoldTheLine::NpcForsakenInvader, HoldTheLine::InvaderSeekRange * 2.0f, true))
                    if (invader->GetDistance(me->GetHomePosition()) <= HoldTheLine::InvaderSeekRange)
                        me->EngageWithTarget(invader);
            context.Repeat(2s, 5s);
        });
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!attacker || !attacker->IsControlledByPlayer())
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    TaskScheduler _scheduler;
};

// 14395 "Gasping for Breath": the watchman rides the clicker (spell 68735 gives it vehicle id 520) and is credited
// (36450) once the carrier stands out of the water.
enum DrowningWatchman
{
    NPC_DROWNING_WATCHMAN_CREDIT   = 36450,
    SPELL_RESCUE_DROWNING_WATCHMAN = 68735,
    SPELL_DROWNING                 = 68730,
    SPELL_RIDE_VEHICLE_HARDCODED   = 46598,
    SAY_SAVED_FIRST                = 0,
    SAY_SAVED_LAST                 = 2
};

struct npc_drowning_watchman : public ScriptedAI
{
    npc_drowning_watchman(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _scheduler.CancelAll();
        _carrierGuid.Clear();
        _carriedMs = 0;
        _saved = false;
        me->SetReactState(REACT_PASSIVE);
        me->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (spellInfo->Id != SPELL_RESCUE_DROWNING_WATCHMAN || !player || !_carrierGuid.IsEmpty())
            return;

        _carrierGuid = player->GetGUID();
        _carriedMs = 0;
        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveAurasDueToSpell(SPELL_DROWNING);

        // The clicker's vehicle kit (aura 296 of the same cast) is applied in the same cast: board a moment later.
        _scheduler.Schedule(300ms, [this](TaskContext /*context*/)
        {
            Player* carrier = ObjectAccessor::GetPlayer(*me, _carrierGuid);
            if (!carrier)
            {
                me->DespawnOrUnsummon(1s);
                return;
            }
            if (carrier->GetVehicleKit())
                me->EnterVehicle(carrier);
            else
                me->CastSpell(carrier, SPELL_RIDE_VEHICLE_HARDCODED, true);
        });

        _scheduler.Schedule(1s, [this](TaskContext context)
        {
            CheckShore();
            if (!_saved && !_carrierGuid.IsEmpty())
                context.Repeat(1s);
        });
    }

    void CheckShore()
    {
        _carriedMs += 1000;
        Player* carrier = ObjectAccessor::GetPlayer(*me, _carrierGuid);

        // Dropped (carrier gone or dead, dismounted, rescue aura expired): the watchman despawns and respawns.
        if (!carrier || !carrier->IsAlive() || me->GetVehicleBase() != carrier || !carrier->HasAura(SPELL_RESCUE_DROWNING_WATCHMAN))
        {
            if (_carriedMs < 2000 && carrier && carrier->HasAura(SPELL_RESCUE_DROWNING_WATCHMAN))
                return; // still boarding
            if (carrier)
                carrier->RemoveAurasDueToSpell(SPELL_RESCUE_DROWNING_WATCHMAN);
            if (me->GetVehicleBase())
                me->ExitVehicle();
            _carrierGuid.Clear();
            me->DespawnOrUnsummon(1s);
            return;
        }

        if (_carriedMs >= 2000 && !carrier->IsInWater())
        {
            _saved = true;
            carrier->KilledMonsterCredit(NPC_DROWNING_WATCHMAN_CREDIT);
            Talk(uint8(urand(SAY_SAVED_FIRST, SAY_SAVED_LAST)), carrier);
            me->ExitVehicle();
            carrier->RemoveAurasDueToSpell(SPELL_RESCUE_DROWNING_WATCHMAN);
            _carrierGuid.Clear();
            me->DespawnOrUnsummon(4s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _carrierGuid;
    uint32 _carriedMs = 0;
    bool _saved = false;
};

// 24438 Exodus: the Stagecoach from Greymane Manor to Prince Liam (port of LoA's npc_stagecoach_harness /
// npc_stagecoach_carriage_exodus, MoP 5.4.8). The click on the parked carriage 44928 casts 72767: 73081 summons
// the Stagecoach Harness 43336 (vehicle 958: two horses and a caravan seat) and 763295 credits 44928. The harness
// carries a second 44928 (vehicle 959, the passengers) in seat 2; the summoner rides in that carriage's seat 1.
// The harness's own path 4333600 runs it to Liam, opening the manor's First Gate at the start and King's Gate at
// node 16; Lorna Crowley calls out at node 24 and the rider is set down at node 30, 4.3 yd from Liam.
namespace Exodus
{
    static constexpr uint32 NpcLornaCrowley = 51409;
    static constexpr uint32 GoFirstGate = 196401;
    static constexpr uint32 GoKingsGate = 196412;
    static constexpr uint32 PathStagecoach = 4333600;
    static constexpr int8 SeatCaravan = 2;
    static constexpr int8 SeatRider = 1;
    static constexpr int8 SeatLorna = 6;
    static constexpr uint32 NodeKingsGate = 16;
    static constexpr uint32 NodeLornaCallsOut = 24;
    static constexpr uint32 NodeSetDown = 30;
    static constexpr uint8 SayLornaUnderAttack = 0;
    static constexpr float HarnessRunSpeedRate = 1.34f;
    static constexpr uint32 NpcStagecoachHarness = 43336;
}

// The Stagecoach lines are Guide.interact.vehicle events about a bot rider; a human rider writes nothing.
static bool StagecoachBot(WorldObject const* unit)
{
    Player const* player = unit ? unit->ToPlayer() : nullptr;
    return player && player->GetSession() && player->GetSession()->IsBotSession();
}

// The bot riding `vehicle` in any seat, or nullptr.
static Player* StagecoachBotRider(Unit* vehicle)
{
    if (Vehicle* kit = vehicle->GetVehicleKit())
        for (int8 seat = 0; seat < 8; ++seat)
            if (Unit* passenger = kit->GetPassenger(seat))
                if (StagecoachBot(passenger))
                    return passenger->ToPlayer();
    return nullptr;
}

// Item 942 gate: the rider is sampled once per second for 45 s after the set-down - who moves it (the exit spline, a
// leftover transport, the bot's own walk). It runs on the rider's own event queue, so it outlives the harness.
class StagecoachRiderWatch : public BasicEvent
{
public:
    StagecoachRiderWatch(Player* rider, uint32 sample) : _rider(rider), _sample(sample) { }

    bool Execute(uint64 /*time*/, uint32 /*diff*/) override
    {
        Player* const r = _rider;
        MovementGenerator const* top = r->GetMotionMaster()->GetCurrentMovementGenerator();
        G3D::Vector3 const dest = r->movespline->Finalized() ? G3D::Vector3::zero() : r->movespline->FinalDestination();
        if (StagecoachBot(r))
            BotEvent("Guide", "interact", "vehicle").Bot(r).Str("what", "rider_watch").UInt("sample_s", _sample)
                .Int("mm_type", int32(r->GetMotionMaster()->GetCurrentMovementGeneratorType())).Int("mm_slot", int32(r->GetMotionMaster()->GetCurrentSlot()))
                .UInt("mm_prio", top ? uint32(top->Priority) : 0u).Bool("spline_final", r->movespline->Finalized()).Int("spline_id", r->movespline->GetId())
                .Real("spline_dest_x", dest.x).Real("spline_dest_y", dest.y).Real("spline_dest_z", dest.z)
                .Bool("in_vehicle", r->GetVehicle() != nullptr).UInt("vehicle_base", r->GetVehicleBase() ? r->GetVehicleBase()->GetEntry() : 0u)
                .Str("trans", r->GetTransGUID().ToString()).Real("trans_x", r->m_movementInfo.transport.pos.GetPositionX())
                .Real("trans_y", r->m_movementInfo.transport.pos.GetPositionY()).Real("trans_z", r->m_movementInfo.transport.pos.GetPositionZ())
                .Bool("state_move", r->HasUnitState(UNIT_STATE_MOVE)).Bool("movinfo_transport", !r->m_movementInfo.transport.guid.IsEmpty()).Emit();
        if (_sample < 45)
            r->m_Events.AddEventAtOffset(new StagecoachRiderWatch(r, _sample + 1), 1s);
        return true;
    }

private:
    Player* _rider;
    uint32 _sample;
};

struct npc_stagecoach_harness : public ScriptedAI
{
    npc_stagecoach_harness(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        using namespace Exodus;
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        if (Player* player = summoner->ToPlayer())
            _riderGUID = player->GetGUID();

        if (GameObject* gate = me->FindNearestGameObject(GoFirstGate, 80.0f))
            gate->UseDoorOrButton(0, false, me);

        if (StagecoachBot(summoner))
            BotEvent("Guide", "interact", "vehicle").Bot(summoner->ToPlayer()).Str("what", "harness_summoned")
                .Str("harness", me->GetGUID().ToString()).Emit();

        // The accessories (horses, the caravan and its passengers) board on the next updates; the rider is seated in the
        // caravan once it is on the harness, then the road starts.
        _scheduler.Schedule(500ms, [this](TaskContext context)
        {
            if (!SeatRider() && context.GetRepeatCounter() < 20)
            {
                context.Repeat(500ms);
                return;
            }
            context.Schedule(1s, [this](TaskContext /*start*/)
            {
                me->SetWalk(false);
                me->SetSpeedRate(MOVE_RUN, Exodus::HarnessRunSpeedRate);
                me->GetMotionMaster()->MovePath(Exodus::PathStagecoach, false);
            });
        });
    }

    Unit* Caravan() const
    {
        Vehicle* kit = me->GetVehicleKit();
        return kit ? kit->GetPassenger(Exodus::SeatCaravan) : nullptr;
    }

    Player* RiderInCaravan() const
    {
        Player* rider = ObjectAccessor::GetPlayer(*me, _riderGUID);
        Unit* caravan = Caravan();
        return rider && caravan && rider->GetVehicleBase() == caravan ? rider : nullptr;
    }

    // True once the rider is in the caravan (or cannot be: gone or dead).
    bool SeatRider()
    {
        Player* rider = ObjectAccessor::GetPlayer(*me, _riderGUID);
        if (!rider || !rider->IsAlive() || !rider->IsInWorld() || rider->GetMap() != me->GetMap())
            return true;
        Unit* caravan = Caravan();
        if (!caravan || !caravan->GetVehicleKit())
            return false;
        if (rider->GetVehicleBase() == caravan)
        {
            if (StagecoachBot(rider))
                BotEvent("Guide", "interact", "vehicle").Bot(rider).Str("what", "rider_seated").Str("harness", me->GetGUID().ToString())
                    .Str("caravan", caravan->GetGUID().ToString()).UInt("caravan_entry", caravan->GetEntry()).Int("seat", Exodus::SeatRider).Emit();
            return true;
        }
        rider->EnterVehicle(caravan, Exodus::SeatRider);
        return false;
    }

    void WaypointReached(uint32 nodeId, uint32 pathId) override
    {
        using namespace Exodus;
        if (pathId != PathStagecoach)
            return;

        Player* rider = RiderInCaravan();
        Unit* const caravan = Caravan();
        if (Player* const owner = ObjectAccessor::GetPlayer(*me, _riderGUID); StagecoachBot(owner))
            BotEvent("Guide", "interact", "vehicle").Bot(owner).Str("what", "node").Str("harness", me->GetGUID().ToString())
                .UInt("node", nodeId).Real("harness_x", me->GetPositionX()).Real("harness_y", me->GetPositionY())
                .Real("harness_z", me->GetPositionZ()).Bool("seated", rider != nullptr)
                .Real("caravan_x", caravan ? caravan->GetPositionX() : 0.0f).Real("caravan_y", caravan ? caravan->GetPositionY() : 0.0f)
                .Str("caravan_charmer", caravan ? caravan->GetCharmerGUID().ToString() : std::string("-"))
                .Str("caravan_mover", caravan && caravan->GetPlayerMovingMe() ? caravan->GetPlayerMovingMe()->GetName() : std::string("-")).Emit();

        switch (nodeId)
        {
            case NodeKingsGate:
                if (GameObject* gate = me->FindNearestGameObject(GoKingsGate, 80.0f))
                    gate->UseDoorOrButton(0, false, me);
                break;
            case NodeLornaCallsOut:
                if (Unit* caravan = Caravan())
                    if (Vehicle* kit = caravan->GetVehicleKit())
                        if (Unit* lorna = kit->GetPassenger(SeatLorna))
                            if (Creature* lornaCreature = lorna->ToCreature(); lornaCreature && lornaCreature->GetEntry() == NpcLornaCrowley)
                                lornaCreature->AI()->Talk(SayLornaUnderAttack, rider);
                break;
            case NodeSetDown:
                if (rider)
                {
                    rider->ExitVehicle();
                    if (StagecoachBot(rider))
                        BotEvent("Guide", "interact", "vehicle").Bot(rider).Str("what", "set_down").Str("harness", me->GetGUID().ToString()).Emit();
                    StagecoachRiderWatch(rider, 0).Execute(0, 0);
                }
                // The road past Liam is ~190 yd (about 20 s): a harness that has not ended its path by then is removed.
                _scheduler.Schedule(45s, [this](TaskContext /*fallback*/)
                {
                    if (Player* rider = ObjectAccessor::GetPlayer(*me, _riderGUID); StagecoachBot(rider))
                        BotEvent("Guide", "interact", "vehicle").Bot(rider).Str("what", "path_timeout").Str("harness", me->GetGUID().ToString())
                            .UInt("path", Exodus::PathStagecoach).Real("harness_x", me->GetPositionX()).Real("harness_y", me->GetPositionY())
                            .Real("harness_z", me->GetPositionZ()).Emit();
                    me->DespawnOrUnsummon();
                });
                break;
            default:
                break;
        }
    }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId != Exodus::PathStagecoach)
            return;
        if (Player* rider = ObjectAccessor::GetPlayer(*me, _riderGUID); StagecoachBot(rider))
            BotEvent("Guide", "interact", "vehicle").Bot(rider).Str("what", "path_ended").Str("harness", me->GetGUID().ToString())
                .UInt("path", pathId).Emit();
        _scheduler.CancelAll();
        me->DespawnOrUnsummon(1s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        damage = 0;
    }

    // Item 942 player-rider lines: what ends a ride before node 30 (a death, a despawn, a passenger leaving a seat).
    void JustDied(Unit* killer) override
    {
        if (Player* rider = StagecoachBotRider(me))
            BotEvent("Guide", "interact", "vehicle").Bot(rider).Str("what", "died").Str("vehicle", me->GetGUID().ToString())
                .UInt("vehicle_entry", me->GetEntry()).Str("killer", killer ? killer->GetName() : std::string("-")).Emit();
    }

    void OnDespawn() override
    {
        if (Player* rider = StagecoachBotRider(me))
            BotEvent("Guide", "interact", "vehicle").Bot(rider).Str("what", "despawn").Str("vehicle", me->GetGUID().ToString())
                .UInt("vehicle_entry", me->GetEntry()).Emit();
    }

    void PassengerBoarded(Unit* passenger, int8 seatId, bool apply) override
    {
        if (apply || !passenger)
            return;
        if (StagecoachBot(passenger))
            BotEvent("Guide", "interact", "vehicle").Bot(passenger->ToPlayer()).Str("what", "passenger_left").Str("vehicle", me->GetGUID().ToString())
                .UInt("vehicle_entry", me->GetEntry()).Int("seat", seatId).Emit();
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _riderGUID;
};

// The parked carriage (spawn 99275106) is the click target. The one riding on a harness is the passengers' car and
// no second click target. Its rider's seat does not charm it, so the rider is given no control of it: a
// SetClientControl(me) here made the rider the caravan's mover with no charm removal to undo it, and the caravan's
// ~Unit asserted (!m_playerMovingMe) when the harness despawned at the end of its path.
struct npc_stagecoach_carriage_exodus : public NullCreatureAI
{
    npc_stagecoach_carriage_exodus(Creature* creature) : NullCreatureAI(creature) { }

    void JustAppeared() override
    {
        if (me->IsSummon())
        {
            me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            me->SetImmuneToAll(true);
        }
    }


    // Item 942 player-rider lines: what ends a ride before node 30 (a death, a despawn, a passenger leaving a seat).
    void JustDied(Unit* killer) override
    {
        if (Player* rider = StagecoachBotRider(me))
            BotEvent("Guide", "interact", "vehicle").Bot(rider).Str("what", "died").Str("vehicle", me->GetGUID().ToString())
                .UInt("vehicle_entry", me->GetEntry()).Str("killer", killer ? killer->GetName() : std::string("-")).Emit();
    }

    void OnDespawn() override
    {
        if (Player* rider = StagecoachBotRider(me))
            BotEvent("Guide", "interact", "vehicle").Bot(rider).Str("what", "despawn").Str("vehicle", me->GetGUID().ToString())
                .UInt("vehicle_entry", me->GetEntry()).Emit();
    }

    void PassengerBoarded(Unit* passenger, int8 seatId, bool apply) override
    {
        if (apply || !passenger)
            return;
        if (StagecoachBot(passenger))
            BotEvent("Guide", "interact", "vehicle").Bot(passenger->ToPlayer()).Str("what", "passenger_left").Str("vehicle", me->GetGUID().ToString())
                .UInt("vehicle_entry", me->GetEntry()).Int("seat", seatId).Emit();
    }
};

// 72764, cast by the clicker at the Stagecoach Harness 73081 summoned (summon_properties_addon 3105 = RideSpell): its
// CONTROL_VEHICLE (seat -1) would seat the clicker on the harness in a horse's seat. The harness is the clicker's
// vehicle minion, which Unit::_ExitVehicle despawns as soon as its owner leaves it - so the rider's later move to the
// caravan would despawn the whole stagecoach under them. The rider is seated in the caravan by npc_stagecoach_harness.
class spell_gilneas_stagecoach_ride : public SpellScript
{
    SpellCastResult CheckCast()
    {
        if (Unit* target = GetExplTargetUnit(); target && target->GetEntry() == Exodus::NpcStagecoachHarness)
            return SPELL_FAILED_DONT_REPORT;
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_gilneas_stagecoach_ride::CheckCast);
    }
};
}

void AddSC_gilneas_chapter_1()
{
    using namespace Scripts::EasternKingdoms::Gilneas::Chapter1;

    // Creatures
    RegisterCreatureAI(npc_frightened_citizen);
    RegisterCreatureAI(npc_king_genn_greymane_save_krennan);
    RegisterCreatureAI(npc_king_greymanes_horse);
    RegisterCreatureAI(npc_krennan_aranas_rescued);
    RegisterCreatureAI(npc_gilneas_rebel_cannon);
    RegisterCreatureAI(npc_lord_darius_crowley_last_stand);
    RegisterCreatureAI(npc_frenzied_stalker_last_stand);
    RegisterCreatureAI(npc_northgate_rebel_last_stand);
    RegisterCreatureAI(npc_prince_liam_greymane_duskhaven);
    RegisterCreatureAI(npc_drowning_watchman);
    RegisterCreatureAI(npc_stagecoach_harness);
    RegisterCreatureAI(npc_stagecoach_carriage_exodus);

    // Spells
    RegisterSpellScript(spell_gilneas_knocking);
    RegisterSpellScript(spell_gilneas_rescue_krennan);
    RegisterSpellScript(spell_gilneas_stagecoach_ride);
}
