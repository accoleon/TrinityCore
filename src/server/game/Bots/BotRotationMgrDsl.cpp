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
// BotRotationMgr: the rotation DSL walk (RunDslRotation), derived spells and the conjure log.

#include "BotBurstOrders.h"
#include "BotTravelMgr.h"
#include "BotAreaReach.h"
#include "BotDispelPlanner.h"
#include "BotThreatPictures.h"
#include "BotThrowLanding.h"
#include "BotRotationMgr.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "BotPerfCount.h"
#include "BotAfterTankOrders.h"
#include "BotAI.h"
#include "BotDungeonMgr.h"
#include "BotGateOrders.h"
#include "BotHealerReach.h"
#include "BotLeapLanding.h"
#include "BotEncounter.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotPickUpRules.h"
#include "SpellAuras.h"
#include "BotGroundCross.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotConsumables.h"
#include "BotLfgMgr.h"
#include "BotQuestMgr.h"
#include "BotWayOrders.h"
#include "BotAggroMap.h"
#include "BotTankTools.h"
#include "BotTargetMgr.h"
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
#include "ObjectMgr.h"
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

// **Core file:line citations**. Every rotation refusal and every
// post-cast verification line carries the `file:line` it was emitted from, so "the bot cast
// nothing and the log says nothing" is diagnosable from `Bots.log` alone, without a rebuild and
// without stepping through the rotation. `__FILE_NAME__` is the compiler's trimmed source name
// (GCC/Clang); the fallback keeps other compilers building.
#ifndef __FILE_NAME__
#define __FILE_NAME__ __FILE__
#endif
#define BOT_ROTATION_STR2(x) #x
#define BOT_ROTATION_STR(x) BOT_ROTATION_STR2(x)
#define BOT_ROTATION_SITE __FILE_NAME__ ":" BOT_ROTATION_STR(__LINE__)

#include "BotRotationMgrInternal.h"
#include "BotZoneSpot.h"

using namespace BotRotationDetail;


namespace
{
    /// How far a caster may walk while its own caster-centred area aura (Starfall 191034, a periodic trigger round the
    /// caster) still ticks: the area-open test reaches this much further for such a spell.
    constexpr float BOT_FOLLOWING_AREA_WALK_YD = 15.0f;

    /// How far a caster that stands to cast still goes while a ring attached to it grows (Divine Halo), or before the ring its talent sends
    /// after the first one (Power Surge): a step out of a strike or to its place.
    constexpr float BOT_WORN_RING_WALK_YD = 8.0f;

    /// Whether \a info puts a growing ring on its caster (Halo).
    bool WearsRing(SpellInfo const* info)
    {
        return std::any_of(info->GetEffects().begin(), info->GetEffects().end(), [](SpellEffectInfo const& effect)
        {
            return effect.IsAura(SPELL_AURA_AREA_TRIGGER) && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER;
        });
    }

    /// Guardians are called with the caster's target within this.
    constexpr float SUMMON_TARGET_YD = 40.0f;

    /// Whether \a info summons guardians that fight by themselves; a totem, a companion and a vehicle do not.
    bool CallsFighters(SpellInfo const* info)
    {
        return std::any_of(info->GetEffects().begin(), info->GetEffects().end(), [](SpellEffectInfo const& effect)
        {
            SummonPropertiesEntry const* const properties = effect.IsEffect(SPELL_EFFECT_SUMMON) ? sSummonPropertiesStore.LookupEntry(uint32(effect.MiscValueB)) : nullptr;
            if (!properties)
                return false;
            SummonTitle const title = SummonTitle(properties->Title);
            return properties->Control == SUMMON_CATEGORY_PET || title == SummonTitle::Guardian || title == SummonTitle::Minion;
        });
    }

    /// The spells by which a spell's script calls fighters: no effect of the spell itself shows them.
    std::vector<uint32> ScriptCalls(Player const* bot, uint32 spellId)
    {
        switch (spellId)
        {
            case 55342: // Mirror Image
                return { 321686 };
            case 104316: // Call Dreadstalkers: the Dreadstalkers, the Gloomhound or the Vilefiend
                return { 364750, 455465, 1251781 };
            case 365350: // Arcane Surge and Combustion with Invocation: Arcane Phoenix
            case 190319:
                return bot->HasAura(448658) ? std::vector<uint32>{ 448659 } : std::vector<uint32>{};
            default:
                return {};
        }
    }

    /// The fighters \a info calls for \a bot, by an effect of its own or by its script; none for a spell that calls nobody.
    std::optional<BotWayRules::Called> CalledBy(Player const* bot, SpellInfo const* info)
    {
        std::vector<uint32> const scripted = ScriptCalls(bot, info->Id);
        if (scripted.empty() && !CallsFighters(info))
            return {};
        BotWayRules::Called called;
        auto const add = [&](SpellInfo const* by)
        {
            for (SpellEffectInfo const& effect : by->GetEffects())
            {
                CreatureTemplate const* const unit = effect.IsEffect(SPELL_EFFECT_SUMMON) && effect.MiscValue > 0
                    ? sObjectMgr->GetCreatureTemplate(uint32(effect.MiscValue)) : nullptr;
                if (!unit)
                    continue;
                called.OffsetYd = std::max(called.OffsetYd, effect.CalcRadius().Max);
                called.ReachMoreYd = std::max(called.ReachMoreYd, BotWayOrders::SummonedReach(unit->Entry) - bot->GetCombatReach());
                // A caster fights from where it appears.
                called.Runs = called.Runs || unit->unit_class != UNIT_CLASS_MAGE;
            }
        };
        add(info);
        for (uint32 const id : scripted)
            if (SpellInfo const* const by = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE))
                add(by);
        return called;
    }

    /// The effect of \a info that puts down a unit which stands where it appears and which creatures notice (a totem), null for none.
    SpellEffectInfo const* PutsDown(SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect(SPELL_EFFECT_SUMMON) || effect.MiscValue <= 0)
                continue;
            SummonPropertiesEntry const* const properties = sSummonPropertiesStore.LookupEntry(uint32(effect.MiscValueB));
            CreatureTemplate const* const unit = sObjectMgr->GetCreatureTemplate(uint32(effect.MiscValue));
            if (!properties || !unit || (unit->unit_flags & (UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_UNINTERACTIBLE)))
                continue;
            SummonTitle const title = SummonTitle(properties->Title);
            if (title == SummonTitle::Totem || title == SummonTitle::Lightwell || title == SummonTitle::Statue || title == SummonTitle::WarBanner
                || (properties->Control != SUMMON_CATEGORY_PET && title == SummonTitle::None))
                return &effect;
        }
        return nullptr;
    }

    // Whether a spell moves its caster (a charge, a jump, a leap back). Started while the
    // caster is already on a charge or jump spline, it replaces that spline's movement generator
    // (`MotionMaster::DirectAdd` removes it with movementInform=false), so the first movement's
    // arrival cast (Heroic Leap's 52174 damage) never fires.
    bool SpellMovesCaster(SpellInfo const* info)
    {
        // Charge 100 has no charge effect of its own: `spell_warr_charge` casts Charge Effect 198337
        // (`Spell::EffectCharge`) from its dummy effect, so the spell is named here.
        // Shadowstep 36554 triggers its teleport (36563).
        if (info->Id == 100 || info->Id == 36554)
            return true;

        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            switch (effect.Effect)
            {
                case SPELL_EFFECT_CHARGE:
                case SPELL_EFFECT_CHARGE_DEST:
                case SPELL_EFFECT_JUMP:
                case SPELL_EFFECT_JUMP_DEST:
                case SPELL_EFFECT_JUMP_CHARGE:
                case SPELL_EFFECT_LEAP_BACK:
                    return true;
                default:
                    break;
            }
        }

        return false;
    }

    /// What \a info strikes when all it does for \a bot is to strike the enemies round it: everything about it (`Round`) or only what its front
    /// holds (`Cone`). None: it strikes a target, helps a friend, protects or strengthens the bot, or moves it.
    enum class SelfStrike : uint8 { None, Round, Cone };
    SelfStrike SelfStrikeOf(SpellInfo const* info)
    {
        if (SpellMovesCaster(info) || BotLeapLanding::CarryOf(info).Yd > 0.0f || info->HasEffect(SPELL_EFFECT_HEAL) || info->HasEffect(SPELL_EFFECT_HEAL_PCT)
            || (info->GetExplicitTargetMask() & TARGET_FLAG_DEST_LOCATION))
            return SelfStrike::None;
        bool round = false, cone = false;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            for (SpellImplicitTargetInfo const& target : { effect.TargetA, effect.TargetB })
            {
                if (target.GetCheckType() == TARGET_CHECK_ALLY || target.GetCheckType() == TARGET_CHECK_PARTY || target.GetCheckType() == TARGET_CHECK_RAID
                    || target.GetCheckType() == TARGET_CHECK_RAID_CLASS || target.GetTarget() == TARGET_UNIT_TARGET_ENEMY || target.GetTarget() == TARGET_DEST_TARGET_ENEMY)
                    return SelfStrike::None;
                cone = cone || (target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_CONE && target.GetCheckType() == TARGET_CHECK_ENEMY);
                round = round || (target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_AREA && target.GetCheckType() == TARGET_CHECK_ENEMY);
            }
            if (effect.TargetA.GetTarget() == TARGET_UNIT_CASTER
                && (effect.IsAura(SPELL_AURA_SCHOOL_ABSORB) || effect.IsAura(SPELL_AURA_SCHOOL_IMMUNITY) || effect.IsAura(SPELL_AURA_MOD_SHAPESHIFT)
                    || effect.IsAura(SPELL_AURA_TRANSFORM) || effect.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE) || effect.IsAura(SPELL_AURA_MOD_CRIT_PCT)
                    || effect.IsAura(SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE) || (effect.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN) && effect.CalcValue() < 0)))
                return SelfStrike::None;
        }
        return cone && !round ? SelfStrike::Cone : SelfStrike::Round;
    }

    /// Whether \a bot's strike round itself of \a radius yards is worth its cast from where it stands. A fighting bot presses none that reaches
    /// nobody, and holds one with a long cooldown until it reaches two thirds of what stands about its victim: on its way back into the pack it
    /// presses it on arrival. A creature is reached once its body is (`WorldObjectSpellAreaTargetCheck`).
    bool SelfStrikeReaches(Player* bot, BotRotationDsl::TargetSource const& source, SpellInfo const* info, SelfStrike strike, float radius)
    {
        constexpr uint32 LONG_COOLDOWN_MS = 45000;
        if (strike == SelfStrike::None || !bot->IsInCombat())
            return true;
        Unit* const victim = bot->GetVictim();
        bool const atVictim = victim && victim->IsInRange2d(bot, 0.0f, radius);
        // The bot faces its victim: a cone strikes the others behind it.
        if (strike == SelfStrike::Cone)
            return !victim || atVictim;
        bool const kept = victim && std::max(info->RecoveryTime, info->CategoryRecoveryTime) >= LONG_COOLDOWN_MS;
        if (atVictim && !kept)
            return true;
        // `EnemiesWithin` measures from body to body.
        uint32 const here = source.EnemiesWithin(bot, bot, std::max(0.0f, radius - bot->GetCombatReach()));
        if (!kept || !here)
            return here > 0;
        return here * 3 >= source.EnemiesWithin(bot, victim, std::max(0.0f, radius - victim->GetCombatReach())) * 2;
    }

    // Whether `info`, cast by `bot` from a row with `guard` while its victim is `victim`, is a major cooldown spent on damage:
    // one the rotation saves for bosses (`boss_reserve`), or one of a minute or more that hits the victim, summons, or raises
    // the bot's own damage, haste or critical strikes. A defensive, a heal, an interrupt, a control, a taunt and a movement
    // spell are none; a healer's cooldowns are for the party.
    bool IsDamageCooldown(Player* bot, BotRotationDsl::Expr const* guard, SpellInfo const* info, Unit const* castTarget, Unit const* victim)
    {
        constexpr uint32 MAJOR_COOLDOWN_MS = 60000;
        if (sBotRotationMgr->IsPartyHealer(bot) || SpellMovesCaster(info) || info->HasEffect(SPELL_EFFECT_INTERRUPT_CAST)
            || info->HasEffect(SPELL_EFFECT_HEAL) || info->HasEffect(SPELL_EFFECT_HEAL_PCT) || info->HasEffect(SPELL_EFFECT_ATTACK_ME)
            || (info->GetAllEffectsMechanicMask() & IMMUNE_TO_MOVEMENT_IMPAIRMENT_AND_LOSS_CONTROL_MASK))
            return false;
        bool raisesDamage = info->HasEffect(SPELL_EFFECT_SUMMON);
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsAura(SPELL_AURA_SCHOOL_ABSORB) || effect.IsAura(SPELL_AURA_SCHOOL_IMMUNITY) || effect.IsAura(SPELL_AURA_MOD_TAUNT)
                || (effect.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN) && effect.CalcValue() < 0 && castTarget != victim))
                return false;
            raisesDamage = raisesDamage || effect.IsAura(SPELL_AURA_MOD_CRIT_PCT) || effect.IsAura(SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE)
                || effect.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE)
                || (effect.IsAura(SPELL_AURA_ADD_PCT_MODIFIER) && effect.CalcValue() > 0
                    && (effect.MiscValue == int32(SpellModOp::HealingAndDamage) || effect.MiscValue == int32(SpellModOp::PeriodicHealingAndDamage)));
        }
        if (guard && ExprReferencesGate(*guard, BotRotationDsl::G_BossReserve))
            return true;
        uint32 cooldownMs = std::max(info->RecoveryTime, info->CategoryRecoveryTime);
        if (info->ChargeCategoryId)
            cooldownMs = std::max<uint32>(cooldownMs, uint32(std::max(0, bot->GetSpellHistory()->GetChargeRecoveryTime(info->ChargeCategoryId))));
        return cooldownMs >= MAJOR_COOLDOWN_MS && (castTarget == victim || raisesDamage);
    }

    // Whether a spell carries its caster to its target or destination: a charge or a jump forward (not a leap back), or
    // Deep Breath 357210, whose flight to its destination is scripted.
    bool SpellLandsCaster(SpellInfo const* info)
    {
        // Deep Breath; Felblade, whose dummy's script casts the charge (213243) at the target; Skull Bash, whose dummy's
        // script casts the charge (221514) at the target; Blade Rush, whose dummy's script casts the charge (271878).
        if (info->Id == 357210 || info->Id == 232893 || info->Id == 106839 || info->Id == 271877)
            return true;
        if (!SpellMovesCaster(info))
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_LEAP_BACK))
                return false;
        return true;
    }

    // Whether a spell runs or leaps its caster over the ground to where it lands: a teleport (Shadowstep) and a flight (Deep Breath) pass nothing.
    bool SpellRushesCaster(SpellInfo const* info) { return SpellLandsCaster(info) && info->Id != 36554 && info->Id != 357210; }

    // Where a charge at a unit puts the caster: `Spell::CheckCast` shortens the charge path to the target's combat reach
    // (`ShortenPathUntilDist`), on the caster's side of the target. Charge 100 (whose script casts Charge Effect 198337),
    // Felblade 232893 (its script casts 213243), Skull Bash 106839 (its script casts 221514), Blade Rush 271877 (its script casts 271878) and a SPELL_EFFECT_CHARGE spell
    // with an explicit unit target land there;
    // a jump or leap lands at the target's own point.
    bool ChargeLandsAtReach(SpellInfo const* info)
    {
        if (info->Id == 100 || info->Id == 232893 || info->Id == 106839 || info->Id == 271877)
            return true;
        return info->HasEffect(SPELL_EFFECT_CHARGE) && info->NeedsExplicitUnitTarget();
    }

    void ChargeLandingPoint(Player const* bot, Unit const* target, SpellInfo const* info, float& x, float& y)
    {
        x = target->GetPositionX();
        y = target->GetPositionY();
        if (!ChargeLandsAtReach(info))
            return;
        float const dx = bot->GetPositionX() - x;
        float const dy = bot->GetPositionY() - y;
        float const length = std::hypot(dx, dy);
        float const reach = std::min(target->GetCombatReach(), length);
        if (length <= 0.01f)
            return;
        x += dx / length * reach;
        y += dy / length * reach;
    }

}

namespace BotRotationDetail
{
    // Whether the core would refuse the cast at `target` with SPELL_FAILED_OUT_OF_RANGE: the range `Spell::CheckRange`
    // reads at the cast's start (`Spell::GetMinMaxRange(true)`): a melee-range spell reaches `Unit::GetMeleeRange`, any
    // other spell its SpellRange row widened by both combat reaches, 8/3 yd more when both units run, and the range spell
    // modifiers. `maxOut` and `distOut` carry the range and the centre-to-centre distance for the refusal line.
    bool CastOutOfRange(Player* bot, Unit* target, SpellInfo const* info, float& maxOut, float& distOut)
    {
        maxOut = 0.0f;
        distOut = 0.0f;
        if (!info->RangeEntry || !target || target == bot || info->IsNextMeleeSwingSpell())
            return false;
        float rangeMod = 0.0f;
        SpellRange range;
        if (info->RangeEntry->Flags & SPELL_RANGE_MELEE)
            rangeMod = bot->GetMeleeRange(target);
        else
        {
            float const meleeRange = (info->RangeEntry->Flags & SPELL_RANGE_RANGED) ? bot->GetMeleeRange(target) : 0.0f;
            range = bot->GetSpellMinMaxRangeForTarget(target, info);
            range.Min += meleeRange;
            rangeMod = bot->GetCombatReach() + target->GetCombatReach();
            if (range.Min > 0.0f && !(info->RangeEntry->Flags & SPELL_RANGE_RANGED))
                range.Min += rangeMod;
        }
        if (Spell::CanIncreaseRangeByMovement(target) && Spell::CanIncreaseRangeByMovement(bot)
            && ((info->RangeEntry->Flags & SPELL_RANGE_MELEE) || target->GetTypeId() == TYPEID_PLAYER))
            rangeMod += 8.0f / 3.0f;
        if (info->HasAttribute(SPELL_ATTR0_USES_RANGED_SLOT))
            if (Item* ranged = bot->GetWeaponForAttack(RANGED_ATTACK, true))
                range.Max *= ranged->GetTemplate()->GetRangedModRange() * 0.01f;
        bot->ApplySpellMod(info, SpellModOp::Range, range.Max);
        range.Max += rangeMod;

        float const distSq = bot->GetExactDistSq(target);
        maxOut = range.Max;
        distOut = std::sqrt(distSq);
        return distSq > range.Max * range.Max || (range.Min > 0.0f && distSq < range.Min * range.Min);
    }
}

namespace
{
    constexpr uint32 SPELL_HEART_OF_THE_WILD = 1261867;
    constexpr uint32 SPELL_KEG_SMASH = 121253;
    constexpr uint32 SPELL_TIGER_PALM = 100780;
    constexpr uint32 SPELL_BLACKOUT_COMBO = 228563;
    constexpr uint32 SPELL_FEROCIOUS_BITE = 22568;
    constexpr uint32 SPELL_RAVAGE = 441591;
    constexpr uint32 SPELL_RAMPANT_FEROCITY = 391709;
    constexpr uint32 SPELL_JUDGMENT_HOLY = 275773;
    constexpr uint32 SPELL_HAMMER_OF_WRATH_HOLY = 1241413;
    constexpr uint32 SPELL_RIGHTEOUS_JUDGMENT = 414113;
    constexpr uint32 SPELL_CONSECRATION = 26573;
    constexpr uint32 SPELL_CONSECRATION_DAMAGE = 81297;
    constexpr float RAMPANT_FEROCITY_YD = 8.0f;
    constexpr uint32 SPELL_ARCANE_ORB = 153626;
    constexpr float ARCANE_ORB_WAY_YD = 40.0f;
    constexpr uint32 SPELL_ARCANE_BARRAGE = 44425;
    constexpr uint32 SPELL_ORB_BARRAGE = 384858;
    constexpr uint32 SPELL_RAKE = 1822;
    constexpr uint32 SPELL_DOUBLE_CLAWED_RAKE = 391700;
    constexpr float DOUBLE_CLAWED_RAKE_YD = 8.0f;

}

namespace
{
    /// Whether \a bot stands past the rim of an arena whose ground outside hurts everyone; a tank at the spot the guide places it at does not.
    bool OutsideHurtingArena(Player const* bot)
    {
        BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
        BotEncounter::Policy const* const policy = ai && bot->GetGroup() ? BotEncounter::ActiveArena(bot) : nullptr;
        return policy && policy->Arena.HarmSpell
            && std::hypot(bot->GetPositionX() - policy->Arena.X, bot->GetPositionY() - policy->Arena.Y) > ai->ArenaLimitAt(*policy, bot->GetPositionX(), bot->GetPositionY());
    }

    // A spell whose explicit target is an enemy and never an ally, party or raid member: it is cast on a hostile unit
    // whatever `IsPositive()` says (a DUMMY-effect spell - Hand of Gul'dan, Call Dreadstalkers - rates positive).
    bool SpellNeedsEnemyTarget(SpellInfo const* info)
    {
        uint32 const mask = info->GetExplicitTargetMask();
        return (mask & TARGET_FLAG_UNIT_ENEMY) && !(mask & (TARGET_FLAG_UNIT_ALLY | TARGET_FLAG_UNIT_PARTY | TARGET_FLAG_UNIT_RAID));
    }
}

namespace
{
    char const* DerivedSpellName(BotRotationDsl::DerivedSpell spell)
    {
        for (BotRotationDsl::DerivedSpellInfo const& info : BotRotationDsl::DERIVED_SPELLS)
            if (info.Id == spell)
                return info.Name;
        return "?";
    }

    /// The ordered variant pair a derived value-helper pick resolves through (mapper spec
    /// §1.3). `Mode` mirrors the helper's own body: 0 = `knows(primary) ? primary : knows(secondary)
    /// ? secondary : 0` (`PickKnown`, `KnownCorruption`, ...); 1 = primary when known **and** ready,
    /// else secondary when known (`DoBladeDance`); 2 = the first of the pair that is known **and**
    /// ready (`BestShadowstepSpell`/`BestRollTheBonesSpell`/`BestShurikenStormSpell`).
    struct DerivedSpec { uint32 Primary; uint32 Secondary; uint8 Mode; };
    constexpr DerivedSpec DERIVED_SPECS[] =
    {
        { 0, 0, 0 },                 // None
        { 0, 0, 0 },                 // Taunt (discovered separately)
        { 321028, 203720, 0 },       // demon_spikes: Vengeance variant, legacy 203720
        { 320962, 204021, 0 },       // fiery_brand
        { 320639, 212084, 0 },       // fel_devastation
        { 320794, 204596, 0 },       // sigil_of_flame
        { 204157, 185123, 0 },       // throw_glaive
        { 146739, 172, 0 },          // corruption: modern, legacy
        { 231811, 20707, 0 },        // soulstone
        { 193541, 348, 0 },          // immolate: Destro, generic
        { 394932, 36554, 2 },        // shadowstep: Assassination, base (known && ready)
        { 1214909, 315508, 2 },      // roll_the_bones: modern, classic (known && ready)
        { 1279401, 197835, 2 },      // shuriken_storm: modern, classic (known && ready)
        { 2825, 32182, 0 },          // bloodlust: Bloodlust, Heroism
        { 320402, 188499, 1 }        // blade_dance: Havoc when known && ready, else base
    };

    uint32 ResolveDerivedVariant(Player* bot, DerivedSpec const& spec)
    {
        auto known = [&](uint32 id) { return id != 0 && bot->HasSpell(id); };
        auto ready = [&](uint32 id)
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE);
            SpellHistory* const history = bot->GetSpellHistory();
            return info && history && history->IsReady(info);
        };

        switch (spec.Mode)
        {
            case 2:
                if (known(spec.Primary) && ready(spec.Primary))
                    return spec.Primary;
                if (known(spec.Secondary) && ready(spec.Secondary))
                    return spec.Secondary;
                return 0;
            case 1:
                if (known(spec.Primary) && ready(spec.Primary))
                    return spec.Primary;
                return known(spec.Secondary) ? spec.Secondary : 0;
            default:
                if (known(spec.Primary))
                    return spec.Primary;
                return known(spec.Secondary) ? spec.Secondary : 0;
        }
    }
}

uint32 BotRotationMgr::ResolveDerivedSpellId(Player* bot, BotRotationDsl::DerivedSpell spell)
{
    if (!bot || uint8(spell) == 0 || uint8(spell) >= uint8(BotRotationDsl::DerivedSpell::Count))
        return 0;

    DerivedSpells& known = StateFor(bot).Derived;

    // A ready-dependent pick (`Mode` 1/2) answers about *this* tick, so it is never cached: the
    // cache only holds the known-spell picks, whose answer moves with a level-up.
    bool const readyDependent = DERIVED_SPECS[uint8(spell)].Mode != 0;
    if (!readyDependent && (!known.Scanned || known.Level != bot->GetLevel()))
    {
        // First ask, or the bot's level moved: the ability-level gate is part of the answer, so
        // every slot is recomputed in one scan. The walk is a per-bot cost, not a per-tick one.
        known = DerivedSpells{};
        known.Level = bot->GetLevel();
        known.Scanned = true;

        // The variant walk starts after the Taunt slot. Its `DERIVED_SPECS` row is the
        // empty `{0, 0, 0}` placeholder, so walking it overwrote the discovered class taunt with 0
        // and `ready(taunt)` / `cast taunt` never fired for any tank.
        known.Id[uint8(BotRotationDsl::DerivedSpell::Taunt)] = BotTankTools::ClassTaunt(bot);
        for (uint8 slot = uint8(BotRotationDsl::DerivedSpell::Taunt) + 1; slot < uint8(BotRotationDsl::DerivedSpell::Count); ++slot)
            if (DERIVED_SPECS[slot].Mode == 0)
                known.Id[slot] = ResolveDerivedVariant(bot, DERIVED_SPECS[slot]);
    }

    uint32 const resolved = readyDependent
        ? ResolveDerivedVariant(bot, DERIVED_SPECS[uint8(spell)])
        : known.Id[uint8(spell)];

    // `Bot.Rotation.Debug`: one line per (bot, derived spell, level) - the level resets the
    // throttle with the answer, since a level-up can move the resolved id. This is what makes the
    // per-class matrix provable from the log without a single fight.
    if (sBotConfig->Rotation.Debug
        && SkipLogOnce(bot, 0xF0000030u | uint8(spell)))
        BotEvent("Combat", "rotation", "derived_spell").Bot(bot).Str("derived", DerivedSpellName(spell)).UInt("resolved", resolved).Emit();

    return resolved;
}

namespace
{
    /// Where a ground strike of \a radius yd goes for an enemy just out of its range: the farthest spot on the way to it that still strikes it. None for
    /// one in range, which it is cast at, and for one it cannot strike.
    std::optional<Position> GroundSpotInRange(Player* bot, Unit* target, SpellInfo const* info, float radius)
    {
        if (radius <= 0.0f || !target || target == bot || !bot->IsValidAttackTarget(target))
            return {};
        float const share = BotPickUpRules::AimShare(bot->GetExactDist(target), info->GetMaxRange(false, bot), radius);
        if (share <= 0.0f || share >= 1.0f)
            return {};
        Position spot(bot->GetPositionX() + share * (target->GetPositionX() - bot->GetPositionX()), bot->GetPositionY() + share * (target->GetPositionY() - bot->GetPositionY()),
            target->GetPositionZ(), target->GetOrientation());
        bot->UpdateAllowedPositionZ(spot.m_positionX, spot.m_positionY, spot.m_positionZ);
        return spot;
    }

    /// How far a spell on an enemy jumps to its next enemy (`Spell::SearchChainTargets`' reach before the caster's modifiers);
    /// 0 for a spell that does not chain between enemies.
    float ChainJumpYd(SpellInfo const* spell)
    {
        for (SpellEffectInfo const& effect : spell->GetEffects())
            if (effect.IsEffect() && effect.ChainTargets > 1 && effect.TargetA.GetCheckType() == TARGET_CHECK_ENEMY)
                return spell->DmgClass == SPELL_DAMAGE_CLASS_RANGED ? 7.5f : spell->DmgClass == SPELL_DAMAGE_CLASS_MELEE ? 5.0f : 10.0f;
        return 0.0f;
    }

    /// The radius in which the rain \a spell puts down strikes enemies, 0 for none: Healing Rain 73920, the Surging Totem's
    /// 444995 and the totem moved by Totemic Projection 108287.
    float AcidRainYd(Player const* bot, SpellInfo const* spell)
    {
        return spell->Id == 73920 || spell->Id == 444995 || spell->Id == 108287 ? BotAreaReach::LyingYd(BotDungeonMgr::HealingAreaStrikeYd(bot)) : 0.0f;
    }

    /// Whether an area that goes with \a bot for \a runMs reaches nobody the party has not pulled from where a throw that comes meanwhile lands the bot.
    bool AreaClearAtLanding(Player* bot, SpellInfo const* spell, float radius, uint32 runMs)
    {
        if (!bot->GetMap()->IsDungeon() || !bot->IsInCombat())
            return true;
        std::optional<Position> const land = BotThrowLanding::Ahead(bot, runMs);
        return !land || sBotDungeonMgr->AreaOpenAllowed(bot, land->GetPositionX(), land->GetPositionY(), land->GetPositionZ(), radius, "area_thrown", spell->Id, true,
            bot, bot, BotAreaReach::LASTING_MARGIN_YD);
    }

    /// Whether the heal \a spell of \a bot on \a target may lay an area that also strikes enemies and reaches a creature nobody has pulled: the Restoration
    /// set 1296629 lets Healing Wave and Chain Heal lay a Healing Rain at a healed ally, Chain Heal at one it jumps to as well.
    bool HealLaysOnSleeper(Player* bot, SpellInfo const* spell, Unit const* target)
    {
        constexpr uint32 SPELL_HEALING_WAVE = 77472, SPELL_CHAIN_HEAL = 1064, SPELL_HEALING_RAIN = 73920, AURA_RESTORATION_SET = 1296629;
        /// How far Chain Heal jumps.
        constexpr float JUMP_YD = 12.5f;
        if ((spell->Id != SPELL_HEALING_WAVE && spell->Id != SPELL_CHAIN_HEAL) || !bot->GetMap()->IsDungeon() || !bot->HasAura(AURA_RESTORATION_SET))
            return false;
        float const radius = BotAreaReach::LyingYd(BotDungeonMgr::HealingAreaStrikeYd(bot));
        if (radius <= 0.0f || !BotAreaReach::HealWaits(target->GetHealthPct()))
            return false;
        auto const reaches = [&](Unit const* healed)
        {
            return !sBotDungeonMgr->AreaOpenAllowed(bot, healed->GetPositionX(), healed->GetPositionY(), healed->GetPositionZ(), radius, "set_rain",
                SPELL_HEALING_RAIN);
        };
        if (reaches(target))
            return true;
        if (Group const* const group = spell->Id == SPELL_CHAIN_HEAL ? bot->GetGroup() : nullptr)
            for (GroupReference const& reference : group->GetMembers())
                if (Player const* const member = reference.GetSource(); member && member != target && member->IsInWorld() && member->GetMap() == bot->GetMap()
                    && member->IsAlive() && !member->IsFullHealth() && member->GetExactDist(target) <= JUMP_YD && reaches(member))
                    return true;
        return false;
    }

    // The conjure log. A rotation cast of Conjure Refreshment (190336) or Create Healthstone
    // (6201) that the core accepts remembers the carried count of the item it makes; a later tick
    // that sees the count rise says so once (`conjured:`). Read from the bags only - no core hook.
    struct ConjureWatch
    {
        uint32 Spell = 0;
        std::array<uint32, 2> Items{};
        std::array<uint32, 2> Before{};
        uint32 StartMs = 0;
    };
    constexpr uint32 CONJURE_WATCH_MS = 15000;
    std::mutex ConjureLock;
    std::unordered_map<ObjectGuid, ConjureWatch> ConjureWatches;

    std::array<uint32, 2> ConjureItems(uint32 spellId)
    {
        switch (spellId)
        {
            case 190336: return { 80610, 0 };       // Conjure Refreshment -> Conjured Mana Pudding (solo)
            case 6201:   return { 5512, 235895 };   // Create Healthstone -> Healthstone / Bloodstone
            default:     return { 0, 0 };
        }
    }
}

namespace BotRotationDetail
{
    void NoteConjureCast(Player* bot, uint32 spellId)
    {
        std::array<uint32, 2> const items = ConjureItems(spellId);
        if (!items[0])
            return;
        ConjureWatch watch;
        watch.Spell = spellId;
        watch.Items = items;
        for (size_t i = 0; i < items.size(); ++i)
            watch.Before[i] = items[i] ? bot->GetItemCount(items[i]) : 0;
        watch.StartMs = getMSTime();
        std::lock_guard<std::mutex> lock(ConjureLock);
        ConjureWatches[bot->GetGUID()] = watch;
    }

    void CheckConjure(Player* bot)
    {
        ConjureWatch watch;
        {
            std::lock_guard<std::mutex> lock(ConjureLock);
            auto const itr = ConjureWatches.find(bot->GetGUID());
            if (itr == ConjureWatches.end())
                return;
            watch = itr->second;
        }

        bool risen = false;
        for (size_t i = 0; i < watch.Items.size(); ++i)
        {
            if (!watch.Items[i])
                continue;
            uint32 const now = bot->GetItemCount(watch.Items[i]);
            if (now > watch.Before[i])
            {
                risen = true;
                BotEvent("Items", "gear", "conjured").Bot(bot).UInt("spell", watch.Spell).UInt("item", watch.Items[i])
                    .UInt("count", now - watch.Before[i]).Emit();
            }
        }

        if (risen || GetMSTimeDiffToNow(watch.StartMs) > CONJURE_WATCH_MS)
        {
            std::lock_guard<std::mutex> lock(ConjureLock);
            ConjureWatches.erase(bot->GetGUID());
        }
    }
} // namespace BotRotationDetail

namespace
{
    /// Where \a bot places a group cooldown that protects the members inside an area on the ground (`BotZoneSpot`); none for any other
    /// spell, or with no spot in its range and sight.
    std::optional<Position> PartyZoneSpot(Player* bot, SpellInfo const* info)
    {
        float radius = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER) && (effect.TargetA.GetTarget() == TARGET_UNIT_DEST_AREA_ALLY || effect.TargetB.GetTarget() == TARGET_UNIT_DEST_AREA_ALLY))
                radius = std::max({ radius, effect.CalcRadius(bot, SpellTargetIndex::TargetA).Max, effect.CalcRadius(bot, SpellTargetIndex::TargetB).Max });
        Group const* const group = bot->GetGroup();
        if (radius <= 0.0f || !group)
            return std::nullopt;
        std::vector<BotZoneSpot::Member> members;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->IsAlive() && member->IsInMap(bot))
                members.push_back({ { member->GetPositionX(), member->GetPositionY() }, sBotRotationMgr->IsPartyHealer(member) ? BotZoneSpot::HealerWorth
                    : sBotLfgMgr->IsPartyTank(member) ? BotZoneSpot::TankWorth : 1.0f });
        float const range = info->GetMaxRange(true, bot);
        std::vector<BotZoneSpot::Spot> spots;
        std::vector<float> heights;
        for (BotZoneSpot::Spot const& spot : BotZoneSpot::Candidates(members, radius))
        {
            float z = bot->GetPositionZ();
            bot->UpdateAllowedPositionZ(spot.X, spot.Y, z);
            if (bot->GetExactDist2d(spot.X, spot.Y) > range || !bot->IsWithinLOS(spot.X, spot.Y, z + bot->GetCollisionHeight()))
                continue;
            spots.push_back(spot);
            heights.push_back(z);
        }
        std::optional<std::size_t> const best = BotZoneSpot::Best(spots, members, radius);
        return best ? std::optional<Position>(Position(spots[*best].X, spots[*best].Y, heights[*best])) : std::nullopt;
    }
}

bool BotRotationMgr::UsePreStartPotion(Player* bot)
{
    BotRotationDsl::Program const* const program = ResolveRotationCached(bot, StateFor(bot)).Program;
    if (!program || BotBurstOrders::Holds(bot, BotBurstPlan::Action::DamagePotion, 0).value_or(false))
        return false;
    BotRotationDsl::Context ctx(bot, bot->GetVictim(), *this);
    for (BotRotationDsl::Rule const& rule : program->Rules())
    {
        BotRotationDsl::Action const& action = rule.Action;
        if (action.Kind != BotRotationDsl::ActionKind::UseItem
            || BotConsumables::Category(action.ItemCategory) != BotConsumables::Category::DamagePotion
            || !BotRotationDsl::Program::Match(rule, ctx))
            continue;
        uint32 itemEntry = 0, itemSpell = 0;
        if (BotConsumables::Use(bot, BotConsumables::Category::DamagePotion, bot->IsInCombat(), itemEntry, itemSpell,
                { .Prefer = action.ItemSpell }) != BotConsumables::UseResult::Used)
            return false;
        sBotQuestMgr->NoteConsumable(bot, BotConsumables::Category::DamagePotion, itemSpell);
        return true;
    }
    return false;
}

bool BotRotationMgr::RunDslRotation(Player* bot, BotRotationDsl::Program const& program, bool debug)
{
    // A party healer's projection of every member, once a second in combat (`Combat.heal.projection`).
    LogPartyProjection(bot);
    ProjectionWalk const projections;
    // While the victim is out of a melee damage dealer's reach the rules read, and strike, the enemy beside it.
    Unit* const reachTarget = BotAI::ReachTarget(bot);
    BotRotationDsl::Context ctx(bot, reachTarget ? reachTarget : bot->GetVictim(), *this);
    // The first rule that wanted to cast and what stopped it, for `Combat.rotation.idle`.
    BotRotationState& idleState = StateFor(bot);
    BotStrategy const* const strategy = ResolveRotationCached(bot, idleState).Strategy;
    std::string const& strategyName = strategy ? strategy->Name : _defaultStrategy;
    idleState.IdleWhy.clear();
    idleState.IdleSpell = 0;
    idleState.IdleLine = 0;
    std::string kegRefusal;
    auto noteBlocked = [&idleState, &kegRefusal](std::string why, uint32 blockedSpell, uint32 line)
    {
        if (blockedSpell == SPELL_KEG_SMASH)
            kegRefusal = why;
        if (!idleState.IdleWhy.empty())
            return;
        idleState.IdleWhy = std::move(why);
        idleState.IdleSpell = blockedSpell;
        idleState.IdleLine = line;
    };
    // A gate that passes a matched rule over writes its `not_cast` row, once per spell and gate in a log bucket.
    auto noteGate = [&](char const* gate, char const* why, uint32 key, uint32 blockedSpell, std::string const& spellName, uint32 line, Unit const* at)
    {
        if (StateFor(bot).RefusalLogged.Due((uint64(blockedSpell) << 8) | key))
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", gate).Str("why", why)
                .Str("strategy", strategyName).Str("spell", spellName).Str("site", BOT_ROTATION_SITE).UInt("line", line)
                .Str("target", at ? at->GetName() : std::string()).Emit();
        noteBlocked(gate, blockedSpell, line);
    };

    // A dish eaten for its Well Fed buff holds the casts too, ready or not, until its periodic Become Well Fed has ticked.
    bool const sittingToRecover = !bot->IsInCombat() && !bot->IsStandState()
        && (((sBotQuestMgr->IsDrinking(bot) || sBotQuestMgr->IsEating(bot)) && !IsReadyForCombat(bot) && !HealsFirst(bot))
            || BotConsumables::EatingBeforeTick(bot));

    // Whether a hostile cast target sees the bot, by the core's own test (`Spell::CheckCast`: the line runs from the
    // target to the caster, M2 models ignored; a charge's line ignores none), read once per unit per walk.
    Unit* sightUnit = nullptr;
    bool sightSees = true;
    auto seesForCast = [&](Unit* unit, SpellInfo const* info)
    {
        if (info->HasAttribute(SPELL_ATTR2_IGNORE_LINE_OF_SIGHT) || DisableMgr::IsDisabledFor(DISABLE_TYPE_SPELL, info->Id, nullptr, SPELL_DISABLE_LOS)
            || (unit->IsCreature() && unit->ToCreature()->CanIgnoreLineOfSightWhenCastingOnMe()))
            return true;
        if (info->HasEffect(SPELL_EFFECT_CHARGE) && info->NeedsExplicitUnitTarget())
            return unit->IsWithinLOSInMap(bot, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
        if (sightUnit != unit)
        {
            sightUnit = unit;
            sightSees = unit->IsWithinLOSInMap(bot, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2);
        }
        return sightSees;
    };

    // Asked by a strike at most once a walk.
    std::optional<bool> keepsUpAsked;
    auto const keepsUp = [&]()
    {
        if (!keepsUpAsked)
            keepsUpAsked = sBotDungeonMgr->KeepsUpWithDraw(bot);
        return *keepsUpAsked;
    };

    // Asked by a spell with a cast time at most once a walk.
    std::optional<uint32> thrownAsked;
    auto const thrownInMs = [&]()
    {
        if (!thrownAsked)
            thrownAsked = BotRotationDetail::ThrownInMs(bot);
        return *thrownAsked;
    };

    // The strike a healer keeps its global cooldown for, asked at most once a walk.
    std::optional<uint32> strikeAsked;
    auto const strikeInMs = [&]()
    {
        if (!strikeAsked)
            strikeAsked = BotRotationDetail::CastStrikeInMs(bot);
        return *strikeAsked;
    };

    for (BotRotationDsl::Rule const& rule : program.Rules())
    {
        // The early match reads the target-side gates on the victim, whatever target the previous rule
        // resolved. A `party_member` or `group_tank` rule's health gate is about the
        // ally it is about to resolve, so the early match does not veto that rule: it is matched
        // after the target resolves (a projected band read on the victim refused Life
        // Cocoon whenever the healer had one, and Time Dilation / Blessing of Sacrifice read the
        // tank's projection the same way). The early answer still gates the rule's "heals nothing"
        // line, as before.
        // A row that casts a spell the bot does not have never casts: its guard is not read.
        if (rule.Action.SpellId && rule.Action.Derived == BotRotationDsl::DerivedSpell::None && !bot->HasSpell(rule.Action.SpellId)
            && (rule.Action.Kind == BotRotationDsl::ActionKind::Cast || rule.Action.Kind == BotRotationDsl::ActionKind::CastAt
                || rule.Action.Kind == BotRotationDsl::ActionKind::PetCast))
            continue;

        BotPerf::CountShort<BotPerf::Id::RotationGuardMatch>();
        bool const earlyMatch = BotRotationDsl::Program::EarlyMatch(rule, ctx);
        if (!earlyMatch && rule.Action.Target != BotRotationDsl::TargetKind::PartyMember
            && rule.Action.Target != BotRotationDsl::TargetKind::GroupTank)
            continue;
        // What the rule does may change what the guards after it read.
        ctx.GuardRound = 0;

        BotRotationDsl::Action const& action = rule.Action;

        // Out of combat a bot sitting with a drink or food aura below its `ready` line casts nothing: the
        // cast stands it up (NoteCastPrepared), the aura ends and the drink rule uses the next item - a Holy
        // paladin's Beacon of Light swap burned its 20 Conjured Mana Buns in seconds. `use_item` and
        // `cancel_channel` (the stand-up once ready) still run.
        if (sittingToRecover && (action.Kind == BotRotationDsl::ActionKind::Cast || action.Kind == BotRotationDsl::ActionKind::CastAt
            || action.Kind == BotRotationDsl::ActionKind::PetCast))
            continue;

        // `noop` (the mapper's `DoNothing`) is an idle rule that consumes the tick, and
        // `cancel_cast` (the heal swap's `DoCancelHealForSwap`) drops the in-flight cast; both are
        // id-less and target-less, and both block later rules exactly like a cast.
        if (action.Kind == BotRotationDsl::ActionKind::Noop)
            return true;
        if (action.Kind == BotRotationDsl::ActionKind::CancelCast)
        {
            bot->InterruptNonMeleeSpells(false);
            return true;
        }
        // `cancel_channel` ends the channel / stands the bot up; nothing to cancel falls
        // through to the next rule.
        if (action.Kind == BotRotationDsl::ActionKind::CancelChannel)
        {
            if (!CancelChannel(bot))
                continue;
            return true;
        }

        // `use_item <category>` uses the strongest usable bag item of the category on the bot
        // itself. No item, a cooldown or the item's aura already up falls through to the next rule
        // (the tick is not consumed), like an unresolved cast.
        if (action.Kind == BotRotationDsl::ActionKind::UseItem)
        {
            BotConsumables::Category const category = BotConsumables::Category(action.ItemCategory);
            uint32 itemEntry = 0, itemSpell = 0;
            bool const damagePotion = category == BotConsumables::Category::DamagePotion;
            bool const healPotion = category == BotConsumables::Category::HealPotion;
            bool const health = healPotion || category == BotConsumables::Category::Healthstone;
            BotBurstPlan::Action const healthAction = healPotion ? BotBurstPlan::Action::HealthPotion : BotBurstPlan::Action::Healthstone;
            if (health && GuardItemHeld(bot, healthAction))
                continue;
            if (damagePotion && !idleState.BurstStep && BotBurstOrders::Holds(bot, BotBurstPlan::Action::DamagePotion, 0).value_or(false))
                continue;
            // A damage potion another rule of the rotation names (the pre-key one) is left to that rule while the bot
            // carries a second kind.
            BotConsumables::Choice choice{ .Prefer = action.ItemSpell };
            if (category == BotConsumables::Category::DamagePotion && !action.ItemSpell)
                for (BotRotationDsl::Rule const& named : program.Rules())
                    if (named.Action.Kind == BotRotationDsl::ActionKind::UseItem && named.Action.ItemCategory == action.ItemCategory
                        && named.Action.ItemSpell)
                        choice.Avoid = named.Action.ItemSpell;
            if (BotConsumables::Use(bot, category, bot->IsInCombat(), itemEntry, itemSpell, choice) != BotConsumables::UseResult::Used)
                continue;
            sBotQuestMgr->NoteConsumable(bot, category, itemSpell);
            if (damagePotion)
                BotBurstOrders::NotePress(bot, BotBurstPlan::Action::DamagePotion, itemSpell, !idleState.BurstStep);
            else if (health)
                BotBurstOrders::NotePress(bot, healthAction, itemSpell, true);
            return true;
        }

        // `use_trinket` uses the first ready on-use trinket effect. Nothing ready falls through like an unresolved
        // cast. A use ends the tick even off the global cooldown: an instant cast prepared this tick executes on the
        // spell's next update, and a cast started in the same tick would cancel it.
        if (action.Kind == BotRotationDsl::ActionKind::UseTrinket)
        {
            if (sittingToRecover)
                continue;
            if (!idleState.BurstStep && BotBurstOrders::Holds(bot, BotBurstPlan::Action::Trinket, 0).value_or(false))
                continue;
            uint32 itemEntry = 0, itemSpell = 0;
            if (BotConsumables::UseTrinket(bot, ctx.UnitFor(BotRotationDsl::TargetKind::Victim),
                ctx.UnitFor(BotRotationDsl::TargetKind::LowestAlly), itemEntry, itemSpell)
                != BotConsumables::UseResult::Used)
                continue;
            BotBurstOrders::NotePress(bot, BotBurstPlan::Action::Trinket, itemSpell, !idleState.BurstStep);
            if (debug)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "use_trinket").Str("strategy", strategyName)
                    .UInt("item", itemEntry).UInt("spell", itemSpell).UInt("line", rule.Line).Emit();
            return true;
        }

        if (action.Kind == BotRotationDsl::ActionKind::StartAttack)
        {
            // `start_attack a else b else c`: the first kind that resolves wins (the grammar's own
            // chain), and the bot then swings at it - the same `Attack` + `MoveChase` the row-based
            // walker's engage does, including the mount gate (`Unit::Attack` refuses a mounted bot).
            Unit* target = nullptr;
            for (BotRotationDsl::TargetKind kind : action.Chain)
            {
                target = ctx.UnitFor(kind);
                if (target)
                    break;
            }
            if (!target)
                continue;

            // The posture's engage (dismount, attack, chase).
            BotAI::EngageTarget(bot, target, MoveOwner::Assist, "start_attack");
            if (debug)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "start_attack").Str("strategy", strategyName)
                    .Str("target", target->GetName()).UInt("line", rule.Line).Emit();
            return true;
        }

        // The action's spell: a literal id, or the derived one resolved for *this* bot (a rotation's
        // `cast taunt` is the class taunt, `BotTankTools::ClassTaunt` - one rule, every class). A
        // derived spell the bot does not resolve (below the ability's level, a class with no taunt)
        // is not a match, exactly like an unknown literal id.
        BotPerf::Scope lookupScope(BotPerf::Id::RotationSpellLookup);
        uint32 const spellId = action.Derived == BotRotationDsl::DerivedSpell::None
            ? action.SpellId
            : sBotRotationMgr->ResolveDerivedSpellId(bot, action.Derived);
        if (!spellId)
            continue;

        SpellInfo const* const spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!spellInfo || spellInfo->IsPassive())
            continue;
        if (!bot->HasSpell(spellId))
            continue;

        // Resolve the engine override (Divine Toll -> Hammer of Light, ...) like the player
        // path. resolved before the default target and the gates, because both must read the
        // spell that is actually cast - Divine Toll's 60 s cooldown is always running while its override
        // Hammer of Light is offered, and Divine Toll's DUMMY effects rate it positive (default target:
        // the bot), while Hammer of Light needs an enemy. With no override `castInfo` is `spellInfo`.
        uint32 castId = spellId;
        TriggerCastFlags castFlags = TRIGGERED_NONE;
        SpellInfo const* castInfo = spellInfo;
        {
            // Each druid form offers its own Heart of the Wild in place of the spell; a rotation that names the spell at the
            // victim means the form's (Cat Form's Feral Frenzy), one that names it for anyone else means the one outside a
            // form, and the form is left before the cast below.
            Unit::GetCastSpellInfoResult const resolved = static_cast<Unit const*>(bot)->GetCastSpellInfo(spellInfo);
            if (resolved.SpellInfo && resolved.SpellInfo->Id != spellId
                && (spellId != SPELL_HEART_OF_THE_WILD || action.Target == BotRotationDsl::TargetKind::Victim))
            {
                castId = resolved.SpellInfo->Id;
                castFlags = resolved.TriggerFlag;
                castInfo = resolved.SpellInfo;
            }
        }
        lookupScope.Stop();
        // A passive override is not castable (Radiant Glory: Avenging Wrath 31884 -> the passive
        // Radiant Glory 462048, which only marks the button) - not a match, before the target and gates.
        if (castInfo->IsPassive())
        {
            // A talent can turn the button passive for good (Lifetreading 1217941 on Efflorescence 145205): the rule never
            // casts, which only this debug line shows.
            if (debug && StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 12u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "passive_override")
                    .Str("strategy", strategyName).UInt("spell", spellId).UInt("cast_id", castId).Str("site", BOT_ROTATION_SITE)
                    .UInt("line", rule.Line).Emit();
            continue;
        }
        // The refusal lines name the resolved spell when it differs from the rotation's.
        std::string const gateSpell = castId == spellId
            ? std::to_string(spellId) : Trinity::StringFormat("{} (-> {})", spellId, castId);
        // A seated bot casts only what its seat allows - the core's own answer (SpellInfo::CheckVehicle: the
        // seat's flags against the spell's, Crowley's Horse seat 5106 has no CAN_ATTACK/CAN_CAST bit), not a blanket
        // vehicle check, since some seats do cast. The rule is not a match, so the next one gets the tick; the core
        // would refuse the cast with SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW (215).
        if (bot->GetVehicle() && castInfo->CheckVehicle(bot) != SPELL_CAST_OK)
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 6u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "vehicle_seat")
                    .Str("strategy", strategyName).Str("spell", gateSpell)
                    .UInt("vehicle_entry", bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("vehicle_seat", castId, rule.Line);
            continue;
        }

        // The action's own target: resolved *before* the guard, because the rule's target-side
        // gates (`target_hp_pct`, `target_aura`, `target_enemies_within`, `dot_still_running`)
        // read it - the row walker's `gateTarget`. A kind that resolves to nothing this tick is
        // not a match (the next rule gets its chance), which is the row walker's `continue` for
        // every target kind it could not fill either.
        //
        // `party_member` is the one kind whose *selection* needs the rule's own band
        // (`target_hp_pct <= N`, native's healer rules carry theirs there), so the band is read
        // off the guard before the member is picked. A rule with no band is "no band" (100), never
        // the band an earlier rule of the walk left in the context (the bandless Power Word:
        // Shield row read Pain Suppression's 30).
        if (action.Target == BotRotationDsl::TargetKind::PartyMember
            || (action.TargetExpr && BotRotationDsl::TargetPicksOnIncoming(*action.TargetExpr)))
        {
            ctx.HealBandPct = 100;
            if (rule.Guard)
                BotRotationDsl::FindHealBand(*rule.Guard, ctx.HealBandPct);
        }

        // A generic `at <pointer-gate>` / `at first(...)` target carries its gate expression on the
        // action; a named target resolves through the cached `UnitFor`.
        // The target's gate reads the row's spell: a dispel walk skips a type the row's dispel does not remove.
        ctx.StepSpell = action.SpellId;
        BotPerf::Scope targetScope(BotPerf::Id::RotationTargetResolve);
        Unit* target = action.TargetExpr ? BotRotationDsl::ResolveUnitGate(*action.TargetExpr, ctx)
                                         : ctx.UnitFor(action.Target);
        targetScope.Stop();
        ctx.StepSpell = 0;
        // An interrupt rule's kick goes to the cast the bot is assigned, not only its victim's.
        if (RuleIsInterruptAction(rule))
            if (Unit* const assigned = AssignedKickCaster(bot))
                if (assigned->IsAlive() && ctx.UnitFor(BotRotationDsl::TargetKind::Interruptible) == assigned)
                    target = assigned;
        Unit* castTarget = target;
        if (action.Target == BotRotationDsl::TargetKind::None && !action.TargetExpr)
        {
            // `cast <id>` with no target: the engine's derived default - the current victim when the spell
            // can only target an enemy (its explicit target mask names an enemy and no ally/party/raid; a
            // dummy-effect spell such as Hand of Gul'dan rates positive yet needs one), else the bot when
            // the spell is positive, else the victim (the row walker's own derivation for a step with no
            // condition row). A hostile spell with nothing to cast it on is not a match.
            castTarget = !SpellNeedsEnemyTarget(castInfo) && castInfo->IsPositive()
                ? static_cast<Unit*>(bot)
                : ctx.UnitFor(BotRotationDsl::TargetKind::Victim);
            if (!castTarget)
                continue;
        }
        else if (!target)
        {
            // A `party_member` rule with nobody to heal is the healer's own "heals nothing" line
            //, logged on *change* rather than once per tick: it is the one
            // place both halves of the anti-overheal gate are visible ("nobody is below the band",
            // "a heal is already in flight"), which a human watching the party frame cannot see
            // any other way.
            if (action.Target == BotRotationDsl::TargetKind::PartyMember && earlyMatch)
            {
                HealPick const pick = ResolvePartyHealTarget(bot, ctx.HealBandPct, action.SpellId);
                HealLogState& log = StateFor(bot).HealLog;
                if (log.Reason != pick.Reason)
                {
                    log.SpellId = spellId;
                    log.Target.Clear();
                    log.Reason = pick.Reason;
                    FightSpan(BotEvent("Combat", "heal", "nothing").Bot(bot), bot).Str("reason", pick.Reason).UInt("spell", spellId)
                        .UInt("band_pct", uint32(ctx.HealBandPct)).Emit();
                }
            }
            continue;
        }

        // `StepTarget` stays null for an action that named no target: the target-side gates then
        // read the victim, exactly as they do for a `self`/no-target action.
        ctx.StepTarget = target;
        ctx.StepSpell = action.SpellId;

        ctx.PartyMemberStep = action.Target == BotRotationDsl::TargetKind::PartyMember;
        BotPerf::CountShort<BotPerf::Id::RotationGuardMatch>();
        bool const matched = BotRotationDsl::Program::Match(rule, ctx);
        ctx.PartyMemberStep = false;
        ctx.StepSpell = 0;
        if (!matched)
            continue;
        if (castTarget->IsPlayer() && TargetBars(castInfo, castTarget))
        {
            noteGate("target_bars", "", 65, castId, gateSpell, rule.Line, castTarget);
            continue;
        }
        // A cast at the victim that dies before it lands is begun at the creature beside it that lives longer.
        Unit* dying = nullptr;
        if (action.Kind == BotRotationDsl::ActionKind::Cast && castTarget != bot && castTarget == bot->GetVictim())
            if (Unit* const other = OutlivesCast(bot, castTarget, castInfo))
            {
                // The last of a prison is struck by what lands at once: a member stands in it until then, the bot itself perhaps.
                if (BotAI::PrisonerIn(castTarget, bot->GetGroup()))
                {
                    noteBlocked("prison_dies", castId, rule.Line);
                    continue;
                }
                dying = std::exchange(castTarget, other);
            }
        BotPerf::Scope gatesScope(BotPerf::Id::RotationCastGates);

        // A charge or leap is not started while one is already moving the bot (see
        // `SpellMovesCaster`); the walk goes on to the next rule, which is not a refusal.
        if (bot->HasUnitState(UNIT_STATE_JUMPING | UNIT_STATE_CHARGING) && SpellMovesCaster(castInfo))
            continue;

        // While the bot moves, a spell the core would refuse or break for the move (`Spell::CheckMovement`: a cast time
        // with the Movement interrupt flag, or a channel that does not allow movement, unless the caster may cast it
        // while moving) is not started: the walk goes on to the instants below it in the same tick, and the bot is not
        // turned to face a target for a cast the core refuses with SPELL_FAILED_MOVING. The cast time is the one the core
        // casts with: the caster's cast time modifiers (`WorldObject::ModSpellCastTime`) make a spell instant (Maelstrom
        // Weapon's Lightning Bolt at 5 stacks).
        int32 movingCastTime = 0;
        if (bot->isMoving())
        {
            movingCastTime = int32(castInfo->CalcCastTime());
            if (movingCastTime > 0)
                bot->ModSpellCastTime(castInfo, movingCastTime);
        }
        if (bot->isMoving() && !bot->CanCastSpellWhileMoving(castInfo)
            && ((movingCastTime > 0 && castInfo->InterruptFlags.HasFlag(SpellInterruptFlags::Movement))
                || (castInfo->IsChanneled() && !castInfo->IsMoveAllowedChannel())))
        {
            if (debug && StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 13u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "moving")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("moving", castId, rule.Line);
            continue;
        }

        // A hostile spell at an enemy the bot does not see is not started: the core refuses it with
        // SPELL_FAILED_LINE_OF_SIGHT. The stand (`BotAI::UpdateStandSpot`) walks the bot back into sight, or the target
        // rule (`BotAI::DropSightBlockedVictim`) leaves the enemy for one it sees.
        if (castTarget && castTarget != bot && !castInfo->IsPositive() && !bot->IsFriendlyTo(castTarget)
            && !seesForCast(castTarget, castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 14u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "out_of_sight")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                    .Str("target", castTarget->GetName()).Emit();
            noteBlocked("out_of_sight", castId, rule.Line);
            continue;
        }

        // An aura on the bot refuses this ability (Bladestorm lets the interrupt, the shouts and the defensives through and
        // no attack): the next rule is tried.
        if (action.Kind == BotRotationDsl::ActionKind::Cast && castFlags == TRIGGERED_NONE && bot->IsCastingDisabledFor(castInfo))
        {
            noteGate("casting_disabled", "", 66, castId, gateSpell, rule.Line, castTarget);
            continue;
        }

        // A spell at a hostile unit outside its range is not started: the core refuses it with SPELL_FAILED_OUT_OF_RANGE
        // (`Spell::CheckRange`). A melee step while the bot is still on its way to its victim falls through to the next
        // rule (a gap closer, a ranged filler); the walk brings the victim into reach.
        if (action.Kind == BotRotationDsl::ActionKind::Cast && castTarget && castTarget != bot && !bot->IsFriendlyTo(castTarget)
            && (castInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_CORPSE_MASK)))
        {
            float maxRange = 0.0f, distance = 0.0f;
            if (CastOutOfRange(bot, castTarget, castInfo, maxRange, distance))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 18u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "out_of_range")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                        .Str("target", castTarget->GetName()).Real("distance", distance).Real("max_range", maxRange)
                        .Bool("moving", bot->isMoving()).Emit();
                noteBlocked("out_of_range", castId, rule.Line);
                continue;
            }
        }

        bool const orderedCast = idleState.OrderedCast == spellId;
        bool const orderedGrave = orderedCast && idleState.OrderedGrave;
        // A charging interrupt carries a bot already in its target's melee reach nowhere.
        bool const movesCaster = SpellMovesCaster(castInfo) && !(orderedCast && castTarget && castTarget != bot && bot->IsWithinMeleeRange(castTarget));
        // A damage dealer on the way behind a gather its tank draws runs: what the tank has struck once would turn on it.
        // Interrupts, and what holds a creature off the member, go out. So does a strike without a cast time at a creature in reach that the
        // tank has struck: it costs the way nothing, and `BotThreatPictures::CastAllowed` below refuses what would turn anything on the member.
        auto const strikesHeld = [&]()
        {
            Player* const tank = castTarget && castTarget != bot && castTarget->IsCreature() && !movesCaster && !castInfo->IsChanneled() && !castInfo->CalcCastTime()
                ? sBotDungeonMgr->GetMarchAnchor(bot) : nullptr;
            return tank && BotThreatPictures::Covers(bot) && BotThreatPictures::TankStruck(tank, castTarget);
        };
        if (!orderedCast && !idleState.BurstStep && (!castInfo->IsPositive() || SpellNeedsEnemyTarget(castInfo)) && !castInfo->HasEffect(SPELL_EFFECT_INTERRUPT_CAST)
            && !castInfo->HasAura(SPELL_AURA_MOD_ROOT) && !castInfo->HasAura(SPELL_AURA_MOD_STUN) && !castInfo->HasAura(SPELL_AURA_MOD_CONFUSE) && keepsUp() && !strikesHeld())
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 61u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "gather_draw")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("gather_draw", castId, rule.Line);
            continue;
        }
        if (!orderedCast && BotRotationDetail::HealsFirstScope::Stands() && castTarget && castTarget != bot && !castInfo->HasEffect(SPELL_EFFECT_INTERRUPT_CAST)
            && !castInfo->HasEffect(SPELL_EFFECT_DISPEL) && !castInfo->HasAura(SPELL_AURA_MOD_ROOT) && !castInfo->HasAura(SPELL_AURA_MOD_STUN)
            && !castInfo->HasAura(SPELL_AURA_MOD_CONFUSE) && bot->IsValidAttackTarget(castTarget))
        {
            noteBlocked("heals_first", castId, rule.Line);
            continue;
        }
        // The healer behind that draw stands for no cast on a member in good health: its instants go out from the walk.
        if (!orderedCast && castInfo->IsPositive() && castTarget && castTarget->GetHealthPct() >= BotHealerReach::STAND_BELOW_PCT)
        {
            int32 standMs = int32(castInfo->CalcCastTime());
            if (standMs > 0)
                bot->ModSpellCastTime(castInfo, standMs);
            if (standMs > 0 && sBotDungeonMgr->HealerKeepsUpWithDraw(bot))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 62u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "gather_draw_heal")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
                noteBlocked("gather_draw_heal", castId, rule.Line);
                continue;
            }
        }
        // In a dungeon run a charge or leap at a unit lands where the bot's own walk there would be refused (an
        // un-engaged creature's aggro radius reaches the unit's point: a Shadowy Attendant 12 yd from Baron Silverlaine),
        // so it is not started; a `Group.pull.move_refused` row (kind gap_closer) says so, and the walk goes on.
        if (movesCaster && castTarget && castTarget != bot && bot->GetMap() && bot->GetMap()->IsDungeon()
            && !sBotDungeonMgr->MemberMoveAllowed(bot, castTarget->GetPositionX(), castTarget->GetPositionY(),
                castTarget->GetPositionZ(), "gap_closer"))
        {
            noteBlocked("gap_closer", castId, rule.Line);
            continue;
        }

        // A charge or leap is not started while an encounter's mechanic keeps the bot on a place (Metamorphosis 191427 out of a cover),
        // while it walks out of an encounter cast aimed at it, carries a carried aura's area to its drop or waits on the drop for the aura to end, escapes a hazard, or waits at the edge of harmful ground
        // for its victim to come out: a Charge back to its victim undoes the walk.
        // In the open world, and on such a place out of the target's reach, this includes a charge that the spell's script casts (Felblade).
        bool const placeHeld = !orderedCast && BotLeapLanding::PlaceHeld(bot);
        bool const carriesCaster = movesCaster || (castTarget && castTarget != bot && (!bot->GetMap()->IsDungeon() || (placeHeld && !bot->IsWithinMeleeRange(castTarget)))
            && SpellLandsCaster(castInfo));
        if (carriesCaster && !orderedGrave)
            if (BotAI const* const walker = dynamic_cast<BotAI const*>(bot->GetAI()))
            {
                float dropX = 0.0f;
                float dropY = 0.0f;
                if (walker->IsEncounterWalkingOut() || walker->IsHazardEscaping() || walker->IsChaseHeldAtGround() || walker->GetCarriedSpot(dropX, dropY)
                    || placeHeld)
                {
                    noteGate("walking_out", "", 67, castId, gateSpell, rule.Line, castTarget);
                    continue;
                }
            }

        // On the walk to the creature its order names no charge or leap goes to another one: it carries the bot off the way, into the ground the
        // walk went round, and the walk stops it there.
        if (movesCaster && !orderedCast && castTarget && castTarget != bot)
            if (BotAI const* const striker = dynamic_cast<BotAI const*>(bot->GetAI()); striker && striker->StrikeWalking())
                if (Creature const* const ordered = striker->OrderedKillFirst(); ordered && ordered != castTarget)
                {
                    noteGate("off_ordered_walk", "", 97, castId, gateSpell, rule.Line, castTarget);
                    continue;
                }

        // A charge or leap whose way to its target runs through an announced line or cone (Soul Transfer's beam) is not
        // started: it lands the bot in the shape as it lands.
        if (SpellMovesCaster(castInfo) && castTarget && castTarget != bot
            && BotEncounter::WalkEntersFrontShape(bot, castTarget->GetPositionX(), castTarget->GetPositionY()))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 17u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "through_front_shape")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                    .Str("target", castTarget->GetName()).Emit();
            noteBlocked("through_front_shape", castId, rule.Line);
            continue;
        }

        // In the open world a charge or leap whose way leads into lasting harmful ground is not started: the bot waits for its
        // target at the edge (`BotAI::HoldsChaseAtGround`).
        if (carriesCaster && !orderedGrave && SpellLandsCaster(castInfo) && castTarget && castTarget != bot)
            if (BotAI const* const walker = dynamic_cast<BotAI const*>(bot->GetAI()))
            {
                float landX = 0.0f, landY = 0.0f;
                ChargeLandingPoint(bot, castTarget, castInfo, landX, landY);
                if (walker->WayEntersGround(landX, landY))
                {
                    if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 27u))
                        FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "through_ground")
                            .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                            .Str("target", castTarget->GetName()).Real("land_x", landX).Real("land_y", landY).Emit();
                    noteBlocked("through_ground", castId, rule.Line);
                    continue;
                }
            }

        // A charge or leap that lands inside an engaged encounter's no-go disk (a well that hurts whoever stands in it)
        // is not started, and the walk goes on to the next rule. A leap lands at the target's point, a charge at the
        // target's combat reach on the bot's side (`ChargeLandingPoint`). A bot already standing in the disk's clearance
        // band at its target (in melee of a boss beside the well) is not moved deeper by a charge that lands no more than
        // a yard further in, so that charge is cast.
        if (SpellLandsCaster(castInfo) && castTarget && castTarget != bot)
        {
            BotEncounter::NoGo noGo;
            float landX = 0.0f, landY = 0.0f;
            ChargeLandingPoint(bot, castTarget, castInfo, landX, landY);
            float const clearance = bot->GetCombatReach() + 1.0f;
            if (BotEncounter::ActiveNoGo(bot, noGo)
                && BotEncounter::InsideNoGo(noGo, landX, landY, clearance)
                && (!BotEncounter::InsideNoGo(noGo, bot->GetPositionX(), bot->GetPositionY(), clearance)
                    || std::hypot(landX - noGo.X, landY - noGo.Y) < std::hypot(bot->GetPositionX() - noGo.X, bot->GetPositionY() - noGo.Y) - 1.0f))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 15u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "lands_in_no_go")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                        .Str("target", castTarget->GetName())
                        .Real("target_no_go_yd", std::hypot(castTarget->GetPositionX() - noGo.X, castTarget->GetPositionY() - noGo.Y))
                        .Real("land_no_go_yd", std::hypot(landX - noGo.X, landY - noGo.Y)).Emit();
                noteBlocked("lands_in_no_go", castId, rule.Line);
                continue;
            }
            // Nor one whose way meets a creature that wanders about hurting whoever it touches: the walk goes round it.
            if (!orderedGrave && !bot->IsWithinMeleeRange(castTarget) && BotHazard::ChargeMeetsWanderer(bot, landX, landY, castTarget))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 24u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "meets_wanderer")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                        .Str("target", castTarget->GetName()).Real("land_x", landX).Real("land_y", landY).Emit();
                noteBlocked("meets_wanderer", castId, rule.Line);
                continue;
            }
            // Nor one that rushes through the reach of a creature that strikes at a touch; a teleport passes none.
            if (!orderedGrave && SpellRushesCaster(castInfo) && BotHazard::ChargeMeetsTouch(bot, landX, landY, castTarget))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 32u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "meets_touch")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                        .Str("target", castTarget->GetName()).Real("land_x", landX).Real("land_y", landY).Emit();
                noteBlocked("meets_touch", castId, rule.Line);
                continue;
            }
            // Nor one that breaks off the walk out of a hazard before the bot is out.
            if (BotAI const* const escaper = !orderedGrave && !orderedCast ? dynamic_cast<BotAI const*>(bot->GetAI()) : nullptr; escaper && escaper->IsHazardEscaping())
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 92u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "breaks_escape")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                        .Str("target", castTarget->GetName()).Real("land_x", landX).Real("land_y", landY).Emit();
                noteBlocked("breaks_escape", castId, rule.Line);
                continue;
            }
            // Nor one that has the bot in an area as it strikes, however short the way (a kick that charges from melee reach).
            if (!orderedGrave && BotHazard::ChargeMeetsStrike(bot, landX, landY, sBotLfgMgr->IsPartyTank(bot) ? nullptr : castTarget))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 26u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "lands_in_strike")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                        .Str("target", castTarget->GetName()).Real("land_x", landX).Real("land_y", landY).Emit();
                noteBlocked("lands_in_strike", castId, rule.Line);
                continue;
            }
            // Nor one that lands in lasting ground whose next tick takes more than the bot has to spare. The tank holds its creatures where they are.
            if (!orderedGrave && !sBotLfgMgr->IsPartyTank(bot))
                if (float const tickPct = BotGroundCross::TickPctAt(bot, landX, landY); !BotGroundCross::LandsIn(tickPct, bot->GetHealthPct()))
                {
                    if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 98u))
                        FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "lands_in_ground")
                            .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                            .Str("target", castTarget->GetName()).Real("tick_pct", tickPct).Real("land_x", landX).Real("land_y", landY).Emit();
                    noteBlocked("lands_in_ground", castId, rule.Line);
                    continue;
                }
            // Nor one that lands beside another creature that strikes whoever comes near it. A charge within melee reach still goes up to its target.
            constexpr float ChargeStepYd = 1.0f;
            if (!orderedGrave && (!bot->IsWithinMeleeRange(castTarget) || bot->GetExactDist2d(landX, landY) > ChargeStepYd) && BotHazard::LandsInReach(bot, landX, landY, castTarget))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 27u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "lands_in_reach")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                        .Str("target", castTarget->GetName()).Real("land_x", landX).Real("land_y", landY).Emit();
                noteBlocked("lands_in_reach", castId, rule.Line);
                continue;
            }
            // Nor one out of the healer's reach, into water, or at a creature that walks to the tank by itself.
            if (!orderedCast && !bot->IsWithinMeleeRange(castTarget))
                if (BotAI const* const lander = dynamic_cast<BotAI const*>(bot->GetAI()))
                    if (char const* const refused = lander->RefusedLanding(landX, landY, castTarget->GetPositionZ(), castTarget, false))
                    {
                        noteGate("landing", refused, 79, castId, gateSpell, rule.Line, castTarget);
                        continue;
                    }
            // Nor one that lands inside the area a creature's running cast is about to hit.
            if (!bot->IsWithinMeleeRange(castTarget) && BotHazard::LandsInCastArea(bot, landX, landY))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 25u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "lands_in_cast_area")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                        .Str("target", castTarget->GetName()).Real("land_x", landX).Real("land_y", landY).Emit();
                noteBlocked("lands_in_cast_area", castId, rule.Line);
                continue;
            }
            // Nor one that lands in a liquid that hurts the bot (a flying target over a venom pool): the liquid step-out
            // walks the bot back out at once. A bot in melee reach of its target is not carried far.
            if (!bot->IsImmuneToEnvironmentalDamage() && !bot->IsWithinMeleeRange(castTarget))
            {
                float landZ = bot->GetMap()->GetHeight(bot->GetPhaseShift(), landX, landY, castTarget->GetPositionZ() + 2.0f, true, 50.0f);
                if (!std::isfinite(landZ) || landZ <= INVALID_HEIGHT)
                    landZ = castTarget->GetPositionZ();
                if (BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(bot, landX, landY, landZ); liquid.Contact && liquid.Harmful)
                {
                    if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 19u))
                        FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "lands_in_liquid")
                            .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                            .Str("target", castTarget->GetName()).UInt("liquid", liquid.Entry).Real("land_x", landX).Real("land_y", landY)
                            .Real("land_z", landZ).Emit();
                    noteBlocked("lands_in_liquid", castId, rule.Line);
                    continue;
                }
            }
        }

        if (action.Kind == BotRotationDsl::ActionKind::PetCast)
        {
            Pet* const pet = bot->GetPet();
            if (!pet)
                continue;
            if (Unit* const petTarget = pet->GetVictim())
                castTarget = petTarget;
        }

        if (!castTarget)
            castTarget = bot;

        // A refusal names the `file:line` that made it, once per
        // (bot, spell, reason). The two checks below are the engine's own gates - the spell's own
        // cooldown and the global cooldown - and the cast-result line below carries the core's
        // own result. Without the citation a rotation that casts nothing is a silent no-op.
        // During the route's pack retreat only instants start - a cast-time or channelled
        // spell roots the bot while the retreat's re-aim needs it to move.
        if ((castInfo->IsChanneled() || castInfo->CalcCastTime() > 0) && sBotQuestMgr->IsRetreating(bot))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 5u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "retreat_cast_time")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("retreat_cast_time", castId, rule.Line);
            continue;
        }
        // While the in-instance hazard escape is under way, a spell that would hold the
        // bot in place does not start - the escape cancelled the last one, and a new one would
        // stop the point move again before it launches (MotionMaster runs before the AI tick). While it is urgent nothing goes out.
        // A rooted bot walks nowhere yet: it casts, and the escape cancels the cast when the root ends.
        if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
            ai && ((ai->IsHazardEscapeUrgent() && (!orderedCast || movesCaster)
                && !BotDefensivePlan::GoesOnEscape(BotAI::CastHoldsInPlace(bot, castInfo), movesCaster, castTarget == bot,
                    BotRotationDetail::DefensiveShare(castId), castInfo->CheckShapeshift(bot->GetShapeshiftForm()) != SPELL_CAST_OK))
                || (BotAI::LeavesOnFoot(bot) && BotAI::CastHoldsInPlace(bot, castInfo))))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 7u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "hazard_escape")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("hazard_escape", castId, rule.Line);
            continue;
        }
        // Nor one outside an arena whose ground hurts everyone past its rim: the bot walks back in first.
        if (bot->IsInCombat() && !bot->HasUnitState(UNIT_STATE_ROOT) && BotAI::CastHoldsInPlace(bot, castInfo) && OutsideHurtingArena(bot))
        {
            noteGate("outside_arena", "", 99, castId, gateSpell, rule.Line, castTarget);
            continue;
        }
        // Nor a cast that an ability throwing the bot back breaks before its end: the instants go out meanwhile. What a channel gives before that stays.
        if (!orderedCast && !castInfo->IsChanneled() && bot->IsInCombat())
            if (int32 castMs = int32(castInfo->CalcCastTime()); castMs > 0)
            {
                bot->ModSpellCastTime(castInfo, castMs);
                if (castMs > 0 && uint32(castMs) >= thrownInMs() && BotAI::CastHoldsInPlace(bot, castInfo))
                {
                    noteBlocked("thrown_back", castId, rule.Line);
                    continue;
                }
            }
        // Nor a cast or channel that would still run when a scripted impact the bot stands in is due to be walked out of
        // (`BotHazard::ImpactDueInMs`): the walk would stop it. The instants go out meanwhile.
        if (BotAI::CastHoldsInPlace(bot, castInfo))
        {
            int32 const dueInMs = BotHazard::ImpactDueInMs(bot);
            int32 const holdMs = castInfo->IsChanneled() ? std::max(castInfo->GetDuration(), 0) : int32(castInfo->CalcCastTime());
            if (dueInMs >= 0 && holdMs > dueInMs)
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 23u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "impact_due")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Int("due_in_ms", dueInMs).Int("hold_ms", holdMs)
                        .Str("site", BOT_ROTATION_SITE).Emit();
                noteBlocked("impact_due", castId, rule.Line);
                continue;
            }
        }
        // Nor while the stand walks the bot back into casting reach or sight of its victim: the cast would stop the walk
        // where the victim is still out of reach, and the instants below it still go out on the way.
        if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
            ai && ai->IsStandWalking() && BotAI::CastHoldsInPlace(bot, castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 16u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "stand_walk")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("stand_walk", castId, rule.Line);
            continue;
        }
        // A friendly non-melee cast at another unit is not started while a targeting-interference aura refuses it
        // (the `Spell::CheckCast` test, SPELL_FAILED_VISION_OBSCURED): a target expression the heal selectors do not
        // filter (`first(party_members, ...)`) falls through to the next rule instead of failing every tick.
        if (castTarget && castTarget != bot && bot->IsFriendlyTo(castTarget) && castInfo->DmgClass != SPELL_DAMAGE_CLASS_MELEE
            && !castInfo->HasAttribute(SPELL_ATTR2_IGNORE_LINE_OF_SIGHT) && InterferenceRefuses(bot, castTarget))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 10u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "interference")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("target", castTarget->GetName())
                    .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("interference", castId, rule.Line);
            continue;
        }
        // A redirect hands its caster what it takes off the member: no order and no rule has it pressed by one that falls by it.
        if (Player* const member = castTarget && castTarget != bot ? castTarget->ToPlayer() : nullptr;
            member && castInfo->HasAura(SPELL_AURA_SPLIT_DAMAGE_PCT) && RedirectPressFells(bot, member, castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 90u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "caster_falls")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("target", castTarget->GetName())
                    .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("caster_falls", castId, rule.Line);
            continue;
        }
        // A stun or root at a spread add that a hold covers, or that another bot's tactic order holds, is left to the
        // tactic orders (an area one by its main target: the cast target, or the victim of a spell cast round the bot).
        if (uint32 heldMs = 0; char const* const why = BotEncounter::RotationHoldRefusal(bot,
                castTarget && castTarget != bot ? castTarget : bot->GetVictim(), castInfo, heldMs))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 29u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "tactic_hold")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("reason", why).UInt("held_ms", heldMs)
                    .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("tactic_hold", castId, rule.Line);
            continue;
        }
        // While the named spell itself is on cooldown its button may cast another one in its place (Wild Guardian after Incarnation: Guardian of
        // Ursoc): that one spends nothing of it, and left unused it would take the planned press.
        bool const planned = castId == spellId || bot->GetSpellHistory()->IsReady(spellInfo);
        // A cooldown the party's burst plan names is kept for its window. A row that spends it on a life reads the plan itself
        // (`burst_waits`) beside the danger it answers.
        if (planned && !idleState.BurstStep && !(rule.Guard && ExprReferencesGate(*rule.Guard, BotRotationDsl::G_BurstWaits)
                && (ExprAsksGate(*rule.Guard, BotRotationDsl::G_SelfDeadly) || ExprReferencesGate(*rule.Guard, BotRotationDsl::G_GroupLowestHpPct)))
            && BotBurstOrders::Holds(bot, BotBurstPlan::Action::Spell, BotBurstOrders::PlannedId(bot, spellId, castId)).value_or(false))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 63u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "burst_plan")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("burst_plan", castId, rule.Line);
            continue;
        }
        // A spell of the party's guard plan is kept for its next planned use, unless the member it covers dies without it. A stop the controller
        // ordered now is due.
        if (planned && !idleState.BurstStep && !orderedCast && GuardSpellHeld(bot, spellId, castTarget ? castTarget->ToPlayer() : nullptr))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 64u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "guard_plan")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("guard_plan", castId, rule.Line);
            continue;
        }
        // A heal that reaches the tank waits for its first strike on the creatures that run at it.
        if (!orderedCast && castTarget && castTarget->IsPlayer() && sBotRotationMgr->IsPartyHealer(bot) && SpellHealsOrShields(castInfo)
            && sBotDungeonMgr->HealWaitsForTank(bot, castTarget->ToPlayer(), castInfo))
        {
            noteBlocked("unstruck_pack", castId, rule.Line);
            continue;
        }
        // A heal with a cooldown waits for the strike on the party that is ahead.
        if (planned && !orderedCast && castTarget && bot->GetSpellHistory()->IsReady(castInfo) && HealKept(bot, castInfo, castTarget->ToPlayer()))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 91u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "strike_ahead")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("strike_ahead", castId, rule.Line);
            continue;
        }
        // Its global cooldown is free as a strike on the party that is being cast lands.
        if (planned && !orderedCast && !idleState.BurstStep && BotRotationDetail::WaitsForStrike(bot, castInfo, castTarget ? castTarget->ToPlayer() : nullptr, strikeInMs()))
        {
            noteBlocked("hand_free", castId, rule.Line);
            continue;
        }
        if (!bot->GetSpellHistory()->IsReady(castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 1u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "ready")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("ready", castId, rule.Line);
            continue;
        }
        if (BotAI::GlobalCooldownBars(bot, castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 2u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "gcd")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("gcd", castId, rule.Line);
            continue;
        }

        // A heal of which a part would be overhealing gives way to the rotation's heal that restores more in its time.
        if (planned && !orderedCast && !idleState.BurstStep && action.Kind == BotRotationDsl::ActionKind::Cast && castTarget->IsPlayer() && bot->IsInCombat()
            && sBotRotationMgr->IsPartyHealer(bot) && bot->GetGroup() && bot->GetGroup()->GetMembersCount() <= MAX_GROUP_SIZE)
        {
            bool held = false;
            if (SpellInfo const* const better = BotRotationDetail::BetterHeal(bot, castInfo, castTarget->ToPlayer(), held))
            {
                float const healthPct = castTarget->GetHealthPct();
                if (bot->CastSpell(castTarget, better->Id) == SPELL_CAST_OK)
                {
                    ProjectionWalk::Forget();
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "better_heal").UInt("spell", better->Id).UInt("row_spell", castId)
                        .Str("target", castTarget->GetName()).Real("hp_pct", healthPct).UInt("line", rule.Line).Emit();
                    return true;
                }
            }
            if (held)
            {
                noteBlocked("overheals", castId, rule.Line);
                continue;
            }
        }

        // A major damage cooldown is kept while no damage gets through to the bot's victim (an immunity, an absorb without a
        // limit): its duration would run out on nothing. The rest of the rotation goes on.
        if (action.Kind == BotRotationDsl::ActionKind::Cast && !orderedCast && bot->IsInCombat())
            if (Unit const* const victim = bot->GetVictim(); victim && BotTargetMgr::TakesNoDamage(victim)
                && IsDamageCooldown(bot, rule.Guard, castInfo, castTarget, victim))
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 28u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "victim_takes_no_damage")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("target", victim->GetName()).UInt("target_entry", victim->GetEntry())
                        .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
                noteBlocked("victim_takes_no_damage", castId, rule.Line);
                continue;
            }

        // A major damage cooldown aimed at the victim waits for it to come back into reach: the enemy struck in passing gets the other strikes.
        if (action.Kind == BotRotationDsl::ActionKind::Cast && !orderedCast && reachTarget && castTarget == reachTarget
            && IsDamageCooldown(bot, rule.Guard, castInfo, castTarget, castTarget))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 83u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "victim_out_of_reach")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("target", castTarget->GetName()).UInt("target_entry", castTarget->GetEntry())
                    .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
            noteBlocked("victim_out_of_reach", castId, rule.Line);
            continue;
        }

        // A dispel cure removes every aura of its type, so a target (or the bot itself)
        // carrying a listed do-not-dispel aura of a type this spell covers is not cast on; the rule
        // falls through like any other gate-false. Only an effect that removes something counts: its
        // value with the caster's spell mods is the count `Spell::EffectDispel` removes, so a 0-point
        // effect (Purify 527's disease effect without the talent) does not refuse the cure's live type.
        if (castTarget && castInfo->HasEffect(SPELL_EFFECT_DISPEL) && BotRotationDsl::DoNotDispelAuraOn(castTarget, DISPEL_NONE))
        {
            uint32 covered = 0;
            for (SpellEffectInfo const& effect : castInfo->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_DISPEL)
                    && BotRotationDsl::DispelEffectValue(bot, castInfo, effect, castTarget) > 0.0)
                    covered |= SpellInfo::GetDispelMask(DispelType(effect.MiscValue));
            uint32 listed = 0;
            for (uint32 type = DISPEL_MAGIC; !listed && type < DISPEL_MAX; ++type)
                if (covered & (1u << type))
                    listed = BotRotationDsl::DoNotDispelAuraOn(castTarget, DispelType(type));
            if (listed)
            {
                if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 9u))
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "do_not_dispel")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("target", castTarget->GetName()).UInt("aura", listed)
                        .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
                noteBlocked("do_not_dispel", castId, rule.Line);
                continue;
            }
        }
        // Only the tank opens - a non-tank's hostile spell does not start on a creature that is not already
        // fighting the party while the run's tank is alive (`BotDungeonMgr::OpenAllowed`).
        // An interrupt the controller ordered on the creature opens nothing: the creature is casting at the party.
        bool const orderedKick = castInfo->HasEffect(SPELL_EFFECT_INTERRUPT_CAST) && AssignedKickCaster(bot) == castTarget;
        if (castTarget != bot && !orderedKick && !orderedCast && (!castInfo->IsPositive() || SpellNeedsEnemyTarget(castInfo))
            && !sBotDungeonMgr->OpenAllowed(bot, castTarget, "rotation"))
        {
            noteGate("only_tank_opens", "target", 68, castId, gateSpell, rule.Line, castTarget);
            continue;
        }
        // ... nor on one that this cast would turn on the member: another row, or another creature, takes its place.
        if (castTarget != bot && !orderedKick && !orderedCast && (!castInfo->IsPositive() || SpellNeedsEnemyTarget(castInfo))
            && !BotThreatPictures::CastAllowed(bot, castTarget, castInfo))
        {
            noteGate("threat", "turns", 81, castId, gateSpell, rule.Line, castTarget);
            continue;
        }
        // A member on its way to a gate's spawn away from the puller strikes only what attacks it.
        if (castTarget != bot && !orderedKick && !orderedCast && (!castInfo->IsPositive() || SpellNeedsEnemyTarget(castInfo))
            && !BotGateOrders::AttackAllowed(bot, castTarget))
        {
            noteGate("only_tank_opens", "errand", 76, castId, gateSpell, rule.Line, castTarget);
            continue;
        }
        // The puller of a gather strikes the pack beside its stand's place from that place, not on the way there.
        if (castTarget != bot && !orderedCast && (!castInfo->IsPositive() || SpellNeedsEnemyTarget(castInfo))
            && BotPullApproachOrders::StrikeAwaitsPlace(bot, castTarget))
        {
            noteGate("only_tank_opens", "awaits_place", 77, castId, gateSpell, rule.Line, castTarget);
            continue;
        }
        // Nor does it spend the pull its next draw needs on a creature that is drawn already.
        if (castTarget != bot && !orderedCast && BotPullApproachOrders::KeepsPull(bot, castId, castTarget))
        {
            noteGate("draw", "keeps_pull", 82, castId, gateSpell, rule.Line, castTarget);
            continue;
        }
        // ... nor the global cooldown in which its strike reaches the next pack.
        if (!orderedKick && !orderedCast && (!castInfo->IsPositive() || SpellNeedsEnemyTarget(castInfo))
            && BotPullApproachOrders::KeepsDraw(bot, castInfo, castTarget))
        {
            noteGate("draw", "keeps_draw", 84, castId, gateSpell, rule.Line, castTarget);
            continue;
        }
        // ... nor the power its battle resurrection waits for.
        if (!orderedKick && !orderedCast && BotAfterTankOrders::KeepsRaise(bot, castInfo))
        {
            noteGate("battle_res", "keeps_power", 85, castId, gateSpell, rule.Line, castTarget);
            continue;
        }
        // ... nor on one whose neighbour nobody has pulled a worn proc would strike. While the puller draws a gather that holds for an
        // ordered interrupt too: the neighbour is on its way to the puller, and the proc's hit turns it on the member.
        bool const kickSpills = orderedKick && sBotDungeonMgr->PullGatherPhase(bot) == 1 && !BotPullChainOrders::IsTagger(bot);
        if (castTarget != bot && (kickSpills || (!orderedKick && !orderedCast)) && (!castInfo->IsPositive() || SpellNeedsEnemyTarget(castInfo))
            && !sBotDungeonMgr->ProcOpenAllowed(bot, castTarget, !castInfo->HasAura(SPELL_AURA_MOD_TAUNT) && !castInfo->HasEffect(SPELL_EFFECT_ATTACK_ME)))
        {
            noteGate("only_tank_opens", "worn_proc", 69, castId, gateSpell, rule.Line, castTarget);
            continue;
        }
        // ... nor on what guardians called now would wake or run past: they fight the member's target by themselves.
        std::optional<BotWayRules::Called> const called = bot->GetMap()->IsDungeon() ? CalledBy(bot, castInfo) : std::nullopt;
        if (Unit const* const fought = bot->GetVictim() ? bot->GetVictim() : castTarget != bot && bot->IsValidAttackTarget(castTarget) ? castTarget : nullptr;
            called && fought && !BotWayOrders::SummonsFit(bot, fought, SUMMON_TARGET_YD, *called))
        {
            noteGate("only_tank_opens", "summon", 74, castId, gateSpell, rule.Line, castTarget);
            continue;
        }
        // ... nor on what would notice a totem where it is put down, or walk by while it stands there.
        if (SpellEffectInfo const* const put = bot->GetMap()->IsDungeon() ? PutsDown(castInfo) : nullptr)
        {
            Position place = put->TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER ? bot->GetPosition() : castTarget->GetPosition();
            if (action.Kind == BotRotationDsl::ActionKind::CastAt && action.TargetExpr)
                place = BotRotationDsl::AllyLinkSpot(*action.TargetExpr, ctx).value_or(place);
            else if (put->TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER && put->TargetA.GetDirectionType() != TARGET_DIR_NONE)
            {
                /// How far from its caster a totem without a radius of its own stands (`Spell::SelectImplicitCasterDestTargets`).
                constexpr float BESIDE_YD = 3.0f;
                float const beside = std::max(put->HasRadius(SpellTargetIndex::TargetA) ? put->CalcRadius().Max : BESIDE_YD, bot->GetCombatReach());
                float const bearing = bot->GetOrientation() + put->TargetA.CalcDirectionAngle();
                place.m_positionX += beside * std::cos(bearing);
                place.m_positionY += beside * std::sin(bearing);
            }
            if (!BotWayOrders::StandsUnnoticed(bot, place.GetPositionX(), place.GetPositionY(), place.GetPositionZ(),
                std::max(0, castInfo->CalcDuration(bot)) / 1000.0f, BotWayOrders::SummonedReach(uint32(put->MiscValue))))
            {
                noteGate("only_tank_opens", "put_down", 75, castId, gateSpell, rule.Line, castTarget);
                continue;
            }
        }
        // ... and an area spell does not start where it would reach one (Multi-Shot, Shuriken Storm, a pet's area):
        // any spell with an enemy area (its own or a periodic trigger's - a self aura reads as positive), the
        // tank's too (`AreaOpenAllowed` lets the tank's pack and whatever fights the party through).
        {
            bool casterCentered = false;
            float areaRadius = BotDungeonMgr::EnemyAreaRadius(castInfo, bot, casterCentered);
            // The tank lays its ground (Consecration) before the pack it draws arrives.
            if (casterCentered && areaRadius > 0.0f && !orderedCast && !(sBotLfgMgr->IsPartyTank(bot) && castInfo->HasEffect(SPELL_EFFECT_CREATE_AREATRIGGER))
                && !SelfStrikeReaches(bot, ctx.Source, castInfo, SelfStrikeOf(castInfo), areaRadius))
            {
                noteGate("area_reach", "nobody", 94, castId, gateSpell, rule.Line, bot->GetVictim());
                continue;
            }
            // Nor is a strike round itself, which passes over a creature immune to area damage, spent beside the one the bot is ordered to kill first.
            if (casterCentered && areaRadius > 0.0f && !orderedCast && !sBotLfgMgr->IsPartyTank(bot) && SelfStrikeOf(castInfo) != SelfStrike::None)
                if (BotAI const* const striker = dynamic_cast<BotAI const*>(bot->GetAI()))
                    if (Creature const* const first = striker->OrderedKillFirst(); first && first == bot->GetVictim() && bot->IsWithinMeleeRange(first)
                        && !BotAI::AreaReaches(first))
                    {
                        noteGate("area_reach", "misses_ordered", 96, castId, gateSpell, rule.Line, bot->GetVictim());
                        continue;
                    }
            // A member's chain (Chain Lightning) jumps from its target to any enemy in reach, fighting or not.
            if (areaRadius <= 0.0f && castTarget != bot && !sBotLfgMgr->IsPartyTank(bot))
                areaRadius = ChainJumpYd(castInfo);
            if (areaRadius <= 0.0f)
                areaRadius = AcidRainYd(bot, castInfo);
            // An area that ticks round the caster for the aura's duration moves with it: the walk the caster may make
            // meanwhile is part of what it reaches (`AreaOpenAllowed` says which creatures it counts for). Any member but a melee one stands
            // to cast, and takes a ring that is attached to it (Halo) along on its next steps.
            float walkYd = 0.0f;
            if (areaRadius > 0.0f && BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee && (casterCentered || castTarget == bot) && castInfo->GetDuration() > 0
                && std::any_of(castInfo->GetEffects().begin(), castInfo->GetEffects().end(), [](SpellEffectInfo const& effect)
                    {
                        return effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)
                            || effect.IsAura(SPELL_AURA_AREA_TRIGGER);
                    }))
                walkYd = BOT_FOLLOWING_AREA_WALK_YD;
            else if (areaRadius > 0.0f && casterCentered && WearsRing(castInfo))
                walkYd = BOT_WORN_RING_WALK_YD;
            Unit const* const centre = casterCentered || castTarget == bot ? static_cast<Unit const*>(bot) : castTarget;
            // An area cast at a spot instead of a member lands there.
            Position place = centre->GetPosition();
            if (areaRadius > 0.0f && action.Kind == BotRotationDsl::ActionKind::CastAt && action.TargetExpr)
                place = BotRotationDsl::AllyLinkSpot(*action.TargetExpr, ctx).value_or(GroundSpotInRange(bot, castTarget, castInfo, areaRadius).value_or(place));
            if (areaRadius > 0.0f && !sBotDungeonMgr->AreaOpenAllowed(bot, place.GetPositionX(), place.GetPositionY(),
                    place.GetPositionZ(), areaRadius, "rotation_area", castInfo->Id, true, bot, castTarget,
                    BotAreaReach::MarginYd(walkYd <= 0.0f && BotDungeonMgr::AreaStrikesAtOnce(castInfo)), walkYd))
            {
                noteGate("only_tank_opens", "area", 70, castId, gateSpell, rule.Line, castTarget);
                continue;
            }
            if (walkYd > 0.0f && !AreaClearAtLanding(bot, castInfo, areaRadius, uint32(std::max(0, castInfo->CalcDuration(bot)))))
            {
                noteGate("only_tank_opens", "area_thrown", 98, castId, gateSpell, rule.Line, castTarget);
                continue;
            }
            if (HealLaysOnSleeper(bot, castInfo, castTarget))
            {
                noteGate("only_tank_opens", "set_rain", 80, castId, gateSpell, rule.Line, castTarget);
                continue;
            }
            if (areaRadius > 0.0f && !sBotDungeonMgr->AreaProcsSpare(bot, centre, areaRadius,
                BotAreaReach::ProcLookSec(BotDungeonMgr::AreaStrikesAtOnce(castInfo), std::max(0, castInfo->CalcDuration(bot)) / 1000.0f)))
            {
                noteGate("only_tank_opens", "worn_proc", 69, castId, gateSpell, rule.Line, castTarget);
                continue;
            }
            // Arcane Orb flies past its target to the end of its way and strikes all it passes; with Orb Barrage 384858 an Arcane Barrage
            // launches one too.
            if (castTarget != bot && BotAreaReach::SendsOrb(castInfo->Id == SPELL_ARCANE_ORB, castInfo->Id == SPELL_ARCANE_BARRAGE, bot->HasAura(SPELL_ORB_BARRAGE)))
            {
                float orbRadius = areaRadius;
                if (castInfo->Id != SPELL_ARCANE_ORB)
                {
                    bool centred = false;
                    SpellInfo const* const orb = sSpellMgr->GetSpellInfo(SPELL_ARCANE_ORB, bot->GetMap()->GetDifficultyID());
                    orbRadius = orb ? BotDungeonMgr::EnemyAreaRadius(orb, bot, centred) : 0.0f;
                }
                Position const end = bot->GetFirstCollisionPosition(ARCANE_ORB_WAY_YD, bot->GetRelativeAngle(castTarget));
                float const longYd = bot->GetExactDist(end);
                bool flies = true;
                for (float yd = BotAreaReach::NextOrbYd(0.0f, orbRadius, longYd); flies && yd > 0.0f; yd = BotAreaReach::NextOrbYd(yd, orbRadius, longYd))
                {
                    float const share = yd / longYd;
                    Position const at(bot->GetPositionX() + share * (end.GetPositionX() - bot->GetPositionX()),
                        bot->GetPositionY() + share * (end.GetPositionY() - bot->GetPositionY()), bot->GetPositionZ() + share * (end.GetPositionZ() - bot->GetPositionZ()));
                    // A patrol walks into the orb's way while it flies.
                    flies = sBotDungeonMgr->AreaOpenAllowed(bot, at.GetPositionX(), at.GetPositionY(), at.GetPositionZ(),
                        orbRadius, "rotation_area", castInfo->Id, true, nullptr, nullptr, BotAreaReach::INSTANT_MARGIN_YD)
                        && !sBotDungeonMgr->PatrolComesBy(bot, at.GetPositionX(), at.GetPositionY(), at.GetPositionZ(), orbRadius + BotAreaReach::INSTANT_MARGIN_YD,
                            BotAreaReach::ORB_LOOK_SEC);
                }
                if (!flies)
                {
                    noteGate("only_tank_opens", "orb", 71, castId, gateSpell, rule.Line, castTarget);
                    continue;
                }
            }
            // Strikes round the target from a script, which no effect shows: Rampant Ferocity 391709 with Ferocious Bite and Ravage,
            // Double-Clawed Rake 391700 with Rake.
            float const scriptRadius = (castInfo->Id == SPELL_FEROCIOUS_BITE || castInfo->Id == SPELL_RAVAGE) && bot->HasAura(SPELL_RAMPANT_FEROCITY)
                ? RAMPANT_FEROCITY_YD : castInfo->Id == SPELL_RAKE && bot->HasAura(SPELL_DOUBLE_CLAWED_RAKE) ? DOUBLE_CLAWED_RAKE_YD : 0.0f;
            // Righteous Judgment 414113: Judgment and Hammer of Wrath lay a Consecration where the target stands, which strikes there for
            // its whole duration.
            if ((castInfo->Id == SPELL_JUDGMENT_HOLY || castInfo->Id == SPELL_HAMMER_OF_WRATH_HOLY) && castTarget != bot && bot->HasSpell(SPELL_RIGHTEOUS_JUDGMENT))
            {
                bool centred = false;
                SpellInfo const* const strike = sSpellMgr->GetSpellInfo(SPELL_CONSECRATION_DAMAGE, bot->GetMap()->GetDifficultyID());
                float const groundRadius = strike ? BotDungeonMgr::EnemyAreaRadius(strike, bot, centred) : 0.0f;
                if (groundRadius > 0.0f && !sBotDungeonMgr->AreaOpenAllowed(bot, castTarget->GetPositionX(), castTarget->GetPositionY(),
                        castTarget->GetPositionZ(), groundRadius, "rotation_area", SPELL_CONSECRATION, true, nullptr, nullptr, BotAreaReach::INSTANT_MARGIN_YD))
                {
                    noteGate("only_tank_opens", "ground", 72, castId, gateSpell, rule.Line, castTarget);
                    continue;
                }
            }
            if (scriptRadius > 0.0f && castTarget != bot
                && !sBotDungeonMgr->AreaOpenAllowed(bot, castTarget->GetPositionX(), castTarget->GetPositionY(), castTarget->GetPositionZ(),
                    scriptRadius, "rotation_area", castInfo->Id, true, nullptr, nullptr, BotAreaReach::INSTANT_MARGIN_YD))
            {
                noteGate("only_tank_opens", "script_area", 73, castId, gateSpell, rule.Line, castTarget);
                continue;
            }
        }
        // ... nor where its area reaches the body of a creature that is not hostile and must not be fought
        // (BotAggroMap::IsStrikeHazard): the area lands on it and starts that fight. A creature the spell's own area
        // selection drops (`BotDungeonMgr::AreaSelects`: Dark Harvest and Darkglare reach only the caster's dotted enemies)
        // is not reached.
        {
            bool casterCentered = false;
            float const areaRadius = BotDungeonMgr::EnemyAreaRadius(castInfo, bot, casterCentered);
            Unit* const centre = casterCentered || !castTarget || castTarget == bot ? bot : castTarget;
            if (areaRadius > 0.0f)
            {
                BotPerf::Scope const hazardScope(BotPerf::Id::RotationStrikeHazard);
                int32 const above = sBotConfig->Target.MaxLevelAbove;
                std::list<Creature*> around;
                Trinity::AllWorldObjectsInRange check(centre, areaRadius + 60.0f);
                Trinity::CreatureListSearcher searcher(centre, around, check);
                Cell::VisitGridObjects(centre, searcher, areaRadius + 60.0f);
                Creature const* hazard = nullptr;
                for (Creature const* c : around)
                    if (c != castTarget && BotAggroMap::IsStrikeHazard(c, bot, above)
                        && centre->GetExactDist(c) <= areaRadius + c->GetCombatReach() + 1.0f
                        && BotDungeonMgr::AreaSelects(bot, castInfo, castTarget, const_cast<Creature*>(c)))
                    {
                        hazard = c;
                        break;
                    }
                if (hazard)
                {
                    if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 11u))
                        FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "strike_hazard")
                            .Str("strategy", strategyName).Str("spell", gateSpell).UInt("hazard_entry", hazard->GetEntry())
                            .Real("radius", areaRadius).Real("hazard_yd", centre->GetExactDist(hazard)).Str("site", BOT_ROTATION_SITE)
                            .UInt("line", rule.Line).Emit();
                    noteBlocked("strike_hazard", castId, rule.Line);
                    continue;
                }
            }
        }
        // A spell that throws the bot along its facing (Vengeful Retreat, Fel Rush) is pressed where its landing is free; a retreat
        // turns the bot to a free side.
        std::optional<float> leapFacing;
        if (BotLeapLanding::CarryOf(castInfo).Yd > 0.0f)
        {
            float facing = 0.0f;
            if (char const* const refused = BotLeapLanding::Refused(bot, castInfo, { .Victim = bot->GetVictim() }, facing))
            {
                noteGate("leap_landing", refused, 93, castId, gateSpell, rule.Line, bot->GetVictim());
                continue;
            }
            leapFacing = facing;
        }
        if (castTarget != bot)
        {
            BotAI::FaceForAction(bot, castTarget);
            // A spell whose heal lands later with no explicit target (Verdant
            // Embrace: jump 373514 -> 396557 -> 361195) falls back to the caster's selection
            // (Spell::InitExplicitTargets), as a player's would. A player selects the ally it heals;
            // a bot that never selects heals itself.
            if (castTarget->IsPlayer() && bot->IsFriendlyTo(castTarget))
                bot->SetSelection(castTarget->GetGUID());
        }
        if (BotTravelMgr::OnFlightLeg(bot))
        {
            noteBlocked("on_flight_leg", castId, rule.Line);
            continue;
        }
        // From here on the bot changes what the projections read: its form, and what its cast does.
        ProjectionWalk::Forget();
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        // Ghost Wolf refuses every spell marked not-while-shapeshifted (SPELL_FAILED_NOT_SHAPESHIFT); a player's
        // client leaves the form before such a cast. The kit holds the form while the bot breaks off (`leaving`,
        // the pack retreat); afterwards the first such cast drops it, so the rotation casts again.
        // The aura is the test, not a form id: Ghost Wolf applies two shapeshift effects (forms 16 and 48, both
        // "Ghost Wolf" in SpellShapeshiftForm) and the unit's form is the last one applied, 48.
        if (BotAI::InGhostWolf(bot) && castInfo->CheckShapeshift(bot->GetShapeshiftForm()) != SPELL_CAST_OK
            && !sBotQuestMgr->IsRetreating(bot) && !sBotQuestMgr->IsLeaving(bot))
        {
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "unshift").UInt("form", uint32(bot->GetShapeshiftForm()))
                .Str("strategy", strategyName).UInt("spell", castId).UInt("line", rule.Line).Emit();
            BotAI::LeaveGhostWolf(bot);
        }
        if (castId == SPELL_HEART_OF_THE_WILD && castInfo->CheckShapeshift(bot->GetShapeshiftForm()) != SPELL_CAST_OK)
        {
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "unshift").UInt("form", uint32(bot->GetShapeshiftForm()))
                .Str("strategy", strategyName).UInt("spell", castId).UInt("line", rule.Line).Emit();
            bot->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
        }

        // `cast ... pool` - the rule's gates pass; when the spell costs more power than the bot
        // has, the tick ends on this rule (no lower rule spends the power it waits for; the swing goes on)
        // and one `Combat.rotation.pool` span covers the wait. The cost is the core's own (`CalcPowerCost`,
        // with the bot's modifiers), read before `CastSpell`, so a pooled wait is never a NO_POWER refusal.
        if (action.Pool)
        {
            Powers shortPower = POWER_MANA;
            int32 shortNow = 0;
            int32 shortCost = 0;
            bool shortfall = false;
            for (SpellPowerCost const& cost : castInfo->CalcPowerCost(bot, castInfo->GetSchoolMask()))
                if (cost.Amount > 0 && int32(bot->GetPower(cost.Power)) < cost.Amount)
                {
                    shortfall = true;
                    shortPower = cost.Power;
                    shortNow = int32(bot->GetPower(cost.Power));
                    shortCost = cost.Amount;
                    break;
                }
            if (shortfall)
            {
                BotRotationState& state = StateFor(bot);
                state.Pool.SeenThisTick = true;
                if (state.Pool.Open && (state.Pool.CastId != castId || state.Pool.Line != rule.Line))
                    ClosePoolWait(bot, state, "rule_dropped");
                if (!state.Pool.Open)
                {
                    state.Pool.Open = true;
                    state.Pool.SpellId = spellId;
                    state.Pool.CastId = castId;
                    state.Pool.Line = rule.Line;
                    state.Pool.StartMs = getMSTime();
                    float const regen = bot->GetPowerRegen(shortPower);
                    uint32 const expectedMs = regen > 0.0f ? uint32(float(shortCost - shortNow) * 1000.0f / regen) : 0;
                    FightSpan(BotEvent("Combat", "rotation", "pool").Bot(bot), bot).Str("what", "open").Str("strategy", strategyName)
                        .UInt("spell", spellId).UInt("cast_id", castId).UInt("line", rule.Line).Int("power", int32(shortPower))
                        .Int("power_now", shortNow).Int("cost", shortCost).Real("regen", regen).UInt("expected_ms", expectedMs).Emit();
                }
                return true;
            }
        }

        // The bot's defensive ordered for a hit ahead costs a resource: a cast that would leave too little of it waits until that is fired.
        if (uint32 const kept = sBotRotationMgr->DefensiveLeftShort(bot, castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 30u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "defensive_cost")
                    .Str("strategy", strategyName).Str("spell", gateSpell).UInt("defensive", kept).Str("site", BOT_ROTATION_SITE)
                    .UInt("line", rule.Line).Emit();
            noteBlocked("defensive_cost", castId, rule.Line);
            continue;
        }
        // ... and so does what the next step of the party's burst plan costs.
        if (uint32 const kept = idleState.BurstStep || orderedCast || castInfo->IsPositive() ? 0 : BotBurstOrders::LeftShort(bot, castInfo))
        {
            if (StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 31u))
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "burst_cost")
                    .Str("strategy", strategyName).Str("spell", gateSpell).UInt("step_spell", kept).Str("site", BOT_ROTATION_SITE)
                    .UInt("line", rule.Line).Emit();
            noteBlocked("burst_cost", castId, rule.Line);
            continue;
        }

        // Capture the enemy cast instance this rule is aimed
        // at *before* the kick lands - an instant interrupt clears the victim's cast inside the
        // CastSpell call, and with it the instance the claim and the kick line are keyed on.
        bool const interruptAction = RuleIsInterruptAction(rule);
        Spell* interruptCast = nullptr;
        ObjectGuid interruptCastId;
        uint32 interruptSpellId = 0;
        int64 interruptRemainingMs = 0;
        uint8 interruptRank = BOT_INTERRUPT_NO_RANK;
        if (interruptAction && castTarget && castTarget != bot)
        {
            bool scheduled = false;
            int64 const window = KickWindowFor(bot, castTarget, interruptRank, scheduled);
            interruptCast = FindInterruptibleCast(castTarget, bot, window, interruptRemainingMs);
            if (interruptCast)
            {
                // An instant kick frees the victim's `Spell` inside the CastSpell call, so the
                // instance must be recorded before that call, not read after it.
                interruptCastId = interruptCast->m_castId;
                interruptSpellId = interruptCast->m_spellInfo ? interruptCast->m_spellInfo->Id : 0;
            }
        }

        // Take the claim here, immediately before the cast is issued - never on a mere predicate
        // evaluation. A cast the core then refuses releases it below, so a backup can still kick.
        bool const interruptClaimEnabled = sBotConfig->Rotation.InterruptClaim;
        bool const kickWasAssigned = interruptCast && AssignedKickCaster(bot) == castTarget;
        // An instance with a controller records the kick on its order board at SPELL_CAST_OK (`FireKickOrder`).
        bool const kickOrders = interruptCast && KickOrdersControlled(castTarget);
        if (interruptCast && interruptClaimEnabled && !kickOrders)
            sBotRotationMgr->ClaimInterruptCast(bot, castTarget, interruptCast, interruptRemainingMs);

        // Fault injection (`Bot.Debug.InterruptClaimMiss`): the first taker of a
        // cast claims it but does not cast, simulating a kick that was accepted and then missed.
        // Other bots then log `interrupt-claim-skip`, the claim is freed as `kick-missed` after the
        // grace, and a backup really casts on the same cast instance.
        if (interruptCast && interruptClaimEnabled
            && sBotConfig->Debug.InterruptClaimMiss
            && sBotRotationMgr->InterruptInjectMiss(interruptCastId, interruptRemainingMs))
        {
            sBotRotationMgr->MarkInterruptClaimKicked(castTarget);
            BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "claim_inject").UInt("victim_entry", castTarget->GetEntry())
                .UInt("victim_guid", castTarget->GetGUID().GetCounter()).UInt("cast_id", interruptCastId.GetCounter())
                .UInt("spell", interruptSpellId).UInt("rank", uint32(interruptRank)).UInt("remaining_ms", interruptRemainingMs).Emit();
            continue;
        }

        // A raid buff (Fortitude, Arcane Intellect, Battle Shout, Mark of the Wild, Skyfury) recast while the same
        // members within its reach still lack it waits longer with every repeat (`BotRaidBuffs::RepeatWaitMs`).
        if (spellId == 21562 || spellId == 1459 || spellId == 6673 || spellId == 1126 || spellId == 462854)
        {
            uint32 lacking = 0;
            if (Group const* const group = bot->GetGroup())
            {
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player const* const member = reference.GetSource();
                    if (member && member->IsAlive() && member->GetMap() == bot->GetMap() && bot->GetDistance(member) <= 40.0f
                        && !member->HasAura(spellId))
                        ++lacking;
                }
            }
            else if (!bot->HasAura(spellId))
                lacking = 1;
            uint32 const nowMs = GameTime::GetGameTimeMS();
            BotRaidBuffs::Repeat& last = StateFor(bot).RaidBuffCasts[spellId];
            uint32 const sinceMs = last.Ms ? getMSTimeDiff(last.Ms, nowMs) : 0;
            if (last.Ms && sinceMs < BotRaidBuffs::RepeatWaitMs(last, lacking))
                continue;
            last = BotRaidBuffs::RepeatNoted(last, lacking, sinceMs, nowMs);
        }

        gatesScope.Stop();
        BotPerf::Scope const castScope(BotPerf::Id::RotationCastIssue);
        // An instant spell applies its damage inside `CastSpell`, so the verifier's baseline is read
        // here, before the cast, not after it.
        uint64 const healthBeforeCast = castTarget->GetHealth();
        uint64 const casterHealthBefore = bot->GetHealth();
        // The resource the cast spends, read before it (the cast's verification line carries it).
        int32 const powerBeforeCast = int32(bot->GetPower(bot->GetPowerType()));
        int32 const secondPowerBeforeCast = SecondPower(bot);
        // A cast that clears a pool of deferred damage moves no health and applies no aura: its outcome is the pool, read before it.
        int64 const poolBeforeCast = castId == BotTankTools::DEFER_CLEAR_SPELL ? BotTankTools::DeferredPool(bot) : -1;

        // The party heal line's projection, read before the cast (an instant heal lands
        // inside `CastSpell` and would already be in the member's window), and only when the line
        // will print. `healPick` is the selection as this rule saw it, for the `heal predict:` line.
        bool const partyHeal = action.Target == BotRotationDsl::TargetKind::PartyMember
            || (action.TargetExpr && BotRotationDsl::TargetPicksOnIncoming(*action.TargetExpr));
        HealProjection healProjection;
        HealPick healPick;
        bool healLineDue = false;
        if (partyHeal)
        {
            HealLogState const& log = StateFor(bot).HealLog;
            healLineDue = log.SpellId != spellId || log.Target != castTarget->GetGUID() || !log.Reason.empty();
            if (healLineDue)
            {
                ProjectedHealthPct(bot, castTarget, &healProjection);
                if (debug)
                    healPick = ResolvePartyHealTarget(bot, ctx.HealBandPct, action.SpellId);
            }
        }

        // The override's pre-cast line only under Bot.Rotation.Debug (an accepted override logs below).
        if (castId != spellId && debug)
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "override").UInt("spell", spellId).UInt("cast_id", castId).Emit();
        // A Tiger Palm with no Blackout Combo to spend is the filler below Keg Smash: its row says what Keg Smash had left.
        if (castId == SPELL_TIGER_PALM && bot->HasSpell(SPELL_KEG_SMASH) && !bot->HasAura(SPELL_BLACKOUT_COMBO))
            if (SpellInfo const* const base = sSpellMgr->GetSpellInfo(SPELL_KEG_SMASH, DIFFICULTY_NONE))
            {
                SpellInfo const* const keg = static_cast<Unit const*>(bot)->GetCastSpellInfo(base).SpellInfo;
                SpellHistory const* const history = bot->GetSpellHistory();
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "filler").UInt("spell", castId).UInt("line", rule.Line)
                    .UInt("keg_spell", keg ? keg->Id : 0).Bool("keg_ready", keg && history->IsReady(keg))
                    .Int("keg_charges", history->GetCharges(base->ChargeCategoryId)).Int("keg_max_charges", history->GetMaxCharges(base->ChargeCategoryId))
                    .Int("keg_recharge_ms", history->GetChargeRecoveryRemaining(base->ChargeCategoryId))
                    .Int("keg_recovery_ms", history->GetChargeRecoveryTime(base->ChargeCategoryId))
                    .Int("keg_cooldown_ms", int64(std::chrono::duration_cast<Milliseconds>(history->GetRemainingCooldown(base)).count()))
                    .Str("keg_refused", kegRefusal).Int("power", int32(bot->GetPower(bot->GetPowerType()))).Emit();
            }
        // `ally_link` names a spot, not a member: the spell lands there. So does a group cooldown that is an area on the ground.
        std::optional<Position> linkSpot;
        if (action.Kind == BotRotationDsl::ActionKind::CastAt && action.TargetExpr)
        {
            linkSpot = BotRotationDsl::AllyLinkSpot(*action.TargetExpr, ctx);
            bool casterCentred = false;
            if (!linkSpot)
                linkSpot = GroundSpotInRange(bot, castTarget, castInfo, BotDungeonMgr::EnemyAreaRadius(castInfo, bot, casterCentred));
        }
        else if (rule.Guard && ExprReferencesGate(*rule.Guard, BotRotationDsl::G_GroupCooldownClaimed))
            linkSpot = PartyZoneSpot(bot, castInfo);
        BotThreatPictures::NoteCast(bot, castTarget, castInfo, false);
        if (leapFacing)
            BotLeapLanding::Turn(bot, *leapFacing);
        SpellCastResult const result = linkSpot ? bot->CastSpell(*linkSpot, castId, CastSpellExtraArgs(castFlags)) : castId == spellId
            ? bot->CastSpell(static_cast<WorldObject*>(castTarget), spellId)
            : bot->CastSpell(static_cast<WorldObject*>(castTarget), castId, CastSpellExtraArgs(castFlags));
        ProjectionWalk::Forget();
        if (spellId == 34428 && result == SPELL_CAST_OK) // Victory Rush: its AfterCast heals the caster 10% (118779)
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "victory_rush_heal").UInt("hp_from", casterHealthBefore)
                .UInt("hp_to", bot->GetHealth()).UInt("max_hp", bot->GetMaxHealth())
                .Int("gain", int64(bot->GetHealth()) - int64(casterHealthBefore)).UInt("ten_pct", bot->CountPctFromMaxHealth(10)).Emit();
        if (spellId == 1231411) // per-cast classification of the Recuperate rule (P1)
        {
            char const* const rn = SpellCastResultName(result);
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "recuperate")
                .Str("result", result == SPELL_CAST_OK ? std::string("success") : (rn ? std::string(rn) : std::to_string(uint32(result))))
                .Bool("mounted", bot->IsMounted()).Bool("resting", sBotQuestMgr->IsResting(bot)).Real("hp", bot->GetHealthPct()).Emit();
        }
        if (result == SPELL_CAST_OK)
        {
            NoteConjureCast(bot, spellId);
            BotThreatPictures::NoteCast(bot, castTarget, castInfo, true);
        }
        // A raid haste spell or a cooldown of a minute or more cast in an instance: whether it was a boss fight and
        // whether the pre-pull phase's opener row cast it (the cooldown reserve's and the opener's measure).
        if (result == SPELL_CAST_OK && bot->GetMap() && bot->GetMap()->Instanceable())
        {
            static constexpr uint32 hasteSpells[] = { 80353, 2825, 32182, 390386, 264667 };
            bool const haste = std::find(std::begin(hasteSpells), std::end(hasteSpells), castId) != std::end(hasteSpells);
            uint32 const cooldownMs = std::max(castInfo->RecoveryTime, castInfo->CategoryRecoveryTime);
            bool const opener = rule.Guard && ExprReferencesGate(*rule.Guard, BotRotationDsl::G_PrePullOpener);
            if (opener)
                NotePrePullOpenerCast(bot);
            if (haste || cooldownMs >= 60000 || opener)
            {
                InstanceScript const* const instance = bot->GetInstanceScript();
                Unit* const victimNow = bot->GetVictim();
                FightSpan(BotEvent("Combat", "cooldown", "cast").Bot(bot), bot).UInt("spell", castId).UInt("line", rule.Line)
                    .Bool("haste", haste).Bool("opener", opener).UInt("cooldown_ms", cooldownMs)
                    .Bool("encounter", instance && instance->IsEncounterInProgress()).Bool("in_combat", bot->IsInCombat())
                    .UInt("target_entry", castTarget->ToCreature() ? castTarget->GetEntry() : 0)
                    .UInt("victim_entry", victimNow && victimNow->ToCreature() ? victimNow->GetEntry() : 0).Emit();
            }
        }
        if (result == SPELL_CAST_OK && carriesCaster)
            if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
                ai->NoteMover("spell", spellId);
        if (result == SPELL_CAST_OK && dying)
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "outlives").UInt("spell", castId)
                .Str("target", castTarget->GetName()).UInt("target_guid", castTarget->GetGUID().GetCounter()).Str("dies", dying->GetName())
                .UInt("dies_guid", dying->GetGUID().GetCounter()).Real("dies_hp_pct", dying->GetHealthPct()).UInt("line", rule.Line).Emit();
        // A cast started while the bot walks: what its walk is spent on.
        if (result == SPELL_CAST_OK && bot->isMoving() && bot->IsInCombat())
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "moving_cast").UInt("spell", castId)
                .UInt("line", rule.Line).Emit();
        if (result == SPELL_CAST_OK && castTarget->IsPlayer())
            if (char const* const externalRow = ExternalRowKind(rule))
            {
                // An external row's cast fires its order on the controller's board (or is recorded as the bot's own).
                uint64 const orderId = FireExternalOrder(bot, castTarget, spellInfo);
                FightSpan(BotEvent("Combat", "rotation", "external_cast").Bot(bot), bot).UInt("spell", castId)
                    .Str("target", castTarget->GetName()).UInt("target_guid", castTarget->GetGUID().GetCounter()).UInt("line", rule.Line)
                    .Str("row", externalRow).UInt("order_id", orderId).Real("target_hp_pct", castTarget->GetHealthPct()).Emit();
            }
        if (result == SPELL_CAST_OK && castTarget->IsPlayer() && bot->IsFriendlyTo(castTarget)
            && (castInfo->HasEffect(SPELL_EFFECT_DISPEL) || BotDispelPlan::FindGroupCure(castInfo->Id)))
        {
            // A dispel row's cast fires its order on the controller's board (or is recorded as the bot's own).
            uint64 const orderId = FireDispelOrder(bot, castTarget, castInfo);
            FightSpan(BotEvent("Combat", "rotation", "dispel_cast").Bot(bot), bot).UInt("spell", castId)
                .Str("target", castTarget->GetName()).UInt("target_guid", castTarget->GetGUID().GetCounter()).UInt("line", rule.Line)
                .Str("row", action.TargetExpr && ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_AssignedDispelTarget) ? "assigned" : "own")
                .UInt("order_id", orderId).Emit();
        }
        if (result == SPELL_CAST_OK)
            BotBurstOrders::NotePress(bot, BotBurstPlan::Action::Spell, BotBurstOrders::PlannedId(bot, spellId, castId), !idleState.BurstStep);
        if (result == SPELL_CAST_OK && rule.Guard)
        {
            // A row that reads the projection's gates takes its claim and reports it.
            if (ExprAsksGate(*rule.Guard, BotRotationDsl::G_SelfDeadly))
                OnTimelineDefensiveCast(bot, castInfo);
            else if (ExprReferencesGate(*rule.Guard, BotRotationDsl::G_GroupCooldownClaimed))
                OnTimelineGroupCooldownCast(bot, castInfo);
            else if (castTarget->IsPlayer() && castTarget != bot)
            {
                bool const reservation = action.TargetExpr && (ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_ElemDeadly)
                    || ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_ElemDeadlyByAbility)
                    || ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_AssignedExternalTarget));
                OnTimelineExternalCast(bot, castTarget, castInfo, reservation);
            }
        }
        if (result == SPELL_CAST_OK)
        {
            // An accepted override cast (one line per cast; the pre-cast line is Bot.Rotation.Debug's).
            if (castId != spellId && !debug)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "override").UInt("spell", spellId).UInt("cast_id", castId).Emit();
            // The pooled rule cast - its wait is over.
            if (action.Pool)
            {
                BotRotationState& state = StateFor(bot);
                state.Pool.SeenThisTick = true;
                if (state.Pool.Open)
                    ClosePoolWait(bot, state, state.Pool.CastId == castId && state.Pool.Line == rule.Line ? "cast" : "rule_dropped");
            }

            // Hand the rule's `empower N` rank to the channel; `Spell::update` releases at N.
            if (action.EmpowerRank && castInfo->IsEmpowerSpell())
                for (CurrentSpellTypes type : { CURRENT_CHANNELED_SPELL, CURRENT_GENERIC_SPELL })
                    if (Spell* current = bot->GetCurrentSpell(type))
                        if (current->GetSpellInfo()->Id == castId)
                        {
                            current->SetEmpowerWantedRank(action.EmpowerRank);
                            break;
                        }

            // One line per interrupt actually cast - the acceptance's unit
            // of measurement, keyed on the enemy cast instance (`cast <castKey>`) so the A/B can
            // count kicks per cast. `claim claimed` is a kick this bot claimed; `off` is a kick
            // cast with the claim feature disabled.
            if (interruptCast)
            {
                BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "kick").UInt("victim_entry", castTarget->GetEntry())
                    .UInt("victim_guid", castTarget->GetGUID().GetCounter()).UInt("cast_id", interruptCastId.GetCounter())
                    .UInt("spell", interruptSpellId).UInt("rank", uint32(interruptRank)).UInt("remaining_ms", interruptRemainingMs)
                    .Str("claim", interruptClaimEnabled ? "claimed" : "off").Bool("assigned", kickWasAssigned)
                    .Bool("own_victim", castTarget == bot->GetVictim()).Emit();
                // Stamp the accepted kick so a cast still running
                // after the grace is released as `kick-missed` and a backup can take over.
                if (kickOrders)
                    sBotRotationMgr->FireKickOrder(bot, castTarget, interruptCastId, interruptSpellId, spellId);
                else
                    sBotRotationMgr->MarkInterruptClaimKicked(castTarget);
            }

            // The party heal gets its own line, once per decision change: who
            // healed whom is what a human in the dungeon looks for in the log, and the rotation's
            // generic cast line is behind `Bot.Rotation.Debug`.
            if (partyHeal && healLineDue)
            {
                HealLogState& log = StateFor(bot).HealLog;
                log.SpellId = spellId;
                log.Target = castTarget->GetGUID();
                log.Reason = std::string_view();

                // The projection the pick ranked on, and its terms - the net rate of the
                // member's window (with the window's own damage, healing, hits and span, so a reader
                // can recompute the rate), each enemy cast landing inside the look-ahead, and the
                // melee swings due. The terms are omitted with the key at 0 (projected = now).
                HealProjection const& p = healProjection;
                bool const predicting = sBotHealPredict->IsEnabled();
                std::string incoming;
                std::string predicted;
                if (predicting)
                {
                    for (HealProjection::Cast const& cast : p.Casts)
                    {
                        if (!cast.Source)
                            incoming += Trinity::StringFormat("{}{:.0f}% spell {} from '{}' in {:.1f} s{}{}{}",
                                incoming.empty() ? "" : " + ", cast.Pct, cast.SpellId, cast.Caster, cast.InSeconds,
                                cast.LandsInSeconds > cast.InSeconds + 0.05f
                                    ? Trinity::StringFormat(", hit in {:.1f} s", cast.LandsInSeconds) : std::string(),
                                cast.Learned ? " learned" : "", cast.Halved ? " halved" : "");
                        else
                            predicted += Trinity::StringFormat("{}{:.0f}% spell {} from '{}' ({}) on '{}' in {:.1f} s, hit in {:.1f} s{}{}{}",
                                predicted.empty() ? "" : " + ", cast.Pct, cast.SpellId, cast.Caster, cast.Source,
                                castTarget->GetName(), cast.InSeconds, cast.LandsInSeconds,
                                cast.SplitOver > 1 ? Trinity::StringFormat(" split over {}", cast.SplitOver) : std::string(),
                                cast.Learned ? " learned" : "", cast.Halved ? " halved" : "");
                    }
                    if (p.Swings > 0.0f)
                        incoming += Trinity::StringFormat("{}swing {:.0f}% ({:.4g} swings)", incoming.empty() ? "" : " + ",
                            p.SwingPct, p.Swings);
                }
                {
                    BotEvent ev("Combat", "heal", "cast");
                    FightSpan(ev.Bot(bot), bot).Str("target", castTarget->GetName()).UInt("spell", spellId).UInt("band_pct", uint32(ctx.HealBandPct))
                        .Real("now_pct", p.NowPct).Real("projected_pct", p.ProjectedPct)
                        .Bool("heals_for_more", HealsForMore(bot, spellId, castTarget));
                    if (predicting)
                        ev.Real("net_pct_per_sec", p.NetPctPerSec).UInt("window_hits", p.WindowHits).Real("window_damage_pct", p.WindowDamagePct)
                            .Real("window_heal_pct", p.WindowHealPct).Real("window_s", p.WindowSeconds).Str("incoming", incoming);
                    // Which side of the loss term won, and the SmartAI predicted casts.
                    if (predicting && p.IncomingPredict)
                        ev.Real("loss_pct", p.LossPct).Real("rate_loss_pct", p.RateLossPct).Real("damage_rate_pct_per_sec", p.DamageRatePctPerSec)
                            .Real("look_ahead_s", float(sBotHealPredict->GetPredictMs()) / 1000.0f).Real("due_pct", p.EventsLossPct)
                            .Real("heal_rate_pct_per_sec", p.HealRatePctPerSec).Str("predicted", predicted)
                            .Real("arriving_pct", p.ArrivingPct).UInt("arriving", p.Arriving).Real("periodic_pct", p.PeriodicPct)
                            .Real("stagger_pct", p.StaggerPct).Real("own_shield_pct", p.OwnShieldPct).UInt("own_heal_spell", p.OwnHealSpell)
                            .Real("own_heal_pct", p.OwnHealPct).Real("health_share", p.HealthShare);
                    ev.Emit();
                }

                // The projection changed the pick: the health now alone would have healed another member.
                if (debug && healPick.Target == castTarget && healPick.NowPick && healPick.NowPick != castTarget)
                    FightSpan(BotEvent("Combat", "heal", "predict").Bot(bot), bot).Str("target", castTarget->GetName())
                        .Real("now_pct", healPick.TargetNowPct).Real("projected_pct", healPick.TargetProjectedPct)
                        .Str("over", healPick.NowPick->GetName()).Real("over_now_pct", healPick.NowPickNowPct)
                        .Real("over_projected_pct", healPick.NowPickProjectedPct).Emit();
            }

            // The peel chain gets its own line: a `Taunt` on the enemy that is
            // on a party member, or an `Intervene`-style peel onto the dying member, is exactly
            // what the strategy A/B counts.
            if ((action.Target == BotRotationDsl::TargetKind::Untaunted
                 || action.Target == BotRotationDsl::TargetKind::LowestAlly) && castTarget)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "peel").Str("strategy", strategyName)
                    .UInt("spell", spellId).Str("target", castTarget->GetName()).UInt("target_entry", castTarget->GetEntry())
                    .Real("target_hp", castTarget->GetHealthPct())
                    .Str("on", action.Target == BotRotationDsl::TargetKind::Untaunted && castTarget->GetVictim()
                        ? castTarget->GetVictim()->GetName() : std::string()).Emit();

            if (debug)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "cast").Str("strategy", strategyName)
                    .UInt("spell", spellId).Str("target", castTarget->GetName()).UInt("line", rule.Line).Emit();

            // A summon-pet cast logs the pet state the rotation's `has_pet`/`pet_is_summon_of`
            // gates read on this tick (`summon-of` is the gate's answer for this spell): a
            // re-summon while the pet is out names which gate passed.
            if (debug && spellInfo->HasEffect(SPELL_EFFECT_SUMMON_PET))
            {
                Pet* const pet = bot->GetPet();
                std::string marks;
                for (uint32 mark : { 17735u, 19647u, 30213u, 3110u })
                    marks += Trinity::StringFormat(" {}={}", mark, pet && pet->HasSpell(mark) ? 1 : 0);
                uint32 summonEntry = 0;
                for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                    if (effect.IsEffect(SPELL_EFFECT_SUMMON_PET))
                        summonEntry = uint32(effect.MiscValue);
                marks += Trinity::StringFormat(" summon-of={}", pet && summonEntry && pet->GetEntry() == summonEntry ? 1 : 0);
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "pet_probe").Str("strategy", strategyName)
                    .UInt("spell", spellId).UInt("line", rule.Line).Str("pet_guid", bot->GetPetGUID().ToString())
                    .Bool("resolved", pet != nullptr).UInt("pet_entry", pet ? pet->GetEntry() : 0).Bool("alive", pet && pet->IsAlive())
                    .Bool("in_world", pet && pet->IsInWorld()).Bool("loading", pet && pet->IsLoading())
                    .UInt("pet_spells", pet ? uint32(pet->m_spells.size()) : 0).Str("marks", marks).Emit();
            }

            // Queue the ground-truth check for this accepted cast.
            QueueCastVerification(bot, castTarget, castId, castInfo, BOT_ROTATION_SITE, healthBeforeCast, powerBeforeCast, secondPowerBeforeCast, poolBeforeCast);
            return true;
        }

        // The kick never started (range, line of sight, silenced, dead, ...):
        // release the claim so a backup gets its turn rather than the cast being left unkicked
        // behind a stale claim.
        if (interruptCast && interruptClaimEnabled && !kickOrders)
            sBotRotationMgr->ReleaseInterruptClaim(castTarget, "cast-failed");
        {
            char const* const refusedName = SpellCastResultName(result);
            noteBlocked(refusedName ? refusedName : std::to_string(uint32(result)), castId, rule.Line);
        }

        // The core's own refusal, named. The result is the core's
        // `Spell::CheckCast` (`Spell.cpp:5745`, reached through `WorldObject::CastSpell`,
        // `Object.cpp:2222`); the site is this call. One line per (bot, spell) per 5 s bucket, so a
        // rotation that keeps asking for an impossible cast does not flood and a lasting refusal stays visible.
        bool logRefusal;
        if (result == SPELL_FAILED_NO_POWER)
        {
            uint32 const bucket = getMSTime() / 5000u + 1;
            uint32& stored = StateFor(bot).NoPowerLogBucket[castId];
            logRefusal = stored != bucket;
            stored = bucket;
        }
        else
            logRefusal = StateFor(bot).RefusalLogged.Due((uint64(castId) << 8) | 3u);
        if (logRefusal)
        {
            char const* const resultName = SpellCastResultName(result);
            BotEvent refused("Combat", "rotation", "cast_refused");
            FightSpan(refused.Bot(bot), bot).Str("strategy", strategyName).Str("spell", gateSpell)
                .Str("result", resultName ? resultName : "unmapped result").UInt("result_id", uint32(result))
                .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line)
                .Str("target", castTarget ? castTarget->GetName() : std::string()).Bool("target_friendly", castTarget && bot->IsFriendlyTo(castTarget));
            if (result == SPELL_FAILED_NO_POWER)
            {
                // Which power is short, and by how much.
                Powers const pt = bot->GetPowerType();
                refused.Int("power", int(pt)).UInt("power_now", bot->GetPower(pt)).UInt("power_max", bot->GetMaxPower(pt));
                int p2 = -1;
                for (uint32 p = 0; p < MAX_POWERS; ++p)
                    if (Powers(p) != pt && bot->GetPowerIndex(Powers(p)) < MAX_POWERS_PER_CLASS && bot->GetMaxPower(Powers(p)) > 0)
                    {
                        p2 = int(p);
                        break;
                    }
                if (p2 >= 0)
                    refused.Int("power2", p2).UInt("power2_now", bot->GetPower(Powers(p2))).UInt("power2_max", bot->GetMaxPower(Powers(p2)));
                else
                    refused.Int("power2", -1).UInt("power2_now", 0).UInt("power2_max", 0);
                std::string cost;
                for (SpellPowerCost const& c : castInfo->CalcPowerCost(bot, castInfo->GetSchoolMask()))
                    cost += Trinity::StringFormat("{}{}:{}", cost.empty() ? "" : " ", int(c.Power), c.Amount);
                refused.Str("cost", cost);
            }
            refused.Emit();
        }
        else if (castId != spellId && debug)
        {
            // Under Bot.Rotation.Debug an override cast prints its pre-cast line on every attempt; its
            // refusal is closed the same way when the throttled REFUSED line was written earlier (without the debug key neither line is written, so the override follows the refusal throttle).
            char const* const resultName = SpellCastResultName(result);
            FightSpan(BotEvent("Combat", "rotation", "cast_refused").Bot(bot), bot).Bool("again", true).Str("strategy", strategyName)
                .Str("spell", gateSpell).Str("result", resultName ? resultName : "unmapped result").UInt("result_id", uint32(result))
                .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
        }
    }

    return false;
}
