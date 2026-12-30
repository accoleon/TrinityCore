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

#include "BotAI.h"
#include "BotTravelMgr.h"
#include "BotCooldownBoard.h"
#include "BotEncounterBoss.h"
#include "BotRootOrders.h"
#include "BotTargetBoard.h"
#include "BotTurnMemo.h"
#include "BotBurstOrders.h"
#include "BotDefensiveOrders.h"
#include "BotFinishRules.h"
#include "BotFloor.h"
#include "BotGateOrders.h"
#include "BotGroundCross.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotHealProjectMath.h"
#include "BotHoldOrders.h"
#include "BotPassageOrders.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotPullJail.h"
#include "BotRecoveryOrders.h"
#include "BotWakeGate.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "Config.h"
#include "BotEventLog.h"
#include "BotEncounter.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotGatherCapacity.h"
#include "BotGatherProjection.h"
#include "BotCasterEscort.h"
#include "BotBoonOrders.h"
#include "BotBossFloorOrders.h"
#include "BotDungeonDetail.h"
#include "BotDungeonPrepRules.h"
#include "BotOutputModel.h"
#include "BotPriorityEnemy.h"
#include "BotRootBreak.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotStandOpener.h"
#include "BotStrikeOrder.h"
#include "BotStrikeWalk.h"
#include "BotTankTools.h"
#include "BotTargetMarks.h"
#include "BotTargetPlanner.h"
#include "ChallengeModeRun.h"
#include "Creature.h"
#include "Group.h"
#include "InstanceScript.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include <algorithm>
#include <limits>
#include <list>
#include <mutex>
#include <optional>
#include <set>
#include <unordered_map>

namespace
{
    /// The units of an engaged encounter are searched this far from the member it is read from.
    constexpr float TargetPlanSearchYards = 150.0f;
    // A member this close to a caster's body stands next to it (a melee kick's reach with a step).
    constexpr float GuardNextToYards = 8.0f;
    /// At a chained gather with a guide stand the pack stacks on one spot (the members' wait point, then the tank): a guard
    /// caster farther from it than this (beyond its body) is outside the stacked pack, and the melee dealers stay on the
    /// pack's cleave targets instead of walking to it.
    constexpr float StandPackYards = 10.0f;
    /// At a chained gather's stand a kill-first creature farther than this from the tank (beyond its body) is outside the
    /// stacked pack's cleave: the summoner of kill-first creatures (Spirit of Hunger) is the damage dealers' priority before it,
    /// unless its casts lower the party's maximum health (`BotTargetPlan::Weakens`).
    constexpr float StandCleaveYards = 8.0f;
    /// A kill-first creature a member strikes counts to that stack until the tank stands this much farther off: the tank's steps along
    /// the rim change no target.
    constexpr float StandCleaveSlackYards = 4.0f;
    // A summoner that runs to the tank, or casts a few steps off it, is struck before it stands in the stack.
    constexpr float StandSummonerYards = 14.0f;
    /// A stand's guard caster outside its pack gets the tagger's guard only within this of the pack.
    constexpr float StandFarGuardYards = 20.0f;
    /// A dealer's rate counts only after this much of its fight (its first casts are no rate yet).
    constexpr uint32 FightRateMinMs = 3000;
    /// The per-unit damage map of a bot is cleared past this size (a long trash fight).
    constexpr std::size_t DamageByUnitCap = 512;

    bool Contains(std::vector<uint32> const& list, uint32 entry)
    {
        return std::find(list.begin(), list.end(), entry) != list.end();
    }

    /// Whether \a caster casts something \a member can interrupt: now, or one of its heals or crowd controls (`GuardCasts`).
    bool Interruptible(Creature* caster, Player* member)
    {
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            if (Spell const* const spell = caster->GetCurrentSpell(CurrentSpellTypes(i)); spell && spell->m_spellInfo->CanBeInterrupted(member, caster))
                return true;
        for (uint32 const id : BotRotationMgr::GuardCasts(caster))
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(id, caster->GetMap()->GetDifficultyID()); info && info->CanBeInterrupted(member, caster))
                return true;
        return false;
    }

    /// The aggro areas of the living creatures in no fight round \a caster, a walking escort's margin wider; a patrol's also
    /// where it walks in the next `BotCasterEscort::PATROL_SEC`. Round a \a killFirst creature, which weakens the party until it is dead,
    /// the areas are the distance they notice a member from and little more.
    std::vector<BotCasterEscort::Disk> UnpulledRound(Player* member, Unit const* caster, bool killFirst = false)
    {
        std::vector<BotCasterEscort::Disk> disks;
        for (auto const& [spawnId, creature] : caster->GetMap()->GetCreatureBySpawnIdStore())
            if (creature && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat() && creature->HasReactState(REACT_AGGRESSIVE)
                && creature->GetExactDist2d(caster) <= 2.0f * BotCasterEscort::MAX_WALK_YD && std::fabs(creature->GetPositionZ() - caster->GetPositionZ()) <= 15.0f
                && BotTurnMemo::MayAttack(member, creature) && creature->IsHostileTo(member))
            {
                /// What a creature may come nearer while the member passes it.
                constexpr float PASSING_YD = 1.5f;
                /// How long the way past a patrol takes; the place beside the creature is asked about for the time the member stays there.
                constexpr float PASSING_SEC = 4.0f;
                float const radius = killFirst ? BotDungeonDetail::AggroRadius(creature, member) + PASSING_YD
                    : creature->GetAttackDistance(member) + creature->GetCombatReach() + member->GetCombatReach() + BotCasterEscort::WAY_MARGIN_YD;
                disks.push_back({ creature->GetPositionX(), creature->GetPositionY(), radius });
                if (uint32 const path = BotDungeonDetail::PatrolPathOf(creature))
                    for (BotPatrolRules::TrackPoint const& at : BotDungeonDetail::PatrolTrackOf(creature, path, killFirst ? PASSING_SEC : BotCasterEscort::PATROL_SEC))
                        disks.push_back({ at.X, at.Y, radius });
            }
        return disks;
    }

    int32 IndexOf(std::vector<uint32> const& list, uint32 entry)
    {
        auto const itr = std::find(list.begin(), list.end(), entry);
        return itr == list.end() ? -1 : int32(itr - list.begin());
    }

    /// The cast a creature repeats that lowers the maximum health of the players round it (Starvation Effigy's Insatiable Hunger):
    /// the share a finished cast takes, the time between two, and how many stay on a member at once.
    struct RepeatedLoss
    {
        float LossPct = 0.0f;
        float PeriodSec = 0.0f;
        uint32 MaxStacks = 1;
        uint32 Spell = 0;
        float FirstSec = 0.0f;      // from its engage to the first cast's end
        float ReachYd = 0.0f;       // how far from it the cast takes health
        float HoldSec = 0.0f;       // how long a finished cast stays on a member
    };

    /// The repeated maximum health loss from the SmartAI casts of a creature of \a entry, \a caster being one on its map; none: 0. Read once per entry.
    RepeatedLoss RepeatedLossOf(uint32 entry, Creature const* caster)
    {
        static std::mutex lock;
        static std::unordered_map<uint32, RepeatedLoss> byEntry;
        std::lock_guard<std::mutex> guard(lock);
        auto const [known, fresh] = byEntry.try_emplace(entry);
        if (!fresh)
            return known->second;
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
        {
            if (holder.event.type != SMART_EVENT_UPDATE_IC || holder.action.type != SMART_ACTION_CAST || !holder.action.cast.spell)
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE);
            if (!info)
                continue;
            float const periodSec = float(std::max<uint32>(info->CalcCastTime(), holder.event.minMaxRepeat.repeatMin)) / 1000.0f;
            for (SpellEffectInfo const& effect : info->GetEffects())
            {
                if (!effect.IsAura(SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT) && !effect.IsAura(SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT2))
                    continue;
                float const lossPct = -float(effect.CalcBaseValue(caster, nullptr, 0, -1));
                if (lossPct <= known->second.LossPct || periodSec <= 0.0f)
                    continue;
                uint32 const stacks = BotTargetPlan::StacksHeld(float(info->GetMaxDuration()) / 1000.0f, periodSec, info->StackAmount);
                known->second = { lossPct, periodSec, stacks, info->Id,
                    float(holder.event.minMaxRepeat.min + info->CalcCastTime()) / 1000.0f,
                    std::max(effect.CalcRadius(nullptr, SpellTargetIndex::TargetA).Max, effect.CalcRadius(nullptr, SpellTargetIndex::TargetB).Max),
                    float(info->GetMaxDuration()) / 1000.0f };
            }
        }
        return known->second;
    }

    RepeatedLoss RepeatedLossOf(Creature const* creature)
    {
        return RepeatedLossOf(creature->GetEntry(), creature);
    }

    /// The reach of the aura of \a bot's own that strikes every enemy round it each period and leaves it no cast but its abilities
    /// (Bladestorm 227847, 446035), or 0.
    float StormReach(Player const* bot)
    {
        for (AuraEffect const* const effect : bot->GetAuraEffectsByType(SPELL_AURA_PERIODIC_TRIGGER_SPELL))
        {
            if (effect->GetCasterGUID() != bot->GetGUID() || effect->GetBase()->IsPermanent()
                || !effect->GetSpellInfo()->HasAura(SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES))
                continue;
            SpellInfo const* const strike = sSpellMgr->GetSpellInfo(effect->GetSpellEffectInfo().TriggerSpell, bot->GetMap()->GetDifficultyID());
            if (!strike)
                continue;
            float reach = 0.0f;
            for (SpellEffectInfo const& strikeEffect : strike->GetEffects())
                if (strikeEffect.IsEffect() && strikeEffect.IsTargetingArea())
                    reach = std::max({ reach, strikeEffect.CalcRadius(nullptr, SpellTargetIndex::TargetA).Max, strikeEffect.CalcRadius(nullptr, SpellTargetIndex::TargetB).Max });
            if (reach > 0.0f)
                return reach;
        }
        return 0.0f;
    }

    /// A damage area this wide holds the whole party wherever its members stand in a fight.
    constexpr float WholePartyRadiusYd = 30.0f;

    /// Whether the instance's hazard comes before \a held, out of its prison in \a breakMs, has walked to the shelter it is ordered to.
    bool HazardMeetsFreed(BotInstanceController& controller, Player const* held, uint32 breakMs)
    {
        InstanceMap const* const map = held->GetMap()->ToInstanceMap();
        InstanceScript const* const script = map ? map->GetInstanceScript() : nullptr;
        BotShelterState state;
        if (!script || !InstanceBotInfo::Of(script).GetShelterState(state))
            return false;
        for (BotOrder::Order const& order : std::as_const(controller.OrderBoard()).Of(BotOrder::OrderKind::Shelter))
            if (order.Bot == held->GetGUID() && BotOrder::IsOpen(order.State) && order.Shelter.HasSpot)
                return state.msUntilWind <= breakMs + uint32(held->GetExactDist2d(order.Shelter.X, order.Shelter.Y) / std::max(held->GetSpeed(MOVE_RUN), 1.0f) * 1000.0f);
        return false;
    }

    /// Whether \a info, or a spell it triggers, damages every enemy within `WholePartyRadiusYd`; \a depth bounds the chain of triggers.
    bool DamagesWholeParty(SpellInfo const* info, uint32 depth)
    {
        if (!info)
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.TriggerSpell && depth && effect.TriggerSpell != info->Id
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL))
                && DamagesWholeParty(sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE), depth - 1))
                return true;
            if (!effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) && !effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE) && !effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE_PERCENT))
                continue;
            for (auto const& [target, index] : { std::pair(effect.TargetA, SpellTargetIndex::TargetA), std::pair(effect.TargetB, SpellTargetIndex::TargetB) })
                if (target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_AREA && target.GetCheckType() == TARGET_CHECK_ENEMY
                    && effect.CalcRadius(nullptr, index).Max >= WholePartyRadiusYd)
                    return true;
        }
        return false;
    }

    /// Whether \a creature damages the whole party again and again with a cast its SmartAI repeats in a fight. Read once per entry.
    bool HurtsWholeParty(Creature const* creature)
    {
        static std::mutex lock;
        static std::unordered_map<uint32, bool> byEntry;
        std::lock_guard<std::mutex> guard(lock);
        auto const [known, fresh] = byEntry.try_emplace(creature->GetEntry(), false);
        if (fresh)
            for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
                if (holder.event.type == SMART_EVENT_UPDATE_IC && holder.event.minMaxRepeat.repeatMin && holder.action.type == SMART_ACTION_CAST
                    && DamagesWholeParty(sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE), 2))
                    known->second = true;
        return known->second;
    }

    /// Whether \a member would see \a unit after \a walkedYd yards straight towards it.
    bool SeesAfter(Player const* member, Unit const* unit, float walkedYd)
    {
        float const yd = member->GetExactDist2d(unit);
        float const share = yd > 0.0f ? std::min(walkedYd / yd, 1.0f) : 0.0f;
        float const x = member->GetPositionX() + (unit->GetPositionX() - member->GetPositionX()) * share;
        float const y = member->GetPositionY() + (unit->GetPositionY() - member->GetPositionY()) * share;
        float z = member->GetPositionZ() + (unit->GetPositionZ() - member->GetPositionZ()) * share;
        member->UpdateAllowedPositionZ(x, y, z);
        return unit->IsWithinLOS(x, y, z);
    }

    /// The damage a second on the tank and on the others of a creature whose entry has no row (`BotGatherCapacity::TankIncoming`), at
    /// level 24: about what the common trash of the rows deals.
    constexpr double UnknownTankPerSec = 80000.0;
    constexpr double UnknownOthersPerSec = 5000.0;
    constexpr uint32 UnknownKeyLevel = 24;

    /// The member of \a members that \a prison holds: a creature the member itself summoned while it is rooted (Glacial Tomb 246591).
    Player* PrisonerOf(Creature const* prison, std::vector<Player*> const& members)
    {
        TempSummon const* const summon = prison->ToTempSummon();
        for (Player* const member : members)
            if (summon && summon->GetSummonerGUID() == member->GetGUID() && !prison->IsControlledByPlayer() && member->IsAlive()
                && (member->HasAuraType(SPELL_AURA_MOD_ROOT) || member->HasAuraType(SPELL_AURA_MOD_ROOT_2)))
                return member;
        return nullptr;
    }

    /// Whether \a info is such a shield: it absorbs and strikes again and again.
    bool IsStrikingWard(SpellInfo const* info)
    {
        return info && info->HasAura(SPELL_AURA_SCHOOL_ABSORB) && std::any_of(info->GetEffects().begin(), info->GetEffects().end(), [](SpellEffectInfo const& other)
        {
            SpellInfo const* const pulse = other.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) ? sSpellMgr->GetSpellInfo(other.TriggerSpell, DIFFICULTY_NONE) : nullptr;
            return pulse && pulse->HasEffect(SPELL_EFFECT_SCHOOL_DAMAGE);
        });
    }

    /// What is left of a shield \a creature put on itself whose aura strikes the party until it breaks.
    double WardOf(Creature const* creature)
    {
        for (AuraEffect const* const effect : creature->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
            if (effect->GetAmount() > 0 && effect->GetCasterGUID() == creature->GetGUID() && IsStrikingWard(effect->GetSpellInfo()))
                return double(effect->GetAmount());
        return 0.0;
    }

    /// Whether \a creature puts up such a shield again and again while it fights.
    bool RenewsWard(Creature const* creature)
    {
        SmartAIEventList const scripts = sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE);
        return std::any_of(scripts.begin(), scripts.end(), [](SmartScriptHolder const& holder)
        {
            return holder.event.type == SMART_EVENT_UPDATE_IC && holder.event.minMaxRepeat.repeatMin && holder.action.type == SMART_ACTION_CAST
                && IsStrikingWard(sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE));
        });
    }

    ChallengeModeRun const* RunningKeystone(Map const* map)
    {
        InstanceMap const* const instance = map->ToInstanceMap();
        ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
        return challenge && challenge->GetState() == ChallengeModeRunState::Running ? challenge : nullptr;
    }

    /// \a creatures as \a tank's party weighs them (`BotPriorityEnemy`), all of them in the reach of its area damage.
    std::vector<BotPriorityEnemy::Enemy> EnemiesOf(Player* tank, std::vector<Player*> const& members, std::vector<Creature*> const& creatures)
    {
        ChallengeModeRun const* const challenge = RunningKeystone(tank->GetMap());
        uint32 const key = std::max<uint32>(challenge ? challenge->GetLevel() : 2, 2);
        double const unknown = double(ChallengeModeRun::GetLevelMultiplier(key)) / double(ChallengeModeRun::GetLevelMultiplier(UnknownKeyLevel));
        double health = 0.0;
        uint32 others = 0;
        for (Player* const member : members)
            if (member != tank && member->IsAlive())
            {
                health += double(member->GetMaxHealth());
                ++others;
            }
        double const memberHealth = others ? health / double(others) : 0.0;
        ObjectGuid const ender = BotShelterOrders::EnderOf(tank->GetMap());
        // What one dealer deals to its target, the mean of them.
        double strikesPerSec = 0.0;
        uint32 dealers = 0;
        for (Player* const member : members)
            if (member != tank && member->IsAlive() && !sBotRotationMgr->IsPartyHealer(member))
            {
                strikesPerSec += BotGatherCapacity::StrikeDamage(tank, member);
                ++dealers;
            }
        strikesPerSec /= double(std::max(dealers, 1u));
        std::vector<BotPriorityEnemy::Enemy> enemies;
        std::vector<double> const rages = sBotRotationMgr->DeathRages(creatures);
        std::vector<double> const enraged = sBotRotationMgr->DeathRages(creatures, true);
        for (Creature* const creature : creatures)
        {
            double tankPerSec = UnknownTankPerSec * unknown, othersPerSec = UnknownOthersPerSec * unknown;
            double rowTank = 0.0, rowOthers = 0.0;
            if (BotGatherCapacity::TankIncoming(creature->GetEntry(), key, rowTank, &rowOthers))
            {
                tankPerSec = rowTank;
                othersPerSec = rowOthers;
            }
            std::vector<BotGatherProjection::EnemyCast> const casts = sBotRotationMgr->InterruptibleCasts(creature, members, tank);
            BotPriorityEnemy::Enemy enemy;
            enemy.Health = double(creature->GetHealth());
            enemy.MaxHealth = double(creature->GetMaxHealth());
            enemy.HarmPerSec = BotPriorityEnemy::Harm(tankPerSec, othersPerSec, memberHealth);
            enemy.Caster = !casts.empty();
            enemy.Overrun = sBotRotationMgr->OverrunCaster(tank, creature);
            enemy.X = creature->GetPositionX();
            enemy.Y = creature->GetPositionY();
            for (BotGatherProjection::EnemyCast const& cast : casts)
                if (cast.HealShare > 0.0 && cast.RepeatSec > 0.0)
                    enemy.HealPerSec += cast.HealShare / cast.RepeatSec;
            enemy.Ends = creature->GetGUID() == ender;
            enemy.Rage = rages[enemies.size()];
            enemy.Enraged = enraged[enemies.size()];
            enemy.Focus = BotInstanceController::FocusRank(creature->GetMapId(), creature->GetEntry());
            enemy.Ward = WardOf(creature);
            if (BotPullApproachOrders::SummonsKillFirst(creature))
                for (BotGatherProjection::Summon const& called : BotGatherCapacity::Summons(creature))
                {
                    BotPriorityEnemy::Summon summon;
                    summon.RepeatSec = called.RepeatSec;
                    summon.Health = called.Health;
                    if (BotGatherCapacity::TankIncoming(called.Entry, key, rowTank, &rowOthers))
                        summon.HarmPerSec = BotPriorityEnemy::Harm(rowTank, rowOthers, memberHealth);
                    // The summon is one more creature in the area damage, and nobody strikes it; one that damage does not reach a dealer strikes.
                    summon.AreaPerSec = BotAI::AreaReaches(called.Entry) ? BotGatherCapacity::DamagePerCreature(tank, members, creatures.size() + 1) * (1.0 - BotGatherProjection::FOCUS_SHARE)
                        : strikesPerSec;
                    RepeatedLoss const loss = RepeatedLossOf(called.Entry, creature);
                    summon.Loss = double(loss.LossPct) / 100.0;
                    summon.LossFirstSec = double(loss.FirstSec);
                    summon.LossPeriodSec = double(loss.PeriodSec);
                    summon.LossHoldSec = double(loss.HoldSec);
                    summon.LossStacks = loss.MaxStacks;
                    enemy.Summons.push_back(summon);
                }
            enemies.push_back(std::move(enemy));
        }
        return enemies;
    }

    /// The stand's priority enemy among the creatures stacked on \a tank (`BotPriorityEnemy::Pick`), \a held the one struck now; \a stack
    /// takes those creatures. Null when fewer than `BotPriorityEnemy::MIN_ENEMIES` stand there, not two alike ones, and no ward stands, while a boss fights, and in a party with a
    /// real player, whose marks choose the target, outside the fight of one of \a summoners (`BotPriorityEnemy::Summoners`). A summoner is it from the moment
    /// it is in the dealers' reach (`BotPriorityEnemy::StruckNow`), and while the tank draws a gather (\a drawing) nothing else is. \a ordered: nothing
    /// puts one enemy of the stack before the others, and each dealer with a strike order (`BotStrikeOrder`), one of \a struck now, follows that.
    /// \a weighed takes the stack as the pick weighed it; empty when a summoner or nothing is picked.
    Creature* PriorityEnemyOf(Player* tank, std::vector<Player*> const& members, ObjectGuid held, std::vector<Creature*> const& summoners,
        std::vector<uint32> const& killFirst, bool drawing, std::set<ObjectGuid> const& struck, std::vector<Creature*>& stack, bool& ordered,
        BotPriorityEnemy::Stand& weighed)
    {
        if (summoners.empty() && (!RunningKeystone(tank->GetMap()) || std::any_of(members.begin(), members.end(), [](Player* member) { return !sBotMgr->IsDrivenBot(member->GetGUID()); })))
            return nullptr;
        for (Player* const member : members)
        {
            if (!member->IsAlive())
                continue;
            for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
            {
                Creature* const creature = reference->GetOther(member)->ToCreature();
                if (!creature || !creature->IsAlive() || creature->GetMap() != tank->GetMap() || creature->IsControlledByPlayer()
                    || !BotWakeGate::AnswersFight(creature))
                    continue;
                if (BotDungeonDetail::IsEncounterBoss(creature))
                    return nullptr;
                // The one the guide names, and one struck by a strike order, is kept while the tank steps along the pack.
                bool const kept = struck.count(creature->GetGUID())
                    || (creature->GetGUID() == held && BotInstanceController::FocusRank(creature->GetMapId(), creature->GetEntry()) >= 0);
                float const stackYd = std::find(summoners.begin(), summoners.end(), creature) != summoners.end() ? StandSummonerYards
                    : StandCleaveYards + (kept ? StandCleaveSlackYards : 0.0f);
                if (tank->GetExactDist2d(creature) - creature->GetCombatReach() <= stackYd && !Contains(killFirst, creature->GetEntry())
                    && BotTurnMemo::MayAttack(tank, creature) && !creature->HasBreakableByDamageCrowdControlAura()
                    && !creature->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL) && std::find(stack.begin(), stack.end(), creature) == stack.end())
                    stack.push_back(creature);
            }
        }
        if (std::none_of(members.begin(), members.end(), [tank](Player const* member) { return member != tank && member->IsAlive(); }))
            return nullptr;
        std::vector<BotPriorityEnemy::Enemy> const enemies = EnemiesOf(tank, members, stack);
        if (std::none_of(enemies.begin(), enemies.end(), [](BotPriorityEnemy::Enemy const& enemy) { return enemy.Ends; }))
        {
            Creature* summoned = nullptr;
            bool comes = false;
            for (Creature* const summoner : summoners)
            {
                float dealerYd = std::numeric_limits<float>::max();
                for (Player const* const member : members)
                    if (member->IsAlive() && member != tank && !sBotRotationMgr->IsPartyHealer(member))
                        dealerYd = std::min(dealerYd, member->GetExactDist2d(summoner) - summoner->GetCombatReach());
                float const tankYd = tank->GetExactDist2d(summoner) - summoner->GetCombatReach();
                comes = comes || std::min(dealerYd, tankYd) <= BotPriorityEnemy::SUMMONER_DUE_YD;
                bool const tankStruck = summoner->CanHaveThreatList() && BotStandOpener::Struck(100.0f * summoner->GetThreatManager().GetThreat(tank)
                    / float(std::max<uint64>(summoner->GetMaxHealth(), 1)));
                if (!BotPriorityEnemy::StruckNow(summoner->GetGUID() == held, drawing, tankStruck, dealerYd, tankYd)
                    || summoner->HasBreakableByDamageCrowdControlAura() || summoner->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL))
                    continue;
                if (!summoned || summoner->GetGUID() == held || (summoned->GetGUID() != held && summoner->GetHealth() < summoned->GetHealth()))
                    summoned = summoner;
            }
            // While it is still on its way no other enemy is the priority: the dealers would turn twice within seconds.
            if (summoned || comes || drawing)
                return summoned;
        }
        else if (drawing)
            return nullptr;
        auto const at = std::find_if(stack.begin(), stack.end(), [held](Creature const* creature) { return creature->GetGUID() == held; });
        bool const measured = std::any_of(enemies.begin(), enemies.end(),
            [](BotPriorityEnemy::Enemy const& enemy) { return enemy.HealPerSec > 0.0 || !enemy.Summons.empty(); });
        double const areaPerSec = measured ? BotGatherCapacity::DamagePerCreature(tank, members, enemies.size()) : 0.0;
        int const pick = BotPriorityEnemy::Pick(enemies, at == stack.end() ? -1 : int(at - stack.begin()), areaPerSec * double(enemies.size()));
        ordered = !BotPriorityEnemy::HasFirst(enemies);
        if (pick < 0)
            return nullptr;
        weighed = { enemies, areaPerSec * double(enemies.size()) };
        return stack[pick];
    }

    /// The creature each damage dealer of \a members strikes now by its strike order (`BotStrikeOrder`) at the gather that holds the route pull most of
    /// \a fighters are on: while \a inOrder, of the \a stack. The order waits while \a priority goes first. A summoner is struck by the members whose
    /// order is at it while the others keep to theirs; by all of them when no order is at it, whose steps on it are behind them then, and while the
    /// puller draws. Of a kind the one with the member's own marks goes first, for a member whose damage is round its target then the one with the most others near it,
    /// then the most health, as the players of the logs do, so that the members on one kind strike one creature. A member stays past its step's
    /// time on a creature with marks that take its strikes (`BotTargetMarks`).
    std::map<ObjectGuid, Creature*> StrikesOf(BotTargetPlan::Lane& lane, BotInstanceController::Run const* run, Map* map, std::vector<Player*> const& members,
        std::vector<Creature*> const& fighters, std::vector<Creature*> const& stack, std::vector<Creature*> const& summoners, Creature const* priority,
        bool inOrder, uint32 nowMs)
    {
        std::map<ObjectGuid, Creature*> strikes;
        if (!run || !run->PullRoute.Route || run->MapId != map->GetId() || !RunningKeystone(map))
            return strikes;
        std::map<uint32, uint32> pulls;
        for (Creature const* const creature : fighters)
            if (BotDungeonRoute::Pull const* const pull = run->PullRoute.Route->PullOfSpawn(creature->GetSpawnId()))
                ++pulls[pull->Place()];
        if (pulls.empty())
            return strikes;
        uint32 const pull = std::max_element(pulls.begin(), pulls.end(), [](auto const& a, auto const& b) { return a.second < b.second; })->first;
        bool const summoner = priority && std::find(summoners.begin(), summoners.end(), priority) != summoners.end();
        auto const holds = [](std::vector<Creature*> const& creatures, uint32 entry)
        {
            return std::any_of(creatures.begin(), creatures.end(), [entry](Creature const* creature) { return creature->GetEntry() == entry; });
        };
        struct Hand
        {
            Player* Member;
            std::shared_ptr<BotStrikeOrder::Order const> Order;
            BotStrikeOrder::Progress* At;
            uint32 ElapsedMs;
        };
        std::vector<Hand> hands;
        for (Player* const member : members)
        {
            if (!member->IsAlive() || sBotLfgMgr->IsPartyTank(member) || sBotRotationMgr->IsPartyHealer(member))
                continue;
            std::shared_ptr<BotStrikeOrder::Order const> const order = BotStrikeOrder::Find(map->GetId(), run->PullRoute.RouteId,
                uint32(member->GetPrimarySpecialization()), pull);
            if (!order)
            {
                lane.Strikes().erase(member->GetGUID());
                continue;
            }
            BotStrikeOrder::Progress& progress = lane.Strikes()[member->GetGUID()];
            uint32 const elapsedMs = BotStrikeOrder::Begin(*order, progress, nowMs);
            hands.push_back({ member, order, &progress, elapsedMs });
        }
        auto const atSummoner = [&](Hand const& hand) { return summoner && BotStrikeOrder::IsAt(*hand.Order, *hand.At, priority->GetEntry()); };
        bool const summonerInOrder = std::any_of(hands.begin(), hands.end(), atSummoner);
        bool const drawing = run->Chain.ChainGathering && !run->Chain.StandAtMs;
        for (Hand const& hand : hands)
        {
            Player* const member = hand.Member;
            std::shared_ptr<BotStrikeOrder::Order const> const& order = hand.Order;
            BotStrikeOrder::Progress& progress = *hand.At;
            uint32 const elapsedMs = hand.ElapsedMs;
            ObjectGuid const before = progress.On;
            progress.On.Clear();
            if (summoner && !summonerInOrder)
                BotStrikeOrder::Past(*order, progress, priority->GetEntry());
            else if (inOrder || summoner)
            {
                auto const on = std::find_if(fighters.begin(), fighters.end(), [&](Creature const* creature) { return creature->GetGUID() == before; });
                uint32 const entry = BotStrikeOrder::Advance(*order, progress, before.IsEmpty() ? 0 : elapsedMs, on != fighters.end(),
                    [&](uint32 kind) { return holds(fighters, kind); }, [&](uint32 kind) { return holds(stack, kind); },
                    on != fighters.end() && (RenewsWard(*on) || (!summoner && BotPullApproachOrders::Jails(*on)) || BotTargetMarks::TakesStrikes(BotTargetMarks::On(member, *on))));
                Creature* own = nullptr;
                if (on != fighters.end() && (*on)->GetEntry() == entry && std::find(stack.begin(), stack.end(), *on) != stack.end())
                    own = *on;
                else
                {
                    bool const area = BotTargetMarks::StrikesArea(uint32(member->GetPrimarySpecialization()));
                    std::tuple<uint32, uint32, uint64> most;
                    for (Creature* const creature : stack)
                        if (creature->GetEntry() == entry)
                            if (std::tuple<uint32, uint32, uint64> const place(BotTargetMarks::On(member, creature), area ? BotTargetMarks::CleaveOf(creature, stack) : 0,
                                    creature->GetHealth()); !own || place > most)
                            {
                                own = creature;
                                most = place;
                            }
                }
                if (atSummoner(hand))
                    own = const_cast<Creature*>(priority);
                else if (summoner && drawing)
                    own = nullptr;
                if (own)
                {
                    progress.On = own->GetGUID();
                    strikes[member->GetGUID()] = own;
                    if (own->GetGUID() != before)
                        BotEvent("Group", "controller", "strike_order").By("framework").Str("member", member->GetName()).UInt("spec", uint32(member->GetPrimarySpecialization()))
                            .UInt("pull", order->First).UInt("step", uint32(progress.At + 1)).UInt("entry", own->GetEntry()).UInt("guid", own->GetGUID().GetCounter())
                            .Real("health_pct", own->GetHealthPct()).UInt("spent_ms", progress.SpentMs).UInt("instance_id", map->GetInstanceId()).Emit();
                }
            }
            progress.Ahead = BotStrikeOrder::Ahead(*order, progress);
        }
        return strikes;
    }

    /// The creature of \a pack with the most of \a member's marks that take strikes; null: none.
    Creature* MarkedOf(Player const* member, std::vector<Creature*> const& pack)
    {
        Creature* marked = nullptr;
        uint32 most = BotTargetMarks::STRIKES - 1;
        for (Creature* const creature : pack)
            if (uint32 const marks = BotTargetMarks::On(member, creature); marks > most)
            {
                marked = creature;
                most = marks;
            }
        return marked;
    }

    /// The damage dealers that stay on the creature of the \a stack with their own marks while the others strike the \a priority enemy (`BotTargetMarks::Keeps`): each of
    /// those strikes it in \a strikes. A strike order and a creature to end go before the marks.
    void KeepMarked(BotTargetPlan::Lane& lane, Map* map, std::vector<Player*> const& members, std::vector<Creature*> const& stack,
        BotPriorityEnemy::Stand const& weighed, Creature* priority, std::map<ObjectGuid, Creature*>& strikes)
    {
        std::map<ObjectGuid, ObjectGuid>& kept = lane.Marked();
        auto const at = std::find(stack.begin(), stack.end(), priority);
        bool const picks = priority && at != stack.end() && weighed.Enemies.size() == stack.size();
        std::size_t const wanted = std::size_t(at - stack.begin());
        for (Player* const member : members)
        {
            Creature* own = nullptr;
            BotTargetMarks::KeepView view;
            if (picks && member->IsAlive() && !sBotLfgMgr->IsPartyTank(member) && !sBotRotationMgr->IsPartyHealer(member) && !strikes.count(member->GetGUID()))
            {
                BotOrder::Order const* const open = lane.OpenOrderOf(member->GetGUID());
                own = open && open->Target == priority->GetGUID() ? nullptr : MarkedOf(member, stack);
                if (own && own != priority)
                {
                    view = { BotTargetMarks::On(member, own), BotTargetMarks::On(member, priority),
                        BotPriorityEnemy::Presses(weighed, wanted, std::size_t(std::find(stack.begin(), stack.end(), own) - stack.begin())), own->GetExactDist2d(priority) };
                }
            }
            if (!own || own == priority || !BotTargetMarks::Keeps(view))
            {
                kept.erase(member->GetGUID());
                continue;
            }
            strikes[member->GetGUID()] = own;
            if (std::exchange(kept[member->GetGUID()], own->GetGUID()) != own->GetGUID())
                BotEvent("Group", "controller", "marked_kept").By("framework").Str("member", member->GetName()).UInt("spec", uint32(member->GetPrimarySpecialization()))
                    .UInt("entry", own->GetEntry()).UInt("guid", own->GetGUID().GetCounter()).Real("health_pct", own->GetHealthPct()).UInt("marks", view.Marks)
                    .UInt("wanted_entry", priority->GetEntry()).UInt("wanted_guid", priority->GetGUID().GetCounter()).UInt("wanted_marks", view.WantedMarks)
                    .Real("apart_yd", view.ApartYd).UInt("instance_id", map->GetInstanceId()).Emit();
        }
    }

    /// The creatures of the last fight (\a run's `Finish`) among \a fighters that a few damage dealers of \a members end now (`BotFinish::Plan`): each of
    /// those strikes its own in \a strikes, whatever its strike order says. The area damage counts for one that stands at the tank.
    void AddFinishers(BotTargetPlan::Lane& lane, BotInstanceController::Run const* run, Map* map, std::vector<Player*> const& members,
        std::vector<Creature*> const& fighters, std::map<ObjectGuid, Creature*>& strikes)
    {
        std::map<ObjectGuid, ObjectGuid>& finishers = lane.Finishers();
        std::vector<Creature*> last;
        if (run && run->MapId == map->GetId())
            for (Creature* const creature : fighters)
                if (run->Pull.Finish.contains(creature->GetGUID()) && !creature->HasBreakableByDamageCrowdControlAura()
                    && !creature->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL))
                    last.push_back(creature);
        Player* tank = nullptr;
        for (Player* const member : members)
            if (member->IsAlive() && sBotLfgMgr->IsPartyTank(member))
                tank = member;
        if (last.empty() || !tank)
        {
            for (Player const* const member : members)
                finishers.erase(member->GetGUID());
            return;
        }
        std::vector<BotPriorityEnemy::Enemy> const enemies = EnemiesOf(tank, members, last);
        double const areaPerSec = BotGatherCapacity::DamagePerCreature(tank, members, fighters.size()) * (1.0 - BotGatherProjection::FOCUS_SHARE);
        std::vector<BotFinish::Left> left;
        for (std::size_t i = 0; i < last.size(); ++i)
            left.push_back({ BotGatherCapacity::HealthLeft(last[i]), enemies[i].HarmPerSec,
                tank->GetExactDist2d(last[i]) - last[i]->GetCombatReach() <= StandCleaveYards && BotAI::AreaReaches(last[i]) ? areaPerSec : 0.0 });
        std::vector<Player*> dealers;
        std::vector<BotFinish::Hand> hands;
        for (Player* const member : members)
        {
            if (!member->IsAlive() || member == tank || sBotRotationMgr->IsPartyHealer(member))
                continue;
            BotFinish::Hand hand;
            hand.PerSec = BotGatherCapacity::StrikeDamage(tank, member);
            auto const before = finishers.find(member->GetGUID());
            Creature const* const marked = MarkedOf(member, fighters);
            for (std::size_t i = 0; i < last.size(); ++i)
            {
                hand.Reaches.push_back(member->GetExactDist2d(last[i]) <= BotDungeonPrepRules::FINISHES_YD && member->IsWithinLOSInMap(last[i]));
                hand.Bound.push_back(marked && marked != last[i]);
                if (before != finishers.end() && before->second == last[i]->GetGUID())
                    hand.On = int(i);
            }
            dealers.push_back(member);
            hands.push_back(std::move(hand));
        }
        std::vector<int> const plan = BotFinish::Plan(left, hands);
        for (std::size_t i = 0; i < dealers.size(); ++i)
        {
            ObjectGuid const member = dealers[i]->GetGUID();
            if (plan[i] < 0)
            {
                finishers.erase(member);
                continue;
            }
            Creature* const own = last[std::size_t(plan[i])];
            strikes[member] = own;
            if (std::exchange(finishers[member], own->GetGUID()) != own->GetGUID())
                BotEvent("Group", "controller", "finish_order").By("framework").Str("member", dealers[i]->GetName()).UInt("entry", own->GetEntry())
                    .UInt("guid", own->GetGUID().GetCounter()).Real("health", left[std::size_t(plan[i])].Health).Real("area_per_s", left[std::size_t(plan[i])].AreaPerSec)
                    .Real("strikes_per_s", hands[i].PerSec).UInt("left", uint32(last.size())).UInt("fighting", uint32(fighters.size())).UInt("instance_id", map->GetInstanceId()).Emit();
        }
    }

    BotAI* AiOf(Player* player)
    {
        return player ? dynamic_cast<BotAI*>(player->GetAI()) : nullptr;
    }
}

namespace
{
    /// An encounter whose walking adds cast a raid-wide rite when they reach the boss's home, and what the strategy
    /// choice reads of it. From the encounter's script (boss_the_venomous_abyss.cpp, Nek'zali the Soulcoiler): a
    /// Restless Amani at the Soulcoil Well casts Soulcoil Rite and gives her Soulcoil Rite Energy; at full energy she
    /// takes Uncoiled Rage; a wave is six Amani; Stage Two fills her energy 4 every 9 s; at 50% health the Intermission
    /// brings two Echoes of Jawae whose death ends it, and Stage Two's Uncoiling empties her energy. So the energy only
    /// builds up to her enrage until the next emptying: the horizon the kill is measured against is the end of the
    /// Intermission before it, her death after it.
    struct WalkingAddRite
    {
        uint32 Encounter;
        uint32 RiteSpell;               // the rite's raid damage and damage over time
        uint32 EnergySpell;             // its energize on the boss
        uint32 BlightSpell;             // a walking add's death: raid damage
        uint32 BlightDotSpell;          // and a stacking damage over time on every player
        uint32 AddsPerWave;
        float WaveEverySecEarly;        // the waves before the phase (Stage One: every 68.5 s)
        float WaveEverySecLate;         // and after it (Stage Two: every 40 s)
        float FirstWaveSecEarly;        // the first wave after the pull (40 s) and after the phase (22.5 s)
        float FirstWaveSecLate;
        float RiseSec[3];               // a wave's three rises after its start, two adds each
        float EnergyPerSecFloor;        // the boss's least energy gain a second
        float PhasePct;                 // the boss's health where its phase adds come
        float PhaseAddHealthOfBoss;     // their health together, as a share of the boss's maximum (the reference kill's 85.9 M of 223.0 M)
        uint32 PhaseAddEntry;
        // The priors a pull replaces by its own measure (raid finder Nek'zali kills, tools/dps-model `taken`): a rite's
        // direct hit per player, its damage over time per player, stack and second, and the raid's damage taken a second
        // per player besides the rite.
        float RiteBurstPerPlayer;
        float RiteDotPerPlayerSec;
        float BaseTakenPerPlayerSec;
    };
    WalkingAddRite const WalkingAddRites[] =
    {
        { 3470, 1288772, 1288773, 1294729, 1307939, 6, 68.5f, 40.0f, 40.0f, 22.5f, { 12.7f, 13.9f, 15.2f }, 4.0f / 9.0f, 50.0f,
          0.385f, 263050, 20200.0f, 76900.0f / 25.0f, 204000.0f / 25.0f },
    };

    /// A healer's projected gross healing a second (its effective rate over 1 - its overheal share: the capacity a heavier
    /// damage intake can use), from `bot_heal_model`.
    double ModelGrossHealing(BotOutputModel::Projection const& projection)
    {
        double const overheal = projection.HasRow ? std::clamp(projection.Fit.Overheal, 0.0, 0.9) : 0.4;
        return projection.Rate / (1.0 - overheal);
    }

    /// What one cast of \a direct (and its damage over time \a dot, 0: the same spell) does to one player, from the spell
    /// data at \a difficulty with \a caster's scaling: the direct hit, the damage over time per stack and tick, the tick,
    /// the duration and the stack cap.
    struct EventCost { float Burst = 0.0f; float DotPerTick = 0.0f; float TickSec = 1.0f; float DotSec = 0.0f; uint32 MaxStacks = 1; };
    EventCost CostOf(uint32 direct, uint32 dot, Unit const* caster, Difficulty difficulty)
    {
        EventCost cost;
        for (uint32 spellId : { direct, dot ? dot : direct })
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, difficulty);
            if (!info)
                continue;
            for (SpellEffectInfo const& effect : info->GetEffects())
            {
                if (spellId == direct && effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE))
                    cost.Burst += float(effect.CalcValue(caster));
                if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE) && (spellId == dot || !dot))
                {
                    cost.DotPerTick += float(effect.CalcValue(caster));
                    cost.TickSec = effect.ApplyAuraPeriod ? float(effect.ApplyAuraPeriod) / 1000.0f : 1.0f;
                    cost.DotSec = info->GetMaxDuration() > 0 ? float(info->GetMaxDuration()) / 1000.0f : 0.0f;
                    cost.MaxStacks = std::max(1u, info->StackAmount);
                }
            }
            if (direct == dot || !dot)
                break;
        }
        return cost;
    }

    WalkingAddRite const* RiteOf(uint32 encounter)
    {
        for (WalkingAddRite const& rite : WalkingAddRites)
            if (rite.Encounter == encounter)
                return &rite;
        return nullptr;
    }

    /// The party's damage a second expected before a pull: the sum of its living members' projected single-target damage
    /// (`bot_dps_model`: spec, talent build, item level or primary stat) times their role's presence factor.
    float PriorRaidRate(std::vector<Player*> const& members)
    {
        double total = 0.0;
        for (Player* const member : members)
            if (member->IsAlive())
                total += sBotOutputModel->Damage(member).Rate * sBotOutputModel->DamagePresence(member);
        return float(total);
    }

    /// The pull's measured rate replaces the prior over its first this many seconds.
    constexpr float MeasuredRateFullSec = 20.0f;

    float EnergyOf(uint32 spellId)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info)
            return 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_ENERGIZE) || effect.IsEffect(SPELL_EFFECT_ENERGIZE_PCT) || effect.IsAura())
                if (effect.BasePoints > 0)
                    return effect.BasePoints;
        return 0.0f;
    }
}

float BotAI::FightDamageRate() const
{
    if (!_fightDamageSinceMs)
        return 0.0f;
    uint32 const elapsed = getMSTimeDiff(_fightDamageSinceMs, getMSTime());
    if (elapsed < FightRateMinMs)
        return 0.0f;
    return float(double(_fightDamage) * 1000.0 / double(elapsed));
}

/// The yards of a way that may lie within an area's margin: a walker that starts at the edge of one has not entered it.
static constexpr float DRY_WAY_INSIDE_YD = 1.0f;

/// The whole way of \a player over dry ground between the areas of \a ground to (\a x, \a y), off their edges as far as the gaps between them leave;
/// `InsideYd` over `DRY_WAY_INSIDE_YD`: there is none.
static BotGroundWalk::Step DryWayTo(BotAI const& ai, Player const* player, std::vector<BotGroundWalk::Disk> const& ground, float x, float y)
{
    return BotGroundWalk::WalkRound(player->GetPositionX(), player->GetPositionY(), x, y, ground, { BotHazard::CLOSE_RELEASE_MARGIN, BotHazard::EDGE_MARGIN },
        ai.FloorWay());
}

namespace
{
    /// The walking-add strategy of one party on \a rite's encounter: the projection of the kill against the boss's full
    /// energy and the health curves of both sides (`BotTargetPlan::ChooseStrategy`), kept by `KeepStrategy`, or the
    /// strategy a GM forced on the instance. Writes `Group.controller.target_strategy` on a change and
    /// `Group.controller.target_projection` every 5 s.
    void ChooseWalkingAddStrategy(BotInstanceController& controller, Map* map, WalkingAddRite const& rite, ObjectGuid groupGuid,
        std::vector<Player*> const& members, Creature* boss, Player* reader, uint32 encounter, uint32 now,
        BotTargetPlan::Party& party)
    {
        BotTargetBoard& board = controller.TargetBoard();
        BotTargetBoard::Strategy& strategy = board.Strategies[groupGuid];
        BotTargetPlan::StrategyInput input;
        double maxHealth = 0.0;
        double health = 0.0;
        double meanHealthPct = 0.0;
        float lowestPct = 100.0f;
        uint32 living = 0;
        uint32 fightMs = 0;
        uint32 fightFrom = 0;
        double healed = 0.0;
        double priorCapacity = 0.0;
        double overhealSum = 0.0;
        uint32 overhealN = 0;
        double mana = 0.0;
        double maxMana = 0.0;
        std::vector<std::pair<Player*, BotOutputModel::Projection>> healers;
        // The model's rate is the boss's damage a second over a whole pull (the time on its phase adds included): over the
        // encounter's units (the boss and its phase adds, the work below) the same pull deals it that much more.
        float const priorBossRate = PriorRaidRate(members);
        input.PriorRatePerSec = priorBossRate * (1.0f + rite.PhaseAddHealthOfBoss);
        for (Player* const member : members)
        {
            BotAI* const ai = AiOf(member);
            if (ai)
            {
                input.MeasuredRatePerSec += ai->FightDamageRate();
                if (uint32 const since = ai->FightSinceMs())
                {
                    fightMs = std::max(fightMs, getMSTimeDiff(since, now));
                    fightFrom = fightFrom ? std::min(fightFrom, since) : since;
                }
            }
            if (sBotRotationMgr->IsPartyHealer(member) && member->IsAlive())
            {
                if (ai)
                    healed += double(ai->FightHealing());
                BotOutputModel::Projection projection = sBotOutputModel->Healing(member);
                priorCapacity += ModelGrossHealing(projection);
                if (projection.HasRow)
                {
                    overhealSum += projection.Fit.Overheal;
                    ++overhealN;
                }
                healers.push_back({ member, std::move(projection) });
                if (member->GetMaxPower(POWER_MANA) > 0)
                {
                    mana += member->GetPower(POWER_MANA);
                    maxMana += member->GetMaxPower(POWER_MANA);
                }
            }
            maxHealth += member->GetMaxHealth();
            if (member->IsAlive())
            {
                health += member->GetHealth();
                meanHealthPct += member->GetHealthPct();
                lowestPct = std::min(lowestPct, member->GetHealthPct());
                ++living;
            }
        }
        if (members.empty() || maxHealth <= 0.0)
            return;
        float const memberMaxHealth = float(maxHealth / double(members.size()));
        float const toPct = 100.0f / memberMaxHealth;           // per player amount -> share of a member's health
        float const raidToPct = float(100.0 / maxHealth);       // raid amount -> share of the raid's health
        float const fightSec = float(fightMs) / 1000.0f;
        if (!strategy.FightFromMs || (fightFrom && fightFrom != strategy.FightFromMs && getMSTimeDiff(strategy.FightFromMs, fightFrom) > 30000))
        {
            strategy = BotTargetBoard::Strategy();
            strategy.FightFromMs = fightFrom ? fightFrom : now;
            strategy.ManaFrom = maxMana > 0.0 ? float(mana / maxMana) : 0.0f;
        }
        input.MeasuredWeight = std::min(1.0f, fightSec / MeasuredRateFullSec);
        float const raidHealthPct = living ? float(meanHealthPct / living) : 0.0f;

        // The healers' capacity: their highest healing a second over 5 s on this pull, made gross by their overheal share,
        // never under the per-spec prior.
        strategy.Healing.emplace_back(now, healed);
        while (strategy.Healing.size() > 2 && getMSTimeDiff(strategy.Healing.front().first, now) > 5000)
        {
            auto const& front = strategy.Healing.front();
            float const sec = float(getMSTimeDiff(front.first, now)) / 1000.0f;
            if (sec >= 4.5f)
                strategy.PeakHealPerSec = std::max(strategy.PeakHealPerSec, float((healed - front.second) / sec));
            strategy.Healing.pop_front();
        }
        float const overheal = overhealN ? float(overhealSum / overhealN) : 0.4f;
        float const measuredCapacity = strategy.PeakHealPerSec / (1.0f - overheal);
        float const capacity = std::max(measuredCapacity, float(priorCapacity));

        // The damage taken besides the add events: the healing so far and the health missing, over the fight, against the prior.
        float const measuredTaken = fightSec >= 10.0f ? float((healed + (maxHealth - health)) / fightSec) : 0.0f;
        float const priorTaken = rite.BaseTakenPerPlayerSec * float(members.size());
        float const baseTaken = fightSec >= 10.0f ? input.MeasuredWeight * measuredTaken + (1.0f - input.MeasuredWeight) * priorTaken : priorTaken;

        // Mana: the healers' measured spend from the pull, their mana left over it.
        float const manaShare = maxMana > 0.0 ? float(mana / maxMana) : 1.0f;
        float const manaSpendPerSec = fightSec >= 10.0f ? (strategy.ManaFrom - manaShare) / fightSec : 0.0f;
        float const manaSec = manaSpendPerSec > 0.0f ? manaShare / manaSpendPerSec : 1e9f;

        uint32 phaseAddsAlive = 0;
        double phaseAddsWork = 0.0;
        std::vector<float> walkingEta;
        bool newWalker = false;
        for (BotTargetPlan::Enemy const& enemy : party.Enemies)
        {
            if (enemy.Kind == BotTargetPlan::UnitKind::Walking)
            {
                ++input.AddsWalking;
                walkingEta.push_back(enemy.EtaSec);
                if (strategy.Walkers.insert(enemy.Guid).second)
                {
                    newWalker = true;
                    strategy.WalkSec = std::max(strategy.WalkSec, enemy.EtaSec);
                }
            }
            if (enemy.Entry == rite.PhaseAddEntry)
            {
                ++phaseAddsAlive;
                phaseAddsWork += double(enemy.Health);
            }
        }
        if (newWalker && (!strategy.WaveMs || getMSTimeDiff(strategy.WaveMs, now) > 25000))
            strategy.WaveMs = now - uint32(rite.RiseSec[0] * 1000.0f);
        bool const beforePhase = boss->GetHealthPct() > rite.PhasePct && !phaseAddsAlive;
        if (!beforePhase && !phaseAddsAlive && !strategy.StageTwoMs)
            strategy.StageTwoMs = now;
        if (beforePhase)
            phaseAddsWork = double(boss->GetMaxHealth()) * rite.PhaseAddHealthOfBoss;
        double const killWork = double(boss->GetHealth()) + phaseAddsWork;
        input.WorkLeft = beforePhase ? double(boss->GetHealth()) - double(boss->GetMaxHealth()) * rite.PhasePct / 100.0 + phaseAddsWork
            : phaseAddsAlive ? phaseAddsWork : double(boss->GetHealth());
        Powers const power = boss->GetPowerType();
        input.Energy = float(boss->GetPower(power));
        input.MaxEnergy = float(boss->GetMaxPower(power));
        if (!strategy.EnergyFromMs || input.Energy < strategy.EnergyFrom)
        {
            strategy.EnergyFrom = input.Energy;
            strategy.EnergyFromMs = now;
        }
        uint32 const energyMs = getMSTimeDiff(strategy.EnergyFromMs, now);
        float const measuredEnergy = energyMs >= 5000 ? (input.Energy - strategy.EnergyFrom) * 1000.0f / float(energyMs) : 0.0f;
        input.EnergyPerSec = std::max(measuredEnergy, rite.EnergyPerSecFloor);
        input.EnergyPerAdd = EnergyOf(rite.EnergySpell);
        input.AddsPerWave = rite.AddsPerWave;
        bool const early = beforePhase || phaseAddsAlive;
        input.WaveEverySec = early ? rite.WaveEverySecEarly : rite.WaveEverySecLate;

        // The add events: the walking adds alive at their walk, then the waves to come (a wave's three rises, two adds
        // each, then the walk) up to five minutes out.
        float const walkSec = strategy.WalkSec > 0.0f ? strategy.WalkSec : 20.0f;
        float nextWaveSec;
        if (!early && strategy.StageTwoMs && (!strategy.WaveMs || int32(strategy.WaveMs - strategy.StageTwoMs) < 0))
            nextWaveSec = rite.FirstWaveSecLate - float(getMSTimeDiff(strategy.StageTwoMs, now)) / 1000.0f;
        else if (strategy.WaveMs)
            nextWaveSec = input.WaveEverySec - float(getMSTimeDiff(strategy.WaveMs, now)) / 1000.0f;
        else
            nextWaveSec = rite.FirstWaveSecEarly - fightSec;
        while (nextWaveSec < 0.0f)
            nextWaveSec += input.WaveEverySec;
        std::vector<float> arrivals = walkingEta;
        for (float wave = nextWaveSec; wave < 300.0f; wave += input.WaveEverySec)
            for (float rise : rite.RiseSec)
                for (uint32 i = 0; i < rite.AddsPerWave / 3; ++i)
                    arrivals.push_back(wave + rise + walkSec);

        EventCost const riteData = CostOf(rite.RiteSpell, 0, boss, map->GetDifficultyID());
        EventCost const blight = CostOf(rite.BlightSpell, rite.BlightDotSpell, boss, map->GetDifficultyID());
        BotTargetPlan::HealthCurveInput common;
        common.RaidHealthPct = raidHealthPct;
        common.SpreadPct = living ? std::max(0.0f, raidHealthPct - lowestPct) : 0.0f;
        common.BaseTakenPctPerSec = baseTaken * raidToPct;
        common.HealPctPerSec = capacity * raidToPct;
        common.ManaSec = manaSec;
        for (BotCooldownPlan::PlanEntry const& entry : controller.CooldownBoard().OfParty(groupGuid).Fight.Sequence)
            if (entry.Status == BotCooldownPlan::PlanStatus::Planned || entry.Status == BotCooldownPlan::PlanStatus::Issued
                || entry.Status == BotCooldownPlan::PlanStatus::Fired)
            {
                float const from = float(int32(entry.Row.StartMs - now)) / 1000.0f;
                float const to = from + float(entry.Row.EffectMs ? entry.Row.EffectMs : entry.Row.EndMs - entry.Row.StartMs) / 1000.0f;
                if (to > 0.0f)
                    common.CooldownSec.emplace_back(std::max(0.0f, from), to);
            }
        // A rite's cost: `bot_rite_model` (the raid's measured totals, per player), else the encounter's priors.
        BotOutputModel::RiteRow riteModel;
        bool const riteModelled = sBotOutputModel->Rite(rite.RiteSpell, riteModel) && riteModel.Players > 0.0;
        float const riteBurstPerPlayer = riteModelled ? float(riteModel.Burst / riteModel.Players) : rite.RiteBurstPerPlayer;
        float const riteDotPerPlayerSec = riteModelled ? float(riteModel.PerStackPerSec / riteModel.Players) : rite.RiteDotPerPlayerSec;
        float const riteDotSec = riteModelled && riteModel.DotSec > 0.0 ? float(riteModel.DotSec)
            : riteData.DotSec > 0.0f ? riteData.DotSec : 44.0f;

        // The healing test over the projected kill (the boss and the phase adds left, at the projected rate): the healers'
        // projected gross healing a second, each cut by its mana over the kill, against the damage taken a second besides
        // the rites, each active rite stack's rate and each rite's direct hit over the kill, every walking add arriving.
        float const projectedRate = input.MeasuredRatePerSec > 0.0f ? input.MeasuredWeight * input.MeasuredRatePerSec
            + (1.0f - input.MeasuredWeight) * input.PriorRatePerSec : input.PriorRatePerSec;
        BotTargetPlan::StrategyConfig strategyConfig;
        strategyConfig.GateOnHealing = false;
        float const killSec = projectedRate > 0.0f ? std::min(float(killWork / projectedRate), strategyConfig.MaxKillSec) : 0.0f;
        double modelHealing = 0.0;
        float lowestManaShare = 1.0f;
        for (auto const& [healer, projection] : healers)
        {
            float const share = projection.HasRow
                ? float(BotOutputModel::ManaShareOverHorizon(projection.Fit, healer->GetPower(POWER_MANA), killSec)) : 1.0f;
            lowestManaShare = std::min(lowestManaShare, share);
            modelHealing += ModelGrossHealing(projection) * share;
        }
        BotOutputModel::RiteLoad const riteLoad = BotOutputModel::LoadOfRites(arrivals, killSec, riteDotSec, riteData.MaxStacks);
        float const ritePerStack = riteDotPerPlayerSec * float(members.size());
        float const riteBurst = riteBurstPerPlayer * float(members.size());
        input.HealPerSec = std::max(measuredCapacity, float(modelHealing));
        input.TakenPerSec = killSec > 0.0f ? baseTaken + ritePerStack * float(riteLoad.MeanStacks)
            + riteBurst * float(riteLoad.Events) / killSec : 0.0f;

        // Boss-through: each arrival a rite (the measured amounts; the spell data's tick and stack cap).
        input.BossCurve = common;
        input.BossCurve.EventSec = arrivals;
        input.BossCurve.BurstPct = riteBurstPerPlayer * toPct;
        input.BossCurve.DotTickSec = riteData.TickSec;
        input.BossCurve.DotPctPerTick = riteDotPerPlayerSec * riteData.TickSec * toPct;
        input.BossCurve.DotSec = riteDotSec;
        input.BossCurve.DotMaxStacks = riteData.MaxStacks;
        // The split: each add killed on its walk, its death a blight (the spell data's amounts).
        input.SplitCurve = common;
        for (float arrival : arrivals)
            input.SplitCurve.EventSec.push_back(arrival * 0.5f);
        input.SplitCurve.BurstPct = blight.Burst * toPct;
        input.SplitCurve.DotTickSec = blight.TickSec;
        input.SplitCurve.DotPctPerTick = blight.DotPerTick * toPct;
        input.SplitCurve.DotSec = blight.DotSec;
        input.SplitCurve.DotMaxStacks = blight.MaxStacks;

        BotTargetPlan::StrategyVerdict const verdict = BotTargetPlan::ChooseStrategy(input, strategyConfig);
        char const* why = verdict.Why;
        bool chosen = BotTargetPlan::KeepStrategy(strategy.Known, strategy.BossThrough, verdict, fightSec, input.MeasuredWeight,
            BotTargetPlan::HysteresisConfig(), why);
        if (board.Force == BotTargetBoard::Forced::Boss)
        {
            chosen = true;
            why = "forced_boss";
        }
        else if (board.Force == BotTargetBoard::Forced::Split)
        {
            chosen = false;
            why = "forced_split";
        }
        float const rate = projectedRate;
        bool const changed = !strategy.Known || strategy.BossThrough != chosen;
        auto curveFields = [&](BotEvent& ev, char const* prefix, BotTargetPlan::HealthCurve const& curve)
        {
            std::string const p(prefix);
            ev.Real((p + "peak_dps").c_str(), curve.PeakTakenPctPerSec / raidToPct).Real((p + "peak_at_s").c_str(), curve.PeakAtSec)
                .Real((p + "capacity_at_peak").c_str(), curve.CapacityAtPeakPctPerSec / raidToPct)
                .Real((p + "sustained_at_peak").c_str(), curve.SustainedAtPeakPctPerSec / raidToPct)
                .Real((p + "lowest_health_pct").c_str(), curve.LowestHealthPct).Real((p + "lowest_at_s").c_str(), curve.LowestAtSec)
                .Real((p + "lowest_member_pct").c_str(), curve.LowestMemberPct).UInt((p + "max_stacks").c_str(), curve.MaxStacks)
                .Real((p + "mana_out_s").c_str(), curve.ManaOutSec).Bool((p + "sustain_ok").c_str(), curve.SustainOk).Bool((p + "floor_ok").c_str(), curve.FloorOk);
        };
        auto fill = [&](BotEvent& ev)
        {
            ev.Bot(reader).By("framework").UInt("party", groupGuid.GetCounter()).UInt("encounter", encounter)
                .Str("strategy", chosen ? "boss_through" : "add_split").Str("why", why).Str("verdict", verdict.BossThrough ? "boss_through" : "add_split")
                .Str("verdict_why", verdict.Why).Real("fight_s", fightSec).Real("prior_rate", input.PriorRatePerSec)
                .Real("measured_rate", input.MeasuredRatePerSec).Real("measured_weight", input.MeasuredWeight)
                .Real("boss_health", double(boss->GetHealth())).Real("phase_adds_health", phaseAddsWork).Real("kill_work", killWork)
                .Str("horizon", early ? "intermission_end" : "kill").Real("horizon_work", input.WorkLeft)
                .Real("rate", rate).Real("kill_total_s", rate > 0.0f ? killWork / rate : 0.0)
                .Real("horizon_s", verdict.KillSec).Real("rite_rate", verdict.RiteRatePerSec).Real("rage_s", verdict.RageSec)
                .Real("margin_s", verdict.MarginSec).Real("energy", input.Energy).Real("max_energy", input.MaxEnergy)
                .Real("energy_per_s", input.EnergyPerSec).Real("energy_per_add", input.EnergyPerAdd)
                .Real("energy_at_kill", verdict.EnergyAtKill).UInt("adds_walking", input.AddsWalking).Real("arrivals", verdict.Arrivals)
                .Real("next_wave_s", nextWaveSec).Real("walk_s", walkSec)
                .Real("base_taken", baseTaken).Real("measured_taken", measuredTaken).Real("capacity", capacity)
                .Real("measured_capacity", measuredCapacity).Real("prior_capacity", priorCapacity).Real("mana_share", manaShare)
                .Real("mana_s", manaSec < 1e8f ? manaSec : -1.0f).UInt("cooldown_rows", uint32(common.CooldownSec.size()))
                .Real("rite_burst_spell", riteData.Burst).Real("rite_dot_tick_spell", riteData.DotPerTick)
                .Real("blight_burst_spell", blight.Burst).Real("blight_dot_tick_spell", blight.DotPerTick)
                .Real("raid_health_pct", raidHealthPct).Real("lowest_member_now_pct", lowestPct)
                .Real("boss_health_pct", boss->GetHealthPct()).Real("raid_max_health", maxHealth);
            curveFields(ev, "boss_", verdict.BossCurve);
            curveFields(ev, "split_", verdict.SplitCurve);
        };
        if (changed)
        {
            BotEvent ev("Group", "controller", "target_strategy");
            fill(ev);
            ev.Bool("changed", strategy.Known).Emit();
        }
        if (changed)
        {
            bool const damageOk = verdict.KillSec > 0.0f && verdict.KillSec <= strategyConfig.MaxKillSec && verdict.MarginSec >= 0.0f;
            BotEvent("Group", "controller", "strategy").Bot(reader).By("framework").UInt("party", groupGuid.GetCounter())
                .UInt("encounter", encounter).Real("fight_s", fightSec)
                .Real("raid_dps", rate).Real("prior_dps", input.PriorRatePerSec).Real("prior_boss_dps", priorBossRate)
                .Real("measured_dps", input.MeasuredRatePerSec)
                .Real("measured_weight", input.MeasuredWeight).Real("boss_health", double(boss->GetHealth()))
                .Real("echo_health", phaseAddsWork).Real("kill_work", killWork).Str("phase", beforePhase ? "stage_one" : phaseAddsAlive ? "intermission" : "stage_two")
                .Real("kill_eta", killSec).Real("horizon_eta", verdict.KillSec).Real("rage_eta", verdict.RageSec)
                .Real("kill_margin", strategyConfig.KillMargin).Real("margin_s", verdict.MarginSec).Bool("damage_ok", damageOk)
                .Real("heal_ps", input.HealPerSec).Real("heal_model_ps", modelHealing).Real("heal_measured_ps", measuredCapacity)
                .UInt("healers", uint32(healers.size())).Real("mana_share_min", lowestManaShare)
                .Real("taken_ps", input.TakenPerSec).Real("base_taken_ps", baseTaken).Real("stacks", riteLoad.MeanStacks)
                .UInt("max_stacks", riteLoad.MaxStacks).UInt("rites", riteLoad.Events).Real("rite_per_stack_ps", ritePerStack)
                .Real("rite_burst", riteBurst).Bool("rite_model", riteModelled)
                .Real("margin", strategyConfig.HealMargin).Bool("heal_ok", verdict.HealOk)
                .Str("verdict", verdict.BossThrough ? "boss" : "split").Str("choice", chosen ? "boss" : "split").Str("why", why)
                .Bool("changed", strategy.Known).Emit();
        }
        // Each member's projection, once a pull: what the raid's prior is the sum of.
        if (!strategy.Projected)
        {
            strategy.Projected = true;
            for (Player* const member : members)
            {
                BotOutputModel::Projection const damage = sBotOutputModel->Damage(member);
                BotEvent ev("Group", "controller", "bot_projection");
                ev.Bot(member).By("framework").UInt("party", groupGuid.GetCounter()).UInt("encounter", encounter)
                    .UInt("spec", uint32(member->GetPrimarySpecialization())).Str("build", BotOutputModel::Store::BuildKeyOf(member))
                    .Real("item_level", member->GetAverageItemLevel()).Bool("alive", member->IsAlive())
                    .Real("dps", damage.Rate).Real("dps_spread", damage.Spread).Str("dps_source", damage.Source)
                    .Real("presence", sBotOutputModel->DamagePresence(member));
                if (sBotRotationMgr->IsPartyHealer(member))
                {
                    BotOutputModel::Projection const healing = sBotOutputModel->Healing(member);
                    ev.Real("hps", healing.Rate).Real("hps_gross", ModelGrossHealing(healing)).Real("hps_spread", healing.Spread)
                        .Str("hps_source", healing.Source).Int("mana", member->GetPower(POWER_MANA)).Int("mana_max", member->GetMaxPower(POWER_MANA));
                }
                ev.Emit();
            }
        }
        if (changed || getMSTimeDiff(strategy.LoggedMs, now) >= 5000)
        {
            strategy.LoggedMs = now;
            BotEvent ev("Group", "controller", "target_projection");
            fill(ev);
            ev.Emit();
        }
        strategy.Known = true;
        strategy.BossThrough = chosen;
        party.BossThrough = chosen;
    }
}

void BotAI::PlanTargetOrders(BotInstanceController& controller, Map* map)
{
    BotTargetPlan::Config const config;
    BotTargetPlan::Snapshot snapshot;
    snapshot.NowMs = getMSTime();
    std::vector<uint32> const killFirst = controller.KillFirstEntries();
    std::map<ObjectGuid, char const*> offKillFirst;

    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
        if (!group)
            continue;
        std::vector<Player*> members;
        Player* reader = nullptr;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map)
            {
                members.push_back(member);
                if (!reader && member->IsAlive() && member->IsInCombat())
                    reader = member;
            }
        if (!reader)
            continue;
        // A creature counts within the search of any living member: a member revived at the entrance, or away on an errand,
        // is not the place the party fights at.
        auto const nearParty = [&](Creature const* creature)
        {
            for (Player* const member : members)
                if (member->IsAlive() && member->GetExactDist(creature) <= TargetPlanSearchYards)
                    return true;
            return false;
        };
        Creature* boss = nullptr;
        BotEncounter::Policy const* policy = BotEncounter::ActivePolicy(reader, &boss);
        if (!policy || !boss)
        {
            policy = nullptr;
            boss = nullptr;
        }
        // A carry (`route ... into BOSS`): the boss the party pulled with carried route creatures alive and those creatures,
        // while both fight the party. The dealers strike the boss and its orders' adds; the carried creatures die to that cleave
        // (`BotTargetPlan::UnitKind::Carried`), with an encounter policy or without one.
        std::vector<Creature*> carried;
        Creature* carryBoss = nullptr;
        if (BotInstanceController::Run const* const run = controller.FindRun(groupGuid))
        {
            auto const fightsParty = [&](Creature const* creature)
            {
                for (Player* const member : members)
                    if (creature->IsInCombatWith(member))
                        return true;
                return false;
            };
            Creature* b = run->Carry.Boss.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*reader, run->Carry.Boss);
            // A boss pulled with nothing carried: the one the party fights.
            if (run->Carry.Boss.IsEmpty())
                for (Player* const member : members)
                    for (auto const& [guid, combat] : member->GetCombatManager().GetPvECombatRefs())
                        if (Creature* const c = combat->GetOther(member)->ToCreature(); !b && c && c->IsAlive() && c->IsDungeonBoss())
                            b = c;
            if (b && b->IsAlive() && fightsParty(b))
            {
                for (ObjectGuid const& guid : run->Carry.Carried)
                    if (Creature* const c = ObjectAccessor::GetCreature(*reader, guid); c && c->IsAlive()
                        && BotTurnMemo::MayAttack(reader, c) && fightsParty(c))
                        carried.push_back(c);
                // A creature of the dungeon that joins the boss's fight uncalled and strikes the whole party again and again is one of them.
                for (Player* const member : members)
                    for (auto const& [guid, combat] : member->GetCombatManager().GetPvECombatRefs())
                        if (Creature* const c = combat->GetOther(member)->ToCreature(); c && c != b && c->IsAlive() && c->GetSpawnId()
                            && !c->IsDungeonBoss() && !c->IsControlledByPlayer() && HurtsWholeParty(c) && BotTurnMemo::MayAttack(reader, c)
                            && std::find(carried.begin(), carried.end(), c) == carried.end())
                            carried.push_back(c);
                if (!carried.empty())
                    carryBoss = b;
            }
            // The guide's kill order of the boss's carried creatures (`carry_kill`): the listed entries first, in order,
            // then the rest.
            std::vector<uint32> const order = b ? controller.CarryKillEntries(b->GetEntry()) : std::vector<uint32>();
            auto const rank = [&](Creature const* c)
            {
                auto const at = std::find(order.begin(), order.end(), c->GetEntry());
                return at == order.end() ? order.size() : std::size_t(at - order.begin());
            };
            std::stable_sort(carried.begin(), carried.end(), [&](Creature const* x, Creature const* y) { return rank(x) < rank(y); });
        }
        // A trash fight's guard casters: the creatures fighting the party whose casts heal or crowd-control
        // (`BotRotationMgr::GuardCasts`), from the first moment they fight it: retail parties keep a melee member on such a
        // caster, and a guard given only once no member stands next to it arrives after its cast began. A creature a carry
        // holds is left to it.
        std::vector<Creature*> guards;
        std::map<Creature*, uint8> stragglers;  // the casters that stand off from the tank, and how many escorts each is given
        Creature* farGuard = nullptr;
        ObjectGuid farGuardHandler;
        if (!policy && !carryBoss)
        {
            BotTargetPlan::Lane const guardLane = controller.TargetLane();
            BotInstanceController::Run const* const guardRun = controller.FindRun(groupGuid);
            // At a guide stand (`stand chain`) the gather draws the pack onto the tank: while the tank gathers, the members
            // wait at the chain's wait point, and once the gathered pack is fought it stacks on the tank. The guard lane keeps
            // a melee dealer only on a caster inside that spot's pack; one away from it is drawn in by the gather or left to a
            // ranged kick, and the melee stay on the stacked pack's cleave targets.
            std::optional<Position> standPack;
            if (guardRun && guardRun->MapId == map->GetId() && guardRun->Chain.StandKind != BotPullChainOrders::ChainStandKind::None)
            {
                if (guardRun->Chain.ChainGathering)
                    standPack = guardRun->Chain.ChainWait;
                else if (guardRun->Chain.ChainFighting)
                    for (Player* const member : members)
                        if (member->IsAlive() && sBotLfgMgr->IsPartyTank(member))
                            standPack = member->GetPosition();
            }
            // Of the guard casters outside the stand's pack one keeps a guard: a melee kicker interrupts it so it walks into
            // the stack (the reference's tagger kicks the far Earthwhisper Tender and it follows into the stack). The one a
            // guard order already holds keeps it, else the nearest to the pack. While the stand has a tagger, that guard is
            // the tagger's alone: the other melee stay on the stack, where a far caster's neighbours would turn on them.
            bool farGuardHeld = false;
            float farGuardYd = 0.0f;
            Player* fightTank = nullptr;
            for (Player* const member : members)
                if (member->IsAlive() && sBotLfgMgr->IsPartyTank(member))
                    fightTank = member;
            float farKickYd = 0.0f;     // the longest interrupt of a living ranged member
            for (Player* const member : members)
                if (member->IsAlive() && ResolveCombatPosture(member) == CombatPosture::Ranged && !sBotRotationMgr->IsPartyHealer(member))
                {
                    uint32 leftMs = 0, recoveryMs = 0;
                    if (SpellInfo const* const kick = sBotRotationMgr->KickSpellOf(member, leftMs, recoveryMs))
                        farKickYd = std::max(farKickYd, kick->GetMaxRange(false, member));
                }
            for (Player* const member : members)
            {
                if (!member->IsAlive())
                    continue;
                for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
                {
                    Creature* const caster = reference->GetOther(member)->ToCreature();
                    if (!caster || !caster->IsAlive() || caster->GetMap() != map || caster->IsControlledByPlayer() || BotDungeonDetail::IsEncounterBoss(caster)
                        || std::find(guards.begin(), guards.end(), caster) != guards.end() || !BotTurnMemo::MayAttack(reader, caster)
                        || !nearParty(caster) || !BotWakeGate::AnswersFight(caster))
                        continue;
                    if (guardRun && guardRun->Carry.Carried.count(caster->GetGUID()))
                        continue;
                    float const standYd = standPack ? standPack->GetExactDist2d(caster) - caster->GetCombatReach() : -1.0f;
                    bool const offStand = standPack && standYd > StandPackYards;
                    // A caster that stands off from the tank walks only while its school is locked: kickers go to it and bring it in
                    // (`BotCasterEscort`), while the tank gathers and at the stand. One that attacks nobody has not been drawn: the
                    // first member beside it would be its target.
                    if (fightTank && caster->GetVictim() && !stragglers.count(caster))
                    {
                        bool const held = guardLane.HasOpen(caster->GetGUID(), BotOrder::TargetRole::Escort);
                        float const tankYd = fightTank->GetExactDist2d(caster) - caster->GetCombatReach();
                        if (!BotCasterEscort::TankNear(BotPullApproachOrders::DrawsGather(fightTank), tankYd, farKickYd))
                            continue;
                        // At the stand a bot as tank pulls such a caster itself while it can.
                        bool const pulled = !held && sBotMgr->IsBotLoggedIn(fightTank->GetGUID()) && BotPullApproachOrders::AtGatherStand(fightTank) && BotTankTools::ReadyPull(fightTank, caster, false);
                        if (!pulled && BotCasterEscort::Straggles(held, tankYd, !caster->isMoving()) && (held || Interruptible(caster, reader)))
                            stragglers[caster] = BotCasterEscort::Escorts(tankYd);
                    }
                    if (stragglers.count(caster))
                        continue;
                    // While the tank draws a gather nobody is sent to guard a caster: the drawn creatures round it turn on the member.
                    if (BotPullChainOrders::PullGatherPhase(member) == 1)
                        continue;
                    std::vector<uint32> const casts = BotRotationMgr::GuardCasts(caster);
                    if (std::none_of(casts.begin(), casts.end(), [&](uint32 spell)
                        {
                            SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, caster->GetMap()->GetDifficultyID());
                            return info && info->CanBeInterrupted(reader, caster);
                        }))
                        continue;
                    bool held = false;
                    for (Player* const other : members)
                        if (BotOrder::Order const* const open = guardLane.OpenOrderOf(other->GetGUID()); open && open->Target == caster->GetGUID()
                            && open->Pick.Role == BotOrder::TargetRole::Guard)
                            held = true;
                    bool covered = false;
                    for (Player* const other : members)
                        if (other->IsAlive() && !sBotRotationMgr->IsPartyHealer(other)
                            && other->GetExactDist2d(caster) - caster->GetCombatReach() <= GuardNextToYards)
                            covered = true;
                    if (!offStand)
                        guards.push_back(caster);
                    else if (!farGuard || (held && !farGuardHeld) || (held == farGuardHeld && standYd < farGuardYd))
                    {
                        farGuard = caster;
                        farGuardHeld = held;
                        farGuardYd = standYd;
                    }
                    // One row per caster and state: guard (uncovered or held), covered, or outside the stand's pack.
                    uint8 const state = offStand ? 3 : held ? 2 : covered ? 0 : 1;
                    {
                        static std::mutex lock;
                        static std::unordered_map<uint64, uint8> last;
                        std::lock_guard<std::mutex> hold(lock);
                        if (last.size() > 4096)
                            last.clear();
                        auto const [itr, fresh] = last.try_emplace(caster->GetGUID().GetRawValue(0) ^ (uint64(map->GetInstanceId()) << 40), state);
                        if (fresh || itr->second != state)
                        {
                            itr->second = state;
                            float nearestYd = 1000.0f;
                            for (Player* const other : members)
                                if (other->IsAlive() && !sBotRotationMgr->IsPartyHealer(other))
                                    nearestYd = std::min(nearestYd, other->GetExactDist2d(caster) - caster->GetCombatReach());
                            BotEvent("Group", "controller", "guard_caster").By("framework").UInt("caster_entry", caster->GetEntry())
                                .UInt("caster_guid", caster->GetGUID().GetCounter()).Str("state", state == 3 ? "off_stand" : state == 2 ? "held" : state == 1 ? "uncovered" : "covered")
                                .Real("nearest_yd", nearestYd).Real("stand_yd", standYd).UInt("instance_id", map->GetInstanceId()).Emit();
                        }
                    }
                }
            }
            // With a stand tagger the far guard is the tagger's once it is back from its tags and the caster stands within
            // `StandFarGuardYards` of the pack: a tagger given it while it tags, or sent further out, walks into the packs
            // round the caster and dies.
            if (farGuard && guardRun && !guardRun->Chain.Tagger.IsEmpty())
            {
                Player* tagger = nullptr;
                for (Player* const member : members)
                    if (member->GetGUID() == guardRun->Chain.Tagger && member->IsAlive())
                        tagger = member;
                if (tagger && !BotPullChainOrders::Tagging(tagger) && farGuardYd <= StandFarGuardYards)
                    farGuardHandler = tagger->GetGUID();
                else
                    farGuard = nullptr;
            }
            if (farGuard)
                guards.push_back(farGuard);
        }
        // With no encounter engaged the party's fight is trash: the lane plans only the guide's kill-first creatures and the
        // guard casters.
        // A creature fighting the party whose kill-first summons cost it much (`BotPriorityEnemy::Summoners`, a Spirit of Hunger) is the damage
        // dealers' priority after the kill-first creatures, the rest cleaved (the reference Arms Warrior single-targets it), at a gather's
        // stand or not (a patrolling one joins a pull as an add). It stays one until it is dead: the fight round it grows and shrinks.
        BotTargetPlan::Lane standLane = controller.TargetLane();
        std::vector<Creature*> summoners;
        std::vector<Creature*> fighters;
        uint32 atStand = 0;
        if (!policy && !carryBoss)
            for (Player* const member : members)
            {
                if (!member->IsAlive())
                    continue;
                if (BotPullApproachOrders::AtGatherStand(member))
                    ++atStand;
                for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
                    if (Creature* const creature = reference->GetOther(member)->ToCreature(); creature && creature->IsAlive()
                        && creature->GetMap() == map && !creature->IsControlledByPlayer() && BotTurnMemo::MayAttack(reader, creature)
                        && nearParty(creature) && BotWakeGate::AnswersFight(creature) && !Contains(killFirst, creature->GetEntry())
                        && std::find(fighters.begin(), fighters.end(), creature) == fighters.end())
                        fighters.push_back(creature);
            }
        if (std::any_of(fighters.begin(), fighters.end(), [](Creature const* creature) { return BotPullApproachOrders::SummonsKillFirst(creature); }))
        {
            auto const tank = std::find_if(members.begin(), members.end(), [](Player* member) { return sBotLfgMgr->IsPartyTank(member); });
            std::vector<bool> const costly = BotPriorityEnemy::Summoners(EnemiesOf(tank == members.end() ? reader : *tank, members, fighters),
                BotGatherCapacity::DamagePerCreature(reader, members, fighters.size()) * double(fighters.size()));
            for (std::size_t i = 0; i < fighters.size(); ++i)
                if (costly[i] || standLane.IsSummoner(groupGuid, fighters[i]->GetGUID()))
                    summoners.push_back(fighters[i]);
        }
        std::vector<ObjectGuid> early;
        for (Creature const* const summoner : summoners)
            early.push_back(summoner->GetGUID());
        standLane.SetSummoners(groupGuid, std::move(early));
        std::vector<ObjectGuid> raging;
        std::vector<double> const rages = sBotRotationMgr->DeathRages(fighters);
        for (std::size_t i = 0; i < fighters.size(); ++i)
            if (rages[i] >= BotPriorityEnemy::RAGE_FIRST)
                raging.push_back(fighters[i]->GetGUID());
        standLane.SetRaging(groupGuid, std::move(raging));
        // The stand's priority enemy: a summoner from its coming into the dealers' reach on, any other from the stand on. While the tank draws a
        // gather the members strike what the wait point allows, and a fight left over from the last pull keeps its targets.
        Creature* priorityEnemy = nullptr;
        std::vector<Creature*> stack;
        BotPriorityEnemy::Stand weighed;
        bool strikesInOrder = false;
        std::set<ObjectGuid> struck;
        for (Player const* const member : members)
            if (auto const at = standLane.Strikes().find(member->GetGUID()); at != standLane.Strikes().end() && !at->second.On.IsEmpty())
                struck.insert(at->second.On);
        for (auto const& [member, creature] : standLane.Marked())
            struck.insert(creature);
        if (BotInstanceController::Run const* const standRun = controller.FindRun(groupGuid); !policy && !carryBoss
            && std::none_of(members.begin(), members.end(), [](Player* member) { return BotPullChainOrders::LeftoverRuns(member); }))
            for (Player* const member : members)
                if (member->IsAlive() && sBotLfgMgr->IsPartyTank(member))
                {
                    priorityEnemy = PriorityEnemyOf(member, members, standLane.PriorityOf(groupGuid), summoners, killFirst,
                        standRun && standRun->Chain.ChainGathering && !standRun->Chain.StandAtMs, struck, stack, strikesInOrder, weighed);
                    break;
                }
        if (ObjectGuid const next = priorityEnemy ? priorityEnemy->GetGUID() : ObjectGuid::Empty; next != standLane.PriorityOf(groupGuid))
        {
            standLane.SetPriority(groupGuid, next);
            if (priorityEnemy)
                BotEvent("Group", "controller", "priority_enemy").By("framework").UInt("party", groupGuid.GetCounter())
                    .UInt("entry", priorityEnemy->GetEntry()).UInt("guid", priorityEnemy->GetGUID().GetCounter())
                    .Real("health_pct", priorityEnemy->GetHealthPct()).Bool("heals", sBotRotationMgr->RepeatsHeal(priorityEnemy)).UInt("stack", uint32(stack.size())).UInt("instance_id", map->GetInstanceId()).Emit();
        }
        std::map<ObjectGuid, Creature*> strikes = !policy && !carryBoss
            ? StrikesOf(standLane, controller.FindRun(groupGuid), map, members, fighters, stack, summoners, priorityEnemy, strikesInOrder, snapshot.NowMs) : std::map<ObjectGuid, Creature*>();
        AddFinishers(standLane, controller.FindRun(groupGuid), map, members, fighters, strikes);
        KeepMarked(standLane, map, members, stack, weighed, priorityEnemy, strikes);
        if (priorityEnemy)
        {
            std::erase_if(guards, [&](Creature const* caster)
            {
                float yd = priorityEnemy->GetExactDist2d(caster);
                for (auto const& [member, own] : strikes)
                    yd = std::min(yd, own->GetExactDist2d(caster));
                return caster == priorityEnemy || !BotPriorityEnemy::NeedsOwnGuard(yd - caster->GetCombatReach(),
                    standLane.HasOpen(caster->GetGUID(), BotOrder::TargetRole::Guard));
            });
        }
        for (auto const& [caster, escorts] : stragglers)
            guards.push_back(caster);
        // While the party bursts on the pack at the tank no damage dealer has a target it would leave that pack for.
        auto const tankOf = std::find_if(members.begin(), members.end(), [](Player* member) { return member->IsAlive() && sBotLfgMgr->IsPartyTank(member); });
        Player const* const packTank = tankOf == members.end() ? nullptr : *tankOf;
        bool const packFirst = packTank && BotBurstOrders::PackFirst(controller, groupGuid);
        // Nor, with a pack at the tank, a summoned creature that stands off alone: nobody of the party has more than one target there.
        bool const packStands = packTank && BotBurstOrders::PackStands(controller, groupGuid);
        if (!policy && killFirst.empty() && !carryBoss && guards.empty() && summoners.empty() && !priorityEnemy && strikes.empty())
            continue;

        BotTargetPlan::Party party;
        party.Guid = groupGuid;
        party.Encounter = policy ? policy->DungeonEncounterId : 0;
        party.AddShield = policy && policy->BossShieldAura != 0;
        party.Trash = !policy && !carryBoss;
        party.HasPriority = priorityEnemy != nullptr;
        party.Priority = priorityEnemy ? priorityEnemy->GetGUID() : ObjectGuid::Empty;
        party.Summoner = priorityEnemy && standLane.IsSummoner(groupGuid, priorityEnemy->GetGUID());
        std::vector<Creature const*> fought;
        auto const cleaveOf = [&](Creature const* target)
        {
            return uint32(std::count_if(fought.begin(), fought.end(), [&](Creature const* other)
            {
                return target->GetExactDist2d(other) <= BotPriorityEnemy::CLEAVE_YARDS;
            }));
        };
        if (party.Trash)
        {
            std::set<ObjectGuid> fighting;
            for (Player* const member : members)
                for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
                    if (Creature const* const other = reference->GetOther(member)->ToCreature(); other && other->IsAlive() && BotWakeGate::AnswersFight(other))
                        fighting.insert(guid);
            party.Fighting = uint32(fighting.size());
            for (ObjectGuid const& guid : fighting)
                if (Creature const* const creature = map->GetCreature(guid))
                {
                    party.FightingHealth += creature->GetHealth();
                    fought.push_back(creature);
                }
            for (Creature const* const creature : fought)
                party.MostCleave = std::max(party.MostCleave, cleaveOf(creature));
        }
        std::vector<Unit*> units;
        auto const addEnemy = [&](Creature* creature, BotTargetPlan::UnitKind kind, int32 rank)
        {
            for (BotTargetPlan::Enemy const& known : party.Enemies)
                if (known.Guid == creature->GetGUID())
                    return;
            BotTargetPlan::Enemy enemy;
            enemy.Guid = creature->GetGUID();
            enemy.Entry = creature->GetEntry();
            enemy.Name = creature->GetName();
            enemy.Kind = kind;
            enemy.Rank = rank;
            enemy.SpawnOrder = creature->GetGUID().GetCounter();
            enemy.Health = creature->GetHealth();
            enemy.MaxHealth = creature->GetMaxHealth();
            enemy.X = creature->GetPositionX();
            enemy.Y = creature->GetPositionY();
            enemy.CombatReach = creature->GetCombatReach();
            enemy.NoDamage = (kind == BotTargetPlan::UnitKind::Boss && policy && policy->BossShieldAura
                    && creature->HasAura(policy->BossShieldAura))
                || creature->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL);
            // A walking add held in place (a stun or root of the tactic orders) walks on when the hold ends: its time
            // left is its distance at its walking pace either way.
            if (kind == BotTargetPlan::UnitKind::Walking && boss)
            {
                float const speed = creature->GetSpeed(MOVE_WALK);
                if (speed > 0.0f)
                    enemy.EtaSec = creature->GetExactDist2d(boss->GetHomePosition()) / speed;
            }
            party.Enemies.push_back(std::move(enemy));
            units.push_back(creature);
        };
        auto const addCarried = [&]()
        {
            for (std::size_t i = 0; i < carried.size(); ++i)
            {
                addEnemy(carried[i], BotTargetPlan::UnitKind::Carried, int32(i));
                BotTargetPlan::Enemy& enemy = party.Enemies.back();
                if (enemy.Guid != carried[i]->GetGUID() || enemy.Kind != BotTargetPlan::UnitKind::Carried)
                    continue;
                enemy.HurtsParty = HurtsWholeParty(carried[i]);
                if (enemy.HurtsParty)
                {
                    for (AuraEffect const* const absorb : carried[i]->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
                        enemy.Shield += uint64(std::max(0.0, double(absorb->GetAmount())));
                    BotTargetPlan::Watched const watched = standLane.Watch(enemy.Guid, enemy.Health + enemy.Shield, snapshot.NowMs);
                    enemy.WatchedSec = float(watched.AtMs - watched.SinceMs) / 1000.0f;
                    if (watched.AtMs != watched.SinceMs)
                        enemy.OwnPerSec = watched.LossPerSec;
                }
                if (carried[i]->isMoving())
                    continue;
                for (uint32 const spell : BotRotationMgr::GuardCasts(carried[i]))
                    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, map->GetDifficultyID()); info && info->CanBeInterrupted(reader, carried[i]))
                        enemy.GuardCaster = true;
            }
        };
        if (!policy)
        {
            // A kill-first creature is the party's while it fights a member, or a member summoned it (a prison on it).
            auto const fightsParty = [&](Creature* creature)
            {
                Unit* const summoner = creature->IsSummon() ? creature->ToTempSummon()->GetSummonerUnit() : nullptr;
                for (Player* const member : members)
                    if (summoner == member || creature->IsInCombatWith(member))
                        return true;
                return false;
            };
            // At a gather's stand with a summoner fighting: a kill-first creature within the stack's cleave first, then the
            // summoner, then the kill-first creatures away from the stack.
            Player* standTank = nullptr;
            uint32 killFirstNear = 0, killFirstAway = 0;
            float prisonAreaPerSec = -1.0f;     // what the party's area damage does to each creature of the pack a second; negative: not asked yet
            if (!summoners.empty() || priorityEnemy)
                for (Player* const member : members)
                    if (member->IsAlive() && sBotLfgMgr->IsPartyTank(member))
                        standTank = member;
            for (std::size_t rank = 0; rank < killFirst.size(); ++rank)
            {
                std::set<Creature*> found;
                for (Player* const member : members)
                    if (member->IsAlive())
                    {
                        std::list<Creature*> round;
                        member->GetCreatureListWithEntryInGrid(round, killFirst[rank], TargetPlanSearchYards);
                        found.insert(round.begin(), round.end());
                    }
                for (Creature* const creature : found)
                    if (creature->IsAlive() && BotTurnMemo::MayAttack(reader, creature) && fightsParty(creature))
                    {
                        Player* const held = PrisonerOf(creature, members);
                        if (held)
                            BotPullApproachOrders::NoteJailer(held, creature);
                        // A prison whose member is free, or freed by a cast, needs no strikes.
                        if (held ? BotRootOrders::EndsSoon(controller, held) : creature->IsSummon() && creature->ToTempSummon()->GetSummonerGUID().IsPlayer())
                            continue;
                        float const stackYd = StandCleaveYards + (standLane.HasOpen(creature->GetGUID(), BotOrder::TargetRole::Focus) ? StandCleaveSlackYards : 0.0f);
                        bool const away = !held && standTank && standTank->GetExactDist2d(creature) - creature->GetCombatReach() > stackYd;
                        bool const tankHeld = held && sBotLfgMgr->IsPartyTank(held);
                        bool const healerHeld = held && BotAI::HoldsHealerPosture(held);
                        bool const inStrike = held && BotHazard::LandsInCastArea(held, held->GetPositionX(), held->GetPositionY());
                        // One held away from the party is broken by nobody's area strikes, like one outside its shelter.
                        bool const exposed = held && (BotShelterOrders::Exposed(held) || BotPullApproachOrders::HeldApart(held));
                        // Its jailer's next strike, and what the member needs to walk out of its area.
                        Creature const* const jailer = held ? BotPullApproachOrders::JailerOf(held) : nullptr;
                        float strikeYd = 0.0f;
                        int32 const strikesMs = jailer ? BotPullApproachOrders::JailerStrikesMs(jailer, &strikeYd) : -1;
                        float const leaveSec = strikesMs < 0 ? 0.0f : BotTargetPlan::LeaveStrikeSec(strikeYd > 0.0f ? strikeYd + held->GetCombatReach() : 0.0f, BotPullApproachOrders::JailerStrikeYd(jailer, held), held->GetSpeed(MOVE_RUN));
                        bool const coming = leaveSec > 0.0f && strikesMs <= BotPullJail::CLEAR_HOLD_MS;
                        bool const outlives = coming && (BotPullApproachOrders::OutlivesStrike(jailer, held) || (tankHeld && BotRootOrders::FreesItself(held)));
                        addEnemy(creature, BotTargetPlan::UnitKind::Priority, int32(rank));
                        if (BotTargetPlan::Enemy& enemy = party.Enemies.back(); enemy.Guid == creature->GetGUID())
                        {
                            enemy.KillFirst = true;
                            enemy.Prison = held != nullptr;
                            enemy.Holds = tankHeld ? BotTargetPlan::MemberRole::Tank : healerHeld ? BotTargetPlan::MemberRole::Healer : BotTargetPlan::MemberRole::Dealer;
                            // Its strikers leave the area over the same way as the member, with their spare.
                            enemy.DueSec = coming ? std::max(0.0f, float(strikesMs - BotHazard::PRISON_STAY_SPARE_MS) / 1000.0f - leaveSec) : 0.0f;
                            enemy.Among = held ? BotTargetPlan::PrisonRank(tankHeld, healerHeld, 0, inStrike, exposed, coming, outlives, creature->GetHealthPct()) : 0;
                            // One the instance's hazard would meet on its way into its shelter, broken out now, comes before them all while no strike
                            // lands before two prisons are broken.
                            constexpr int32 BreakMs = 3000;
                            constexpr int32 HazardFirstRank = 2 * BotTargetPlan::TANK_PRISON_RANK;
                            if (held && !inStrike && (strikesMs < 0 || strikesMs > 2 * BreakMs) && BotShelterOrders::Exposed(held)
                                && HazardMeetsFreed(controller, held, uint32(BreakMs)))
                                enemy.Among += HazardFirstRank;
                        }
                        // The damage on the pack breaks a prison beside it: nobody turns to one it brings its member out of in time.
                        if (BotTargetPlan::Enemy& enemy = party.Enemies.back(); held && enemy.Guid == creature->GetGUID() && !inStrike && !exposed && packTank
                            && packTank->GetExactDist2d(creature) - creature->GetCombatReach() <= StandCleaveYards && AreaReaches(creature))
                        {
                            if (prisonAreaPerSec < 0.0f)
                                prisonAreaPerSec = float(BotGatherCapacity::DamagePerCreature(*tankOf, members, std::max<uint32>(party.Fighting, 1))
                                    * (1.0 - BotGatherProjection::FOCUS_SHARE));
                            float aimed = 0.0f;
                            for (BotOrder::Order const& order : standLane.Orders())
                                if (order.Target == enemy.Guid)
                                    aimed += float(order.Pick.Damage);
                            float const stoodSec = float(getMSTimeDiff(standLane.Watch(enemy.Guid, enemy.Health, snapshot.NowMs).SinceMs, snapshot.NowMs)) / 1000.0f;
                            enemy.AreaPerSec = BotTargetPlan::AreaRate(prisonAreaPerSec, float(enemy.MaxHealth - std::min(enemy.MaxHealth, enemy.Health)), aimed, stoodSec);
                            float const breaksSec = float(enemy.Health) / std::max(enemy.AreaPerSec, 1.0f);
                            enemy.FreeInSec = BotTargetPlan::LowInSec(held->GetHealthPct(),
                                sBotRotationMgr->ProjectedHealthPct(reader, held, nullptr, uint32(std::clamp(breaksSec, 0.5f, 10.0f) * 1000.0f), false),
                                std::clamp(breaksSec, 0.5f, 10.0f), BotRootBreak::LOW_HEALTH_PCT);
                            if (coming && !outlives)
                                enemy.FreeInSec = std::min(enemy.FreeInSec, std::max(0.0f, enemy.DueSec - BotTargetPlan::PRISON_SPARE_SEC) * BotTargetPlan::STRUCK_AREA_SHARE);
                        }
                        (away ? killFirstAway : killFirstNear) += 1;
                    }
            }
            // One row per party each time the stand's ranking changes: members at the stand, summoners, kill-first near and away.
            if (atStand || !summoners.empty())
            {
                static std::mutex lock;
                static std::unordered_map<uint64, uint32> last;
                uint32 const key = (std::min<uint32>(atStand, 15) << 12) | (std::min<uint32>(uint32(summoners.size()), 15) << 8)
                    | (std::min<uint32>(killFirstNear, 15) << 4) | std::min<uint32>(killFirstAway, 15);
                std::lock_guard<std::mutex> hold(lock);
                if (last.size() > 4096)
                    last.clear();
                auto const [itr, fresh] = last.try_emplace(groupGuid.GetRawValue(0), key);
                if (fresh || itr->second != key)
                {
                    itr->second = key;
                    BotEvent("Group", "controller", "stand_focus").By("framework").UInt("party", groupGuid.GetCounter())
                        .UInt("at_stand", atStand).UInt("summoners", uint32(summoners.size())).UInt("kill_first_near", killFirstNear)
                        .UInt("kill_first_away", killFirstAway).Bool("tank", standTank != nullptr).UInt("instance_id", map->GetInstanceId()).Emit();
                }
            }
            // One whose shield strikes the party comes after the guide's list, from the stand on, while neither the stack's priority enemy nor a
            // strike order names what the dealers strike.
            if (BotInstanceController::Run const* const fightRun = controller.FindRun(groupGuid); !priorityEnemy && strikes.empty() && (!fightRun || !fightRun->Chain.ChainGathering || fightRun->Chain.StandAtMs))
                for (Creature* const creature : fighters)
                    if (WardOf(creature) > 0.0)
                    {
                        addEnemy(creature, BotTargetPlan::UnitKind::Priority, int32(killFirst.size()));
                        party.Enemies.back().KillFirst = true;
                    }
            // The priority enemy stands in for the summoners, which it is chosen among with the rest of the stack.
            if (priorityEnemy)
                addEnemy(priorityEnemy, BotTargetPlan::UnitKind::Priority, int32(killFirst.size()));
            else for (Creature* const summoner : summoners)
                addEnemy(summoner, BotTargetPlan::UnitKind::Priority, int32(killFirst.size()));
            for (Creature* const caster : guards)
            {
                addEnemy(caster, BotTargetPlan::UnitKind::Guard, 0);
                for (BotTargetPlan::Enemy& enemy : party.Enemies)
                    if (enemy.Guid == caster->GetGUID() && enemy.Kind == BotTargetPlan::UnitKind::Guard)
                    {
                        enemy.Cleave = cleaveOf(caster);
                        enemy.Comes = caster->isMoving() && caster->GetVictim() && caster->GetVictim()->ToPlayer()
                            && sBotLfgMgr->IsPartyTank(caster->GetVictim()->ToPlayer());
                        enemy.GuardCaster = !BotRotationMgr::GuardCasts(caster).empty();
                    }
                if (auto const straggler = stragglers.find(caster); straggler != stragglers.end())
                    for (BotTargetPlan::Enemy& enemy : party.Enemies)
                        if (enemy.Guid == caster->GetGUID())
                            enemy.Escorts = straggler->second;
                if (caster == farGuard && !farGuardHandler.IsEmpty())
                    for (BotTargetPlan::Enemy& enemy : party.Enemies)
                        if (enemy.Guid == caster->GetGUID())
                            enemy.Handler = farGuardHandler;
            }
            for (auto const& [member, creature] : strikes)
                addEnemy(creature, BotTargetPlan::UnitKind::Priority, BotTargetPlan::STRIKE_ORDER_RANK);
            if (carryBoss)
            {
                addEnemy(carryBoss, BotTargetPlan::UnitKind::Boss, 0);
                addCarried();
            }
            if (party.Enemies.empty())
                continue;
        }
        if (policy)
            for (Creature* const engaged : BotEncounter::EngagedBosses(reader, *policy))
                if (engaged->IsAlive() && BotTurnMemo::MayAttack(reader, engaged))
                    addEnemy(engaged, BotTargetPlan::UnitKind::Boss, 0);
        if (party.Enemies.empty())
            continue;
        for (uint32 const entry : policy ? policy->PriorityAdds : std::vector<uint32>())
        {
            bool const walking = Contains(policy->SpreadAdds, entry);
            std::list<Creature*> found;
            reader->GetCreatureListWithEntryInGrid(found, entry, TargetPlanSearchYards);
            for (Creature* const add : found)
            {
                if (!add->IsAlive() || !add->IsInCombat() || !BotTurnMemo::MayAttack(reader, add))
                    continue;
                // A walking add on a ledge has not come down to the floor yet: it is no one's share until it does.
                if (walking && !BotEncounter::OnArenaFloor(add))
                    continue;
                addEnemy(add, walking ? BotTargetPlan::UnitKind::Walking : BotTargetPlan::UnitKind::Priority, IndexOf(policy->PriorityAdds, entry));
                if (BotTargetPlan::Enemy& enemy = party.Enemies.back(); enemy.Guid == add->GetGUID())
                    enemy.KillFirst = !walking && Contains(killFirst, entry);
            }
        }
        // After the encounter's own units: a carried creature that is one of them keeps that kind.
        if (policy)
            addCarried();

        // The creatures nobody has pulled round a target away from the stack: a member's way out to it goes past none of them.
        std::map<Unit const*, std::vector<BotCasterEscort::Disk>> unpulled;
        auto const unpulledRound = [&](Unit const* unit) -> std::vector<BotCasterEscort::Disk> const&
        {
            auto const known = unpulled.find(unit);
            return known != unpulled.end() ? known->second : unpulled.emplace(unit, UnpulledRound(reader, unit,
                unit->IsCreature() && Contains(killFirst, unit->GetEntry()))).first->second;
        };
        auto const wayClear = [&](Player const* member, Unit const* unit)
        {
            return BotCasterEscort::WayClear(member->GetPositionX(), member->GetPositionY(), unit->GetPositionX(), unit->GetPositionY(), unpulledRound(unit));
        };
        // Why each member that could interrupt a caster off the stack does not go to it, and the casters one can go to.
        std::map<ObjectGuid, std::string> noEscort;
        std::set<ObjectGuid> escortable;
        BotInstanceController::Run const* const drawRun = controller.FindRun(groupGuid);
        bool const drawing = drawRun && drawRun->MapId == map->GetId() && drawRun->Chain.ChainGathering && !drawRun->Chain.StandAtMs;
        bool const taggerLives = drawing && std::any_of(members.begin(), members.end(), [&](Player const* member)
        {
            return member->GetGUID() == drawRun->Chain.Tagger && member->IsAlive();
        });
        // The targets of trash a member walks out to: a guard caster, and a kill-first creature that holds no member.
        std::set<ObjectGuid> walkedTo;
        if (party.Trash)
            for (BotTargetPlan::Enemy const& enemy : party.Enemies)
                if (enemy.Kind == BotTargetPlan::UnitKind::Guard || (enemy.Kind == BotTargetPlan::UnitKind::Priority && enemy.KillFirst && !enemy.Prison))
                    walkedTo.insert(enemy.Guid);
        // The targets a melee dealer walks to, and whether a place beside each is clear of the creatures nobody has pulled. The members of a
        // party share a level, so one answer serves them all.
        std::map<Unit const*, bool> meleeOpen;
        auto const standsBeside = [&](Player* member, Unit const* unit)
        {
            BotTargetPlan::Enemy const* const enemy = party.FindEnemy(unit->GetGUID());
            if (!party.Trash || !enemy || enemy->Prison || member->IsWithinMeleeRange(unit)
                || (enemy->Kind != BotTargetPlan::UnitKind::Priority && enemy->Kind != BotTargetPlan::UnitKind::Guard))
                return true;
            auto const [itr, fresh] = meleeOpen.try_emplace(unit, true);
            if (fresh)
                itr->second = BotWakeGate::MeleeSpotOpen(member, unit);
            return itr->second;
        };
        // Whether lasting harmful ground covers every place a melee member could strike the creature from.
        std::map<Unit const*, bool> covered;
        auto const meleeCovered = [&](Player const* member, BotAI const* ai, Unit const* unit)
        {
            if (member->IsWithinMeleeRange(unit))
                return false;
            auto const [itr, fresh] = covered.try_emplace(unit, false);
            if (float x = 0.0f, y = 0.0f, z = 0.0f; fresh)
                itr->second = !ai->DryStrikePlace(unit, x, y, z);
            return itr->second;
        };
        // The yards a melee dealer walks until it strikes a creature, `straightYd` without the lasting ground between them: its way round what it has not the
        // health to cross; none where no way leads round. Ground no data tells the damage of counts as crossed, as the walk itself takes it.
        auto const strikeWayYd = [](Player* member, BotAI const* ai, Unit const* unit, float straightYd) -> std::optional<float>
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (EndsInGround(member, member->GetPositionX(), member->GetPositionY()) || !WalkMeetsGround(member, unit->GetPositionX(), unit->GetPositionY()))
                return straightYd;
            if (!ai->DryStrikePlace(unit, x, y, z))
                return std::nullopt;
            if (float const lossPct = BotGroundCross::LossPct(member, x, y, nullptr); lossPct >= BotGroundCross::DEADLY_PCT || BotGroundCross::Survives(lossPct, member->GetHealthPct()))
                return straightYd;
            BotGroundWalk::Step const way = DryWayTo(*ai, member, ai->LastingGround(nullptr, true), x, y);
            return way.InsideYd > DRY_WAY_INSIDE_YD ? std::nullopt : std::optional<float>(std::max(straightYd, way.WayYd));
        };
        auto const prison = [&](Unit const* unit)
        {
            BotTargetPlan::Enemy const* const enemy = party.FindEnemy(unit->GetGUID());
            return enemy && enemy->Prison;
        };
        auto const killedFirst = [&](Unit const* unit)
        {
            BotTargetPlan::Enemy const* const enemy = party.FindEnemy(unit->GetGUID());
            return enemy && enemy->KillFirst;
        };
        // One of the guide's list casts where it stands and turns on nobody: the dealers go to it during the draw too.
        auto const planted = [&](Unit const* unit) { return killedFirst(unit) && Contains(killFirst, unit->GetEntry()); };
        for (Player* const member : members)
        {
            if (!sBotMgr->IsBotLoggedIn(member->GetGUID()))
                continue;
            BotAI* const ai = AiOf(member);
            if (!ai)
                continue;
            // Why no kill-first creature is an enemy for this member.
            auto const keptOff = [&](Unit const* unit, char const* why)
            {
                if (killedFirst(unit))
                    offKillFirst[member->GetGUID()] = why;
            };
            BotTargetPlan::Dealer dealer;
            dealer.Bot = member->GetGUID();
            dealer.Name = member->GetName();
            dealer.Role = sBotLfgMgr->IsPartyTank(member) ? BotTargetPlan::MemberRole::Tank
                : sBotRotationMgr->IsPartyHealer(member) ? BotTargetPlan::MemberRole::Healer : BotTargetPlan::MemberRole::Dealer;
            if (dealer.Role == BotTargetPlan::MemberRole::Tank)
                for (Unit* const unit : units)
                    if (unit->GetVictim() == member)
                    {
                        dealer.Tanking = unit->GetGUID();
                        break;
                    }
            // On trash the tank keeps the pack: any other creature it holds counts, before a kill-first one.
            if (dealer.Role == BotTargetPlan::MemberRole::Tank && party.Trash)
                for (Unit* const attacker : member->getAttackers())
                    if (attacker->IsAlive() && attacker->GetVictim() == member
                        && std::find(units.begin(), units.end(), attacker) == units.end())
                    {
                        dealer.Tanking = attacker->GetGUID();
                        break;
                    }
            dealer.Alive = member->IsAlive();
            dealer.CanAct = !member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
                && !member->HasUnitFlag(UNIT_FLAG_PACIFIED);
            dealer.Ranged = ResolveCombatPosture(member) == CombatPosture::Ranged;
            float kickYd = 0.0f;            // the range it interrupts from as an escort (`UpdateCasterEscort`), 0 in melee
            dealer.Rooted = member->HasUnitState(UNIT_STATE_ROOT);
            // A member whose tick another order takes before the assist strikes no ordered target, and one whose feet are taken only what it
            // reaches from its place. A caster to bring in is walked to from the wait point all the same.
            bool waits = false;
            if (party.Trash)
            {
                if (BotRecoveryOrders::Owns(member) || BotBoonOrders::HoldsBot(member) || BotGateOrders::HoldsBot(member)
                    || BotHoldOrders::HoldsBot(member) || BotPassageOrders::HoldsBot(member))
                {
                    dealer.CanAct = false;
                    offKillFirst[member->GetGUID()] = "other_lane";
                }
                dealer.Held = dealer.Rooted || BotShelterOrders::Shelters(member);
                waits = dealer.Role == BotTargetPlan::MemberRole::Dealer && BotPullChainOrders::WaitsForDraw(member);
            }
            {
                uint32 cooldownLeftMs = 0;
                uint32 cooldownMs = 0;
                SpellInfo const* const kick = sBotRotationMgr->KickSpellOf(member, cooldownLeftMs, cooldownMs);
                dealer.Kicks = kick != nullptr;
                if (kick && dealer.Ranged)
                    kickYd = kick->GetMaxRange(false, member);
                dealer.KickLeftMs = cooldownLeftMs;
            }
            if (auto const at = strikes.find(member->GetGUID()); at != strikes.end())
                dealer.Strikes = at->second->GetGUID();
            if (!guards.empty() && dealer.Role == BotTargetPlan::MemberRole::Dealer)
                if (Creature const* const marked = MarkedOf(member, fighters))
                    dealer.Marked = marked->GetGUID();
            dealer.RatePerSec = ai->FightDamageRate();
            if (party.Trash && packTank && std::any_of(party.Enemies.begin(), party.Enemies.end(), [](BotTargetPlan::Enemy const& enemy) { return enemy.Prison; }))
            {
                dealer.AimPerSec = float(BotGatherCapacity::StrikeDamage(*tankOf, member) * BotGatherProjection::FOCUS_SHARE);
                float const packYd = dealer.Ranged ? PostureReach(member, CombatPosture::Ranged) : 0.0f;
                dealer.PackBarred = dealer.Held && std::none_of(fought.begin(), fought.end(), [&](Creature const* creature)
                {
                    BotTargetPlan::Enemy const* const enemy = party.FindEnemy(creature->GetGUID());
                    return !(enemy && enemy->Prison)
                        && (dealer.Ranged ? member->GetExactDist(creature) - creature->GetCombatReach() <= packYd : member->IsWithinMeleeRange(creature))
                        && member->IsWithinLOSInMap(creature);
                });
            }
            dealer.FightDamage = ai->FightDamage();
            dealer.FocusEnemies = BotPriorityEnemy::FocusEnemies(uint32(member->GetPrimarySpecialization()));
            float const reachYd = dealer.Ranged ? PostureReach(member, CombatPosture::Ranged) - 1.0f : 5.0f;
            if (dealer.Alive)
                for (Unit* const unit : units)
                {
                    float const yd = member->GetExactDist(unit);
                    bool const summoner = party.Summoner && unit == priorityEnemy;
                    bool const seen = member->IsWithinLOSInMap(unit);
                    // A caster in or out of a cloud the prison is on the other side of has no cast at it from its place.
                    ObjectGuid cloud;
                    bool const barred = dealer.Ranged && prison(unit) && ai->InterferenceBetween(unit, cloud) != 0;
                    // Feet that are held bring a melee member no nearer: its weapons have to reach.
                    bool const ownSpot = seen && !barred
                        && (dealer.Held && !dealer.Ranged ? member->IsWithinMeleeRange(unit) : yd - unit->GetCombatReach() <= reachYd);
                    bool const alone = BotTargetPlan::LeftAlone(packStands && party.Trash, unit->IsCreature() && !unit->ToCreature()->GetSpawnId(), killedFirst(unit));
                    if (dealer.Role == BotTargetPlan::MemberRole::Dealer && BotTargetPlan::LeavesPack(packFirst || alone,
                            packTank && packTank->GetExactDist2d(unit) - unit->GetCombatReach() > StandSummonerYards, dealer.Ranged, ownSpot, killedFirst(unit),
                            unit->IsCreature() && stragglers.count(unit->ToCreature()) && ai->EscortsCaster(unit->GetGUID()),
                            packTank && member->GetExactDist2d(packTank) <= reachYd && member->IsWithinLOSInMap(packTank)))
                        continue;
                    float const kickWalkYd = seen
                        ? BotCasterEscort::KickWalkYd(yd - member->GetCombatReach() - unit->GetCombatReach(), kickYd) : yd;
                    if (Creature* const creature = unit->ToCreature(); creature && stragglers.count(creature))
                    {
                        // No leash: the caster stands behind because nobody interrupts it.
                        bool const held = ai->EscortsCaster(creature->GetGUID());
                        bool const tagCreature = drawing
                            && std::find(drawRun->Chain.Tags.begin(), drawRun->Chain.Tags.end(), creature->GetGUID()) != drawRun->Chain.Tags.end();
                        char const* const why = !ai->IsAssistTargetInReach(unit, false) ? "reach" : BotPullChainOrders::Tagging(member) ? "tags"
                            : !BotCasterEscort::GoesToTagged(drawing, tagCreature, taggerLives, drawing && drawRun->Chain.Tagger == member->GetGUID()) ? "taggers"
                            : packTank && !BotCasterEscort::TankNear(BotPullApproachOrders::DrawsGather(packTank),
                                packTank->GetExactDist2d(unit) - unit->GetCombatReach(), kickYd) ? "tank_far"
                            : member->GetHealthPct() < (held ? BotCasterEscort::STAY_HEALTH_PCT : BotCasterEscort::GO_HEALTH_PCT) ? "health"
                            : held || kickWalkYd <= 0.0f ? nullptr
                            : yd > BotCasterEscort::MaxWalkYd(packTank && BotPullApproachOrders::DrawsGather(packTank)) ? "far"
                            : !BotCasterEscort::KickWayClear(member->GetPositionX(), member->GetPositionY(), unit->GetPositionX(), unit->GetPositionY(), kickWalkYd, unpulledRound(unit))
                                ? "unpulled" : nullptr;
                        if (dealer.Role == BotTargetPlan::MemberRole::Dealer && dealer.Kicks)
                        {
                            if (why)
                                noEscort[unit->GetGUID()] += std::string(noEscort[unit->GetGUID()].empty() ? "" : ",") + member->GetName() + ":" + why;
                            else
                                escortable.insert(unit->GetGUID());
                        }
                        if (why)
                            continue;
                    }
                    // During the draw it strikes the creatures of the guide's list, and the summoner
                    // that comes into the fight's reach of its wait point, and the creature of the last fight it ends. A summoner it cannot stand at for a moment stays its target.
                    else if ((waits && !(unit->GetGUID() == dealer.Strikes && ownSpot) && !planted(unit)
                            && !(summoner && ((seen && yd - unit->GetCombatReach() <= reachYd) || (!dealer.Ranged && BotPullChainOrders::FightReach(member, unit)))))
                        || !ai->IsAssistTargetInReach(unit, true, summoner))
                    {
                        keptOff(unit, waits && !planted(unit) ? "draw" : "reach");
                        continue;
                    }
                    else if (dealer.Role == BotTargetPlan::MemberRole::Dealer && !dealer.Ranged && !standsBeside(member, unit))
                    {
                        keptOff(unit, "melee_spot_unpulled");
                        continue;
                    }
                    else if (!dealer.Ranged && dealer.Role != BotTargetPlan::MemberRole::Healer && planted(unit) && !prison(unit) && meleeCovered(member, ai, unit))
                    {
                        keptOff(unit, "ground");
                        continue;
                    }
                    else if (walkedTo.count(unit->GetGUID()) && yd - unit->GetCombatReach() > reachYd && !wayClear(member, unit))
                    {
                        keptOff(unit, "way_unpulled");
                        continue;
                    }
                    bool const fromSpot = ownSpot;
                    // A ranged dealer's walk to a creature away from the stack ends at the first point that sees it.
                    float strikeWalkYd = -1.0f;
                    if (!fromSpot && dealer.Role == BotTargetPlan::MemberRole::Dealer
                        && walkedTo.count(unit->GetGUID()))
                        strikeWalkYd = barred ? std::max(0.0f, yd - unit->GetCombatReach()) : dealer.Ranged ? BotStrikeWalk::WalkYd(yd - unit->GetCombatReach(), reachYd, [&](float walkedYd) { return SeesAfter(member, unit, walkedYd); })
                            : std::max(0.0f, yd - unit->GetCombatReach() - reachYd);
                    if (!dealer.Ranged && !barred && strikeWalkYd > 0.0f && !prison(unit))
                    {
                        std::optional<float> const wayYd = strikeWayYd(member, ai, unit, strikeWalkYd);
                        if (!wayYd)
                        {
                            keptOff(unit, "ground_way");
                            continue;
                        }
                        strikeWalkYd = *wayYd;
                    }
                    bool const frees = dealer.Held && !dealer.Rooted && !fromSpot && dealer.Role == BotTargetPlan::MemberRole::Dealer && prison(unit)
                        && BotShelterOrders::TimeToFree(member, unit, dealer.RatePerSec);
                    float const placeYd = std::min(yd, dealer.Ranged ? kickWalkYd : std::max(0.0f, yd - unit->GetCombatReach() - reachYd));
                    float const angle = member->GetAbsoluteAngle(unit);
                    dealer.Reaches.push_back({ unit->GetGUID(), yd, fromSpot, kickWalkYd, strikeWalkYd, frees, dealer.Role == BotTargetPlan::MemberRole::Dealer
                        && BotAI::BeyondHealer(member, member->GetPositionX() + placeYd * std::cos(angle), member->GetPositionY() + placeYd * std::sin(angle)) });
                }
            party.Dealers.push_back(std::move(dealer));
        }
        // A caster back at the stack or dead is written anew when it stands off again.
        std::erase_if(standLane.NoEscort(), [&](auto const& entry)
        {
            Creature* const caster = map->GetCreature(entry.first);
            return !caster || !caster->IsAlive() || !stragglers.count(caster);
        });
        for (auto const& [caster, escorts] : stragglers)
        {
            std::map<ObjectGuid, std::string>& written = standLane.NoEscort();
            if (escortable.count(caster->GetGUID()) || !noEscort.count(caster->GetGUID()))
                written.erase(caster->GetGUID());
            else if (std::string const& why = noEscort[caster->GetGUID()]; written[caster->GetGUID()] != why)
            {
                written[caster->GetGUID()] = why;
                BotEvent("Group", "controller", "no_escort").By("framework").UInt("party", groupGuid.GetCounter()).UInt("caster_entry", caster->GetEntry())
                    .UInt("caster_guid", caster->GetGUID().GetCounter()).Str("why", why).UInt("instance_id", map->GetInstanceId()).Emit();
            }
        }
        if (party.Dealers.empty())
            continue;

        // The strategy of the walking adds.
        if (WalkingAddRite const* const rite = policy ? RiteOf(policy->DungeonEncounterId) : nullptr)
            ChooseWalkingAddStrategy(controller, map, *rite, groupGuid, members, boss, reader, policy->DungeonEncounterId,
                snapshot.NowMs, party);
        snapshot.Parties.push_back(std::move(party));
    }

    BotTargetPlan::Lane lane = controller.TargetLane();
    lane.Sweep(snapshot, config);
    std::vector<BotOrder::Order> const plan = BotTargetPlan::Plan(snapshot, lane, config);
    lane.Commit(snapshot, plan, config);
    BotOrder::EmitChanges(controller.OrderBoard(), map);
    // One row each time the reason changes why a damage dealer is on no living kill-first creature.
    for (BotTargetPlan::Party const& party : snapshot.Parties)
        for (BotTargetPlan::Dealer const& dealer : party.Dealers)
        {
            if (dealer.Role != BotTargetPlan::MemberRole::Dealer)
                continue;
            BotTargetPlan::Enemy const* standing = nullptr;
            bool on = false;
            bool area = true;           // the damage on the pack breaks every one of them in time
            BotOrder::Order const* const open = lane.OpenOrderOf(dealer.Bot);
            for (BotTargetPlan::Enemy const& enemy : party.Enemies)
                if (enemy.KillFirst && enemy.Health && !enemy.NoDamage)
                {
                    standing = &enemy;
                    area = area && BotTargetPlan::LeftToArea(enemy, 0.0f);
                    on = on || (open && open->Target == enemy.Guid);
                }
            if (!standing)
            {
                lane.KeptOff().erase(dealer.Bot);
                continue;
            }
            std::string why;
            if (auto const known = offKillFirst.find(dealer.Bot); !on)
                why = !dealer.Alive ? "dead" : known != offKillFirst.end() ? known->second : !dealer.CanAct ? "stunned" : area ? "area"
                    : dealer.Held ? dealer.Rooted ? "rooted" : "shelter" : open && open->Pick.Role != BotOrder::TargetRole::Focus ? "other_order" : "refused";
            auto const [written, fresh] = lane.KeptOff().try_emplace(dealer.Bot);
            if (written->second == why && (!fresh || why.empty()))
                continue;
            written->second = why;
            BotEvent("Group", "controller", "kill_first_kept_off").By("framework").UInt("party", party.Guid.GetCounter()).UInt("member", dealer.Bot.GetCounter())
                .Str("member_name", dealer.Name).UInt("entry", standing->Entry).UInt("guid", standing->Guid.GetCounter()).Str("why", why.empty() ? "none" : why)
                .UInt("instance_id", map->GetInstanceId()).Emit();
        }
}

Creature* BotAI::OrderedPrison() const
{
    Group const* const group = me->GetGroup();
    if (!group || !_targetOrder.Accepted || ResolveCombatPosture(me) == CombatPosture::Healer || sBotLfgMgr->IsPartyTank(me))
        return nullptr;
    Creature* const prison = ObjectAccessor::GetCreature(*me, _targetOrder.Target);
    if (!prison || !prison->IsAlive())
        return nullptr;
    std::vector<Player*> members;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member != me && member->IsInMap(me))
            members.push_back(member);
    return PrisonerOf(prison, members) ? prison : nullptr;
}

std::vector<Creature*> BotAI::PrisonsAround(float x, float y, float radius) const
{
    std::vector<Creature*> prisons;
    Group const* const group = me->GetGroup();
    if (!group || ResolveCombatPosture(me) == CombatPosture::Healer || sBotLfgMgr->IsPartyTank(me))
        return prisons;
    std::vector<Player*> members;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member != me && member->IsInMap(me) && BotPullApproachOrders::Imprisoned(member))
            members.push_back(member);
    if (members.empty())
        return prisons;
    auto const holds = [&](Creature* creature) { return creature->IsAlive() && creature->GetExactDist2d(x, y) <= radius && PrisonerOf(creature, members) && BotTurnMemo::MayAttack(me, creature); };
    Trinity::CreatureListSearcher searcher(me->GetPhaseShift(), prisons, holds);
    Cell::VisitAllObjects(x, y, me->GetMap(), searcher, radius);
    return prisons;
}

Unit* BotAI::RunTargetOrder()
{
    uint32 const now = getMSTime();
    if (!me->IsInCombat() || _damageByUnit.size() > DamageByUnitCap)
    {
        _fightDamage = 0;
        _fightDamageSinceMs = 0;
        _fightHealing = 0;
        _fightHealingSinceMs = 0;
        _damageByUnit.clear();
    }

    BotOrder::OrderState state = BotOrder::OrderState::Issued;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
        {
            _targetOrder = HeldTargetOrder();
            return nullptr;
        }
        BotOrder::Order const* const order = controller->TargetLane().OpenOrderOf(me->GetGUID());
        if (!order)
        {
            _targetOrder = HeldTargetOrder();
            return nullptr;
        }
        if (_targetOrder.Id != order->Id)
        {
            _targetOrder = HeldTargetOrder();
            _targetOrder.Id = order->Id;
            _targetOrder.Target = order->Target;
            _targetOrder.Role = uint8(order->Pick.Role);
            auto const dealt = _damageByUnit.find(order->Target);
            _targetOrder.Baseline = dealt == _damageByUnit.end() ? 0 : dealt->second;
        }
        state = order->State;
    }

    Unit* const target = ObjectAccessor::GetUnit(*me, _targetOrder.Target);
    bool const hold = BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Hold;
    bool const escort = BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Escort;
    using Reason = BotOrder::Reason;
    Reason refusal = Reason::None;
    if (BotOrder::IsUnfired(state))
    {
        if (!me->IsAlive())
            refusal = Reason::Dead;
        else if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            refusal = Reason::Stunned;
        else if (me->HasUnitFlag(UNIT_FLAG_PACIFIED))
            refusal = Reason::Pacified;
        else if (!target || !target->IsAlive())
            refusal = Reason::TargetDead;
        else if (escort && me->GetHealthPct() < BotCasterEscort::STAY_HEALTH_PCT)
            refusal = Reason::Busy;
        else if (_escortNoWay == target->GetGUID())
        {
            _escortNoWay.Clear();
            refusal = Reason::Range;
        }
        else if (!hold && !IsAssistTargetInReach(target, !escort, IsEarlySummoner(target)))
        {
            auto const blocked = _sightBlocked.find(target->GetGUID());
            refusal = blocked != _sightBlocked.end() ? Reason::LineOfSight : Reason::Range;
        }
        else if (!hold && CarriesNoDamageMark(target))
            refusal = Reason::Busy;
        // Every melee spot at the kill-first creature is inside an unpulled creature's reach: the member would stand between the two.
        else if (!hold && !escort && _meleeGateHeld && _meleeGateTarget == target->GetGUID() && !me->IsWithinMeleeRange(target)
            && BotInstanceController::IsKillFirst(me->GetMapId(), target->GetEntry()))
            refusal = Reason::Range;
    }
    uint64 dealt = 0;
    if (auto const itr = _damageByUnit.find(_targetOrder.Target); itr != _damageByUnit.end() && itr->second > _targetOrder.Baseline)
        dealt = itr->second - _targetOrder.Baseline;

    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return nullptr;
        BotTargetPlan::Lane lane = controller->TargetLane();
        if (dealt)
            lane.ReportDamage(_targetOrder.Id, dealt, now);
        if (state == BotOrder::OrderState::Issued || refusal != Reason::None)
            lane.Ack(_targetOrder.Id, refusal, now);
        // Its target is dead or gone: the next one comes with this turn's plan, not at the end of the planning interval.
        if (!hold && !escort && (!target || !target->IsAlive()))
            controller->PlanTargetsNow();
        BotOrder::EmitChanges(controller->OrderBoard(), me->GetMap());
    }
    if (refusal != Reason::None)
    {
        _targetOrder = HeldTargetOrder();
        return nullptr;
    }
    _targetOrder.Accepted = true;
    // An order under way may outlive its target.
    if (target && target->IsAlive() && !hold && !escort && BotInstanceController::IsKillFirst(me->GetMapId(), target->GetEntry()) && !sBotLfgMgr->IsPartyTank(me)
        && ResolveCombatPosture(me) != CombatPosture::Healer && !me->HasUnitState(UNIT_STATE_ROOT)
        && (ResolveCombatPosture(me) == CombatPosture::Melee || me->GetDistance(target) > PostureReach(me, CombatPosture::Ranged) - 1.0f || !me->IsWithinLOSInMap(target))
        && target->IsSummon() && target->ToTempSummon()->GetSummonerGUID().IsPlayer() && target->ToTempSummon()->GetSummonerGUID() != me->GetGUID()
        && BotShelterOrders::TimeToFree(me, target, FightDamageRate()))
        BotShelterOrders::Frees(me);
    return hold ? nullptr : target;
}

bool BotAI::HoldsWard(Creature const* creature)
{
    return WardOf(creature) > 0.0;
}

float BotAI::MaxHealthCastYd(Creature const* creature)
{
    return RepeatedLossOf(creature).ReachYd;
}

bool BotAI::AreaReaches(Creature const* creature)
{
    return !creature->GetSpellOtherImmunityMask().HasFlag(SpellOtherImmunity::AoETarget);
}

bool BotAI::AreaReaches(uint32 summoned)
{
    CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(summoned);
    CreatureImmunities const* const immunities = info ? SpellMgr::GetCreatureImmunities(info->CreatureImmunitiesId) : nullptr;
    return !immunities || !immunities->Other.HasFlag(SpellOtherImmunity::AoETarget);
}

namespace
{
    // The damage a second of a creature on the members beside the tank is that of a party's four together.
    constexpr uint32 MEMBERS_BESIDE_TANK = 4;
    // A member ordered on a creature turns and strikes it for the first time after this.
    constexpr uint32 ORDERED_STRIKE_MS = 1000;

    /// The damage a second on the tank and on the members beside it together of a creature that burns the party.
    std::pair<double, double> BurnRates(Creature const* creature)
    {
        ChallengeModeRun const* const challenge = RunningKeystone(creature->GetMap());
        double tankPerSec = 0.0, othersPerSec = 0.0;
        if (!BotGatherCapacity::TankIncoming(creature->GetEntry(), std::max<uint32>(challenge ? challenge->GetLevel() : 2, 2), tankPerSec, &othersPerSec))
            return { 0.0, 0.0 };
        return { tankPerSec, othersPerSec };
    }
}

double BotAI::BurnsParty(Creature const* creature)
{
    if (!BotInstanceController::IsKillFirst(creature->GetMapId(), creature->GetEntry()) || MaxHealthCastYd(creature) > 0.0f)
        return 0.0;
    return BurnRates(creature).second;
}

std::optional<BotAI::BurnStrike> BotAI::BurnStrikeOf(Creature const* creature)
{
    if (BurnsParty(creature) <= 0.0)
        return std::nullopt;
    for (AuraEffect const* const effect : creature->GetAuraEffectsByType(SPELL_AURA_PERIODIC_TRIGGER_SPELL))
        if (effect->GetCasterGUID() == creature->GetGUID() && effect->GetPeriod() > 0)
        {
            auto const [tankPerSec, othersPerSec] = BurnRates(creature);
            float const periodSec = float(effect->GetPeriod()) / 1000.0f;
            BurnStrike strike;
            strike.Aura = effect->GetSpellInfo();
            strike.PeriodMs = uint32(effect->GetPeriod());
            strike.NextMs = uint32(std::max(1, effect->GetPeriod() - effect->GetPeriodicTimer()));
            strike.OnOthers = float(othersPerSec) * periodSec / float(MEMBERS_BESIDE_TANK);
            strike.OnTank = float(tankPerSec) * periodSec;
            return strike;
        }
    return std::nullopt;
}

uint32 BotAI::BurnerDiesInMs(Creature const* creature, std::vector<Player*> const& members)
{
    BotHealPredict::Window const window = sBotHealPredict->Read(creature);
    uint32 const measuredMs = BotHealProjectMath::LifetimeMs(float(creature->GetHealth()), float(window.Damage - std::min(window.Damage, window.FirstDamage)), window.CoveredMs);
    if (measuredMs != UINT32_MAX)
        return measuredMs;
    float perSec = 0.0f;
    uint32 startMs = UINT32_MAX;
    for (Player* const member : members)
    {
        BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI());
        if (!ai || ai->OrderedKillFirst() != creature)
            continue;
        float const rate = ai->FightDamageRate();
        if (rate <= 0.0f)
            continue;
        perSec += rate;
        float const walkYd = std::max(0.0f, member->GetDistance(creature) - (ResolveCombatPosture(member) == CombatPosture::Melee ? 0.0f : ai->PostureReach(member, ResolveCombatPosture(member))));
        uint32 const walkMs = uint32(walkYd / std::max(1.0f, member->GetSpeed(MOVE_RUN)) * 1000.0f);
        startMs = std::min(startMs, member->GetVictim() == creature && !walkMs ? 0 : walkMs + ORDERED_STRIKE_MS);
    }
    // Before the first order names one of them the damage dealers count as shared evenly over the creatures that burn the party.
    if (perSec <= 0.0f && std::ranges::none_of(members, [](Player const* member)
        { BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI()); return ai && ai->OrderedKillFirst(); }))
    {
        std::size_t burners = 1;
        for (Player* const member : members)
        {
            BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI());
            burners = std::max(burners, BurnersOf(member, SIZE_OF_GRIDS).size());
            if (!ai || !member->IsAlive() || sBotLfgMgr->IsPartyTank(member) || sBotRotationMgr->IsPartyHealer(member))
                continue;
            CombatPosture const posture = ResolveCombatPosture(member);
            float const walkYd = std::max(0.0f, member->GetDistance(creature) - (posture == CombatPosture::Melee ? 0.0f : ai->PostureReach(member, posture)));
            perSec += ai->FightDamageRate();
            startMs = std::min(startMs, uint32(walkYd / std::max(1.0f, member->GetSpeed(MOVE_RUN)) * 1000.0f) + ORDERED_STRIKE_MS);
        }
        perSec /= float(burners);
    }
    return BotHealProjectMath::OrderedDeathMs(float(creature->GetHealth()), perSec, startMs);
}

bool BotAI::IsEarlySummoner(Unit const* creature) const
{
    Creature const* const summoner = creature ? creature->ToCreature() : nullptr;
    Group const* const group = me->GetGroup();
    if (!summoner || !group || !BotPullApproachOrders::SummonsKillFirst(summoner))
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    return controller && controller->TargetLane().IsSummoner(group->GetGUID(), summoner->GetGUID());
}

Creature* BotAI::PartyPriorityEnemy() const
{
    Group const* const group = me->GetGroup();
    BotControllerRef const controller = group ? BotControllerRef::OfObject(me) : BotControllerRef();
    ObjectGuid const guid = controller ? controller->TargetLane().PriorityOf(group->GetGUID()) : ObjectGuid::Empty;
    Creature* const enemy = guid.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*me, guid);
    return enemy && enemy->IsAlive() ? enemy : nullptr;
}

bool BotAI::IsRaging(Unit const* creature) const
{
    Group const* const group = me->GetGroup();
    if (!creature || !group)
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    return controller && controller->TargetLane().IsRaging(group->GetGUID(), creature->GetGUID());
}

bool BotAI::EscortsCaster(ObjectGuid caster) const
{
    return _targetOrder.Accepted && _targetOrder.Target == caster && BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Escort;
}

Creature* BotAI::OrderedSummoner() const
{
    if (!_targetOrder.Accepted || BotOrder::TargetRole(_targetOrder.Role) != BotOrder::TargetRole::Focus || sBotLfgMgr->IsPartyTank(me))
        return nullptr;
    Creature* const creature = ObjectAccessor::GetCreature(*me, _targetOrder.Target);
    return creature && creature->IsAlive() && IsEarlySummoner(creature) ? creature : nullptr;
}

Creature* BotAI::OrderedKillFirst() const
{
    if (!_targetOrder.Accepted || BotOrder::TargetRole(_targetOrder.Role) != BotOrder::TargetRole::Focus)
        return nullptr;
    Creature* const creature = ObjectAccessor::GetCreature(*me, _targetOrder.Target);
    if (!creature || !creature->IsAlive() || !BotInstanceController::IsKillFirst(me->GetMapId(), creature->GetEntry()))
        return nullptr;
    return creature;
}

bool BotAI::StrikesBurnerOn(float healPct) const
{
    Creature const* const ordered = OrderedKillFirst();
    if (!ordered || ordered != me->GetVictim() || BurnsParty(ordered) <= 0.0
        || !(ResolveCombatPosture(me) == CombatPosture::Melee ? me->IsWithinMeleeRange(ordered) : me->IsWithinLOSInMap(ordered)))
        return false;
    double strike = 0.0;
    float strikeSec = std::numeric_limits<float>::max();
    for (Creature const* const burner : BurnersOf(me, SIZE_OF_GRIDS))
        if (std::optional<BurnStrike> const next = BurnStrikeOf(burner))
        {
            strike += double(next->OnOthers) * MEMBERS_BESIDE_TANK;
            strikeSec = std::min(strikeSec, float(next->NextMs) / 1000.0f);
        }
    double othersHealth = 0.0;
    if (Group const* const group = me->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->IsInMap(me) && member->IsAlive() && !sBotLfgMgr->IsPartyTank(member))
                othersHealth += double(member->GetMaxHealth());
    float const rate = FightDamageRate();
    float const killSec = rate > 0.0f ? float(double(ordered->GetHealth()) / double(rate)) : std::numeric_limits<float>::max();
    return BotTargetPlan::StrikesOn(me->GetHealthPct(), healPct, othersHealth > 0.0 ? float(100.0 * strike / othersHealth) : 0.0f, strikeSec, killSec,
        BotDefensiveOrders::NearLossPct(me));
}

std::vector<Creature*> BotAI::BurnersOf(Player const* player, float rangeYd)
{
    std::vector<Creature*> burners;
    if (!player->IsInCombat() || !player->GetMap()->IsDungeon())
        return burners;
    for (auto const& [guid, reference] : player->GetCombatManager().GetPvECombatRefs())
        if (Creature* const creature = Object::ToCreature(reference->GetOther(player)); creature && creature->IsAlive()
            && player->GetExactDist2d(creature) <= rangeYd && BurnsParty(creature) > 0.0)
            burners.push_back(creature);
    return burners;
}

bool BotAI::WalkToStrike(float x, float y, float z, Position const& goal, bool walking, char const* caller)
{
    MotionMaster* const motion = me->GetMotionMaster();
    uint32 const now = getMSTime();
    _strikeGroundMs = now;
    // Ground lies far longer than a walk waits at its rim, and what the member is ordered to strike goes on meanwhile: with the health for what the
    // ground takes on the way the member crosses at once. It waits for a creature that strikes at a touch to go by.
    constexpr float CROSS_HP_PCT = 75.0f;
    Creature const* const ordered = OrderedKillFirst();
    // A storm lasts for a few seconds: with the health for the ground it goes straight in, and it never waits at a rim.
    bool const storms = StormReach(me) > 0.0f;
    bool const touches = std::ranges::any_of(LastingGround(nullptr, true), [](BotGroundWalk::Disk const& disk) { return disk.Slack > 0.0f; });
    bool const strikesOrdered = ordered && goal.GetExactDist2d(ordered) < 1.0f && !touches;
    bool const crosses = !touches && (storms || (strikesOrdered
        && (me->GetHealthPct() >= CROSS_HP_PCT || BotGroundCross::Survives(BotGroundCross::LossPct(me, x, y, nullptr), me->GetHealthPct()))));
    uint32 const holdMs = crosses || storms ? 0 : GROUND_HOLD_FIGHT_MS;
    BotGroundWalk::GroundLeg leg = BotGroundWalk::GroundLeg::Cross;
    if (crosses && storms && BotGroundCross::Survives(BotGroundCross::LossPct(me, x, y, nullptr), me->GetHealthPct()))
    {
        _groundLeg.CrossMs = now ? now : 1;
        _groundLeg.CrossX = x;
        _groundLeg.CrossY = y;
    }
    else
        leg = WalkPastGround(x, y, z, caller, holdMs);
    // Ground known to take more than the member has to spare is not crossed, however long it has waited.
    if (leg == BotGroundWalk::GroundLeg::Cross && !storms)
        if (float const lossPct = BotGroundCross::LossPct(me, x, y, nullptr);
            lossPct < BotGroundCross::DEADLY_PCT && !BotGroundCross::Survives(lossPct, me->GetHealthPct()))
        {
            _groundLeg.CrossMs = 0;
            leg = BotGroundWalk::GroundLeg::Hold;
        }
    if (leg == BotGroundWalk::GroundLeg::Hold)
    {
        // The way to what it is ordered to strike goes round the whole of the ground, through a gap narrower than the escape's margin too. With none it
        // does not wait: the order is refused at its next read and goes to another dealer. Who stands on ground leaves it first.
        if (strikesOrdered && !storms && !BotGroundWalk::Covered(me->GetPositionX(), me->GetPositionY(), LastingGround(nullptr, true)))
        {
            float legZ = me->GetPositionZ();
            BotGroundWalk::Step const way = DryWayTo(*this, me, LastingGround(nullptr, true), x, y);
            if (way.InsideYd <= DRY_WAY_INSIDE_YD)
                me->UpdateAllowedPositionZ(way.X, way.Y, legZ);
            constexpr float FloorYd = 3.0f;
            bool const goes = way.InsideYd <= DRY_WAY_INSIDE_YD && std::fabs(legZ - me->GetPositionZ()) <= FloorYd && !BotFloor::StepRefused(me, way.X, way.Y, legZ);
            if (!_strikeCoveredLogMs || getMSTimeDiff(_strikeCoveredLogMs, now) >= 2000)
            {
                _strikeCoveredLogMs = now ? now : 1;
                BotEvent("Combat", "target", "strike_way").Bot(me).Str("target", ordered->GetName()).UInt("entry", ordered->GetEntry()).UInt("order", _targetOrder.Id)
                    .Bool("goes", goes).Real("way_yd", way.WayYd).Real("inside_yd", way.InsideYd).Real("target_yd", me->GetExactDist2d(ordered)).Emit();
            }
            if (goes)
            {
                // The escape lets the leg go on within its margin.
                _groundLeg.CrossMs = now ? now : 1;
                _groundLeg.CrossX = way.X;
                _groundLeg.CrossY = way.Y;
                x = way.X;
                y = way.Y;
                z = legZ;
                leg = BotGroundWalk::GroundLeg::Round;
            }
            else
                _escortNoWay = ordered->GetGUID();
        }
    }
    if (leg == BotGroundWalk::GroundLeg::Hold)
    {
        if (walking)
        {
            motion->MoveIdle();
            me->StopMoving();
        }
        return !(strikesOrdered && _escortNoWay == ordered->GetGUID()) && !BotGroundWalk::GivesUp(leg, HeldAtGroundMs(now), holdMs);
    }
    // The walk under way ends there: a new one would only stop it.
    constexpr float SameEndYd = 1.0f;
    bool const same = walking && me->movespline->Initialized() && !me->movespline->Finalized()
        && std::hypot(me->movespline->FinalDestination().x - x, me->movespline->FinalDestination().y - y) <= SameEndYd;
    if (!same)
        motion->MovePoint(0, x, y, z);
    _escortGoal = goal;
    return true;
}

bool BotAI::DryStrikePlace(Unit const* target, float& x, float& y, float& z) const
{
    constexpr uint32 Turns = 8;                             // to either side, 22.5 degrees each
    float const reachYd = me->GetMeleeRange(target);
    float const own = target->GetAbsoluteAngle(me);
    std::vector<BotGroundWalk::Disk> ground = LastingGround(nullptr);
    for (BotGroundWalk::Disk& disk : ground)
        disk.Radius += BotHazard::CLOSE_RELEASE_MARGIN;
    for (uint32 turn = 0; turn <= Turns; ++turn)
        for (float const side : { 1.0f, -1.0f })
            for (float const insideYd : { 1.5f, 0.75f, 2.5f })
            {
                float const yd = std::max(0.5f, reachYd - insideYd), angle = own + side * float(turn) * float(M_PI) / float(Turns);
                float const px = target->GetPositionX() + std::cos(angle) * yd, py = target->GetPositionY() + std::sin(angle) * yd;
                if (BotGroundWalk::Covered(px, py, ground))
                    continue;
                float pz = target->GetPositionZ(), margin = 0.0f;
                me->UpdateAllowedPositionZ(px, py, pz);
                Creature* nearest = nullptr;
                if (std::fabs(pz - target->GetPositionZ()) > 2.5f || !target->IsWithinLOS(px, py, pz + 1.0f) || BotFloor::StepRefused(me, px, py, pz)
                    || !BotWakeGate::MemberSpotClear(me, px, py, pz, nearest, margin))
                    continue;
                x = px, y = py, z = pz;
                return true;
            }
    return false;
}

bool BotAI::UpdateOrderedWalk()
{
    Creature* const target = me->IsAlive() && !sBotRotationMgr->IsPartyHealer(me) ? OrderedKillFirst() : nullptr;
    // The tank strikes it from its place, and a prison is walked to as any other enemy.
    if (!target || sBotLfgMgr->IsPartyTank(me) || BotPullChainOrders::HoldsMember(me, target) || !BotTurnMemo::MayAttack(me, target) || CarriesNoDamageMark(target) || BotBossFloorOrders::OutOfFloor(me, target) || BotShelterOrders::OwnsMovement(me) || BotPullChainOrders::Tagging(me)
        || me->HasUnitState(UNIT_STATE_ROOT))
        return false;
    if (InstanceScript const* const script = me->GetInstanceScript(); script && script->IsEncounterInProgress())
        return false;
    // An open cast it is ordered to kick goes first: its walk there and its kick keep the feet (`ExecuteKickOrders`).
    if (Unit const* const kicked = sBotRotationMgr->AssignedKickCaster(me); kicked && kicked != target)
        return _strikeWalking;

    CombatPosture const posture = ResolveCombatPosture(me);
    bool const melee = posture == CombatPosture::Melee;
    BotStrikeWalk::View view;
    view.Ordered = true;
    // On the way it goes one yard into its reach, so that a small step of either does not begin the walk again.
    view.Strikes = (melee ? me->IsWithinMeleeRange(target) : me->GetDistance(target) <= PostureReach(me, posture) - (_strikeWalking ? 1.0f : 0.0f))
        && me->IsWithinLOSInMap(target);
    if (BotRunRef const run = BotRunRef::OfBot(me->GetGUID()); run)
        view.Held = run->MapId == me->GetMapId() && run->Chain.ChainGathering;

    MotionMaster* const motion = me->GetMotionMaster();
    bool const walking = me->isMoving() && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
    auto const halt = [&]
    {
        if (walking && MayMoveBot(me, MoveOwner::Kick, "strike_walk"))
        {
            motion->MoveIdle();
            me->StopMoving();
        }
    };
    BotStrikeWalk::Step const step = BotStrikeWalk::Next(view);
    if (step == BotStrikeWalk::Step::None)
    {
        if (_strikeWalking)
            halt();
        return false;
    }
    if (step == BotStrikeWalk::Step::Strike)
    {
        halt();
        UpdateChainGatherAssist();
        return true;
    }

    if (me->IsMounted() || me->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(me);
    if (InGhostWolf(me))
        LeaveGhostWolf(me);
    // It waits outside an area about to strike on its way, and strikes what it passes there as on the walk itself.
    if (BotHazard::StepMeetsStrike(me, target->GetPositionX(), target->GetPositionY()))
    {
        // On ground that hurts it does not wait: the way out has its feet.
        if (InLastingGround(me->GetPositionX(), me->GetPositionY()))
            return false;
        StrikeFromHeldSpot(nullptr, true, target);
        halt();
        return true;
    }
    if ((!walking || !_strikeWalking || _escortGoal.GetExactDist2d(target) > 2.0f || getMSTimeDiff(_strikeGroundMs, getMSTime()) >= STRIKE_GROUND_ASK_MS)
        && !me->IsMovementPreventedByCasting()
        && MayMoveBot(me, MoveOwner::Kick, "strike_walk"))
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (BotFloor::StepBeside(me, target, std::max(0.5f, me->GetMeleeRange(target) - 1.5f), x, y, z))
        {
            // No way to it over this floor: the order is refused at its next read.
            _escortNoWay = target->GetGUID();
            return false;
        }
        // The walk ends out of the ground areas round the creature: one that ends in them waits at their rim for as long as they lie there. With
        // every place in reach covered the order goes to another dealer.
        if (melee && InLastingGround(x, y) && !DryStrikePlace(target, x, y, z))
        {
            constexpr uint32 LogMs = 2000;
            if (uint32 const now = getMSTime(); !_strikeCoveredLogMs || getMSTimeDiff(_strikeCoveredLogMs, now) >= LogMs)
            {
                _strikeCoveredLogMs = now ? now : 1;
                BotEvent("Combat", "target", "strike_covered").Bot(me).Str("target", target->GetName()).UInt("entry", target->GetEntry())
                    .UInt("order", _targetOrder.Id).Real("target_yd", me->GetExactDist2d(target)).Emit();
            }
            _escortNoWay = target->GetGUID();
            return false;
        }
        if (!WalkToStrike(x, y, z, target->GetPosition(), walking, "strike_walk"))
            return false;
        if (!_strikeWalking)
            BotEvent("Combat", "target", "strike_walk").Bot(me).Str("target", target->GetName()).UInt("entry", target->GetEntry())
                .UInt("order", _targetOrder.Id).Real("target_yd", me->GetExactDist2d(target)).Bool("gather", view.Held).Emit();
    }
    // Only a walk under way strikes in passing: without one the assist takes the ordered creature this tick, and the two would change the
    // member's target in turns.
    StrikeFromHeldSpot(nullptr, true, target);
    return true;
}

bool BotAI::UpdateStormWalk()
{
    if (!me->IsAlive() || sBotLfgMgr->IsPartyTank(me) || me->HasUnitState(UNIT_STATE_ROOT) || ResolveCombatPosture(me) != CombatPosture::Melee)
        return false;
    float const reach = StormReach(me);
    if (reach <= 0.0f || BotShelterOrders::OwnsMovement(me) || BotPullChainOrders::OwnsMovement(me) || sBotRotationMgr->AssignedKickCaster(me))
        return false;
    if (InstanceScript const* const script = me->GetInstanceScript(); script && script->IsEncounterInProgress())
        return false;

    constexpr float WalkYd = 20.0f;
    int64 here = 0, there = 0;
    Unit* const centre = sBotRotationMgr->ThickOfPack(me, reach, WalkYd, here, there);
    if (!centre || !BotStrikeWalk::StormWalks(here, there, _stormWalking) || BotBossFloorOrders::OutOfFloor(me, centre)
        || BotHazard::StepMeetsStrike(me, centre->GetPositionX(), centre->GetPositionY()))
        return false;

    MotionMaster* const motion = me->GetMotionMaster();
    bool const walking = me->isMoving() && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
    if (walking && _stormWalking && _escortGoal.GetExactDist2d(centre) <= 2.0f && getMSTimeDiff(_strikeGroundMs, getMSTime()) < STRIKE_GROUND_ASK_MS)
        return true;
    if (!MayMoveBot(me, MoveOwner::Kick, "storm_walk"))
        return false;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (BotFloor::StepBeside(me, centre, 1.0f, x, y, z))
        return false;
    // The ground covers the middle: the storm strikes the pack from the dry place next to it.
    EndOffGround(x, y, z, reach);
    if (!WalkToStrike(x, y, z, centre->GetPosition(), walking, "storm_walk"))
        return false;
    if (!_stormWalking)
        BotEvent("Combat", "target", "storm_walk").Bot(me).Str("centre", centre->GetName()).UInt("entry", centre->GetEntry())
            .Real("yd", me->GetExactDist2d(centre)).UInt("here", uint64(here)).UInt("there", uint64(there)).Emit();
    return true;
}

bool BotAI::UpdateCasterEscort()
{
    if (!me->IsAlive() || !_targetOrder.Accepted || !EscortsCaster(_targetOrder.Target) || BotShelterOrders::OwnsMovement(me)
        || BotPullChainOrders::Tagging(me))
        return false;
    Unit* const caster = ObjectAccessor::GetUnit(*me, _targetOrder.Target);
    if (!caster || !caster->IsAlive() || !BotTurnMemo::MayAttack(me, caster) || BotBossFloorOrders::OutOfFloor(me, caster))
        return false;
    // An open cast of another enemy it is ordered to kick goes first: its walk there and its kick keep the feet (`ExecuteKickOrders`).
    if (Unit const* const kicked = sBotRotationMgr->AssignedKickCaster(me); kicked && kicked != caster)
        return true;
    float reach = 5.0f;
    uint32 cooldownLeftMs = 0, cooldownMs = 0;
    if (SpellInfo const* const kick = sBotRotationMgr->KickSpellOf(me, cooldownLeftMs, cooldownMs))
        reach = kick->GetMaxRange(false, me);
    bool const melee = reach <= 8.0f || ResolveCombatPosture(me) == CombatPosture::Melee;
    float const standYd = BotCasterEscort::StandLevelYd(melee ? me->GetMeleeRange(caster) - 1.0f : me->GetCombatReach() + caster->GetCombatReach() + reach - 3.0f,
        me->GetPositionZ() - caster->GetPositionZ());
    // On the way to it the member strikes what it passes; from CLOSE_YD of its place on the caster is a melee one's victim. A ranged one
    // strikes the stack on from there.
    bool const close = me->GetExactDist2d(caster) <= standYd + BotCasterEscort::CLOSE_YD;
    bool const strikesStack = BotCasterEscort::StrikesStack(melee, caster->IsNonMeleeSpellCast(false), !cooldownLeftMs,
        sBotRotationMgr->AssignedKickCaster(me) == caster);
    bool const passing = (!close || strikesStack) && StrikeFromHeldSpot(nullptr, true, strikesStack ? caster : nullptr) && _assistTarget != caster->GetGUID();
    if (!passing && _assistTarget != caster->GetGUID())
    {
        StopPartyAssist("it brings a caster into the stack");
        _assistTarget = caster->GetGUID();
        _assistTargetSinceMs = getMSTime();
        BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", "escort").Str("target", caster->GetName())
            .UInt("entry", caster->GetEntry()).Str("reason", Trinity::StringFormat("the controller's escort order {}", _targetOrder.Id)).Emit();
    }

    if (me->IsMounted() || me->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(me);
    if (InGhostWolf(me))
        LeaveGhostWolf(me);
    // The caster is its victim before it strikes: the interrupt's rule reads the victim. It strikes once the tank has.
    bool const strike = BotWakeGate::OpenAllowed(me, caster, "escort")
        && !AssistHoldsForThreat(caster, nullptr);
    if (close && !passing)
    {
        me->Attack(caster, strike && melee && !StealthHoldsMelee(me, caster));
        if (!me->IsInCombatWith(caster))
            me->SetInCombatWith(caster);
    }

    Player* const tank = ResolveInstanceTank(caster);
    bool const lead = tank && BotCasterEscort::Next(caster->GetVictim() == me, caster->IsNonMeleeSpellCast(false)) == BotCasterEscort::Step::Lead;
    // The way after the tank is the party's own (the gather's trail, the stand's place): the escort only leaves it the feet.
    _escortFollows = tank && !lead && me->GetExactDist2d(caster) <= standYd
        && BotCasterEscort::FollowsTank(!melee, caster->GetVictim() == tank, caster->IsNonMeleeSpellCast(false), me->GetExactDist2d(tank), _escortFollows);
    if (_escortFollows)
        return false;
    Position goal = caster->GetPosition();
    float stopYd = standYd;
    if (lead)
    {
        goal = tank->GetPosition();
        stopYd = 4.0f;
    }
    MotionMaster* const motion = me->GetMotionMaster();
    if (me->GetExactDist2d(goal) > stopYd || (!lead && !me->IsWithinLOSInMap(caster)))
    {
        bool const walking = me->isMoving() && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
        // It waits outside an area about to strike on its way.
        if (BotHazard::StepMeetsStrike(me, goal.GetPositionX(), goal.GetPositionY()))
        {
            if (walking && MayMoveBot(me, MoveOwner::Kick, "escort"))
            {
                motion->MoveIdle();
                me->StopMoving();
            }
            return true;
        }
        if ((!walking || _escortGoal.GetExactDist2d(goal) > 2.0f || getMSTimeDiff(_strikeGroundMs, getMSTime()) >= STRIKE_GROUND_ASK_MS)
            && !me->IsMovementPreventedByCasting() && MayMoveBot(me, MoveOwner::Kick, "escort"))
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (BotFloor::StepBeside(me, lead ? static_cast<Unit const*>(tank) : caster, std::max(0.5f, stopYd - 0.5f), x, y, z))
            {
                // No way to it over this floor: the order is refused at its next read, and the member's own movement goes on.
                _escortNoWay = _targetOrder.Target;
                return false;
            }
            // Straight through a lasting ground area the avoidance would halt it at the rim, tick after tick.
            if (!WalkToStrike(x, y, z, goal, walking, "escort"))
                return false;
        }
        return true;
    }
    if (me->isMoving() && MayMoveBot(me, MoveOwner::Kick, "escort"))
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    if (!passing)
        FaceForAction(me, caster);
    return true;
}
