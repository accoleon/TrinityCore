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
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <map>

enum ProfessionalProtography
{
    QUEST_PROFESSIONAL_PROTOGRAPHY      = 66527,
    NPC_KILL_CREDIT_USED_TRAMPOLINE     = 193865,
    NPC_SLUMBERING_PROTO_DRAGON         = 193868,
    SPELL_KNOCKBACK_BIG                 = 372792, // client data: KNOCK_BACK, MiscValue 180, BasePoints 100, 20 yd
    SPELL_TRAMPOLINE_TIME               = 372614, // client data: JUMP_CHARGE (params 655) + PLAY_SOUND 209630
    EVENT_JUMP_VERTICAL_ENHANCEMENT     = 1
};

// The landing on the pillar top under the Slumbering Proto-Dragon: the guide's photograph point (38.77, 84.04).
// The z is read from the map at the landing; the search starts above the pillar top (the dragon stands at z 216).
Position const PillarTopLanding = { 901.289f, 1561.92f, 0.0f };
float constexpr PillarTopSearchZ = 260.0f;
Milliseconds constexpr LaunchTime = 3s;
float constexpr LaunchArcHeight = 15.0f;
// Spell::EffectKnockBack's speeds for Knockback Big: MiscValue 180 and BasePoints 100, times 0.1.
float constexpr KnockbackSpeedXY = 18.0f;
float constexpr KnockbackSpeedZ = 10.0f;

// Serverside areatrigger on the Vertical Enhancement Apparatus 376894 (The Waking Shores 38.94, 83.39).
// The client data's Trampoline Time 372614 (inferred to be the spring's launch) is a JUMP_CHARGE whose destination is
// TARGET_DEST_NEARBY_ENTRY at range 0; its jump target and JumpChargeParams 655 are in no data source, so the launch is
// a MoveJump to the pillar top: a player on Professional Protography is shot up the pillar and given the trampoline
// credit. The landing, the 3 s flight and the 15 yd arc are inferred.
struct at_waking_shores_vertical_enhancement_apparatus : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Player* player = unit->ToPlayer())
            Launch(player);
    }

    // A player already standing on the spring when the quest is accepted (or one whose jump was cut short and who fell
    // back onto it) does not enter again: the players inside are rechecked every half second.
    void OnUpdate(uint32 diff) override
    {
        if (_recheckMs > diff)
        {
            _recheckMs -= diff;
            return;
        }
        _recheckMs = RecheckIntervalMs;

        for (ObjectGuid const& guid : at->GetInsideUnits())
            if (guid.IsPlayer())
                if (Player* player = ObjectAccessor::GetPlayer(*at, guid))
                    Launch(player);
    }

private:
    static constexpr uint32 RecheckIntervalMs = 500;
    uint32 _recheckMs = RecheckIntervalMs;

    static void Launch(Player* player)
    {
        if (player->GetQuestStatus(QUEST_PROFESSIONAL_PROTOGRAPHY) != QUEST_STATUS_INCOMPLETE)
            return;

        if (!player->IsAlive() || player->IsInFlight() || player->GetVehicle() || player->HasUnitState(UNIT_STATE_JUMPING))
            return;

        Position landing = PillarTopLanding;
        float z = player->GetMap()->GetHeight(player->GetPhaseShift(), landing.GetPositionX(), landing.GetPositionY(), PillarTopSearchZ, true, PillarTopSearchZ);
        if (z <= INVALID_HEIGHT)
        {
            TC_LOG_ERROR("scripts.waking_shores", "at_waking_shores_vertical_enhancement_apparatus: no ground under the pillar landing ({}, {})", landing.GetPositionX(), landing.GetPositionY());
            return;
        }
        landing.m_positionZ = z;
        landing.SetOrientation(player->GetAbsoluteAngle(landing));

        player->KilledMonsterCredit(NPC_KILL_CREDIT_USED_TRAMPOLINE);
        player->GetMotionMaster()->MoveJump(EVENT_JUMP_VERTICAL_ENHANCEMENT, landing, LaunchTime, LaunchArcHeight, {}, {}, false, true);
        TC_LOG_INFO("scripts.waking_shores", "Vertical Enhancement Apparatus: {} launched to the pillar top ({:.1f}, {:.1f}, {:.1f})",
            player->GetName(), landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ());
    }
};

// 372815 - Catalog (Wulferd's Award-Winning Camera)
// Photographing the Slumbering Proto-Dragon 193868 wakes it and it knocks the photographer off the pillar with
// Knockback Big [DNT] 372792's speeds, from the dragon (its SmartAI gives the photograph credit). The knockback is
// applied here, not cast: Knockback Big cast by the dragon or by the photographer hits no one (its area search drops
// the target; the cause is not traced). The knockback on the photograph is inferred from the quest text and the guide.
class spell_wulferd_camera_catalog : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* dragon = GetHitUnit();
        Player* photographer = GetCaster()->ToPlayer();
        if (!dragon || !photographer || dragon->GetEntry() != NPC_SLUMBERING_PROTO_DRAGON)
            return;

        photographer->KnockbackFrom(dragon->GetPosition(), KnockbackSpeedXY, KnockbackSpeedZ, float(M_PI), nullptr, SPELL_KNOCKBACK_BIG);
        TC_LOG_INFO("scripts.waking_shores", "Slumbering Proto-Dragon: {} photographed it and is knocked off the pillar", photographer->GetName());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_wulferd_camera_catalog::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

enum EggCitedForTheFuture
{
    SPELL_PULLING_WEEDS                 = 375390, // client data: Overgrown Weeds 377231's player-cast goober spell
    SPELL_KILL_CREDIT_WEEDS_01          = 374683, // client data: KILL_CREDIT 190801 + KILL_CREDIT 191277 (Weeds In General)
    SPELL_PULLING_WEEDS_TETHER          = 375392, // client data: Pulling Weeds [DNT], a channelled dummy aura
};

// The distance from the point the pull started at which the weeds come out of the ground. The client data names no
// distance (its periodic dummy ticks every 200 ms with no radius); Zygor's tip is "run away from them to pull them out".
constexpr float WeedsPullDistance = 8.0f;

// 375390 - Pulling Weeds (Overgrown Weeds 377231)
// The user channels the weeds (a 50% slow, a periodic dummy every 200 ms) and pulls them out by walking away: the first tick
// at WeedsPullDistance or more from where the aura started casts the Weeds 01 kill credit 374683 and ends the pull.
// The aura's interrupt flags do not include moving, so the walk keeps it; it expires after 20 s without a credit.
class spell_waking_shores_pulling_weeds : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_KILL_CREDIT_WEEDS_01 });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _pullStart = GetTarget()->GetPosition();
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (target->GetExactDist2d(_pullStart) < WeedsPullDistance)
            return;

        target->CastSpell(target, SPELL_KILL_CREDIT_WEEDS_01, true);
        TC_LOG_INFO("scripts.waking_shores", "Overgrown Weeds: {} pulled the weeds out {:.1f} yd from the pull start",
            target->GetName(), target->GetExactDist2d(_pullStart));
        Remove();
        // The pull ends the channel and its tether (375392, force-cast by the channel's effect 3), which otherwise
        // run their full 20 s.
        target->RemoveAurasDueToSpell(SPELL_PULLING_WEEDS_TETHER);
        target->InterruptSpell(CURRENT_CHANNELED_SPELL, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_waking_shores_pulling_weeds::HandleApply, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_waking_shores_pulling_weeds::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    Position _pullStart;
};

namespace ShadowOfHisWings
{
    enum Ids : uint32
    {
        QUEST_THE_SHADOW_OF_HIS_WINGS   = 65691,
        OBJECTIVE_CYGENOTH_CONFRONTED   = 423423,

        NPC_CYGENOTH                    = 186118,
        NPC_AYASANTH                    = 186135,
        NPC_INGOT                       = 196349,

        SPELL_CORRUPTED_INFUSION        = 394166,
        SPELL_MIND_FLAY                 = 394167,
        SPELL_WORLDBREAKERS_WRATH       = 394262,
        SPELL_CRIMSON_FLAME             = 394275
    };

    enum Texts : uint8
    {
        SAY_CYGENOTH_SILENCE            = 0,
        SAY_CYGENOTH_POWERS             = 1,

        SAY_AYASANTH_CHARADE            = 0,
        SAY_AYASANTH_AFTERMATH          = 1
    };

    enum Data : uint32
    {
        DATA_BOUND                      = 1
    };

    // Estimates: the distances, the helpers' places beside the player, and in npc_cygenoth the length of the dialogue and the
    // time between two casts of a spell.
    float constexpr ConfrontRange = 45.0f;
    float constexpr ConfrontHeight = 15.0f;
    float constexpr FightRange = 90.0f;
    float constexpr CastDistance = 25.0f;
    float constexpr CompanionFollowDistance = 3.0f;
    float constexpr CompanionCatchUpDistance = 60.0f;
    float constexpr CompanionSearchRange = 150.0f;

    bool OnQuest(Player const* player)
    {
        return player->GetQuestStatus(QUEST_THE_SHADOW_OF_HIS_WINGS) == QUEST_STATUS_INCOMPLETE;
    }

    Creature* FindOwn(Player const* player, uint32 entry)
    {
        std::list<Creature*> creatures;
        player->GetCreatureListWithEntryInGrid(creatures, entry, CompanionSearchRange);
        for (Creature* creature : creatures)
            if (creature->GetPrivateObjectOwner() == player->GetGUID() && creature->IsAlive())
                return creature;
        return nullptr;
    }

    void SummonCompanions(Player* player)
    {
        for (uint32 entry : { NPC_AYASANTH, NPC_INGOT })
            if (!FindOwn(player, entry))
                player->SummonCreature(entry, player->GetNearPosition(CompanionFollowDistance, entry == NPC_AYASANTH ? float(M_PI) * 0.75f : float(M_PI) * 1.25f),
                    TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player->GetGUID());
    }
}

// 186118 - Cygenoth
// The spawn offers its fight to each player on the quest who comes near; the fight itself is the player's personal clone.
struct npc_cygenoth : public ScriptedAI
{
    npc_cygenoth(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _scheduler.CancelAll();
        me->RemoveAurasDueToSpell(ShadowOfHisWings::SPELL_CORRUPTED_INFUSION);
        _saidPowers = false;
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || !me->IsPrivateObject())
            return;

        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        me->SetFacingToObject(player);
        ShadowOfHisWings::SummonCompanions(player);

        bool const heardBefore = player->GetQuestObjectiveData(ShadowOfHisWings::QUEST_THE_SHADOW_OF_HIS_WINGS, ShadowOfHisWings::OBJECTIVE_CYGENOTH_CONFRONTED) > 0;
        if (!heardBefore)
            _dialogue.Schedule(2s, [this](TaskContext const&)
            {
                if (Player* owner = GetOwner())
                    if (Creature* ayasanth = ShadowOfHisWings::FindOwn(owner, ShadowOfHisWings::NPC_AYASANTH))
                        ayasanth->AI()->Talk(ShadowOfHisWings::SAY_AYASANTH_CHARADE, owner);
            });
        _dialogue.Schedule(heardBefore ? 2s : 8s, [this](TaskContext const&) { BeginFight(); });
    }

    // A player on the quest fights the personal clone, and the clone fights that player, not the helpers.
    bool CanAIAttack(Unit const* target) const override
    {
        if (me->IsPrivateObject())
            return target->GetEntry() != ShadowOfHisWings::NPC_AYASANTH && target->GetEntry() != ShadowOfHisWings::NPC_INGOT;
        Player const* player = target->GetCharmerOrOwnerPlayerOrPlayerItself();
        return !player || player->GetQuestStatus(ShadowOfHisWings::QUEST_THE_SHADOW_OF_HIS_WINGS) == QUEST_STATUS_NONE;
    }

    // He fights with spells and keeps his place while his target is in reach of them.
    void AttackStart(Unit* who) override
    {
        AttackStartCaster(who, ShadowOfHisWings::CastDistance);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _scheduler.Schedule(2s, [this](TaskContext& task) { Cast(task, ShadowOfHisWings::SPELL_CRIMSON_FLAME, 9s); });
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_saidPowers || !me->HealthBelowPctDamaged(15, damage))
            return;
        _saidPowers = true;
        if (Player* owner = GetOwner())
            Talk(ShadowOfHisWings::SAY_CYGENOTH_POWERS, owner);

        // Mind Flay and Worldbreaker's Wrath need the infusion on their caster, and Crimson Flame cannot be cast with it.
        _scheduler.CancelAll();
        _scheduler.Schedule(100ms, [this](TaskContext& task)
        {
            if (!me->HasAura(ShadowOfHisWings::SPELL_CORRUPTED_INFUSION))
            {
                if (!me->GetCurrentSpell(CURRENT_GENERIC_SPELL) || me->GetCurrentSpell(CURRENT_GENERIC_SPELL)->GetSpellInfo()->Id != ShadowOfHisWings::SPELL_CORRUPTED_INFUSION)
                {
                    me->InterruptNonMeleeSpells(false);
                    DoCastSelf(ShadowOfHisWings::SPELL_CORRUPTED_INFUSION);
                }
                task.Repeat(250ms);
                return;
            }
            _scheduler
                .Schedule(500ms, [this](TaskContext& next) { Cast(next, ShadowOfHisWings::SPELL_MIND_FLAY, 15s); })
                .Schedule(9s, [this](TaskContext& next) { Cast(next, ShadowOfHisWings::SPELL_WORLDBREAKERS_WRATH, 15s); });
        });
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (me->IsPrivateObject())
            EndFight();
        else
            ScriptedAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _scheduler.CancelAll();
        if (Player* owner = GetOwner())
        {
            BindAyasanth(false);
            if (Creature* ayasanth = ShadowOfHisWings::FindOwn(owner, ShadowOfHisWings::NPC_AYASANTH))
                ayasanth->AI()->Talk(ShadowOfHisWings::SAY_AYASANTH_AFTERMATH, owner);
        }
        me->DespawnOrUnsummon(30s, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsPrivateObject())
            OfferFights(diff);
        else if (me->IsAlive())
        {
            Player const* owner = GetOwner();
            if (!owner || !owner->IsAlive() || !me->IsWithinDist(owner, ShadowOfHisWings::FightRange) || !ShadowOfHisWings::OnQuest(owner))
            {
                EndFight();
                return;
            }
            _dialogue.Update(diff);
        }

        if (!UpdateVictim())
            return;

        _scheduler.Update(diff);
    }

private:
    Player* GetOwner() const
    {
        return me->IsPrivateObject() ? ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner()) : nullptr;
    }

    void Cast(TaskContext& task, uint32 spellId, Milliseconds again)
    {
        if (me->HasUnitState(UNIT_STATE_CASTING))
        {
            task.Repeat(500ms);
            return;
        }
        DoCastVictim(spellId);
        task.Repeat(again);
    }

    void OfferFights(uint32 diff)
    {
        _offerTimer += diff;
        if (_offerTimer < 1000)
            return;
        _offerTimer = 0;

        std::erase_if(_fights, [this](std::pair<ObjectGuid const, ObjectGuid> const& fight)
        {
            return !ObjectAccessor::GetPlayer(*me, fight.first) || !ObjectAccessor::GetCreature(*me, fight.second);
        });

        std::vector<Player*> players;
        me->GetPlayerListInGrid(players, ShadowOfHisWings::ConfrontRange);
        for (Player* player : players)
        {
            if (!ShadowOfHisWings::OnQuest(player) || _fights.contains(player->GetGUID())
                || std::fabs(player->GetPositionZ() - me->GetPositionZ()) > ShadowOfHisWings::ConfrontHeight || !me->IsWithinLOSInMap(player))
                continue;
            if (TempSummon const* clone = me->SummonPersonalClone(me->GetHomePosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player))
                _fights[player->GetGUID()] = clone->GetGUID();
        }
    }

    void BeginFight()
    {
        Player* owner = GetOwner();
        if (!owner)
            return;
        Talk(ShadowOfHisWings::SAY_CYGENOTH_SILENCE, owner);
        BindAyasanth(true);
        owner->KilledMonsterCredit(ShadowOfHisWings::NPC_CYGENOTH, me->GetGUID());
        me->SetImmuneToAll(false);
        me->SetReactState(REACT_AGGRESSIVE);
        AttackStart(owner);
    }

    void EndFight()
    {
        BindAyasanth(false);
        me->DespawnOrUnsummon();
    }

    void BindAyasanth(bool bound) const
    {
        if (Player const* owner = GetOwner())
            if (Creature* ayasanth = ShadowOfHisWings::FindOwn(owner, ShadowOfHisWings::NPC_AYASANTH))
                ayasanth->AI()->SetData(ShadowOfHisWings::DATA_BOUND, bound ? 1 : 0);
    }

    TaskScheduler _scheduler;
    TaskScheduler _dialogue;
    std::map<ObjectGuid /*player*/, ObjectGuid /*clone*/> _fights;
    uint32 _offerTimer = 0;
    bool _saidPowers = false;
};

// 186135 - Ayasanth, 196349 - Ingot
// They go with their player until the quest is turned in and fight what the player fights.
struct npc_shadow_of_his_wings_companion : public ScriptedAI
{
    npc_shadow_of_his_wings_companion(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Player const* player = summoner->ToPlayer())
        {
            me->SetReactState(REACT_PASSIVE);
            me->SetFaction(player->GetFaction());
            Follow();
        }
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (id != ShadowOfHisWings::DATA_BOUND)
            return;
        _bound = value != 0;
        me->SetControlled(_bound, UNIT_STATE_STUNNED);
    }

    // The quest is the player's fight: a helper stays with one health point.
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage >= me->GetHealth())
            damage = uint32(me->GetHealth() - 1);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        me->CombatStop(true);
        Follow();
    }

    void UpdateAI(uint32 diff) override
    {
        _checkTimer += diff;
        if (_checkTimer < 500)
            return;
        _checkTimer = 0;

        Player* owner = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner());
        if (!owner || !me->IsPrivateObject())
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (!ShadowOfHisWings::OnQuest(owner) && owner->GetQuestStatus(ShadowOfHisWings::QUEST_THE_SHADOW_OF_HIS_WINGS) != QUEST_STATUS_COMPLETE)
        {
            if (!_leaving)
                me->DespawnOrUnsummon(20s);
            _leaving = true;
            return;
        }
        if (_bound)
            return;
        if (!me->IsWithinDist(owner, ShadowOfHisWings::CompanionCatchUpDistance))
        {
            if (!owner->IsFlying() && owner->IsAlive())
            {
                me->CombatStop(true);
                me->NearTeleportTo(owner->GetPosition());
                Follow();
            }
            return;
        }

        // Cygenoth's fight is the player's own; a helper first draws off whoever else has joined it.
        Unit* target = owner->GetVictim();
        for (Unit* attacker : owner->getAttackers())
            if (!target || attacker->GetEntry() != ShadowOfHisWings::NPC_CYGENOTH)
                target = attacker;
        if (target && target->IsAlive() && me->IsValidAttackTarget(target) && owner->IsEngagedBy(target))
        {
            if (me->GetVictim() != target)
                AttackStart(target);
            if (target->GetEntry() != ShadowOfHisWings::NPC_CYGENOTH && target->GetVictim() == owner && target->CanHaveThreatList())
            {
                target->GetThreatManager().AddThreat(me, 1.0f, nullptr, true, true);
                target->GetThreatManager().MatchUnitThreatToHighestThreat(me);
            }
        }
        else if (me->GetVictim())
            EnterEvadeMode(EvadeReason::Other);
    }

private:
    void Follow()
    {
        if (Player* owner = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner()))
            me->GetMotionMaster()->MoveFollow(owner, ShadowOfHisWings::CompanionFollowDistance,
                ChaseAngle(me->GetEntry() == ShadowOfHisWings::NPC_AYASANTH ? float(M_PI) * 0.75f : float(M_PI) * 1.25f));
    }

    uint32 _checkTimer = 0;
    bool _bound = false;
    bool _leaving = false;
};

// 65691 - The Shadow of His Wings
class quest_the_shadow_of_his_wings : public QuestScript
{
public:
    quest_the_shadow_of_his_wings() : QuestScript("quest_the_shadow_of_his_wings") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus oldStatus, QuestStatus newStatus) override
    {
        if (oldStatus == QUEST_STATUS_NONE && newStatus == QUEST_STATUS_INCOMPLETE)
            ShadowOfHisWings::SummonCompanions(player);
    }
};

void AddSC_zone_the_waking_shores()
{
    RegisterAreaTriggerAI(at_waking_shores_vertical_enhancement_apparatus);
    RegisterSpellScript(spell_wulferd_camera_catalog);
    RegisterSpellScript(spell_waking_shores_pulling_weeds);
    RegisterCreatureAI(npc_cygenoth);
    RegisterCreatureAI(npc_shadow_of_his_wings_companion);
    new quest_the_shadow_of_his_wings();
}
