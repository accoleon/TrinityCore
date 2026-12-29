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
// BotRotationMgr: the incoming-damage prediction (predicted enemy casts, hit estimates) and the projected health of a member.

#include "BotRotationMgr.h"
#include "BotConfig.h"
#include "BotCooldownBoard.h"
#include "BotKickBoard.h"
#include "BotPerf.h"
#include "BotInstanceController.h"
#include "BotTakenDamage.h"
#include "ChallengeModeRun.h"
#include "SpellAuras.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotHealProjectMath.h"
#include "PeriodicTickMath.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotQuestMgr.h"
#include "BotTankRules.h"
#include "BotTankTools.h"
#include "CellImpl.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "Group.h"
#include "GroupMgr.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "SpellAuraEffects.h"
#include "Log.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "CreatureAIImpl.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "Map.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include <algorithm>
#include <limits>
#include <cmath>
#include <mutex>
#include <map>
#include <unordered_map>
#include <set>

#include "BotRotationMgrInternal.h"

using namespace BotRotationDetail;


// ---------------------------------------------------------------------------------------------
// The rotation DSL - the parser, the gate table and the evaluator.
//
// The rotation of a `bot_rotation_strategies` row is text (grammar:
// `contrib/bots/rotation-dsl/dslcheck.py`, the reference parser; gate vocabulary:
// `contrib/bots/rotation-dsl/dsl_vocab.py`'s `GATES`). Everything below is read once per rotation at
// load and evaluated per rotation tick: no per-strategy C++ class, no re-parsing, and the engine
// facts the gates read are the ones the row-based rotations read (`TargetSource` is implemented by
// `BotRotationMgr` with the same helpers the per-tick loop uses).
//
// A rotation is all-or-nothing: every rule line must parse and every gate/symbol name must have an
// engine predicate here, or the loader refuses the rotation and names the line (see `Load`). A gate
// *absent* from this table is therefore engine surface to add - never a silently false rule.
// ---------------------------------------------------------------------------------------------
namespace BotRotationDsl
{

    /// The `party_member` band a rule's own guard names (`target_hp_pct <= N`): the same number
    /// the row engine hands `ResolvePartyHealTarget` as `condition.TargetHpMax`. Without it the
    /// candidate list would be filtered *after* the pick instead of before it, and a healer would
    /// aim at the lowest member rather than at the lowest member below its band.
    void FindHealBand(Expr const& node, uint8& band)
    {
        if (node.Type == Expr::Kind::Cmp && node.Op == OpLe && node.Args.size() == 2
            && node.Args[0]->Type == Expr::Kind::Gate
            && (node.Args[0]->Gate == G_TargetHpPct || node.Args[0]->Gate == G_TargetProjectedHpPct)
            && node.Args[1]->Type == Expr::Kind::Number)
        {
            band = uint8(std::min<int64>(100, std::max<int64>(0, node.Args[1]->Number)));
            return;
        }

        for (Expr const* const arg : node.Args)
            FindHealBand(*arg, band);
    }
}

namespace BotRotationDetail
{
    // The effects whose amount is a hit on the target (periodic aura damage is out of scope).
    bool IsHitDamageEffect(SpellEffectInfo const& effect)
    {
        return effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_HEALTH_LEECH)
            || effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE) || effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL)
            || effect.IsEffect(SPELL_EFFECT_NORMALIZED_WEAPON_DMG) || effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }

    SpellInfo const* PeriodicTriggerHit(SpellEffectInfo const& effect)
    {
        if (!effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) || !effect.TriggerSpell)
            return nullptr;
        SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE);
        if (!triggered)
            return nullptr;
        for (SpellEffectInfo const& hit : triggered->GetEffects())
            if (IsHitDamageEffect(hit))
                return triggered;
        return nullptr;
    }

    SpellInfo const* PeriodicTickHit(AuraEffect const* effect)
    {
        if (effect->GetAuraType() == SPELL_AURA_PERIODIC_DUMMY)
            if (uint32 const spell = sBotHealPredict->DummyTickSpell(effect->GetId()))
                return sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        return PeriodicTriggerHit(effect->GetSpellEffectInfo());
    }

    bool CarriesDamage(SpellEffectInfo const& effect)
    {
        return IsHitDamageEffect(effect)
            || (effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE || effect.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH))
            || PeriodicTriggerHit(effect) != nullptr;
    }

    bool IsAreaTarget(SpellImplicitTargetInfo const& target)
    {
        SpellTargetSelectionCategories const category = target.GetSelectionCategory();
        return category == TARGET_SELECT_CATEGORY_AREA || category == TARGET_SELECT_CATEGORY_CONE;
    }

    float DamageTakenBy(Unit* member, Unit* caster, SpellInfo const* info, SpellEffectInfo const& effect, float damage, DamageEffectType type)
    {
        int32 amount = int32(std::clamp(damage, 0.0f, 2.0e9f));
        bool const weapon = effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE) || effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL)
            || effect.IsEffect(SPELL_EFFECT_NORMALIZED_WEAPON_DMG) || effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
        Unit::AuraEffectFilter const innate = &BotTakenDamage::IsInnate;
        amount = weapon ? member->MeleeDamageBonusTaken(caster, amount, BASE_ATTACK, type, info, SPELL_SCHOOL_MASK_NORMAL, innate)
            : member->SpellDamageBonusTaken(caster, info, amount, type, innate);
        bool const area = effect.IsTargetingArea() || effect.IsAreaAuraEffect() || effect.IsEffect(SPELL_EFFECT_PERSISTENT_AREA_AURA)
            || info->HasAttribute(SPELL_ATTR5_TREAT_AS_AREA_EFFECT) || info->HasAttribute(SPELL_ATTR7_TREAT_AS_NPC_AOE);
        // A hit's area avoidance and a tick's armor are applied whatever the spell ignores; the other two are not.
        bool const ignoresTaken = info->HasAttribute(SPELL_ATTR4_IGNORE_DAMAGE_TAKEN_MODIFIERS);
        if (area && (type != DOT || !ignoresTaken))
            amount = member->CalculateAOEAvoidance(amount, info->GetSchoolMask(),
                !caster->IsControlledByPlayer() || info->HasAttribute(SPELL_ATTR7_TREAT_AS_NPC_AOE), innate);
        if (amount > 0 && Unit::IsDamageReducedByArmor(info->GetSchoolMask(), info) && (type == DOT || !ignoresTaken))
            amount = int32(Unit::CalcArmorReducedDamage(caster, member, uint32(amount), info, BASE_ATTACK));
        return float(std::max(0, amount));
    }

    float UnreducedSwingDamage(Unit* enemy, Unit* member)
    {
        float const average = (float(*enemy->m_unitData->MinDamage) + float(*enemy->m_unitData->MaxDamage)) / 2.0f
            * enemy->GetDamageMultiplierForTarget(member);
        int32 const taken = member->MeleeDamageBonusTaken(enemy, int32(std::clamp(average, 0.0f, 2.0e9f)), BASE_ATTACK, DIRECT_DAMAGE, nullptr,
            enemy->GetMeleeDamageSchoolMask(), &BotTakenDamage::IsInnate);
        return Unit::IsDamageReducedByArmor(enemy->GetMeleeDamageSchoolMask())
            ? float(Unit::CalcArmorReducedDamage(enemy, member, uint32(std::max(0, taken)), nullptr, BASE_ATTACK)) : float(std::max(0, taken));
    }

    std::pair<float, float> HealthSharesOf(BotHealPredict::Window const& window, float maxHealth)
    {
        using Kind = std::pair<double, double>;
        uint8 constexpr PHYS = BotHealPredict::SHARE_PHYSICAL, OTHER = BotHealPredict::SHARE_OTHER;
        double const minTotal = double(maxHealth) / 100.0;
        Kind const bothWindow{ double(window.ShareApplied[PHYS] + window.ShareApplied[OTHER]), double(window.Absorbed[PHYS] + window.Absorbed[OTHER]) };
        Kind const bothLong{ window.ShareLongApplied[PHYS] + window.ShareLongApplied[OTHER], window.ShareLongAbsorbed[PHYS] + window.ShareLongAbsorbed[OTHER] };
        Kind const physical[] = { { double(window.ShareApplied[PHYS]), double(window.Absorbed[PHYS]) },
            { window.ShareLongApplied[PHYS], window.ShareLongAbsorbed[PHYS] }, bothWindow, bothLong };
        Kind const other[] = { { double(window.ShareApplied[OTHER]), double(window.Absorbed[OTHER]) },
            { window.ShareLongApplied[OTHER], window.ShareLongAbsorbed[OTHER] }, bothWindow, bothLong };
        return { BotHealProjectMath::FirstShare(physical, minTotal), BotHealProjectMath::FirstShare(other, minTotal) };
    }

    float AuraTickDamage(Unit* caster, SpellInfo const* info, Unit* member, uint32& periodMs)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE) || !effect.ApplyAuraPeriod)
                continue;
            periodMs = effect.ApplyAuraPeriod;
            int32 const base = std::max(0, int32(effect.CalcValue(caster, nullptr, member)));
            float const done = float(caster->SpellDamageBonusDone(member, info, base, DOT, effect, 1)) * caster->GetDamageMultiplierForTarget(member);
            return DamageTakenBy(member, caster, info, effect, done, DOT) * BotTakenDamage::CurveOf(member, caster, BotTakenDamage::KindOf(info, DOT), 0, 0).At(0);
        }
        return 0.0f;
    }

    BotTakenDamage::HitKind LearnedCastKind(uint32 casterEntry, uint32 spellId, Difficulty difficulty)
    {
        uint32 hitSpell = 0;
        bool periodic = false;
        if (sBotHealPredict->LearnedCastHit(casterEntry, spellId, uint8(difficulty), hitSpell, periodic))
            if (SpellInfo const* const hit = sSpellMgr->GetSpellInfo(hitSpell, difficulty))
                return BotTakenDamage::KindOf(hit, periodic ? DOT : SPELL_DIRECT_DAMAGE);
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, difficulty);
        return info ? BotTakenDamage::CastKindOf(info) : BotTakenDamage::HitKind();
    }

    float ScriptShareLeft(Unit const* member, SpellInfo const* info, float share, uint32 inMs)
    {
        if (share >= 1.0f)
            return share;
        uint64 const mechanics = info->GetAllEffectsMechanicMask();
        float const standing = member->GetTotalAuraMultiplier(SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, [mechanics, inMs](AuraEffect const* effect)
        {
            return (mechanics & (UI64LIT(1) << effect->GetMiscValue())) != 0
                && (effect->GetBase()->IsPermanent() || effect->GetBase()->GetDuration() > int64(inMs));
        });
        return standing <= share + 0.01f ? 1.0f : share;
    }

    /// What the armor of \a member makes of a hit of the physical \a info that has struck others of its group: its size by the spell's own numbers over
    /// theirs, times what it dealt them. The shared average is that of the tank a creature mostly strikes: with none of the group struck yet, \a average
    /// is measured against its tank, up to what the spell's own numbers give for the member. 1 with nothing to compare; a member
    /// that was struck itself keeps its own mean, except where that still leans on the average of members in thicker armor.
    float ArmorShare(Unit* caster, SpellInfo const* info, Unit* member, float average)
    {
        Player const* const player = member->ToPlayer();
        Group const* const group = player && Unit::IsDamageReducedByArmor(info->GetSchoolMask(), info) ? player->GetGroup() : nullptr;
        if (!group)
            return 1.0f;
        uint8 const difficulty = uint8(caster->GetMap()->GetDifficultyID());
        auto const shareOf = [&](Player const* of) { return sBotHealPredict->MemberHitShare(of->GetGUID(), caster->GetEntry(), info->Id, difficulty); };
        // Exactly 1: the member was not struck by it yet.
        float const ownShare = shareOf(player);
        bool unused = false;
        float shares = 0.0f, others = 0.0f;
        uint32 struck = 0;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const other = reference.GetSource(); other && other != player && other->IsInMap(player))
                if (float const share = shareOf(other); share != 1.0f)
                    if (float const own = UnreducedHitDamage(caster, info, other, nullptr, unused, true); own > 0.0f)
                    {
                        shares += share / own;
                        others += own;
                        ++struck;
                    }
        if (!struck && ownShare != 1.0f)
            return 1.0f;
        float const mine = UnreducedHitDamage(caster, info, member, nullptr, unused, true);
        if (mine <= 0.0f)
            return 1.0f;
        if (!struck)
        {
            Player* tank = nullptr;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const other = reference.GetSource(); other && other != player && other->IsInMap(player) && sBotLfgMgr->IsPartyTank(other))
                    tank = other;
            float const tanks = tank ? UnreducedHitDamage(caster, info, tank, nullptr, unused, true) : 0.0f;
            return tanks > 0.0f ? std::max(1.0f, std::min(mine / tanks, mine / average)) : 1.0f;
        }
        float const ratio = mine * shares / float(struck);
        if (ownShare == 1.0f)
            return ratio;
        return ownShare > 0.0f && mine > others / float(struck) ? std::max(1.0f, ratio / ownShare) : 1.0f;
    }

    /// One hit of \a caster's \a info on \a member - the learned store's average for the
    /// creature's entry, spell and difficulty once it has seen the spell land, by what it dealt this member before (`MemberHitShare`), else the SpellInfo
    /// estimate: the school-damage effects as `Spell::EffectSchoolDMG` computes them for this caster
    /// (the cast's own `Spell` when there is one), the weapon effects from the caster's weapon
    /// damage, scaled like `Unit::DealDamageMods` and lowered by what the member always takes less (`DamageTakenBy`), so both are
    /// the hit before absorbs and before the member's passing damage taken auras. A share-damage spell's school-damage effect is divided by
    /// \a damageSplit, the members inside its radius, as `Spell::EffectSchoolDMG` divides it by its target count;
    /// the learned store's hits are already per target.
    float UnreducedHitDamage(Unit* caster, SpellInfo const* info, Unit* member, Spell* spell, bool& learned, bool skipLearned /*= false*/,
        uint32 damageSplit /*= 1*/)
    {
        learned = false;
        if (!skipLearned && caster->IsCreature() && caster->GetMap() && sBotHealPredict->IsIncomingEnabled())
        {
            float average = 0.0f;
            uint32 hits = 0;
            if (sBotHealPredict->Learned(caster->GetEntry(), info->Id, uint8(caster->GetMap()->GetDifficultyID()),
                ChallengeModeRun::GetDamageFactor(caster), average, hits))
            {
                learned = true;
                return average * sBotHealPredict->MemberHitShare(member->GetGUID(), caster->GetEntry(), info->Id, uint8(caster->GetMap()->GetDifficultyID()))
                    * (average > 0.0f ? ArmorShare(caster, info, member, average) : 1.0f);
            }
        }

        float const levelScale = caster->GetDamageMultiplierForTarget(member);
        float const weapon = (float(*caster->m_unitData->MinDamage) + float(*caster->m_unitData->MaxDamage)) / 2.0f;
        float damage = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!IsHitDamageEffect(effect))
                continue;
            if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_HEALTH_LEECH))
            {
                int32 base = int32(spell ? spell->CalculateDamage(effect, member) : effect.CalcValue(caster, nullptr, member));
                if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) && damageSplit > 1 && info->HasAttribute(SPELL_ATTR0_CU_SHARE_DAMAGE))
                    base /= int32(damageSplit);
                damage += DamageTakenBy(member, caster, info, effect,
                    float(caster->SpellDamageBonusDone(member, info, base, SPELL_DIRECT_DAMAGE, effect, 1, spell)) * levelScale, SPELL_DIRECT_DAMAGE);
            }
            else if (effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE))
                damage += DamageTakenBy(member, caster, info, effect, weapon * float(effect.CalcValue(caster, nullptr, member)) / 100.0f * levelScale,
                    SPELL_DIRECT_DAMAGE);
            else
                damage += DamageTakenBy(member, caster, info, effect, (weapon + float(effect.CalcValue(caster, nullptr, member))) * levelScale,
                    SPELL_DIRECT_DAMAGE);
        }
        return std::max(0.0f, damage);
    }

    float EstimateHitDamage(Unit* caster, SpellInfo const* info, Unit* member, Spell* spell, bool& learned, uint32 inMs,
        bool skipLearned /*= false*/, uint32 damageSplit /*= 1*/)
    {
        float const damage = UnreducedHitDamage(caster, info, member, spell, learned, skipLearned, damageSplit);
        return damage > 0.0f ? damage * BotTakenDamage::CurveOf(member, caster, BotTakenDamage::KindOf(info, SPELL_DIRECT_DAMAGE), inMs, inMs).At(inMs) : 0.0f;
    }

    /// The bearing of the middle line of a cone \a caster casts at \a unitTarget (a cast bar) or at its victim (`PT_VICTIM`),
    /// else its facing.
    float ConeMiddle(Unit* caster, int32 smartTarget, ObjectGuid unitTarget)
    {
        Unit const* aimedAt = smartTarget == PT_VICTIM ? caster->GetVictim() : nullptr;
        if (smartTarget == PT_CAST_BAR && !unitTarget.IsEmpty())
            aimedAt = ObjectAccessor::GetUnit(*caster, unitTarget);
        return aimedAt && aimedAt != caster ? caster->GetAbsoluteAngle(aimedAt) : caster->GetOrientation();
    }

    uint32 ConeLeaveMs(Unit* caster, SpellInfo const* info, Unit const* member, int32 smartTarget, ObjectGuid unitTarget)
    {
        if (info->ConeAngle <= 0.0f || member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return 0;
        float radius = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!CarriesDamage(effect))
                continue;
            float cone = 0.0f;
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_CONE)
                    cone = std::max(cone, effect.CalcRadius(caster, index).Max);
            }
            // Damage beside the cone's lands wherever the member walks.
            if (cone <= 0.0f)
                return 0;
            radius = std::max(radius, cone);
        }
        return BotHealProjectMath::ConeLeaveMs(DegToRad(info->ConeAngle), caster->GetAbsoluteAngle(member) - ConeMiddle(caster, smartTarget, unitTarget),
            member->GetExactDist2d(caster), radius, member->GetSpeed(MOVE_RUN));
    }

    uint32 CasterCircleLeaveMs(Unit* caster, SpellInfo const* info, Unit const* member)
    {
        if (member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return 0;
        float radius = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!CarriesDamage(effect))
                continue;
            // Damage beside the circle's lands wherever the member walks.
            if ((effect.TargetA.GetTarget() != TARGET_SRC_CASTER && effect.TargetA.GetTarget() != TARGET_DEST_CASTER)
                || effect.TargetB.GetSelectionCategory() != TARGET_SELECT_CATEGORY_AREA)
                return 0;
            radius = std::max(radius, effect.CalcRadius(caster, SpellTargetIndex::TargetB).Max);
        }
        return BotHealProjectMath::CircleLeaveMs(member->GetExactDist2d(caster), radius, member->GetSpeed(MOVE_RUN));
    }

    uint32 VictimCircleLeaveMs(Unit* caster, SpellInfo const* info, Unit const* member)
    {
        Unit const* const victim = caster->GetVictim();
        if (!victim || victim == member || info->HasAttribute(SPELL_ATTR0_CU_SHARE_DAMAGE)
            || member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return 0;
        float radius = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!CarriesDamage(effect))
                continue;
            if (effect.TargetA.GetTarget() == TARGET_DEST_CASTER || effect.TargetB.GetReferenceType() != TARGET_REFERENCE_TYPE_DEST
                || effect.TargetB.GetSelectionCategory() != TARGET_SELECT_CATEGORY_AREA)
                return 0;
            radius = std::max(radius, effect.CalcRadius(caster, SpellTargetIndex::TargetB).Max);
        }
        return BotHealProjectMath::CircleLeaveMs(member->GetExactDist2d(victim), radius, member->GetSpeed(MOVE_RUN));
    }

    uint32 ImpactLeaveMs(Unit const* caster, SpellInfo const* info, Unit const* member)
    {
        if (member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return 0;
        for (BotHazard::PendingImpactInfo const& impact : BotHazard::PendingImpactsOf(caster->GetMapId(), caster->GetInstanceId(), info->Id))
            if (impact.Caster == caster->GetGUID() && impact.Exempt != member->GetGUID())
                if (uint32 const leaveMs = BotHealProjectMath::CircleLeaveMs(member->GetExactDist2d(impact.X, impact.Y),
                    impact.Radius + member->GetCombatReach(), member->GetSpeed(MOVE_RUN)))
                    return leaveMs;
        return 0;
    }

    bool CastGoesUnkicked(Unit const* caster, Spell const* cast)
    {
        if (!cast || cast->m_castId.IsEmpty())
            return false;
        BotControllerRef const controller = BotControllerRef::OfObject(caster);
        return controller && controller->KickBoard().UnkickedCasts.count(cast->m_castId) != 0;
    }

    /// The share of a chained cast at \a first that \a member expects as one of its jumps (`Spell::SearchChainTargets`): 0 when the
    /// spell does not chain or the member stands out of the jumps' reach.
    float ChainShare(SpellInfo const* info, Unit const* first, Unit const* member, Group const* group)
    {
        int32 targets = 0;
        bool fromFirst = false;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (CarriesDamage(effect) && effect.ChainTargets > targets)
            {
                targets = effect.ChainTargets;
                fromFirst = effect.EffectAttributes.HasFlag(SpellEffectAttributes::ChainFromInitialTarget);
            }
        if (targets <= 1 || !first || !group || first == member)
            return 0.0f;
        auto const at = [](Unit const* unit)
        {
            return BotHealProjectMath::ChainUnit{ unit->GetPositionX(), unit->GetPositionY(), unit->GetPositionZ(), unit->GetCombatReach() };
        };
        std::vector<BotHealProjectMath::ChainUnit> others;
        std::size_t self = 0;
        for (GroupReference const& reference : group->GetMembers())
            if (Unit const* const unit = reference.GetSource(); unit && unit != first && unit->IsAlive() && unit->GetMap() == first->GetMap())
            {
                if (unit == member)
                    self = others.size() + 1;
                others.push_back(at(unit));
            }
        if (!self)
            return 0.0f;
        return BotHealProjectMath::ChainJumpShare(at(first), others, self - 1, uint32(targets - 1),
            info->DmgClass == SPELL_DAMAGE_CLASS_RANGED ? 7.5f : info->DmgClass == SPELL_DAMAGE_CLASS_MELEE ? 5.0f : 10.0f, fromFirst);
    }

    bool ComingCastUnheld(Unit const* caster, uint32 spellId)
    {
        BotControllerRef const controller = BotControllerRef::OfObject(caster);
        return controller && controller->KickBoard().UnheldCasts.count({ caster->GetGUID(), spellId }) != 0;
    }

    float ShareWithJumps(Unit const* caster, SpellInfo const* info, Unit const* member, Group const* group, int32 smartTarget, float share)
    {
        if (!group || (smartTarget != PT_RANDOM && smartTarget != PT_RANDOM_NOT_TOP))
            return share;
        float sum = 0.0f;
        uint32 picked = 0;
        for (GroupReference const& reference : group->GetMembers())
        {
            Unit const* const first = reference.GetSource();
            if (!first || !first->IsAlive() || first->GetMap() != caster->GetMap() || (smartTarget == PT_RANDOM_NOT_TOP && first == caster->GetVictim()))
                continue;
            sum += first == member ? 1.0f : ChainShare(info, first, member, group);
            ++picked;
        }
        return picked ? std::max(share, sum / float(picked)) : share;
    }

    /// The one victim classifier of the cast-bar term and the predicted-cast term - the
    /// share of the cast's damage that lands on \a member. An area effect (around the caster, its
    /// destination or its target) hits every member inside its radius in full, a cone those of them
    /// inside its angle toward the unit it is cast at (the caster's facing without one); a
    /// single target, and the members its chain jumps to, is the cast bar's unit target, or, before the cast, the SmartAI target: the
    /// caster's victim (PT_VICTIM) in full, a random hostile (PT_RANDOM,
    /// _NOT_TOP) split over the members in range, \a randomTargets different members a cast. \a smartTarget == PT_CAST_BAR is a cast bar. \a splitOver
    /// receives the split's member count. A share-damage area spell's damage is divided over the members
    /// inside its radius: \a damageSplit receives their count (1 otherwise) while the share stays 1.
    float IncomingShare(Unit* caster, SpellInfo const* info, Unit* member, Group const* group,
        ObjectGuid unitTarget, WorldLocation const* dest, int32 smartTarget, float smartMaxDist, uint32& splitOver,
        uint32& damageSplit, uint32 randomTargets /*= 1*/)
    {
        splitOver = 1;
        damageSplit = 1;
        bool area = false;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!CarriesDamage(effect))
                continue;
            // An aura the caster puts on itself whose ticks are another spell's hits: that spell picks the members.
            if (SpellInfo const* const tick = PeriodicTriggerHit(effect); tick && tick != info && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER)
                return IncomingShare(caster, tick, member, group, unitTarget, dest, smartTarget, smartMaxDist, splitOver, damageSplit,
                    randomTargets);
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (!IsAreaTarget(target))
                    continue;
                float const radius = effect.CalcRadius(caster, index).Max;
                if (radius <= 0.0f)
                    continue;

                // The area's centre: the caster (its own position or a source at it), the cast's
                // destination, or the unit it is cast at (before the cast: the caster's victim).
                WorldObject const* centreUnit = nullptr;
                Position const* centre = nullptr;
                switch (target.GetReferenceType())
                {
                    case TARGET_REFERENCE_TYPE_CASTER:
                    case TARGET_REFERENCE_TYPE_SRC:
                        centreUnit = caster;
                        break;
                    case TARGET_REFERENCE_TYPE_DEST:
                        // A cast bar or a predicted cast has no implicit destination yet (Spell::_cast selects it): the
                        // effect's TargetA names it - the caster's own position whatever the cast is aimed at, else the
                        // unit the spell is cast at.
                        if (dest)
                            centre = dest;
                        else if (effect.TargetA.GetTarget() == TARGET_DEST_CASTER)
                            centreUnit = caster;
                        else if (smartTarget == PT_CAST_BAR)
                        {
                            // A predicted cast at a unit lands where that stands, whatever names its destination.
                            if (effect.TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_TARGET || effect.TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_DEST)
                                centreUnit = unitTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*caster, unitTarget);
                        }
                        else if (smartTarget == PT_VICTIM)
                            centreUnit = caster->GetVictim();
                        break;
                    case TARGET_REFERENCE_TYPE_TARGET:
                        if (smartTarget == PT_CAST_BAR)
                            centreUnit = unitTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*caster, unitTarget);
                        else if (smartTarget == PT_VICTIM)
                            centreUnit = caster->GetVictim();
                        break;
                    default:
                        break;
                }
                if (!centre && !centreUnit)
                    continue;
                area = true;
                if (target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_CONE && info->ConeAngle > 0.0f && member != caster)
                {
                    if (!BotHealProjectMath::InCone(DegToRad(info->ConeAngle), caster->GetAbsoluteAngle(member) - ConeMiddle(caster, smartTarget, unitTarget)))
                        continue;
                }
                // The area reaches the edge of a unit (`WorldObjectSpellAreaTargetCheck`).
                auto const inside = [&](Unit const* unit)
                {
                    return BotHealProjectMath::InCircle(centre ? unit->GetExactDist2d(centre) : unit->GetExactDist2d(centreUnit), radius, unit->GetCombatReach());
                };
                if (inside(member))
                {
                    if (info->HasAttribute(SPELL_ATTR0_CU_SHARE_DAMAGE))
                    {
                        uint32 sharers = 0;
                        auto const count = [&](Unit const* unit)
                        {
                            if (!unit || !unit->IsAlive() || unit->GetMap() != caster->GetMap())
                                return;
                            if (inside(unit))
                                ++sharers;
                        };
                        if (group)
                        {
                            for (GroupReference const& reference : group->GetMembers())
                                count(reference.GetSource());
                        }
                        else
                            count(member);
                        damageSplit = splitOver = std::max<uint32>(1, sharers);
                    }
                    return 1.0f;
                }
            }
        }
        if (area)
            return 0.0f;

        if (smartTarget == PT_CAST_BAR)
            return unitTarget.IsEmpty() ? 0.0f : unitTarget == member->GetGUID() ? 1.0f
                : ChainShare(info, ObjectAccessor::GetUnit(*caster, unitTarget), member, group);

        switch (smartTarget)
        {
            case PT_VICTIM:
                return caster->GetVictim() == member ? 1.0f : ChainShare(info, caster->GetVictim(), member, group);
            case PT_RANDOM:
            case PT_RANDOM_NOT_TOP:
            {
                float const range = smartMaxDist > 0.0f ? smartMaxDist : std::max(5.0f, info->GetMaxRange(false, caster));
                std::vector<Unit const*> inRange;
                auto const consider = [&](Unit const* unit)
                {
                    if (unit && unit->IsAlive() && unit->GetMap() == caster->GetMap() && caster->IsWithinDist(unit, range)
                        && caster->IsValidAttackTarget(unit))
                        inRange.push_back(unit);
                };
                if (group)
                {
                    for (GroupReference const& reference : group->GetMembers())
                        consider(reference.GetSource());
                }
                else
                    consider(member);
                // _NOT_TOP leaves the top of the threat list out while anyone else is there.
                if (smartTarget == PT_RANDOM_NOT_TOP && inRange.size() > 1)
                    std::erase(inRange, caster->GetVictim());
                if (std::find(inRange.begin(), inRange.end(), member) == inRange.end())
                    return 0.0f;
                splitOver = uint32(inRange.size());
                return BotHealProjectMath::RandomTargetShare(randomTargets, splitOver);
            }
            default:
                return 0.0f;
        }
    }

    /// Ms from a cast's end to its hit on \a member, as `Spell::AddUnitTarget` computes it: the spell's
    /// LaunchDelay, plus max(Speed, MinDuration) seconds when SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC, else
    /// max(max(distance, 5 yd) / Speed, MinDuration) when the spell has a speed. The distance runs from the caster's
    /// position now to the member, or to \a dest for an area spell with a destination. None for a self cast.
    uint32 SpellHitDelayMs(Unit const* caster, SpellInfo const* info, Unit const* member, Position const* dest)
    {
        if (!caster || !member || caster == member)
            return 0;
        float delay = info->LaunchDelay;
        if (info->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC))
            delay += std::max(info->Speed, info->MinDuration);
        else if (info->Speed > 0.0f)
        {
            float const distance = dest ? caster->GetDistance(dest->GetPositionX(), dest->GetPositionY(), dest->GetPositionZ())
                : caster->GetDistance(member->GetPositionX(), member->GetPositionY(), member->GetPositionZ());
            delay += std::max(std::max(distance, 5.0f) / info->Speed, info->MinDuration);
        }
        return uint32(std::floor(delay * 1000.0f));
    }

    /// A `bot_boss_event_cast` row's target kind as a PredictTarget: victim, random (split over the
    /// members in range), aoe and self (the spell's own area; no area damage effect, no share), spellinfo as
    /// `UnitAI::DoCast(spell)` resolves it from the spell's AISpellInfo; -2 for other (no prediction).
    int32 BossCastTarget(Creature* creature, uint32 spellId, BotHealPredict::BossTarget kind)
    {
        switch (kind)
        {
            case BotHealPredict::BossTarget::Victim:
                return PT_VICTIM;
            case BotHealPredict::BossTarget::Random:
                return PT_RANDOM;
            case BotHealPredict::BossTarget::Aoe:
            case BotHealPredict::BossTarget::Self:
                return PT_AREA;
            case BotHealPredict::BossTarget::SpellInfo:
            {
                AISpellInfoType const* const aiInfo = GetAISpellInfo(spellId, creature->GetMap()->GetDifficultyID());
                switch (aiInfo ? aiInfo->target : AITARGET_SELF)
                {
                    case AITARGET_VICTIM:
                        return PT_VICTIM;
                    case AITARGET_ENEMY:
                        return PT_RANDOM;
                    case AITARGET_DEBUFF:
                        // The victim unless it carries the aura already, then a random enemy without it.
                        return creature->GetVictim() && !creature->GetVictim()->HasAura(spellId) ? PT_VICTIM : PT_RANDOM;
                    default:
                        return PT_AREA;
                }
            }
            case BotHealPredict::BossTarget::Other:
            default:
                return -2;
        }
    }

    /// The learned per-cast damage total of \a creature's \a spellId on one player (0 when none was learned).
    float LearnedCastTotal(Creature* creature, uint32 spellId)
    {
        float total = 0.0f, hits = 0.0f, duration = 0.0f;
        uint32 casts = 0;
        if (!sBotHealPredict->LearnedCast(creature->GetEntry(), spellId, uint8(creature->GetMap()->GetDifficultyID()),
            ChallengeModeRun::GetDamageFactor(creature), total, hits, duration, casts))
            return 0.0f;
        return std::max(0.0f, total);
    }

    float LastTickShareWithin(AuraEffect const* auraEffect, uint32 lookAheadMs)
    {
        int32 const duration = auraEffect->GetBase()->GetDuration();
        if (duration <= 0 || uint32(duration) > lookAheadMs || !auraEffect->HasPartialLastTick())
            return 0.0f;
        return PeriodicTickMath::LastTickShare(auraEffect->GetPeriodicTimer(), auraEffect->GetPeriod(), duration);
    }

    void CollectHostilePeriodicTicks(Unit* member, uint32 lookAheadMs, std::vector<HostilePeriodicTick>& out)
    {
        for (AuraType type : { SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_DAMAGE_PERCENT, SPELL_AURA_PERIODIC_LEECH,
            SPELL_AURA_PERIODIC_TRIGGER_SPELL, SPELL_AURA_PERIODIC_DUMMY })
            for (AuraEffect const* const auraEffect : member->GetAuraEffectsByType(type))
            {
                if (auraEffect->GetCasterGUID() == member->GetGUID())
                    continue;
                Unit* const caster = auraEffect->GetCaster();
                if (!caster || !caster->IsHostileTo(member))
                    continue;
                bool const casts = type == SPELL_AURA_PERIODIC_TRIGGER_SPELL || type == SPELL_AURA_PERIODIC_DUMMY;
                SpellInfo const* const tickHit = casts ? PeriodicTickHit(auraEffect) : nullptr;
                if (casts && !tickHit)
                    continue;
                // The aura's periodic timer counts the time since its last tick: the next one is due a period after it.
                int32 const period = auraEffect->GetPeriod();
                int32 const duration = auraEffect->GetBase()->GetDuration();
                int32 const next = period - auraEffect->GetPeriodicTimer();
                uint32 const ticks = BotHealProjectMath::PeriodicTicksWithin(next, period, duration, lookAheadMs, duration < 0);
                float const lastShare = LastTickShareWithin(auraEffect, lookAheadMs);
                if (!ticks && lastShare <= 0.0f)
                    continue;
                HostilePeriodicTick tick;
                tick.Effect = auraEffect;
                tick.Caster = caster;
                tick.TickSpell = tickHit ? tickHit->Id : auraEffect->GetId();
                tick.FirstMs = uint32(std::max(1, ticks ? next : duration));
                tick.PeriodMs = period;
                tick.Ticks = ticks;
                tick.LastShare = lastShare;
                tick.LastMs = uint32(std::max(0, duration));
                float amount = float(std::max(0, auraEffect->GetAmountAsInt()));
                if (tickHit)
                    amount = UnreducedHitDamage(caster, tickHit, member, nullptr, tick.Learned);
                else if (type == SPELL_AURA_PERIODIC_DAMAGE_PERCENT)
                    amount = DamageTakenBy(member, caster, auraEffect->GetSpellInfo(), auraEffect->GetSpellEffectInfo(),
                        float(member->GetMaxHealth()) * amount / 100.0f, DOT);
                else
                {
                    uint32 const stacks = !auraEffect->GetSpellEffectInfo().EffectAttributes.HasFlag(SpellEffectAttributes::SuppressPointsStacking)
                        ? auraEffect->GetBase()->GetStackAmount() : 1;
                    uint32 const done = caster->SpellDamageBonusDone(member, auraEffect->GetSpellInfo(), uint32(amount), DOT,
                        auraEffect->GetSpellEffectInfo(), stacks, nullptr, auraEffect);
                    amount = DamageTakenBy(member, caster, auraEffect->GetSpellInfo(), auraEffect->GetSpellEffectInfo(), float(done), DOT);
                }
                if (amount <= 0.0f)
                    continue;
                tick.Amount = amount;
                tick.Taken = BotTakenDamage::CurveOf(member, caster, tickHit ? BotTakenDamage::KindOf(tickHit, SPELL_DIRECT_DAMAGE)
                    : BotTakenDamage::KindOf(auraEffect->GetSpellInfo(), DOT));
                tick.Schools = (tickHit ? tickHit : auraEffect->GetSpellInfo())->GetSchoolMask();
                tick.Physical = tick.Schools == SPELL_SCHOOL_MASK_NORMAL;
                out.push_back(tick);
            }
    }

    bool CarriesHostilePeriodicAura(Unit const* member, Unit const* caster, uint32 spellId)
    {
        Aura const* const aura = member->GetAura(spellId, caster->GetGUID());
        if (!aura)
            return false;
        for (AuraEffect const* const auraEffect : aura->GetAuraEffects())
        {
            if (!auraEffect)
                continue;
            switch (auraEffect->GetAuraType())
            {
                case SPELL_AURA_PERIODIC_DAMAGE:
                case SPELL_AURA_PERIODIC_DAMAGE_PERCENT:
                case SPELL_AURA_PERIODIC_LEECH:
                    return true;
                case SPELL_AURA_PERIODIC_TRIGGER_SPELL:
                case SPELL_AURA_PERIODIC_DUMMY:
                    if (PeriodicTickHit(auraEffect))
                        return true;
                    break;
                default:
                    break;
            }
        }
        return false;
    }
} // namespace BotRotationDetail

namespace
{

    /// The damaging/silence filter and the PredictedCast of one boss cast, shared by the `bot_boss_event_cast`
    /// rows and the script's own timeline. Harmful and damaging: a hit-damage effect or a periodic damage aura (a
    /// ground area such as Rain of Fire included) on a spell that is not positive. Buffs (positive spells) and pure
    /// auras are skipped. A learned per-cast damage on a player is damaging whatever SpellInfo's positivity says: a
    /// dummy with no target (Echoing Maul 1242860) reads as positive, and its script casts the damage spell credited
    /// to it. \a castInfo is the spell the creature casts (its cast time, its silence check); \a hitInfo the spell
    /// whose hit deals the damage (the filter, the learned key and the prediction's spell: the timeline fills the
    /// targets from it), \a castInfo itself unless the script names a damage spell its dummy leads to. \a target is a
    /// PredictTarget (-2: none, no prediction). Returns true when a prediction was added.
    bool AppendBossCast(Creature* creature, SpellInfo const* castInfo, SpellInfo const* hitInfo, int32 target, uint32 eventId,
        char const* source, uint32 startMs, uint32 horizonMs, std::vector<PredictedCast>& out, uint32 targets = 1)
    {
        bool damages = false;
        for (SpellEffectInfo const& effect : hitInfo->GetEffects())
            damages = damages || IsHitDamageEffect(effect)
                || (effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE
                    || effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE_PERCENT || effect.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH));
        // An aura on the caster itself reads as positive; the spell its ticks cast decides.
        bool tickDamages = false;
        for (SpellEffectInfo const& effect : hitInfo->GetEffects())
            if (SpellInfo const* const tick = PeriodicTriggerHit(effect))
                tickDamages = tickDamages || !tick->IsPositive();
        if (!(LearnedCastTotal(creature, hitInfo->Id) > 0.0f || tickDamages || (damages && !hitInfo->IsPositive())))
            return false;
        if (creature->IsSilenced(castInfo->GetSchoolMask()) && castInfo->PreventionType & SPELL_PREVENTION_TYPE_SILENCE)
            return false;
        if (target == -2)
            return false;

        PredictedCast cast;
        cast.EventId = eventId;
        cast.Target = target;
        cast.Targets = targets;
        cast.Info = hitInfo;
        cast.Source = source;
        cast.DueMs = startMs;
        cast.LandMs = cast.DueMs + castInfo->CalcCastTime();
        if (cast.LandMs > horizonMs)
            return false;
        out.push_back(cast);
        return true;
    }

    /// The casts a script AI declares through ScriptedCastTimeline (an energy-gated rotation, a
    /// private TaskScheduler): each one's due time is relative to now. They run one at a time like the events of
    /// CollectBossEventCasts (a cast with a cast time holds the next; \a freeAtMs is the end of the casts before). A
    /// cast HeldByCasts counts ticks that stop while the creature casts, so the cast in progress (\a busyMs) and each
    /// of \a eventCasts (the boss_event predictions of the same creature) starting before it push it back by their
    /// cast time instead. A cast DuringCasts starts at its due time and holds nothing.
    void CollectScriptTimelineCasts(Creature* creature, ScriptedCastTimeline const& timeline, uint32 busyMs, uint32 horizonMs,
        std::vector<PredictedCast> const& eventCasts, std::vector<PredictedCast>& out)
    {
        std::vector<ScriptedCastTimeline::UpcomingCast> upcoming;
        timeline.GetUpcomingCasts(upcoming);
        std::sort(upcoming.begin(), upcoming.end(), [](auto const& a, auto const& b) { return a.Due < b.Due; });
        Difficulty const difficulty = creature->GetMap()->GetDifficultyID();
        // The event casts' (start, cast time), in start order; their LandMs - DueMs is the cast time.
        std::vector<std::pair<uint32, uint32>> holds;
        for (PredictedCast const& held : eventCasts)
            holds.emplace_back(held.DueMs, held.LandMs - held.DueMs);
        std::sort(holds.begin(), holds.end());
        uint32 freeAtMs = busyMs;
        for (ScriptedCastTimeline::UpcomingCast const& next : upcoming)
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(next.SpellId, difficulty);
            if (!info)
                continue;
            SpellInfo const* const hitInfo = next.HitSpellId ? sSpellMgr->GetSpellInfo(next.HitSpellId, difficulty) : info;
            if (!hitInfo)
                continue;
            uint32 startMs = uint32(next.Due.count());
            if (next.HeldByCasts)
            {
                startMs += busyMs;
                for (auto const& [heldStart, heldCast] : holds)
                    if (heldStart < startMs)
                        startMs += heldCast;
            }
            if (!next.DuringCasts)
            {
                startMs = std::max<uint32>(startMs, freeAtMs);
                freeAtMs = std::max<uint32>(freeAtMs, startMs + info->CalcCastTime());
            }
            int32 target = -2;
            switch (next.Kind)
            {
                case ScriptedCastTimeline::Target::Victim: target = PT_VICTIM; break;
                case ScriptedCastTimeline::Target::Random: target = PT_RANDOM; break;
                case ScriptedCastTimeline::Target::Aoe:
                case ScriptedCastTimeline::Target::Self: target = PT_AREA; break;
            }
            if (!next.Unit.IsEmpty())
                target = PT_CAST_BAR;
            for (uint32 hit = 0; hit < next.Hits; ++hit)
            {
                if (!AppendBossCast(creature, info, hitInfo, target, 0, "script_timeline",
                    startMs + uint32((next.FirstHit + next.HitInterval * hit).count()), horizonMs, out, next.Targets))
                    break;
                out.back().Unit = next.Unit;
                out.back().DamageShare = next.DamageShare;
            }
        }
    }
}

namespace BotRotationDetail
{
    /// The creatures that hold \a unit on their threat list and declare their casts (ScriptedCastTimeline), added
    /// beside its attackers: a stationary caster (Fractured Shivercore: no combat movement) is no attacker of anyone
    /// between its casts, yet its next cast is known.
    void AddTimelineCasters(Unit const* unit, Map const* map, std::vector<Unit*>& enemies)
    {
        for (auto const& entry : unit->GetThreatManager().GetThreatenedByMeList())
        {
            Creature* const owner = entry.second->GetOwner();
            if (owner && owner->IsAlive() && owner->GetMap() == map && owner->AI()
                && dynamic_cast<ScriptedCastTimeline const*>(owner->AI())
                && std::find(enemies.begin(), enemies.end(), owner) == enemies.end())
                enemies.push_back(owner);
        }
    }
} // namespace BotRotationDetail

namespace
{

    /// The casts a BossAI/WorldBossAI script's EventMap will start within \a horizonMs: each
    /// pending phase-active event of the creature's ScriptName with rows in `bot_boss_event_cast`, one
    /// prediction per cast call (the table's `site`). The alternative spells of one call (a member variable
    /// the script reassigns, a ternary, a difficulty pick) are cast one at a time, so one of them is kept: the
    /// one this creature cast most recently, else the lowest spell id. Only the kept spell holds the boss:
    /// `BossAI::UpdateAI` runs nothing while the boss is casting, so an event waits for the cast in progress
    /// (\a busyMs) and for the kept casts of the events due before it. The target kind maps through
    /// BossCastTarget. A spell with a learned per-cast damage on a player is predicted; else a positive spell
    /// or one with no hit-damage effect or periodic damage aura (a buff, a pure aura) is skipped. The learned
    /// damage covers a dummy spell whose script casts the damage as a second spell credited to it, which
    /// SpellInfo reads as positive (Echoing Maul 1242860).
    void CollectBossEventCasts(Creature* creature, EventMap const& events, uint32 busyMs, uint32 horizonMs,
        std::vector<PredictedCast>& out)
    {
        std::string const scriptName = creature->GetScriptName();
        if (scriptName.empty())
            return;
        // The events run one at a time in due order: a cast with a cast time holds the next one until it ends
        // (`BossAI::UpdateAI` returns while the boss is casting), so each event starts at the later of its own
        // due time and the end of the casts before it.
        uint32 freeAtMs = busyMs;
        ScriptedCastTimeline const* const declared = dynamic_cast<ScriptedCastTimeline const*>(creature->AI());
        for (EventMap::PendingEvent const& pending : events.GetPendingEvents())
        {
            if (!events.IsPhaseActive(pending.Phase))
                continue;
            auto const* const casts = sBotHealPredict->BossEventCasts(scriptName, pending.Id);
            if (!casts)
                continue;
            uint32 const startMs = std::max<uint32>(uint32(pending.Due.count()), freeAtMs);
            // One alternative per cast call (site): the one the script declares, else the one this creature cast last, else the lowest spell id.
            uint32 const chosen = declared ? declared->GetEventSpell(pending.Id) : 0;
            struct Kept
            {
                BotHealPredict::BossCast const* Cast = nullptr;
                uint32 LastCastMs = 0;          // 0: not cast by this creature
            };
            std::vector<Kept> kept;
            for (BotHealPredict::BossCast const& boss : *casts)
            {
                uint32 const last = chosen && boss.SpellId == chosen ? std::numeric_limits<uint32>::max() : sBotHealPredict->LastCastMs(creature, boss.SpellId);
                auto const site = std::find_if(kept.begin(), kept.end(), [&boss](Kept const& k) { return k.Cast->Site == boss.Site; });
                if (site == kept.end())
                    kept.push_back({ &boss, last });
                else if (last > site->LastCastMs || (last == site->LastCastMs && boss.SpellId < site->Cast->SpellId))
                    *site = { &boss, last };
            }
            for (Kept const& keep : kept)
            {
                BotHealPredict::BossCast const& boss = *keep.Cast;
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(boss.SpellId, creature->GetMap()->GetDifficultyID());
                if (!info)
                    continue;
                freeAtMs = std::max<uint32>(freeAtMs, startMs + info->CalcCastTime());
                AppendBossCast(creature, info, info, BossCastTarget(creature, boss.SpellId, boss.Target), pending.Id,
                    "boss_event", startMs, horizonMs, out);
            }
        }
    }
}

namespace BotRotationDetail
{
    /// The casts \a enemy's SmartAI timers will start within \a horizonMs (to the hit).
    /// SMART_EVENT_UPDATE_IC: the event's own timer (it only counts down while engaged); a due
    /// timer on a caster that is casting lands after the current cast and after the casts of the
    /// events due before it, unless the action interrupts it (SMARTCAST_INTERRUPT_PREVIOUS;
    /// `SmartScript::UpdateTimer` re-queues it otherwise), and after a school lockout on its spell.
    /// SMART_EVENT_HEALTH_PCT: the timer, or the time the caster's health drain (its own 5 s
    /// window) takes to reach the event's band, whichever is later. A stunned, silenced or pacified
    /// caster is skipped. Only SMART_ACTION_CAST events count.
    void CollectPredictedCasts(Unit* enemy, uint32 horizonMs, std::vector<PredictedCast>& out, bool stunnedToo)
    {
        Creature* const creature = enemy->ToCreature();
        if (!creature || !creature->IsEngaged() || creature->IsInEvadeMode())
            return;
        if ((creature->HasUnitState(UNIT_STATE_STUNNED) && !stunnedToo) || creature->HasUnitFlag(UNIT_FLAG_PACIFIED))
            return;
        // The charges of its summons that the party's plan has given their takers.
        for (BotHazard::ChargeHit const& hit : BotHazard::ChargeHitsFrom(creature->GetGUID()))
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(hit.SpellId, creature->GetMap()->GetDifficultyID()))
            {
                PredictedCast charge;
                charge.Target = PT_CAST_BAR;
                charge.Unit = hit.Member;
                charge.Info = info;
                charge.Source = "charge";
                charge.DueMs = charge.LandMs = uint32(std::max<int64>(hit.LandsAtMs - GameTime::GetGameTimeMS(), 0));
                if (charge.LandMs <= horizonMs)
                    out.push_back(charge);
            }
        // The caster's own cast in progress: a due timer waits for it.
        uint32 busyMs = 0;
        for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            if (Spell* const current = creature->GetCurrentSpell(type))
                if (current->getState() == SPELL_STATE_PREPARING || current->getState() == SPELL_STATE_CHANNELING)
                    busyMs = std::max<uint32>(busyMs, uint32(std::max<int32>(0, current->GetTimer())));

        CreatureAI* const creatureAI = creature->AI();
        // A script that declares its upcoming casts (ScriptedCastTimeline), beside the boss_event rows;
        // the boss_event casts come first, so a timeline count the casts hold is pushed back by them.
        std::vector<PredictedCast> eventCasts;
        bool boss = false;
        if (BossAI* const bossAI = dynamic_cast<BossAI*>(creatureAI))
        {
            CollectBossEventCasts(creature, bossAI->GetBossEvents(), busyMs, horizonMs, eventCasts);
            boss = true;
        }
        else if (WorldBossAI* const worldBossAI = dynamic_cast<WorldBossAI*>(creatureAI))
        {
            CollectBossEventCasts(creature, worldBossAI->GetBossEvents(), busyMs, horizonMs, eventCasts);
            boss = true;
        }
        ScriptedCastTimeline const* const timeline = dynamic_cast<ScriptedCastTimeline const*>(creatureAI);
        if (timeline)
            CollectScriptTimelineCasts(creature, *timeline, busyMs, horizonMs, eventCasts, out);
        out.insert(out.end(), eventCasts.begin(), eventCasts.end());
        if (boss || timeline)
            return;
        SmartAI* const ai = dynamic_cast<SmartAI*>(creatureAI);
        if (!ai)
            return;
        SmartScript* const script = ai->GetScript();

        std::vector<PredictedCast> timed;
        for (SmartScriptHolder const& e : script->GetEvents())
        {
            if (e.GetActionType() != SMART_ACTION_CAST || !e.action.cast.spell)
                continue;
            if (!script->IsEventPhaseActive(e.event.event_phase_mask))
                continue;
            if ((e.event.event_flags & SMART_EVENT_FLAG_NOT_REPEATABLE) && e.runOnce)
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(e.action.cast.spell, creature->GetMap()->GetDifficultyID());
            if (!info)
                continue;
            // A silenced caster casts nothing of the silenced schools.
            if (creature->IsSilenced(info->GetSchoolMask()) && info->PreventionType & SPELL_PREVENTION_TYPE_SILENCE)
                continue;

            PredictedCast cast;
            cast.EventId = e.event_id;
            cast.Info = info;
            switch (e.GetTargetType())
            {
                case SMART_TARGET_VICTIM:
                    cast.Target = PT_VICTIM;
                    break;
                case SMART_TARGET_HOSTILE_RANDOM:
                    cast.Target = PT_RANDOM;
                    cast.MaxDist = float(e.target.hostilRandom.maxDist);
                    break;
                case SMART_TARGET_HOSTILE_RANDOM_NOT_TOP:
                    cast.Target = PT_RANDOM_NOT_TOP;
                    cast.MaxDist = float(e.target.hostilRandom.maxDist);
                    break;
                default:
                    cast.Target = PT_AREA;
                    break;
            }
            if (float const* const drawnYd = sBotHealPredict->DrawsOther(info->Id))
            {
                cast.Target = PT_RANDOM_NOT_TOP;
                cast.MaxDist = *drawnYd;
            }
            cast.BandPct = e.event.minMaxRepeat.max;
            cast.Chance = e.event.event_chance && e.event.event_chance < 100 ? e.event.event_chance : 100;
            if (e.GetEventType() == SMART_EVENT_UPDATE_IC)
            {
                cast.Source = "update_ic";
                cast.DueMs = e.timer;
            }
            else if (e.GetEventType() == SMART_EVENT_HEALTH_PCT)
            {
                cast.Source = "health_pct";
                float const hpPct = creature->GetHealthPct();
                cast.HpPct = hpPct;
                uint32 const minPct = e.event.minMaxRepeat.min;
                uint32 const maxPct = e.event.minMaxRepeat.max;
                // `SmartScript::ProcessEvent` reads the health as a truncated integer percent.
                if (uint32(hpPct) < minPct)
                    continue;
                uint32 toBandMs = 0;
                if (uint32(hpPct) > maxPct)
                {
                    BotHealPredict::Window const window = sBotHealPredict->Read(creature);
                    if (!window.Damage || !window.CoveredMs)
                        continue;
                    float const drain = float(window.Damage) * 100.0f / float(std::max<uint64>(1, creature->GetMaxHealth()))
                        / std::max(1.0f, float(window.CoveredMs) / 1000.0f);
                    cast.DrainPctPerSec = drain;
                    if (drain <= 0.0f)
                        continue;
                    toBandMs = uint32((hpPct - float(maxPct + 1)) / drain * 1000.0f);
                }
                cast.DueMs = std::max(e.timer, toBandMs);
            }
            else
                continue;

            cast.InterruptsPrevious = (e.action.cast.castFlags & SMARTCAST_INTERRUPT_PREVIOUS) != 0;
            // An interrupt's school lockout fails the cast until it ends; `SmartScript::ProcessAction` then retries the
            // event when the lockout ends.
            if ((info->PreventionType & SPELL_PREVENTION_TYPE_SILENCE) && !info->HasAttribute(SPELL_ATTR9_IGNORE_SCHOOL_LOCKOUT))
            {
                int64 const lockoutMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                    creature->GetSpellHistory()->GetRemainingSchoolLockout(info->GetSchoolMask())).count();
                if (lockoutMs > 0)
                    cast.DueMs = std::max(cast.DueMs, uint32(lockoutMs));
            }
            timed.push_back(cast);
        }

        // `SmartScript::UpdateTimer` holds a due cast event while the caster is casting (unless the action interrupts
        // the cast), so the events run one at a time in due order: each starts at the later of its own timer and the end
        // of the cast in progress and of the casts due before it.
        std::stable_sort(timed.begin(), timed.end(), [](PredictedCast const& a, PredictedCast const& b) { return a.DueMs < b.DueMs; });
        uint32 freeAtMs = busyMs;
        for (PredictedCast& cast : timed)
        {
            if (!cast.InterruptsPrevious)
                cast.DueMs = std::max(cast.DueMs, freeAtMs);
            uint32 const castMs = uint32(std::max<int32>(0, cast.Info->CalcCastTime()));
            if (castMs)
                freeAtMs = std::max(freeAtMs, cast.DueMs + castMs);
            cast.LandMs = cast.DueMs + castMs;
            if (cast.LandMs > horizonMs)
                continue;
            out.push_back(cast);
        }
    }
} // namespace BotRotationDetail

namespace
{

    /// One entry's damage on one member, the share landing within \a windowMs of a list that is \a ageMs old.
    /// \a periodic = 0: the direct hit alone, when it lands in the window.
    float TimelineDamageWithin(BotTimeline::Entry const& entry, BotTimeline::Target const& target, uint32 ageMs, uint32 windowMs, bool periodic)
    {
        auto const shift = [ageMs](uint32 value) { return value > ageMs ? value - ageMs : 0u; };
        if (!entry.SpellId)
        {
            if (!entry.InRange)
                return 0.0f;
            uint32 const next = shift(entry.DueMs);
            windowMs = entry.SwingWindowMs(ageMs, windowMs);
            if (next > windowMs)
                return 0.0f;
            uint32 const swings = 1 + (windowMs - next) / std::max<uint32>(1, entry.IntervalMs);
            return float(swings) * target.SwingMean(next + ageMs, entry.IntervalMs, float(swings));
        }
        if (!periodic)
            return shift(target.ImpactMs) <= windowMs ? target.HitDamage : 0.0f;
        if (target.Hits < 1.5f)
            return shift(target.ImpactMs) <= windowMs ? target.Total : 0.0f;
        uint32 const hits = target.HitCount();
        uint32 const interval = target.HitIntervalMs();
        uint32 const first = shift(target.TickStartMs);
        if (first > windowMs)
            return 0.0f;
        uint32 const within = interval ? std::min<uint32>(hits, 1 + (windowMs - first) / interval) : hits;
        float damage = 0.0f;
        for (uint32 k = 0; k < within; ++k)
            damage += target.HitAt(k);
        return damage;
    }
}

float BotRotationMgr::IncomingCastPct(Player const* bot, Unit* member, uint32 horizonMs, std::vector<HealProjection::Cast>* out,
    uint32 sumWithinMs) const
{
    if (!member || !member->IsAlive())
        return 0.0f;
    if (!sBotTimeline->IsEnabled() || !member->IsPlayer())
        return IncomingCastPctLegacy(bot, member, horizonMs, out, sumWithinMs);

    // Every reader of a refresh period reads the party's one list.
    BotTimeline::ListPtr const list = AcquireTimeline(member);
    if (!list)
        return IncomingCastPctLegacy(bot, member, horizonMs, out, sumWithinMs);
    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    bool const predict = sBotHealPredict->IsIncomingEnabled();
    bool const periodic = sBotTimeline->PeriodicCounting();
    uint32 const age = GameTime::GetGameTimeMS() - list->BuiltMs;
    Group const* const group = member->ToPlayer()->GetGroup();
    bool const logPredictions = bot && predict && sBotConfig->Rotation.Debug;

    float total = 0.0f;
    for (BotTimeline::Entry const& entry : list->Entries)
    {
        if (!entry.SpellId)
            continue;
        bool const castBar = IsCastBarSource(entry);
        if (!castBar)
        {
            if (!predict)
                continue;
            if (logPredictions)
                if (Unit* const caster = ObjectAccessor::GetUnit(*member, entry.Caster))
                    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.SpellId, caster->GetMap()->GetDifficultyID()))
                        LogPredictedCast(bot, caster, info->Id, entry.Source, entry.EventId, entry.TargetKind,
                            entry.DueMs > age ? entry.DueMs - age : 0, entry.LandMs > age ? entry.LandMs - age : 0, entry.HpPct, entry.BandPct,
                            entry.DrainPctPerSec, group, entry.MaxDist);
        }
        BotTimeline::Target const* target = nullptr;
        for (BotTimeline::Target const& candidate : entry.Targets)
            if (candidate.Member == member->GetGUID())
                target = &candidate;
        // A channel's ticks already on the member as its aura are the periodic term's.
        if (!target || target->OnAura)
            continue;
        uint32 const hitMs = target->ImpactMs > age ? target->ImpactMs - age : 0;
        uint32 const sumMs = std::min(sumWithinMs, horizonMs);
        float const listDamage = TimelineDamageWithin(entry, *target, age, horizonMs, periodic);
        // A direct hit is listed while it lands within the horizon.
        if (!periodic && hitMs > horizonMs)
            continue;
        if (periodic && listDamage <= 0.0f && hitMs > horizonMs)
            continue;
        if (castBar && listDamage <= 0.0f)
            continue;
        float const sumDamage = TimelineDamageWithin(entry, *target, age, sumMs, periodic);
        total += sumDamage * 100.0f / maxHealth;
        if (out)
        {
            HealProjection::Cast cast;
            cast.SpellId = entry.SpellId;
            cast.Caster = entry.CasterName;
            cast.Pct = listDamage * 100.0f / maxHealth;
            cast.InSeconds = float(castBar ? (entry.LandMs > age ? entry.LandMs - age : 0) : (entry.DueMs > age ? entry.DueMs - age : 0)) / 1000.0f;
            cast.LandsInSeconds = float(hitMs) / 1000.0f;
            cast.Source = castBar ? nullptr : entry.Source;
            cast.SplitOver = target->SplitOver;
            cast.Learned = target->Learned;
            cast.Halved = target->Halved;
            out->push_back(std::move(cast));
        }
    }
    return total;
}

float BotRotationMgr::SureCastPct(Unit* member, uint32 horizonMs) const
{
    if (!member || !member->IsAlive() || !member->IsPlayer() || !sBotTimeline->IsEnabled())
        return 0.0f;
    BotTimeline::ListPtr const list = AcquireTimeline(member);
    if (!list)
        return 0.0f;
    uint32 const age = GameTime::GetGameTimeMS() - list->BuiltMs;
    bool const periodic = sBotTimeline->PeriodicCounting();
    bool const predict = sBotHealPredict->IsIncomingEnabled();
    float total = 0.0f;
    for (BotTimeline::Entry const& entry : list->Entries)
    {
        if (!entry.SpellId || (!entry.Boss && !entry.Burns()) || entry.Interruptible || entry.Chance < 100 || (!predict && !IsCastBarSource(entry)))
            continue;
        for (BotTimeline::Target const& target : entry.Targets)
        {
            if (target.Member != member->GetGUID())
                continue;
            if (!target.OnAura && !target.LeaveMs && target.SplitOver <= 1 && target.Share >= 1.0f)
                total += TimelineDamageWithin(entry, target, age, horizonMs, periodic);
            break;
        }
    }
    return total * 100.0f / float(std::max<uint64>(1, member->GetMaxHealth()));
}

float BotRotationMgr::IncomingCastPctLegacy(Player const* bot, Unit* member, uint32 horizonMs, std::vector<HealProjection::Cast>* out,
    uint32 sumWithinMs) const
{
    if (!member || !member->IsAlive())
        return 0.0f;
    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    bool const predict = sBotHealPredict->IsIncomingEnabled();

    // The enemy set: every party member's attackers (the member's own when it has no party).
    std::vector<Unit*> enemies;
    auto const addAttackers = [&](Unit const* unit)
    {
        for (Unit* attacker : unit->getAttackers())
            if (attacker && attacker->IsAlive() && attacker->GetMap() == member->GetMap()
                && std::find(enemies.begin(), enemies.end(), attacker) == enemies.end())
                enemies.push_back(attacker);
        AddTimelineCasters(unit, member->GetMap(), enemies);
    };
    Player const* const memberPlayer = member->ToPlayer();
    Group const* const group = memberPlayer ? memberPlayer->GetGroup() : (bot ? bot->GetGroup() : nullptr);
    if (group)
    {
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const partyMember = reference.GetSource())
                if (partyMember->GetMap() == member->GetMap())
                    addAttackers(partyMember);
    }
    else
        addAttackers(member);

    // An interruptible cast is expected at half its damage while a party bot has an
    // interrupt ready. Asked at most once per call.
    int8 interruptReady = -1;
    auto const partyInterruptReady = [&]() -> bool
    {
        if (interruptReady < 0)
        {
            interruptReady = 0;
            if (group)
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const partyMember = reference.GetSource();
                    if (partyMember && partyMember->IsAlive() && partyMember->GetMap() == member->GetMap()
                        && sBotMgr->IsBotLoggedIn(partyMember->GetGUID()) && InterruptKickReady(partyMember))
                    {
                        interruptReady = 1;
                        break;
                    }
                }
        }
        return interruptReady == 1;
    };
    auto const halve = [&](Unit* caster, SpellInfo const* info, Spell const* cast = nullptr) -> bool
    {
        return predict && !CastGoesUnkicked(caster, cast) && (cast || !ComingCastUnheld(caster, info->Id)) && info->CalcCastTime() > 0 && info->CanBeInterrupted(member, caster) && partyInterruptReady();
    };

    float total = 0.0f;
    for (Unit* enemy : enemies)
    {
        // (a) A cast in progress that lands on the member within the horizon.
        for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = enemy->GetCurrentSpell(type);
            if (!spell)
                continue;
            SpellState const state = spell->getState();
            if (state != SPELL_STATE_PREPARING && state != SPELL_STATE_CHANNELING)
                continue;
            int32 const remainingMs = std::max<int32>(0, spell->GetTimer());
            SpellInfo const* const info = spell->GetSpellInfo();
            WorldLocation const* const dest = spell->m_targets.HasDst() ? spell->m_targets.GetDstPos() : nullptr;
            // A channel's timer is the channel's time left once it channels, else the cast time left (the channel follows).
            bool const channeling = type == CURRENT_CHANNELED_SPELL && state == SPELL_STATE_CHANNELING;
            // The hit on the member is the cast's end plus the missile's flight to it.
            uint32 const hitMs = uint32(remainingMs) + SpellHitDelayMs(enemy, info, member, dest);
            uint32 splitOver = 1, damageSplit = 1;
            float share = IncomingShare(enemy, info, member, group, spell->m_targets.GetUnitTargetGUID(), dest, -1, 0.0f, splitOver, damageSplit);
            if (share <= 0.0f)
                continue;
            bool learned = false;
            float hit = hitMs <= horizonMs ? EstimateHitDamage(enemy, info, member, spell, learned, uint32(remainingMs), false, damageSplit) : 0.0f;
            share = BotHealProjectMath::StruckShare(share, CastGoesUnkicked(enemy, spell), hit / maxHealth);
            hit *= share;
            // The periodic ticks of the spell (a damage aura, a periodic trigger of a hit) from the cast's end, or from now on a
            // channel in progress whose ticks are not the member's aura yet (an aura on it is the periodic term's).
            float ticksWithin = 0.0f, ticksSummed = 0.0f;
            if (!channeling || !CarriesHostilePeriodicAura(member, enemy, info->Id))
            {
                int32 const durationMs = channeling ? remainingMs : info->GetDuration();
                uint32 const startMs = channeling ? 0u : uint32(remainingMs);
                for (SpellEffectInfo const& effect : info->GetEffects())
                {
                    SpellInfo const* const tickHit = PeriodicTriggerHit(effect);
                    bool const periodicDamage = effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE
                        || effect.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH);
                    if ((!tickHit && !periodicDamage) || durationMs <= 0)
                        continue;
                    uint32 const period = effect.ApplyAuraPeriod ? effect.ApplyAuraPeriod : 1000;
                    bool tickLearned = false;
                    float const unreduced = tickHit ? UnreducedHitDamage(enemy, tickHit, member, nullptr, tickLearned)
                        : DamageTakenBy(member, enemy, info, effect, float(enemy->SpellDamageBonusDone(member, info,
                            int32(spell->CalculateDamage(effect, member)), DOT, effect, 1, spell)) * enemy->GetDamageMultiplierForTarget(member), DOT);
                    BotTakenCurve const taken = BotTakenDamage::CurveOf(member, enemy, tickHit ? BotTakenDamage::KindOf(tickHit, SPELL_DIRECT_DAMAGE)
                        : BotTakenDamage::KindOf(info, DOT));
                    for (uint32 at = startMs + period; at <= startMs + uint32(durationMs) && at <= horizonMs; at += period)
                    {
                        float const tick = unreduced * taken.At(at);
                        ticksWithin += tick * share;
                        if (at <= sumWithinMs)
                            ticksSummed += tick * share;
                    }
                }
            }
            bool const halved = halve(enemy, info, spell);
            float const halfFactor = halved ? 0.5f : 1.0f;
            float const damage = (hit + ticksWithin) * halfFactor;
            if (damage <= 0.0f)
                continue;

            float const pct = damage * 100.0f / maxHealth;
            total += ((hitMs <= sumWithinMs ? hit : 0.0f) + ticksSummed) * halfFactor * 100.0f / maxHealth;
            if (out)
            {
                HealProjection::Cast cast;
                cast.SpellId = info->Id;
                cast.Caster = enemy->GetName();
                cast.Pct = pct;
                cast.InSeconds = float(remainingMs) / 1000.0f;
                cast.LandsInSeconds = float(hitMs) / 1000.0f;
                cast.Learned = learned;
                cast.Halved = halved;
                out->push_back(std::move(cast));
            }
        }

        // (c) The casts the enemy's SmartAI timers will start, landing within the horizon.
        if (!predict)
            continue;
        std::vector<PredictedCast> predicted;
        CollectPredictedCasts(enemy, horizonMs, predicted);
        for (PredictedCast const& p : predicted)
        {
            uint32 splitOver = 1, damageSplit = 1;
            float share = IncomingShare(enemy, p.Info, member, group, ObjectGuid::Empty, nullptr, p.Target, p.MaxDist, splitOver, damageSplit, p.Targets);
            if (ComingCastUnheld(enemy, p.Info->Id))
                share = ShareWithJumps(enemy, p.Info, member, group, p.Target, share);
            if (bot && sBotConfig->Rotation.Debug)
                LogPredictedCast(bot, enemy, p.Info->Id, p.Source, p.EventId, p.Target, p.DueMs, p.LandMs,
                    p.HpPct, p.BandPct, p.DrainPctPerSec, group, p.MaxDist);
            if (share <= 0.0f)
                continue;
            bool learned = false;
            float damage = EstimateHitDamage(enemy, p.Info, member, nullptr, learned, p.LandMs, false, damageSplit) * share;
            if (p.Chance < 100)
                damage *= float(p.Chance) / 100.0f;
            bool const halved = halve(enemy, p.Info);
            if (halved)
                damage *= 0.5f;
            float const pct = damage * 100.0f / maxHealth;
            uint32 const hitMs = p.LandMs + SpellHitDelayMs(enemy, p.Info, member, nullptr);
            if (hitMs > horizonMs)
                continue;
            if (hitMs <= sumWithinMs)
                total += pct;
            if (out)
            {
                HealProjection::Cast cast;
                cast.SpellId = p.Info->Id;
                cast.Caster = enemy->GetName();
                cast.Pct = pct;
                cast.InSeconds = float(p.DueMs) / 1000.0f;
                cast.LandsInSeconds = float(hitMs) / 1000.0f;
                cast.Source = p.Source;
                cast.SplitOver = splitOver;
                cast.Learned = learned;
                cast.Halved = halved;
                out->push_back(std::move(cast));
            }
        }
    }
    return total;
}

void BotRotationMgr::LogPredictedCast(Player const* bot, Unit* caster, uint32 spellId, char const* source, uint32 eventId,
    int32 smartTarget, uint32 dueMs, uint32 landMs, float hpPct, uint32 bandPct, float drainPctPerSec, Group const* group,
    float maxDist) const
{
    // One line per prediction: the caster, its event and the second the cast is due.
    uint32 const nowMs = GameTime::GetGameTimeMS();
    uint64 const key = (uint64(caster->GetGUID().GetCounter()) << 24) ^ (uint64(eventId) << 16) ^ uint64((nowMs + dueMs) / 1000)
        ^ (uint64(spellId) << 40);
    {
        std::lock_guard<std::mutex> lock(_predictLogMutex);
        auto& logged = _predictLogged[bot->GetGUID()];
        // Forget the predictions older than a minute.
        if (logged.size() > 64)
            std::erase_if(logged, [nowMs](auto const& entry) { return nowMs - entry.second > 60000; });
        if (!logged.emplace(key, nowMs).second)
            return;
    }

    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, caster->GetMap()->GetDifficultyID());
    std::string victims;
    uint32 count = 0;
    uint32 hitMs = 0;   // the first victim's hit when the missile's flight puts it after the cast's end
    float const maxHealthScale = 100.0f;
    if (group && info)
    {
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const partyMember = reference.GetSource();
            if (!partyMember || !partyMember->IsAlive() || partyMember->GetMap() != caster->GetMap())
                continue;
            uint32 splitOver = 1, damageSplit = 1;
            float const share = IncomingShare(caster, info, partyMember, group, ObjectGuid::Empty, nullptr, smartTarget, maxDist, splitOver, damageSplit);
            if (share <= 0.0f)
                continue;
            bool learned = false;
            float const damage = EstimateHitDamage(caster, info, partyMember, nullptr, learned, landMs, false, damageSplit) * share;
            // The absolute amounts behind the percentage: the learned store's average (before the member's passing
            // reductions) and hit count, and the SpellInfo estimate (the store skipped), both before the victim share.
            float average = 0.0f;
            uint32 hits = 0;
            bool const seen = caster->IsCreature() && sBotHealPredict->Learned(caster->GetEntry(), spellId,
                uint8(caster->GetMap()->GetDifficultyID()), ChallengeModeRun::GetDamageFactor(caster), average, hits);
            bool unused = false;
            float const estimate = EstimateHitDamage(caster, info, partyMember, nullptr, unused, landMs, true, damageSplit);
            victims += Trinity::StringFormat("{}'{}' {:.1f}%{} [damage {:.0f}; store {}; SpellInfo estimate {:.0f}]",
                victims.empty() ? "" : ", ", partyMember->GetName(),
                damage * maxHealthScale / float(std::max<uint64>(1, partyMember->GetMaxHealth())), learned ? " learned" : "",
                damage, seen ? Trinity::StringFormat("avg {:.0f} over {} hits", average, hits) : std::string("empty"), estimate * share);
            uint32 const delayMs = SpellHitDelayMs(caster, info, partyMember, nullptr);
            if (delayMs)
            {
                victims += Trinity::StringFormat(" [hit_ms {}; distance {:.1f}]", landMs + delayMs, caster->GetDistance(partyMember));
                if (!hitMs)
                    hitMs = landMs + delayMs;
            }
            ++count;
        }
    }
    char const* const how = smartTarget == PT_VICTIM ? "victim"
        : smartTarget == PT_RANDOM ? "random hostile"
        : smartTarget == PT_RANDOM_NOT_TOP ? "random hostile not top"
        : "area";
    BotEvent ev("Combat", "heal", "enemy_timer");
    ev.Bot(bot).Str("caster", caster->GetName()).UInt("entry", caster->GetEntry()).Str("source", source).UInt("event", eventId)
        .UInt("spell", spellId).UInt("cast_ms", dueMs).UInt("land_ms", landMs).Str("target_kind", how).UInt("game_ms", GameTime::GetGameTimeMS());
    if (hitMs)
        ev.UInt("hit_ms", hitMs);
    if (std::string_view(source) == "health_pct")
        ev.Real("health_pct", hpPct).UInt("band_pct", bandPct).Real("drain_pct_per_sec", drainPctPerSec);
    if (count > 1 && (smartTarget == PT_RANDOM || smartTarget == PT_RANDOM_NOT_TOP))
        ev.UInt("split_over", count);
    ev.UInt("victim_count", count).Str("victims", victims.empty() ? std::string("nobody in the party") : victims).Emit();
}

namespace
{
    /// The share of \a member's Stagger ticks left after its next Purifying Brew, and when it purifies: a Brewmaster spends a
    /// charge on its pool as soon as one is back (`268_brewmaster.dsl`), so the brew lands at its global cooldown's end or
    /// when its next charge recovers, whichever is later. The brew clears EFFECT_0 percent of the pool, at least EFFECT_1
    /// percent of its maximum health, shrinking the drain by the same share (`spell_monk_purifying_brew`). 1 without the
    /// spell or a pool; \a purifyAtMs past any look-ahead when the brew is on a cooldown of its own.
    float StaggerLeftAfterPurify(Unit* member, uint32& purifyAtMs)
    {
        purifyAtMs = 0;
        Player* const player = member->ToPlayer();
        if (!player || !player->HasSpell(BotTankTools::DEFER_CLEAR_SPELL))
            return 1.0f;
        SpellInfo const* const brew = sSpellMgr->GetSpellInfo(BotTankTools::DEFER_CLEAR_SPELL, DIFFICULTY_NONE);
        if (!brew || brew->GetEffects().size() < 2 || player->GetSpellHistory()->HasCooldown(brew))
            return 1.0f;
        int64 const pool = BotTankTools::DeferredPool(member);
        if (pool <= 0)
            return 1.0f;
        SpellHistory const* const history = player->GetSpellHistory();
        purifyAtMs = uint32(std::max<int64>({ 0, history->GetRemainingGlobalCooldown(brew).count(),
            history->GetNextChargeRemaining(brew->ChargeCategoryId).count() }));
        return BotHealProjectMath::PurifyLeft(double(pool), brew->GetEffect(EFFECT_0).CalcValue(player),
            brew->GetEffect(EFFECT_1).CalcValue(player), double(member->GetMaxHealth()));
    }

    /// The periodic damage ticks landing on \a member within \a lookAheadMs from the auras already on it: an enemy's
    /// (bleeds, poisons, damage over time, a periodic trigger's hit) into \a hostile (its physical part also into \a hostilePhysical), the member's
    /// own (a Brewmaster's Stagger pool) into \a own, the Stagger ticks after the Purifying Brew it has ready weighted by
    /// the pool it leaves (\a staggerLeft). Each tick is its amount as `AuraEffect::HandlePeriodicDamageAurasTick` computes it
    /// (the caster's bonus done, the member's bonus taken; a percent aura of the member's maximum health), before absorbs.
    /// An enemy aura with no duration (a ground effect's) counts its next tick only.
    void PeriodicDamageWithin(Unit* member, uint32 lookAheadMs, float& hostile, float& hostilePhysical, float& own, float& staggerLeft,
        std::string* detail, float* flatStagger = nullptr)
    {
        hostile = hostilePhysical = own = 0.0f;
        staggerLeft = 1.0f;
        uint32 purifyAtMs = 0;
        bool purifyRead = false;
        std::vector<HostilePeriodicTick> enemyTicks;
        CollectHostilePeriodicTicks(member, lookAheadMs, enemyTicks);
        for (HostilePeriodicTick const& tick : enemyTicks)
        {
            float const tickCount = float(tick.Ticks) + tick.LastShare;
            float damage = tick.LastTick();
            for (uint32 k = 0; k < tick.Ticks; ++k)
                damage += tick.TickAt(k);
            hostile += damage;
            if (tick.Physical)
                hostilePhysical += damage;
            if (detail)
            {
                *detail += Trinity::StringFormat("{}{}", detail->empty() ? "" : "; ", tick.Effect->GetId());
                if (tick.TickSpell != tick.Effect->GetId())
                    *detail += Trinity::StringFormat(">{}", tick.TickSpell);
                *detail += Trinity::StringFormat(" from {} {:.0f}x{:.2f} next {} ms{}", tick.Caster->GetEntry(), damage / std::max(0.01f, tickCount), tickCount,
                    tick.FirstMs, tick.Learned ? " learned" : "");
            }
        }
        // The member's own periodic damage (a Brewmaster's Stagger pool).
        for (AuraType type : { SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_DAMAGE_PERCENT, SPELL_AURA_PERIODIC_LEECH })
            for (AuraEffect const* const auraEffect : member->GetAuraEffectsByType(type))
            {
                Unit* const caster = auraEffect->GetCaster();
                if (auraEffect->GetCasterGUID() != member->GetGUID())
                    continue;
                // The aura's periodic timer counts the time since its last tick: the next one is due a period after it.
                int32 const period = auraEffect->GetPeriod();
                int32 const duration = auraEffect->GetBase()->GetDuration();
                float ticks = float(BotHealProjectMath::PeriodicTicksWithin(period - auraEffect->GetPeriodicTimer(), period, duration,
                    lookAheadMs)) + LastTickShareWithin(auraEffect, lookAheadMs);
                // The Stagger ticks at their amount now, scaled by how such forecasts of the member scored against the ticks
                // that landed (Purifying Brew whenever a charge is back, brew cooldown reduction, Quick Sip, the new hits);
                // until enough are scored, the Purifying Brew it has coming.
                if (auraEffect->GetId() == BotTankTools::DEFER_TICK_SPELL)
                {
                    float scale = 1.0f;
                    if (flatStagger)
                        *flatStagger += float(std::max(0, auraEffect->GetAmountAsInt())) * ticks;
                    if (sBotHealPredict->ForecastScale(member->GetGUID(), BotHealPredict::Scored::Own, scale))
                    {
                        staggerLeft = std::clamp(scale, 0.1f, 1.5f);
                        ticks *= staggerLeft;
                    }
                    else
                    {
                        if (!purifyRead)
                        {
                            staggerLeft = StaggerLeftAfterPurify(member, purifyAtMs);
                            purifyRead = true;
                        }
                        ticks = BotHealProjectMath::PeriodicTicksScaled(period - auraEffect->GetPeriodicTimer(), period, duration, lookAheadMs,
                            purifyAtMs, staggerLeft);
                    }
                }
                if (ticks <= 0.0f)
                    continue;
                float amount = float(std::max(0, auraEffect->GetAmountAsInt()));
                if (type == SPELL_AURA_PERIODIC_DAMAGE_PERCENT)
                    amount = float(member->GetMaxHealth()) * amount / 100.0f;
                own += amount * ticks;
                if (detail)
                    *detail += Trinity::StringFormat("{}{} from {} {:.0f}x{:.2f} next {} ms", detail->empty() ? "" : "; ", auraEffect->GetId(),
                        caster ? caster->GetEntry() : 0, amount, ticks, period - auraEffect->GetPeriodicTimer());
            }
    }
}

float BotRotationMgr::HitHealthPct(Unit* caster, uint32 spellId, Player* member) const
{
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, caster->GetMap()->GetDifficultyID());
    if (!info)
        return 0.0f;
    bool learned = false;
    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    auto const [physical, other] = HealthSharesOf(sBotHealPredict->Read(member->GetGUID()), maxHealth);
    return EstimateHitDamage(caster, info, member, nullptr, learned, 0) * 100.0f / maxHealth
        * (info->GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL ? physical : other);
}

float BotRotationMgr::HealthLeftPct(Unit* caster, uint32 spellId, Player* member) const
{
    Difficulty const difficulty = caster->GetMap()->GetDifficultyID();
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, difficulty);
    if (!info)
        return member->GetHealthPct();
    bool learned = false;
    float hit = EstimateHitDamage(caster, info, member, nullptr, learned, 0);
    if (Group const* const group = learned && hit > 0.0f && ArmorShare(caster, info, member, hit) == 1.0f ? member->GetGroup() : nullptr)
    {
        // By the spell's own numbers, which know the armor of each: only their ratio counts, the size is the learned one.
        bool unused = false;
        float others = 0.0f;
        uint32 count = 0;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const other = reference.GetSource(); other && other != member && other->IsAlive() && other->IsInMap(member))
            {
                others += UnreducedHitDamage(caster, info, other, nullptr, unused, true);
                ++count;
            }
        // The member's own hits are in its share of the mean: the two readings are not taken off one another.
        float const share = sBotHealPredict->MemberHitShare(member->GetGUID(), caster->GetEntry(), info->Id, uint8(difficulty));
        if (others > 0.0f && share > 0.0f)
            hit = std::min(hit, hit / share * UnreducedHitDamage(caster, info, member, nullptr, unused, true) * float(count) / others);
    }
    return (float(member->GetHealth()) + StandingAbsorb(member, info->GetSchoolMask()) - hit) * 100.0f / float(std::max<uint64>(1, member->GetMaxHealth()));
}

std::vector<BotDefensivePlan::ThrowRisk> BotRotationMgr::ThrowRisksOf(Unit* member, uint32 horizonMs) const
{
    std::vector<BotDefensivePlan::ThrowRisk> out;
    if (!sBotTimeline->IsEnabled() || !member->IsPlayer())
        return out;
    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    uint8 const difficulty = uint8(member->GetMap()->GetDifficultyID());
    uint32 const now = GameTime::GetGameTimeMS();
    auto const absorbPct = [&](SpellInfo const* info)
    {
        return StandingAbsorb(member, info ? info->GetSchoolMask() : uint32(SPELL_SCHOOL_MASK_ALL)) * 100.0f / maxHealth;
    };

    BotDefensivePlan::ThrowRisk flying;
    for (BotHealPredict::Thrown const& thrown : sBotHealPredict->ThrownAt(member->GetGUID()))
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(thrown.Spell, Difficulty(difficulty));
        Unit* const caster = ObjectAccessor::GetUnit(*member, thrown.Caster);
        uint32 const landMs = thrown.LandMs - now;
        if (!info || !caster || landMs > horizonMs)
            continue;
        bool learned = false;
        float const damage = UnreducedHitDamage(caster, info, member, nullptr, learned) * thrown.Share
            * sBotHealPredict->HardestRollShare(member->GetGUID(), caster->GetEntry(), info->Id, difficulty);
        if (damage <= 0.0f)
            continue;
        flying.Pct += damage * 100.0f / maxHealth;
        flying.LandMs = flying.Thrown ? std::min(flying.LandMs, landMs) : landMs;
        flying.AbsorbPct = flying.Thrown ? std::min(flying.AbsorbPct, absorbPct(info)) : absorbPct(info);
        flying.Spell = info->Id;
        flying.Thrown = true;
    }
    if (flying.Thrown)
        out.push_back(flying);

    BotTimeline::ListPtr const list = AcquireTimeline(member);
    if (!list)
        return out;
    uint32 const age = now - list->BuiltMs;
    for (BotTimeline::Entry const& entry : list->Entries)
    {
        if (!entry.SpellId || IsCastBarSource(entry) || entry.Chance < 100)
            continue;
        for (BotTimeline::Target const& target : entry.Targets)
            if (target.Member == member->GetGUID() && target.SplitOver > 1 && target.Share > 0.0f && target.Share < 1.0f
                && target.ImpactMs >= age && target.ImpactMs - age <= horizonMs && target.LaunchMs >= age)
            {
                BotDefensivePlan::ThrowRisk risk;
                risk.Spell = entry.SpellId;
                risk.LaunchMs = target.LaunchMs - age;
                risk.LandMs = target.ImpactMs - age;
                risk.Chance = target.Share;
                risk.Pct = (target.HitDamage > 0.0f ? target.HitDamage : target.HitAt(0)) / target.Share * 100.0f / maxHealth
                    * sBotHealPredict->HardestRollShare(member->GetGUID(), entry.CasterEntry, entry.SpellId, difficulty);
                risk.AbsorbPct = absorbPct(sSpellMgr->GetSpellInfo(entry.SpellId, Difficulty(difficulty)));
                out.push_back(risk);
            }
    }
    return out;
}

float BotRotationMgr::RandomHitPct(Unit* member, uint32 horizonMs) const
{
    float hardest = 0.0f;
    for (BotDefensivePlan::ThrowRisk const& risk : ThrowRisksOf(member, horizonMs))
        hardest = std::max(hardest, risk.Pct - risk.AbsorbPct);
    return hardest;
}

namespace
{
    struct WalkProjection
    {
        ObjectGuid Bot;
        ObjectGuid Member;
        uint32 LookAheadMs = 0;
        uint64 Health = 0;
        uint64 MaxHealth = 0;
        float Pct = 0.0f;
    };
    /// The projections of this thread's rotation walk; none is kept outside a walk.
    thread_local std::vector<WalkProjection> tWalkProjections;
    thread_local bool tWalks = false;
}

BotRotationDetail::ProjectionWalk::ProjectionWalk() : _outer(!tWalks)
{
    Forget();
    tWalks = true;
}

BotRotationDetail::ProjectionWalk::~ProjectionWalk()
{
    Forget();
    if (_outer)
        tWalks = false;
}

void BotRotationDetail::ProjectionWalk::Forget()
{
    tWalkProjections.clear();
}

float BotRotationMgr::ProjectedHealthPct(Player const* bot, Unit* member, HealProjection* out, uint32 lookAheadMsArg, bool listCasts) const
{
    float const nowPct = member ? member->GetHealthPct() : 0.0f;
    // The parts of a projection are asked for seldom: only its end is kept.
    bool const kept = tWalks && !out && bot && member && member->IsAlive();
    if (kept)
        for (WalkProjection const& one : tWalkProjections)
            if (one.Member == member->GetGUID() && one.Bot == bot->GetGUID() && one.LookAheadMs == lookAheadMsArg
                && one.Health == member->GetHealth() && one.MaxHealth == member->GetMaxHealth())
                return one.Pct;
    if (out)
    {
        *out = HealProjection();
        out->NowPct = nowPct;
        out->ProjectedPct = nowPct;
    }
    if (!member || !member->IsAlive() || !sBotHealPredict->IsEnabled())
        return nowPct;

    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    uint32 const lookAheadMs = lookAheadMsArg ? lookAheadMsArg : sBotHealPredict->GetPredictMs();
    float const lookAheadS = float(lookAheadMs) / 1000.0f;
    bool const predict = sBotHealPredict->IsIncomingEnabled();

    // The net rate: (healing received - damage taken) over the time the window actually covers,
    // at least 1 s, so a member hit once a moment ago does not read as an infinite rate.
    BotHealPredict::Window const window = sBotHealPredict->Read(member->GetGUID());
    float const windowS = std::max(1.0f, float(window.CoveredMs) / 1000.0f);
    float const damagePct = float(window.Damage) * 100.0f / maxHealth;
    float const healPct = float(window.Heal) * 100.0f / maxHealth;
    float const netPctPerSec = (healPct - damagePct) / windowS;

    // (a) cast bars and (c) predicted casts landing within the look-ahead.
    // The heal line (\a out) lists the predicted casts of the longest lead time too; the
    // projection counts the look-ahead's.
    std::vector<HealProjection::Cast>* const casts = out && listCasts ? &out->Casts : nullptr;
    uint32 const listMs = casts && predict ? std::max({ lookAheadMs, sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Absorb),
        sBotHealPredict->GetLeadMs(BotHealPredict::Lead::External), sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Heal) }) : lookAheadMs;
    float const incomingPct = IncomingCastPct(bot, member, listMs, casts, lookAheadMs);

    // (b) The melee swings due within the look-ahead from an attacker on the member, inside its
    // reach: the first when the attack timer runs out, then one per attack speed. Each is the
    // attacker's average weapon damage as the member takes it. With the predicted casts on, an attacker
    // still walking in counts the swings after its arrival.
    float swingPct = 0.0f;
    float swings = 0.0f;
    float arrivingPct = 0.0f;
    float arrivingSwings = 0.0f;
    uint32 arriving = 0;
    BotTimeline::ListPtr const timeline = sBotTimeline->IsEnabled() && member->IsPlayer() ? AcquireTimeline(member) : nullptr;
    if (timeline)
    {
        // The list's melee streams on the member.
        uint32 const age = GameTime::GetGameTimeMS() - timeline->BuiltMs;
        for (BotTimeline::Entry const& entry : timeline->Entries)
        {
            if (entry.SpellId || (!entry.InRange && !predict))
                continue;
            for (BotTimeline::Target const& target : entry.Targets)
            {
                if (target.Member != member->GetGUID())
                    continue;
                uint32 const speed = std::max<uint32>(1, entry.IntervalMs);
                uint32 const swingsMs = entry.SwingWindowMs(age, lookAheadMs);
                if (!entry.InRange)
                {
                    if (entry.ArriveMs == BotHealProjectMath::NEVER_MS)
                        continue;
                    uint32 const arrive = entry.ArriveMs > age ? entry.ArriveMs - age : 0;
                    float const count = BotHealProjectMath::SwingsWithin(swingsMs, arrive, speed, true);
                    if (arrive <= swingsMs)
                        ++arriving;
                    arrivingSwings += count;
                    arrivingPct += count * target.SwingMean(arrive + age, speed, count) * 100.0f / maxHealth;
                    continue;
                }
                uint32 const timer = entry.DueMs > age ? entry.DueMs - age : 0;
                if (timer > swingsMs)
                    continue;
                float const count = BotHealProjectMath::SwingsWithin(swingsMs, timer, speed, false);
                swings += count;
                swingPct += count * target.SwingMean(timer + age, speed, count) * 100.0f / maxHealth;
            }
        }
    }
    else
    for (Unit* enemy : member->getAttackers())
    {
        if (!enemy || !enemy->IsAlive() || enemy->GetMap() != member->GetMap())
            continue;
        if (enemy->GetVictim() != member || !enemy->HasUnitState(UNIT_STATE_MELEE_ATTACKING)
            || !enemy->IsWithinMeleeRange(member))
            continue;
        uint32 timer = 0;
        if (!MeleeSwingDelayMs(enemy, timer))
            continue;
        uint32 const speed = std::max<uint32>(1, enemy->GetBaseAttackTime(BASE_ATTACK));
        if (timer > lookAheadMs)
            continue;
        // The first swing at the attack timer, then one per attack time.
        float const count = BotHealProjectMath::SwingsWithin(lookAheadMs, timer, speed, false);
        swings += count;
        swingPct += count * UnreducedSwingDamage(enemy, member)
            * BotTakenDamage::CurveOf(member, enemy, BotTakenDamage::KindOf(nullptr, DIRECT_DAMAGE)).Mean(timer, speed, count) * 100.0f / maxHealth;
    }

    float projected;
    float damageRate = 0.0f, healRate = 0.0f, rateLoss = 0.0f, eventsLoss = 0.0f, loss = 0.0f;
    float periodicPct = 0.0f, periodicPhysicalPct = 0.0f, staggerPct = 0.0f, share = 1.0f, shareOther = 1.0f, staggerLeft = 1.0f, hitsScale = 1.0f, surePct = 0.0f, randomHitPct = 0.0f;
    float ownShieldPct = 0.0f, ownHealPct = 0.0f;
    uint32 ownHealSpell = 0;
    if (!predict)
    {
        // The projection (`Bot.Heal.IncomingPredict` on): the window's net rate plus every
        // cast bar and swing due.
        projected = std::clamp(nowPct + netPctPerSec * lookAheadS - incomingPct - swingPct, 0.0f, 100.0f);
    }
    else
    {
        // The loss is the larger of the window's damage rate over the look-ahead and the
        // hits already due (cast bars, predicted casts, swings, the arriving attackers' swings, the periodic
        // damage already ticking on the member) - the window's rate already holds
        // the past hits of the same sources, so the two are never added. The rate leaves out the
        // window's opening hit (one hit a moment ago is the window's start, not a rate).
        // The rate is health really lost; the events are before absorbs, so they are put on the health scale by the
        // member's health share (shields and Stagger take the rest), and the member's own Stagger ticks are added back.
        float const rateDamagePct = float(window.Damage - window.FirstDamage) * 100.0f / maxHealth;
        float const rateHealPct = float(window.Heal - window.FirstHeal) * 100.0f / maxHealth;
        damageRate = rateDamagePct / windowS;
        healRate = rateHealPct / windowS;
        rateLoss = damageRate * lookAheadS;
        float periodic = 0.0f, periodicPhysical = 0.0f, own = 0.0f;
        float flatStagger = 0.0f;
        PeriodicDamageWithin(member, lookAheadMs, periodic, periodicPhysical, own, staggerLeft, out ? &out->PeriodicText : nullptr, &flatStagger);
        // The flat Stagger forecast of the healers' look-ahead is scored against the ticks that land (`ForecastScale`).
        bool const scoredLookAhead = lookAheadMs == sBotHealPredict->GetPredictMs();
        if (flatStagger > 0.0f && scoredLookAhead)
            sBotHealPredict->NoteForecast(member->GetGUID(), BotHealPredict::Scored::Own, lookAheadMs, flatStagger);
        periodicPct = periodic * 100.0f / maxHealth;
        periodicPhysicalPct = periodicPhysical * 100.0f / maxHealth;
        staggerPct = own * 100.0f / maxHealth;
        std::tie(share, shareOther) = HealthSharesOf(window, float(maxHealth));
        float const physicalRaw = swingPct + arrivingPct + periodicPhysicalPct;
        float const otherRaw = incomingPct + (periodicPct - periodicPhysicalPct);
        // The hits on the health scale are scored the same way against the health they removed (the creatures that turn
        // away, die, are stopped or never arrive), and scaled by that score.
        float hitsPct = BotHealProjectMath::ProjectedLossPct(0.0f, physicalRaw, share, otherRaw, shareOther, 0.0f);
        // A tank's own answer: the shields it holds now take the hits before its health, whatever the share says of the past, and
        // the heal it has ready lands within the look-ahead. A tank that defers its damage answers with its pool above.
        Player* const tank = member->ToPlayer() && sBotLfgMgr->IsPartyTank(member->ToPlayer()) ? member->ToPlayer() : nullptr;
        if (tank)
        {
            BotTankTools::OwnShield const shield = BotTankTools::LiveShield(tank);
            ownShieldPct = shield.PhysicalPct + shield.AnyPct;
            if (ownShieldPct > 0.0f)
                hitsPct = std::min(hitsPct, BotTankRules::LossThroughShieldsPct(physicalRaw, share, otherRaw, shareOther, shield.PhysicalPct, shield.AnyPct));
        }
        if (hitsPct > 0.0f && scoredLookAhead)
            sBotHealPredict->NoteForecast(member->GetGUID(), BotHealPredict::Scored::Hits, lookAheadMs, hitsPct * maxHealth / 100.0f);
        if (sBotHealPredict->ForecastScale(member->GetGUID(), BotHealPredict::Scored::Hits, hitsScale))
            hitsScale = std::clamp(hitsScale, 0.2f, 1.5f);
        else
            hitsScale = 1.0f;
        surePct = SureCastPct(member, lookAheadMs) * std::clamp(shareOther, 0.0f, 1.0f);
        eventsLoss = BotHealProjectMath::ScaledHitsPct(hitsPct, surePct, hitsScale) + staggerPct;
        loss = std::max(rateLoss, eventsLoss);
        float healGain = healRate * lookAheadS;
        if (tank)
        {
            BotTankTools::OwnHeal const ready = BotTankTools::ReadyHeal(tank);
            ownHealSpell = ready.Spell;
            ownHealPct = ready.Pct;
            // A heal from the damage taken used its record up: the past ones are no rate, the next one counts by the record that stands now.
            float const perHeal = 100.0f / maxHealth / windowS * lookAheadS;
            uint64 const record = window.RecordHeal - window.FirstRecordHeal;
            healGain = std::max(0.0f, healGain - float(record) * perHeal);
            if (ready.Spell)
                healGain = BotTankRules::HealGainPct(healGain, ready.FromRecord ? 0.0f : float(window.OwnHeal - window.FirstOwnHeal - record) * perHeal,
                    ready.Pct, loss);
        }
        projected = std::clamp(nowPct - loss + healGain, 0.0f, 100.0f);
        // The expected share of a hit at random members says nothing of a member that hit kills, nor is one in flight in it: it is healed first.
        randomHitPct = RandomHitPct(member, lookAheadMs);
        if (BotHealProjectMath::NextHitKills(nowPct, randomHitPct))
            projected = 0.0f;
        // A raid damage window that nothing answers for the member: it is healed up before it lands.
        if (scoredLookAhead && nowPct < BotHealProjectMath::OPEN_HIT_HEALTH_PCT)
            if (Player const* const player = member->ToPlayer(); player && player->GetGroup())
                if (BotControllerRef const controller = BotControllerRef::OfObject(player))
                {
                    auto const& open = controller->CooldownBoard().OfParty(player->GetGroup()->GetGUID()).Fight.OpenHits;
                    if (auto const hit = open.find(player->GetGUID()); hit != open.end())
                        projected = BotHealProjectMath::RankedBeforeOpenHit(nowPct, projected, BotOrder::Diff(hit->second, GameTime::GetGameTimeMS()));
                }
    }

    if (out)
    {
        out->ProjectedPct = projected;
        out->NetPctPerSec = netPctPerSec;
        out->WindowDamagePct = damagePct;
        out->WindowHealPct = healPct;
        out->WindowSeconds = windowS;
        out->WindowHits = window.Hits;
        out->SwingPct = swingPct;
        out->Swings = swings;
        out->IncomingPredict = predict;
        out->DamageRatePctPerSec = damageRate;
        out->HealRatePctPerSec = healRate;
        out->RateLossPct = rateLoss;
        out->EventsLossPct = eventsLoss;
        out->LossPct = loss;
        out->CastPct = incomingPct;
        out->RandomHitPct = randomHitPct;
        out->ArrivingPct = arrivingPct;
        out->ArrivingSwings = arrivingSwings;
        out->Arriving = arriving;
        out->PeriodicPct = periodicPct;
        out->StaggerPct = staggerPct;
        out->OwnShieldPct = ownShieldPct;
        out->OwnHealPct = ownHealPct;
        out->OwnHealSpell = ownHealSpell;
        out->HealthShare = share;
        out->HealthShareOther = shareOther;
        out->StaggerLeft = staggerLeft;
        out->HitsScale = hitsScale;
        out->SurePct = surePct;
        out->PeriodicPhysicalPct = periodicPhysicalPct;
        out->LookAheadMs = lookAheadMs;
    }
    if (kept)
        tWalkProjections.push_back({ bot->GetGUID(), member->GetGUID(), lookAheadMsArg, member->GetHealth(), member->GetMaxHealth(), projected });
    return projected;
}

float BotRotationMgr::PartyIncomingPct(Player const* bot, uint32 lookAheadMs) const
{
    if (!bot || !sBotHealPredict->IsIncomingEnabled() || !lookAheadMs)
        return 0.0f;
    float sum = 0.0f;
    auto const add = [&](Player* member)
    {
        if (!member || !member->IsAlive() || member->GetMap() != bot->GetMap())
            return;
        HealProjection p;
        ProjectedHealthPct(bot, member, &p, lookAheadMs, false);
        sum += p.LossPct;
    };
    if (Group const* const group = bot->GetGroup())
    {
        for (GroupReference const& reference : group->GetMembers())
            add(reference.GetSource());
    }
    else
        add(const_cast<Player*>(bot));
    return sum;
}

float BotRotationMgr::PartyTakenPct(Player const* bot, uint32 windowMs) const
{
    if (!bot || !windowMs)
        return 0.0f;
    float sum = 0.0f;
    auto const add = [&](Player const* member)
    {
        if (member && member->IsAlive() && member->IsWithinDistInMap(bot, 40.0f) && member->GetMaxHealth())
            sum += 100.0f * float(member->GetDamageTakenHistory().Sum(GameTime::Now(), Milliseconds(windowMs))) / float(member->GetMaxHealth());
    };
    if (Group const* const group = bot->GetGroup())
    {
        for (GroupReference const& reference : group->GetMembers())
            add(reference.GetSource());
    }
    else
        add(bot);
    return sum;
}

float BotRotationMgr::LostPct(Player const* member)
{
    return 100.0f * float(sBotHealPredict->Read(member->GetGUID()).Damage) / float(std::max<uint64>(1, member->GetMaxHealth()));
}

float BotRotationMgr::PartyLostPct(Player const* bot) const
{
    if (!bot)
        return 0.0f;
    Group const* const group = bot->GetGroup();
    if (!group)
        return bot->IsAlive() ? LostPct(bot) : 0.0f;
    float sum = 0.0f;
    for (GroupReference const& reference : group->GetMembers())
        if (Player const* const member = reference.GetSource(); member && member->IsAlive() && member->GetMap() == bot->GetMap())
            sum += LostPct(member);
    return sum;
}

uint32 BotRotationMgr::PackArrivals(Player const* bot, uint32 withinMs) const
{
    if (!bot || !sBotTimeline->IsEnabled())
        return 0;
    BotTimeline::ListPtr const timeline = AcquireTimeline(const_cast<Player*>(bot));
    if (!timeline)
        return 0;
    uint32 const age = GameTime::GetGameTimeMS() - timeline->BuiltMs;
    uint32 count = 0;
    for (BotTimeline::Entry const& entry : timeline->Entries)
    {
        if (entry.SpellId || entry.InRange || entry.ArriveMs == BotHealProjectMath::NEVER_MS)
            continue;
        if ((entry.ArriveMs > age ? entry.ArriveMs - age : 0) <= withinMs)
            ++count;
    }
    return count;
}

void BotRotationMgr::LogPartyProjection(Player* bot) const
{
    if (!bot || !bot->IsInCombat() || !sBotHealPredict->IsIncomingEnabled() || !IsPartyHealer(bot))
        return;
    uint32 const now = GameTime::GetGameTimeMS();
    if (!sBotTimeline->Throttle(Trinity::StringFormat("hproj:{}", bot->GetGUID().GetCounter()), now, 1000))
        return;
    float const party6s = PartyIncomingPct(bot, 6000);
    uint32 const arrivals3s = PackArrivals(bot, 3000);
    auto const emit = [&](Player* member)
    {
        if (!member || !member->IsAlive() || member->GetMap() != bot->GetMap())
            return;
        HealProjection p;
        ProjectedHealthPct(bot, member, &p, 0, false);
        BotPerf::Scope const perfScope(BotPerf::Id::EventLogRow);
        auto const fight = sBotQuestMgr->GetCombatContext(bot);
        BotRow(BotRowTable::HealProjection).Bot(bot).Who(member).Milli(p.NowPct).Milli(p.ProjectedPct)
            .Milli(p.LossPct).Milli(p.RandomHitPct).Milli(p.RateLossPct).Milli(p.EventsLossPct)
            .Milli(p.SwingPct).Milli(p.Swings).Milli(p.ArrivingPct).Int(p.Arriving)
            .Milli(p.PeriodicPct).Milli(p.StaggerPct).Milli(p.OwnShieldPct).Int(p.OwnHealSpell).Milli(p.OwnHealPct).Milli(p.CastPct)
            .Milli(p.HealthShare).Milli(p.HealthShareOther).Milli(p.StaggerLeft).Milli(p.HitsScale).Milli(p.SurePct)
            .Milli(p.HealRatePctPerSec).Int(p.LookAheadMs).Milli(party6s).Int(arrivals3s).Text(p.PeriodicText)
            .Opt(int64(fight.Attempt)).Opt(int64(fight.Trip)).Emit();
    };
    if (Group const* const group = bot->GetGroup())
    {
        for (GroupReference const& reference : group->GetMembers())
            emit(reference.GetSource());
    }
    else
        emit(bot);
}
