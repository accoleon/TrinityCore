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

#include "CellImpl.h"
#include "Containers.h"
#include "Creature.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "ItemBonusMgr.h"
#include "Log.h"
#include "Loot.h"
#include "LootMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace Scripts::QuelThalas::CoiledIslePrey
{
namespace Spells
{
    // The curse and its torments
    static constexpr uint32 CurseOfTheIsle      = 1302988;
    static constexpr uint32 ActivePreyHunt      = 1277861;
    static constexpr uint32 ToxicSnareNet       = 1286728;
    static constexpr uint32 CorpseSnakes        = 1297434;
    static constexpr uint32 Dazed               = 1604;

    // Ral'kala
    static constexpr uint32 DelayedDemise       = 1297618;
    static constexpr uint32 ChainLightning      = 1287731;
    static constexpr uint32 EarthTombCast       = 1287737;
    static constexpr uint32 EarthTomb           = 1287741;
    static constexpr uint32 FireBarrageImpact   = 1280118;
    static constexpr uint32 FireBarrageLava     = 1287796;
    static constexpr uint32 CallSnakes          = 1287866;
    static constexpr uint32 CallSnakesSummon    = 1287868;
}

namespace Creatures
{
    static constexpr uint32 Ralkala                 = 258928;
    static constexpr uint32 LavaPool                = 190699;
    static constexpr uint32 WildSnake               = 262439;
    static constexpr uint32 EarthTomb               = 262353;
    static constexpr uint32 CreditCurseAccepted     = 267632;
    static constexpr uint32 CreditRock              = 265318;
    static constexpr uint32 CreditRockHidden        = 265323;
}

static constexpr uint32 ItemOssifiedRelic = 274422;

static bool IsCursed(Player const* player)
{
    return player->HasAura(Spells::CurseOfTheIsle);
}

// 266481 - Image of Astalor Bloodsworn
struct npc_image_of_astalor_coiled_isle : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    enum Options : uint32
    {
        OPTION_ACCEPT_CURSE = 0,
        OPTION_END_CURSE    = 1
    };

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        CloseGossipMenuFor(player);

        if (gossipListId == OPTION_END_CURSE)
        {
            player->RemoveAurasDueToSpell(Spells::CurseOfTheIsle);
            TC_LOG_INFO("scripts.prey", "Coiled Isle: {} ended the curse", player->GetName());
            return true;
        }

        if (gossipListId != OPTION_ACCEPT_CURSE)
            return true;

        if (player->HasAura(Spells::ActivePreyHunt))
        {
            me->Whisper("You cannot bear the island's curse during an active hunt.", LANG_UNIVERSAL, player);
            TC_LOG_INFO("scripts.prey", "Coiled Isle: {} refused the curse, active hunt", player->GetName());
            return true;
        }

        player->CastSpell(player, Spells::CurseOfTheIsle, true);
        if (IsCursed(player))
        {
            player->KilledMonsterCredit(Creatures::CreditCurseAccepted);
            TC_LOG_INFO("scripts.prey", "Coiled Isle: {} accepted the curse", player->GetName());
        }
        return true;
    }
};

// Ossified Rock beside Sanctum Attendant Ethrandil
struct go_coiled_isle_ossified_rock : public GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool OnGossipHello(Player* player) override
    {
        player->KilledMonsterCredit(Creatures::CreditRock);
        player->KilledMonsterCredit(Creatures::CreditRockHidden);
        return true;
    }
};

// 652482, 653064, 673863 - Ossified Relic
struct go_coiled_isle_ossified_relic : public GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool OnGossipHello(Player* player) override
    {
        if (IsCursed(player))
        {
            TC_LOG_INFO("scripts.prey", "Coiled Isle: {} opened relic {} while cursed", player->GetName(), me->GetSpawnId());
            return false;
        }

        TC_LOG_INFO("scripts.prey", "Coiled Isle: {} refused relic {}, not cursed", player->GetName(), me->GetSpawnId());
        return true;
    }
};

// 1297148 - [DNT] Pack Ambush Heartbeat, 1297146 - [DNT] Toxic Snare Heartbeat
// The tick strikes a player in combat with the chance the effect's points give; the triggered spell's own cooldown spaces two of them.
class spell_coiled_isle_torment_heartbeat : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ spellInfo->GetEffect(EFFECT_0).TriggerSpell });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        uint32 const spellId = aurEff->GetSpellEffectInfo().TriggerSpell;
        if (!target->IsAlive() || !target->IsInCombat() || target->GetSpellHistory()->HasCooldown(spellId) || !roll_chance(aurEff->GetAmount()))
            return;

        target->GetSpellHistory()->AddCooldown(spellId, 0, Milliseconds(sSpellMgr->AssertSpellInfo(spellId, DIFFICULTY_NONE)->RecoveryTime));
        target->CastSpell(target, spellId, TRIGGERED_FULL_MASK);
        TC_LOG_INFO("scripts.prey", "Coiled Isle: torment {} on {}", spellId, target->GetName());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_coiled_isle_torment_heartbeat::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE);
    }
};

// 1297304 - [DNT] Corpse Snake Heartbeat
class spell_coiled_isle_corpse_snake_heartbeat : public AuraScript
{
    static constexpr float CorpseRange = 20.0f;
    static constexpr uint32 SnakeCount = 3;
    static constexpr Milliseconds SnakeDuration = 20s;

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        if (!target->IsAlive() || target->GetSpellHistory()->HasCooldown(Spells::CorpseSnakes))
            return;

        std::list<Creature*> creatures;
        target->GetCreatureListWithOptionsInGrid(creatures, CorpseRange, { .IsAlive = FindCreatureAliveState::Dead, .IsSummon = false });
        auto corpse = std::ranges::find_if(creatures, [&](Creature const* creature) { return !creature->IsFriendlyTo(target); });
        if (corpse == creatures.end())
            return;

        target->GetSpellHistory()->AddCooldown(Spells::CorpseSnakes, 0, Milliseconds(sSpellMgr->AssertSpellInfo(Spells::CorpseSnakes, DIFFICULTY_NONE)->RecoveryTime));
        for (uint32 i = 0; i < SnakeCount; ++i)
            target->SummonCreature(Creatures::WildSnake, (*corpse)->GetRandomNearPosition(2.0f), TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, SnakeDuration);
        TC_LOG_INFO("scripts.prey", "Coiled Isle: torment {} on {}, corpse of {}", Spells::CorpseSnakes, target->GetName(), (*corpse)->GetEntry());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_coiled_isle_corpse_snake_heartbeat::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// Nature damage of a share of the target's maximum health, logged as spellId.
static void DealVenomDamage(Creature* source, Unit* target, uint32 spellId, float healthPct)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!spellInfo || target->IsImmunedToDamage(source, spellInfo))
        return;

    SpellNonMeleeDamage damage(source, target, spellInfo, { 0, 0 }, SPELL_SCHOOL_MASK_NATURE);
    damage.damage = uint32(target->CountPctFromMaxHealth(healthPct));
    source->SendSpellNonMeleeDamageLog(&damage);
    source->DealSpellDamage(&damage, false);
}

// 261795 - Pack Hunter, 261796 - Pack Scout, 262439 - Wild Snake
struct npc_coiled_isle_ambusher : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    static constexpr float VenomRange = 5.0f;
    static constexpr float VenomHealthPct = 5.0f;

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Player* player = summoner->ToPlayer())
        {
            _fromCorpse = me->GetEntry() == Creatures::WildSnake;
            AttackStart(player);
        }
        else if (Creature* boss = summoner->ToCreature())
            if (Unit* target = boss->AI()->SelectTarget(SelectTargetMethod::Random, 0, 60.0f, true))
                AttackStart(target);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (!_fromCorpse)
            return;

        std::vector<Player*> players;
        me->GetPlayerListInGrid(players, VenomRange);
        for (Player* player : players)
            DealVenomDamage(me, player, Spells::CorpseSnakes, VenomHealthPct);
    }

private:
    bool _fromCorpse = false;
};

// 261732 - Toxic Snare
struct npc_coiled_isle_toxic_snare : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    static constexpr Milliseconds ArmTime = 1500ms;
    static constexpr float TriggerRange = 3.0f;
    static constexpr float HealthPct = 5.0f;

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetControlled(true, UNIT_STATE_ROOT);
        _scheduler.Schedule(ArmTime, [this](TaskContext task)
        {
            Player* player = me->SelectNearestPlayer(TriggerRange);
            if (!player || !player->IsAlive())
            {
                task.Repeat(250ms);
                return;
            }

            DealVenomDamage(me, player, Spells::ToxicSnareNet, HealthPct);
            me->CastSpell(player, Spells::Dazed, true);
            me->DespawnOrUnsummon();
        });
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
    TaskScheduler _scheduler;
};

// 265151 - Haunted Brazier
enum BrazierActions
{
    ACTION_RALKALA_GONE = 1
};

struct npc_haunted_brazier : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    static constexpr int32 RelicsNeeded = 100;
    static constexpr std::array<uint32, 4> OfferingSizes = { 1, 5, 10, 50 };
    static constexpr Milliseconds SummonDelay = 6s;
    static constexpr Milliseconds ResetDelay = 30s;

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, RelicsNeeded);
        ResetOfferings();
    }

    bool OnGossipHello(Player* player) override
    {
        if (!IsCursed(player))
        {
            CloseGossipMenuFor(player);
            return true;
        }

        player->TalkedToCreature(me->GetEntry(), me->GetGUID());
        return false;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        CloseGossipMenuFor(player);
        if (gossipListId >= OfferingSizes.size() || !IsCursed(player) || _offered >= RelicsNeeded)
            return true;

        uint32 const count = std::min<uint32>(OfferingSizes[gossipListId], RelicsNeeded - _offered);
        if (!player->HasItemCount(ItemOssifiedRelic, count))
            return true;

        player->DestroyItemCount(ItemOssifiedRelic, count, true);
        _contributors.insert(player->GetGUID());
        _offered += count;
        me->SetPower(POWER_ENERGY, _offered);
        me->TextEmote(Trinity::StringFormat("The Haunted Brazier has consumed {} of {} Ossified Relics.", _offered, RelicsNeeded), nullptr, false);
        TC_LOG_INFO("scripts.prey", "Haunted Brazier {}: {} offered {} relics, {}/{} from {} players", me->GetSpawnId(), player->GetName(), count,
            _offered, RelicsNeeded, _contributors.size());

        if (_offered >= RelicsNeeded)
        {
            me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
            _scheduler.Schedule(SummonDelay, [this](TaskContext /*task*/) { SummonRalkala(); });
        }
        return true;
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_RALKALA_GONE)
            _scheduler.Schedule(ResetDelay, [this](TaskContext /*task*/) { ResetOfferings(); });
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
    void SummonRalkala();

    void ResetOfferings()
    {
        _offered = 0;
        _contributors.clear();
        me->SetPower(POWER_ENERGY, 0);
        me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->SetVisible(true);
        TC_LOG_INFO("scripts.prey", "Haunted Brazier {}: ready", me->GetSpawnId());
    }

    int32 _offered = 0;
    GuidSet _contributors;
    TaskScheduler _scheduler;
};

// 258928 - Ral'kala, Terror of the Isle
enum RalkalaMisc
{
    SAY_APPEAR              = 0,

    EVENT_CHAIN_LIGHTNING   = 1,
    EVENT_EARTH_TOMB,
    EVENT_FIRE_BARRAGE,
    EVENT_FIRE_BARRAGE_ORB,
    EVENT_CALL_SNAKES,
    EVENT_NOT_ENGAGED
};

struct npc_ralkala : public ScriptedAI
{
    npc_ralkala(Creature* creature) : ScriptedAI(creature), _summons(creature) { }

    // One cycle, read from a video of a whole fight: Chain Lightning at 3 and 37 s, Earth Tomb at 11 s, Fire Barrage at 25.5 s and
    // Call Snakes at 41 s after the engage, all again 47 s later.
    static constexpr Milliseconds Cycle = 47s;
    static constexpr Milliseconds FireBarrageCastTime = 2s;
    static constexpr Milliseconds FireBarrageOrbInterval = 400ms;
    static constexpr uint32 FireBarrageOrbs = 5;
    static constexpr Milliseconds LavaDuration = 20s;
    static constexpr Milliseconds NotEngagedDespawn = 30s;
    static constexpr float LavaRange = 5.0f;
    static constexpr Milliseconds LavaCheckInterval = 500ms;
    static constexpr float FightRange = 100.0f;

    void SetContributors(GuidSet const& contributors, ObjectGuid brazier)
    {
        _contributors = contributors;
        _brazier = brazier;
    }

    void JustAppeared() override
    {
        me->SetCorpseDelay(300, true);
        me->SetCanHaveLoot(false);  // the core rewards whoever tapped her; JustDied rewards the contributors
        DoCastSelf(Spells::DelayedDemise, true);
        Talk(SAY_APPEAR);
        _events.ScheduleEvent(EVENT_NOT_ENGAGED, NotEngagedDespawn);
    }

    void EngageNearestContributor()
    {
        Player* nearest = nullptr;
        for (ObjectGuid const& guid : _contributors)
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                if (player->IsAlive() && me->IsWithinDist(player, 40.0f) && (!nearest || me->GetDistance(player) < me->GetDistance(nearest)))
                    nearest = player;
        if (nearest)
            AttackStart(nearest);
    }

    void JustEngagedWith(Unit* who) override
    {
        TC_LOG_INFO("scripts.prey", "Ral'kala {}: engaged by {}, health {}", me->GetGUID().ToString(), who->GetName(), me->GetMaxHealth());
        _events.Reset();
        _events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, 3s);
        _events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, 37s);
        _events.ScheduleEvent(EVENT_EARTH_TOMB, 11s);
        _events.ScheduleEvent(EVENT_FIRE_BARRAGE, 25500ms);
        _events.ScheduleEvent(EVENT_CALL_SNAKES, 41s);
        _lavaCheck = LavaCheckInterval;
        _engaged = GameTime::Now();
    }

    void JustSummoned(Creature* summon) override { _summons.Summon(summon); }
    void SummonedCreatureDespawn(Creature* summon) override { _summons.Despawn(summon); }

    void JustDied(Unit* /*killer*/) override
    {
        TC_LOG_INFO("scripts.prey", "Ral'kala {}: killed after {:.1f} s, {} contributors", me->GetGUID().ToString(), SecondsEngaged(),
            _contributors.size());
        RewardContributors();
        EndFight();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        TC_LOG_INFO("scripts.prey", "Ral'kala {}: gone (reason {}) at {:.1f}% health", me->GetGUID().ToString(), uint32(why), me->GetHealthPct());
        EndFight();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        UpdateLava(diff);

        if (!me->IsEngaged())
        {
            if (_events.ExecuteEvent() == EVENT_NOT_ENGAGED)
                EnterEvadeMode(EvadeReason::NoHostiles);
            return;
        }

        if (!UpdateVictim())
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_CHAIN_LIGHTNING:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 60.0f, true))
                    Cast(target, Spells::ChainLightning);
                _events.Repeat(Cycle);
                break;
            case EVENT_EARTH_TOMB:
                Cast(me, Spells::EarthTombCast);
                _events.Repeat(Cycle);
                break;
            case EVENT_FIRE_BARRAGE:
                TC_LOG_INFO("scripts.prey", "Ral'kala {}: {:.1f} s, cast {}", me->GetGUID().ToString(), SecondsEngaged(), Spells::FireBarrageLava);
                me->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST_OMNI);
                _orbs = 0;
                _events.ScheduleEvent(EVENT_FIRE_BARRAGE_ORB, FireBarrageCastTime);
                _events.Repeat(Cycle);
                break;
            case EVENT_FIRE_BARRAGE_ORB:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 60.0f, true))
                {
                    Position const spot = target->GetPosition();
                    me->CastSpell(spot, Spells::FireBarrageImpact, true);
                    if (Creature* pool = me->SummonCreature(Creatures::LavaPool, spot, TEMPSUMMON_TIMED_DESPAWN, LavaDuration))
                    {
                        pool->SetReactState(REACT_PASSIVE);
                        pool->SetUninteractible(true);
                        pool->SetControlled(true, UNIT_STATE_ROOT);
                    }
                }
                if (++_orbs < FireBarrageOrbs)
                    _events.Repeat(FireBarrageOrbInterval);
                break;
            case EVENT_CALL_SNAKES:
                Cast(me, Spells::CallSnakes);
                _events.Repeat(Cycle);
                break;
            default:
                break;
        }
    }

private:
    void Cast(Unit* target, uint32 spellId)
    {
        SpellCastResult const result = DoCast(target, spellId);
        TC_LOG_INFO("scripts.prey", "Ral'kala {}: {:.1f} s, cast {} on {}, result {}", me->GetGUID().ToString(), SecondsEngaged(), spellId,
            target->GetName(), uint32(result));
    }

    double SecondsEngaged() const { return duration_cast<FloatSeconds>(GameTime::Now() - _engaged).count(); }

    // The loot and the kill credit go to those who burned a relic in this brazier, whoever dealt the damage.
    void RewardContributors()
    {
        GuidUnorderedSet rewarded;
        for (ObjectGuid const& guid : _contributors)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, guid);
            if (!player || !me->IsWithinDist(player, FightRange))
                continue;

            Loot* loot = new Loot(me->GetMap(), me->GetGUID(), LOOT_CORPSE, nullptr);
            loot->FillLoot(me->GetLootId(), LootTemplates_Creature, player, true, false, me->GetLootMode(),
                ItemBonusMgr::GetContextForPlayer(me->GetMap()->GetMapDifficulty(), player));
            me->m_personalLoot[guid].reset(loot);
            rewarded.insert(guid);
            player->KilledMonster(me);
            TC_LOG_INFO("scripts.prey", "Ral'kala {}: credit and loot for {}", me->GetGUID().ToString(), player->GetName());
        }

        me->SetTapList(std::move(rewarded));
        if (!me->IsFullyLooted())
            me->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
    }

    // A player burns while at least one pool is under him.
    void UpdateLava(uint32 diff)
    {
        if (!me->IsEngaged())
            return;

        _lavaCheck -= Milliseconds(diff);
        if (_lavaCheck > 0ms)
            return;
        _lavaCheck = LavaCheckInterval;

        std::vector<Creature*> pools;
        for (ObjectGuid const& guid : _summons)
            if (guid.GetEntry() == Creatures::LavaPool)
                if (Creature* pool = ObjectAccessor::GetCreature(*me, guid))
                    pools.push_back(pool);

        std::vector<Player*> players;
        me->GetPlayerListInGrid(players, FightRange);
        for (Player* player : players)
        {
            bool const burning = player->HasAura(Spells::FireBarrageLava, me->GetGUID());
            bool const inPool = player->IsAlive()
                && std::ranges::any_of(pools, [&](Creature const* pool) { return pool->GetExactDist2d(player) <= LavaRange; });
            if (inPool == burning)
                continue;

            if (inPool)
                me->CastSpell(player, Spells::FireBarrageLava, true);
            else
                player->RemoveAurasDueToSpell(Spells::FireBarrageLava, me->GetGUID());
            TC_LOG_INFO("scripts.prey", "Ral'kala {}: {:.1f} s, {} {} the lava", me->GetGUID().ToString(), SecondsEngaged(), player->GetName(),
                inPool ? "enters" : "leaves");
        }
    }

    void EndFight()
    {
        _events.Reset();
        _summons.DespawnAll();

        std::vector<Player*> players;
        me->GetPlayerListInGrid(players, FightRange);
        for (Player* player : players)
        {
            player->RemoveAurasDueToSpell(Spells::EarthTomb, me->GetGUID());
            player->RemoveAurasDueToSpell(Spells::FireBarrageLava, me->GetGUID());
        }

        if (Creature* brazier = ObjectAccessor::GetCreature(*me, std::exchange(_brazier, ObjectGuid::Empty)))
            brazier->AI()->DoAction(ACTION_RALKALA_GONE);
    }

    EventMap _events;
    SummonList _summons;
    GuidSet _contributors;
    ObjectGuid _brazier;
    TimePoint _engaged;
    uint32 _orbs = 0;
    Milliseconds _lavaCheck = LavaCheckInterval;
};

void npc_haunted_brazier::SummonRalkala()
{
    me->SetVisible(false);
    if (Creature* ralkala = me->SummonCreature(Creatures::Ralkala, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN))
    {
        TC_LOG_INFO("scripts.prey", "Haunted Brazier {}: summoned {}", me->GetSpawnId(), ralkala->GetGUID().ToString());
        if (npc_ralkala* ai = CAST_AI(npc_ralkala, ralkala->AI()))
        {
            ai->SetContributors(_contributors, me->GetGUID());
            ai->EngageNearestContributor();
        }
    }
    else
        ResetOfferings();
}

// 262353 - Earth Tomb
struct npc_ralkala_earth_tomb : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetControlled(true, UNIT_STATE_ROOT);
        _entombed = summoner->GetGUID();
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Player* player = ObjectAccessor::GetPlayer(*me, _entombed))
        {
            player->RemoveAurasDueToSpell(Spells::EarthTomb);
            TC_LOG_INFO("scripts.prey", "Earth Tomb of {} destroyed", player->GetName());
        }
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    ObjectGuid _entombed;
};

// 1297618 - Delayed Demise
class spell_ralkala_delayed_demise : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = dmgInfo.GetDamage();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_ralkala_delayed_demise::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_ralkala_delayed_demise::Absorb, EFFECT_0);
    }
};

// 1287731 - Chain Lightning: jumps once, to the player closest to the one it struck
class spell_ralkala_chain_lightning : public SpellScript
{
    static constexpr float JumpRange = 40.0f;

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || GetSpell()->IsTriggered())
            return;

        std::vector<Player*> players;
        target->GetPlayerListInGrid(players, JumpRange);
        std::erase_if(players, [&](Player const* player) { return player == target || !player->IsAlive() || !caster->IsValidAttackTarget(player); });
        if (!players.empty())
            caster->CastSpell(*std::ranges::min_element(players, {}, [&](Player const* player) { return target->GetDistance(player); }),
                Spells::ChainLightning, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_ralkala_chain_lightning::HandleAfterHit);
    }
};

// 1287737 - Earth Tomb
class spell_ralkala_earth_tomb : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override { return ValidateSpellInfo({ Spells::EarthTomb }); }

    void FilterTargets(std::list<WorldObject*>& targets) { targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); }); }
    void HandleHit(SpellEffIndex /*effIndex*/) { GetCaster()->CastSpell(GetHitUnit(), Spells::EarthTomb, true); }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ralkala_earth_tomb::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_ralkala_earth_tomb::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1287746 - Earth Tomb: its summon properties would make the tomb the entombed player's guardian, which no player could attack
class spell_ralkala_earth_tomb_summon : public SpellScript
{
    void HandleSummon(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        GetCaster()->SummonCreature(Creatures::EarthTomb, GetCaster()->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_ralkala_earth_tomb_summon::HandleSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

// 1287866 - Call Snakes
class spell_ralkala_call_snakes : public SpellScript
{
    static constexpr uint32 SnakeCount = 6;

    bool Validate(SpellInfo const* /*spellInfo*/) override { return ValidateSpellInfo({ Spells::CallSnakesSummon }); }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        for (uint32 i = 0; i < SnakeCount; ++i)
            GetCaster()->CastSpell(GetCaster(), Spells::CallSnakesSummon, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ralkala_call_snakes::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_coiled_isle_prey()
{
    using namespace Scripts::QuelThalas::CoiledIslePrey;

    // Creatures
    RegisterCreatureAI(npc_image_of_astalor_coiled_isle);
    RegisterCreatureAI(npc_coiled_isle_ambusher);
    RegisterCreatureAI(npc_coiled_isle_toxic_snare);
    RegisterCreatureAI(npc_haunted_brazier);
    RegisterCreatureAI(npc_ralkala);
    RegisterCreatureAI(npc_ralkala_earth_tomb);

    // GameObjects
    RegisterGameObjectAI(go_coiled_isle_ossified_rock);
    RegisterGameObjectAI(go_coiled_isle_ossified_relic);

    // Spells
    RegisterSpellScript(spell_coiled_isle_torment_heartbeat);
    RegisterSpellScript(spell_coiled_isle_corpse_snake_heartbeat);
    RegisterSpellScript(spell_ralkala_delayed_demise);
    RegisterSpellScript(spell_ralkala_chain_lightning);
    RegisterSpellScript(spell_ralkala_earth_tomb);
    RegisterSpellScript(spell_ralkala_earth_tomb_summon);
    RegisterSpellScript(spell_ralkala_call_snakes);
}
