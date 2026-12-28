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

/*
 * Scripts for spells with SPELLFAMILY_PALADIN and SPELLFAMILY_GENERIC spells used by paladin players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_pal_".
 */

#include "BotEventLog.h"
#include "GatheredHitRules.h"
#include "HolyPaladinRules.h"
#include "Item.h"
#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CommonPredicates.h"
#include "CellImpl.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "Log.h"
#include "Group.h"
#include "GridNotifiersImpl.h"
#include "ListUtils.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Random.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "spell_paladin_sacrifice.h"
#include "WorldSession.h"
#include <algorithm>
#include <array>
#include <span>
#include <vector>

enum PaladinSpells
{
    SPELL_PALADIN_A_JUST_REWARD_HEAL             = 469413,
    SPELL_PALADIN_ARDENT_DEFENDER_HEAL           = 66235,
    SPELL_PALADIN_ART_OF_WAR_RESET               = 406086,
    SPELL_PALADIN_LIGHT_WITHIN_WAVE_TALENT       = 1261159,
    SPELL_PALADIN_LIGHT_WITHIN_WAVE              = 1261160,
    SPELL_PALADIN_HIGHLORDS_JUDGMENT_MASTERY     = 267316,
    SPELL_PALADIN_HIGHLORDS_JUDGMENT_DAMAGE      = 383921,
    SPELL_PALADIN_BOUNDLESS_JUDGMENT             = 405278,
    SPELL_PALADIN_ZEALOUS_VINDICATION            = 431463,
    SPELL_PALADIN_LIGHTS_GUIDANCE                = 427445,
    SPELL_PALADIN_HOW_OVERRIDE_DIVINE_TOLL_SOURCE = 1241410,
    SPELL_PALADIN_HOW_DIVINE_TOLL                = 1279408,
    SPELL_PALADIN_AVENGERS_SHIELD                = 31935,
    SPELL_PALADIN_BLESSED_WORD                   = 1301732,
    SPELL_PALADIN_AVENGING_WRATH                 = 31884,
    SPELL_PALADIN_LAY_ON_HANDS                   = 633,
    SPELL_PALADIN_SENTINEL                       = 389539,
    SPELL_PALADIN_GLORY_OF_THE_VANGUARD          = 1267203,
    SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BUFF     = 1268810,
    SPELL_PALADIN_GLORY_OF_THE_VANGUARD_HOLY_POWER_TALENT = 1267211,
    SPELL_PALADIN_GLORY_OF_THE_VANGUARD_VALOR_TALENT = 1267215,
    SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BOLT     = 1269175,
    SPELL_PALADIN_GLORY_OF_THE_VANGUARD_VALOR    = 1269179,
    SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BLAZE    = 1269224,
    SPELL_PALADIN_GLORY_OF_THE_VANGUARD_ENERGIZE = 1307639,
    SPELL_PALADIN_GRAND_CRUSADER                 = 85043,
    SPELL_PALADIN_GRAND_CRUSADER_BUFF            = 85416,
    SPELL_PALADIN_BEACON_OF_FAITH                = 156910,
    SPELL_PALADIN_BEACON_OF_LIGHT                = 53563,
    SPELL_PALADIN_BEACON_OF_LIGHT_HEAL           = 53652,
    SPELL_PALADIN_BEACON_OF_THE_LIGHTBRINGER     = 197446,
    SPELL_PALADIN_BLADE_OF_JUSTICE               = 184575,
    SPELL_PALADIN_BLADE_OF_VENGEANCE             = 403826,
    SPELL_PALADIN_BLESSING_OF_FREEDOM            = 1044,
    SPELL_PALADIN_BLINDING_LIGHT_EFFECT          = 105421,
    SPELL_PALADIN_CONCENTRACTION_AURA            = 19746,
    SPELL_PALADIN_CONSECRATION_DEBUFF            = 204242,
    SPELL_PALADIN_BLESSED_HAMMER                 = 204019,
    SPELL_PALADIN_BLESSED_HAMMER_DAMAGE          = 204301,
    SPELL_PALADIN_CONSECRATION                   = 26573,
    SPELL_PALADIN_CONSECRATION_DAMAGE            = 81297,
    SPELL_PALADIN_CONSECRATION_PROTECTION_AURA   = 188370,
    SPELL_PALADIN_CRUSADING_STRIKES_ENERGIZE     = 406834,
    SPELL_PALADIN_CRUSADING_STRIKES_MARKER       = 406833,
    SPELL_PALADIN_CRUSADING_STRIKES_DAMAGE       = 408385,
    SPELL_PALADIN_DIVINE_AUXILIARY_ENERGIZE      = 408386,
    SPELL_PALADIN_DIVINE_AUXILIARY_TALENT        = 406158,
    SPELL_PALADIN_DIVINE_PURPOSE_TRIGGERED       = 223819,
    SPELL_PALADIN_RETRIBUTION_DIVINE_PURPOSE     = 408459,
    SPELL_PALADIN_CRUSADE_DIVINE_PURPOSE_BUFF    = 408458, // free-spender buff of Retribution's Divine Purpose 408459
    SPELL_PALADIN_DIVINE_SHIELD                  = 642,
    SPELL_PALADIN_DIVINE_STEED_HUMAN             = 221883,
    SPELL_PALADIN_DIVINE_STEED_DWARF             = 276111,
    SPELL_PALADIN_DIVINE_STEED_DRAENEI           = 221887,
    SPELL_PALADIN_DIVINE_STEED_DARK_IRON_DWARF   = 276112,
    SPELL_PALADIN_DIVINE_STEED_BLOODELF          = 221886,
    SPELL_PALADIN_DIVINE_TOLL                    = 375576,
    SPELL_PALADIN_DIVINE_RESONANCE_PULSE         = 386731,
    SPELL_PALADIN_JUDGMENT_RET                   = 20271,
    SPELL_PALADIN_JUDGMENT_RET_DIVINE_TOLL       = 406957,
    SPELL_PALADIN_DIVINE_STEED_TAUREN            = 221885,
    SPELL_PALADIN_DIVINE_STEED_ZANDALARI_TROLL   = 294133,
    SPELL_PALADIN_DIVINE_STEED_LF_DRAENEI        = 363608,
    SPELL_PALADIN_DIVINE_STORM_DAMAGE            = 224239,
    SPELL_PALADIN_ENDURING_LIGHT                 = 40471,
    SPELL_PALADIN_ENDURING_JUDGEMENT             = 40472,
    SPELL_PALADIN_ETERNAL_FLAME                  = 156322,
    SPELL_PALADIN_WORD_OF_GLORY_RANK_2           = 315921,
    SPELL_PALADIN_GUIDED_PRAYER                  = 404357,
    SPELL_PALADIN_EXECUTION_SENTENCE_DAMAGE      = 387113,
    SPELL_PALADIN_EXECUTION_SENTENCE_11_SECONDS  = 406919,
    SPELL_PALADIN_EXECUTION_SENTENCE_8_SECONDS   = 386579,
    SPELL_PALADIN_EXECUTIONERS_WILL              = 406940,
    SPELL_PALADIN_EXPURGATION                    = 383346,
    SPELL_PALADIN_EYE_FOR_AN_EYE_TRIGGERED       = 205202,
    SPELL_PALADIN_FINAL_STAND                    = 204077,
    SPELL_PALADIN_FINAL_STAND_EFFECT             = 204079,
    SPELL_PALADIN_FINAL_VERDICT                  = 383329,
    SPELL_PALADIN_FORBEARANCE                    = 25771,
    SPELL_PALADIN_GOLDEN_PATH_TALENT             = 377128,
    SPELL_PALADIN_GOLDEN_PATH_HEAL               = 377129,
    SPELL_PALADIN_GUARDIAN_OF_ANCIENT_KINGS      = 86659,
    SPELL_PALADIN_HAMMER_OF_JUSTICE              = 853,
    SPELL_PALADIN_HAMMER_OF_THE_RIGHTEOUS_AOE    = 88263,
    SPELL_PALADIN_HAMMER_OF_LIGHT_READY_PROT     = 1246643,
    SPELL_PALADIN_LIGHTS_DELIVERANCE_STACKS      = 433674,
    SPELL_PALADIN_LIGHTS_DELIVERANCE_FREE        = 433732,
    SPELL_PALADIN_HAMMER_OF_LIGHT_READY_RET      = 427441,
    SPELL_PALADIN_WAKE_OF_ASHES                  = 255937,
    SPELL_PALADIN_SHAKE_THE_HEAVENS_PERIODIC     = 431536,
    SPELL_PALADIN_SHAKE_THE_HEAVENS_HAMMER       = 431398,
    SPELL_PALADIN_HAND_OF_SACRIFICE              = 6940,
    SPELL_PALADIN_HOLY_MENDING                   = 64891,
    SPELL_PALADIN_HOLY_POWER_ARMOR               = 28790,
    SPELL_PALADIN_HOLY_POWER_ATTACK_POWER        = 28791,
    SPELL_PALADIN_HOLY_POWER_SPELL_POWER         = 28793,
    SPELL_PALADIN_HOLY_POWER_MP5                 = 28795,
    SPELL_PALADIN_HOLY_PRISM_AREA_BEAM_VISUAL    = 121551,
    SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY         = 114871,
    SPELL_PALADIN_HOLY_PRISM_TARGET_ENEMY        = 114852,
    SPELL_PALADIN_HOLY_PRISM_TARGET_BEAM_VISUAL  = 114862,
    SPELL_PALADIN_HOLY_RITUAL_HEAL               = 199423,
    SPELL_PALADIN_HOLY_RITUAL_TALENT             = 199422,
    SPELL_PALADIN_HOLY_SHOCK                     = 20473,
    SPELL_PALADIN_HOLY_SHOCK_DAMAGE              = 25912,
    SPELL_PALADIN_HOLY_SHOCK_HEALING             = 25914,
    SPELL_PALADIN_HOLY_LIGHT                     = 82326,
    SPELL_PALADIN_INFUSION_OF_LIGHT              = 54149,
    SPELL_PALADIN_DIVINE_REVELATIONS             = 387808,
    SPELL_PALADIN_DIVINE_REVELATIONS_ENERGIZE    = 387812,
    SPELL_PALADIN_JUDGMENT_HOLY                  = 275773,
    SPELL_PALADIN_HAMMER_OF_WRATH_HOLY           = 1241413,
    SPELL_PALADIN_SEEK_DELIVERANCE               = 1271016,
    SPELL_PALADIN_IMMUNE_SHIELD_MARKER           = 61988, // Serverside
    SPELL_PALADIN_ITEM_HEALING_TRANCE            = 37706,
    SPELL_PALADIN_JUDGMENT_GAIN_HOLY_POWER       = 220637,
    SPELL_PALADIN_JUDGMENT_OF_JUSTICE_TALENT     = 403495,
    SPELL_PALADIN_JUDGMENT_OF_JUSTICE            = 408383,
    SPELL_PALADIN_JUDGMENT_RANK_3                = 315867,
    SPELL_PALADIN_LIGHT_HAMMER_COSMETIC          = 122257,
    SPELL_PALADIN_LIGHT_HAMMER_DAMAGE            = 114919,
    SPELL_PALADIN_LIGHT_HAMMER_HEALING           = 119952,
    SPELL_PALADIN_LIGHT_HAMMER_PERIODIC          = 114918,
    SPELL_PALADIN_RIGHTEOUS_DEFENSE_TAUNT        = 31790,
    SPELL_PALADIN_RIGHTEOUS_JUDGMENT             = 414113,
    SPELL_PALADIN_RIGHTEOUS_VERDICT_AURA         = 267611,
    SPELL_PALADIN_SEAL_OF_RIGHTEOUSNESS          = 25742,
    SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS_ARMOR  = 132403,
    SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS        = 53600,
    SPELL_PALADIN_HOLY_SHIELD_OF_THE_RIGHTEOUS_MANA = 1270617,
    SPELL_PALADIN_WORD_OF_GLORY                  = 85673,
    SPELL_PALADIN_FAITHS_ARMOR_BUFF              = 379017,
    SPELL_PALADIN_SHIELD_OF_VENGEANCE_DAMAGE     = 184689,
    SPELL_PALADIN_TEMPLAR_VERDICT_DAMAGE         = 224266,
    SPELL_PALADIN_T30_2P_HEARTFIRE_DAMAGE        = 408399,
    SPELL_PALADIN_T30_2P_HEARTFIRE_HEAL          = 408400,
    SPELL_PALADIN_WAKE_OF_ASHES_STUN             = 255941,
    SPELL_PALADIN_ZEAL_AURA                      = 269571
};

/// AreaTriggerAI data: the Consecration strikes on its own timer, not on the paladin's aura
constexpr uint32 DATA_PALADIN_CONSECRATION_OWN_TICKS = 1;

enum PaladinCovenantSpells
{
    SPELL_PALADIN_ASHEN_HALLOW                   = 316958,
    SPELL_PALADIN_ASHEN_HALLOW_DAMAGE            = 317221,
    SPELL_PALADIN_ASHEN_HALLOW_HEAL              = 317223,
    SPELL_PALADIN_ASHEN_HALLOW_ALLOW_HAMMER      = 330382
};

enum PaladinSpellVisualKit
{
    PALADIN_VISUAL_KIT_DIVINE_STORM              = 73892
};

enum PaladinSpellVisual
{
    PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE       = 83731,
    PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE_CRIT  = 83881,
    PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL         = 83732,
    PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL_CRIT    = 83880
};

enum PaladinSpellLabel
{
    SPELL_LABEL_PALADIN_T30_2P_HEARTFIRE         = 2598
};

// Holy Paladin talents that had no handler (Lightsmith hero tree and the Holy class tree).
namespace Paladin1169
{
    constexpr uint32 SPELL_BEACON_OF_THE_SAVIOR_TALENT   = 1244878;
    constexpr uint32 SPELL_BEACON_OF_THE_SAVIOR          = 1244893;
    constexpr uint32 SPELL_BEACON_OF_THE_SAVIOR_ABSORB   = 1245369;
    constexpr uint32 SPELL_BEACON_OF_THE_SAVIOR_SHIELDS  = 1245368;
    constexpr uint32 SPELL_SELFLESS_HEALER_HOLY          = 469434;
    constexpr uint32 SPELL_SELFLESS_HEALER_HEAL          = 469435;
    constexpr uint32 SPELL_FLASH_OF_LIGHT                = 19750;
    constexpr uint32 SPELL_VALIANCE                      = 432919;
    constexpr uint32 SPELL_HOLY_BULWARK                  = 432459;
    constexpr uint32 SPELL_SOLIDARITY                    = 432802;
    constexpr uint32 SPELL_HOLY_BULWARK_BUFF             = 432496;
    constexpr uint32 SPELL_SACRED_WEAPON_BUFF            = 432502;
    constexpr uint32 SPELL_SHINING_RIGHTEOUSNESS         = 414443;
    constexpr uint32 SPELL_SHINING_RIGHTEOUSNESS_DAMAGE  = 414448;
    constexpr uint32 SPELL_HOLY_SHIELD_OF_THE_RIGHTEOUS  = 415091;
    constexpr uint32 SPELL_DIVINE_GUIDANCE               = 433106;
    constexpr uint32 SPELL_DIVINE_GUIDANCE_STACKS        = 460822;
    constexpr uint32 SPELL_DIVINE_GUIDANCE_DAMAGE        = 433808;
    constexpr uint32 SPELL_DIVINE_GUIDANCE_HEAL          = 1310389;
    constexpr uint32 SPELL_HOLY_PALADIN_PASSIVE          = 137029;
    constexpr uint32 SPELL_LIGHTS_CONVICTION             = 414073;
    constexpr uint32 SPELL_MOMENT_OF_COMPASSION          = 387786;
    constexpr uint32 SPELL_GREATER_JUDGMENT              = 231644;
    constexpr uint32 SPELL_GREATER_JUDGMENT_SHIELD       = 414019;
    constexpr uint32 SPELL_TOWER_OF_RADIANCE_ENERGIZE    = 88852;
    constexpr uint32 SPELL_FORGE_SACRED_WORD             = 447246;
    constexpr uint32 SPELL_FORGE_RADIANT_AURA            = 447250;

    // The amount of a talent effect: from the live aura, else from the spell data when the paladin knows the talent.
    Optional<int32> TalentAmount(Unit const* unit, uint32 spellId, SpellEffIndex effIndex)
    {
        if (AuraEffect const* effect = unit->GetAuraEffect(spellId, effIndex))
            return effect->GetAmountAsInt();
        if (Player const* player = unit->ToPlayer())
            if (player->HasSpell(spellId))
                if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, unit->GetMap()->GetDifficultyID()))
                    if (spellInfo->GetEffects().size() > uint32(effIndex))
                        return int32(spellInfo->GetEffect(effIndex).CalcValue(unit));
        return {};
    }

    // The beacons copy what the paladin casts: a triggered heal only when its data makes it no proc (Holy Shock), or when a summoned Sacred
    // Weapon casts it (Sacred Word, Radiant Aura). The logged beacons copy no other triggered heal and no periodic one. A beacon's own transfer
    // 53652 carries the same attribute as Holy Shock and is not copied: two beacons would pass it back and forth.
    bool IsCopiedByBeacons(ProcEventInfo const& eventInfo)
    {
        HealInfo const* healInfo = eventInfo.GetHealInfo();
        Spell const* spell = eventInfo.GetProcSpell();
        if (!healInfo || !healInfo->GetHeal() || !spell || (eventInfo.GetTypeMask() & PROC_FLAG_DEAL_HELPFUL_PERIODIC))
            return false;
        SpellInfo const* spellInfo = spell->GetSpellInfo();
        if (spellInfo->Id == SPELL_PALADIN_BEACON_OF_LIGHT_HEAL)
            return false;
        return !spell->IsTriggered() || spellInfo->HasAttribute(SPELL_ATTR3_NOT_A_PROC)
            || spellInfo->Id == SPELL_FORGE_SACRED_WORD || spellInfo->Id == SPELL_FORGE_RADIANT_AURA;
    }

    // Alive members of the paladin's group on its map within \a range yards.
    std::vector<Unit*> PartyAllies(Unit* paladin, float range, bool includeSelf)
    {
        std::vector<Unit*> allies;
        Player* player = paladin->ToPlayer();
        if (!player)
            return allies;
        if (Group* group = player->GetGroup())
        {
            for (GroupReference const& ref : group->GetMembers())
            {
                Player* member = ref.GetSource();
                if (!member || !member->IsInWorld() || !member->IsAlive() || member->GetMap() != paladin->GetMap())
                    continue;
                if (member == paladin && !includeSelf)
                    continue;
                if (!paladin->IsWithinDist(member, range))
                    continue;
                allies.push_back(member);
            }
        }
        return allies;
    }

    Unit* LowestHealth(std::vector<Unit*> const& units)
    {
        Unit* lowest = nullptr;
        for (Unit* unit : units)
            if (!lowest || unit->GetHealthPct() < lowest->GetHealthPct())
                lowest = unit;
        return lowest;
    }

    // The party member that carries the paladin's Beacon of the Savior (any distance).
    Unit* FindSaviorHolder(Unit* paladin)
    {
        for (Unit* member : PartyAllies(paladin, 500.0f, true))
            if (member->HasAura(SPELL_BEACON_OF_THE_SAVIOR, paladin->GetGUID()))
                return member;
        return nullptr;
    }

    void MoveSavior(Unit* paladin, Unit* from, Unit* to)
    {
        if (from)
            from->RemoveAurasDueToSpell(SPELL_BEACON_OF_THE_SAVIOR, paladin->GetGUID());
        paladin->CastSpell(to, SPELL_BEACON_OF_THE_SAVIOR, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

        // 1245368: "when Beacon of the Savior transfers to a new injured target, they are granted" the 1245369 absorb.
        if (from && from != to && to->IsAlive() && !to->IsFullHealth() && paladin->HasAura(SPELL_BEACON_OF_THE_SAVIOR_SHIELDS))
            paladin->CastSpell(to, SPELL_BEACON_OF_THE_SAVIOR_ABSORB, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    /// The ally that shares or finds an armament: one that does not bear \a buffId from the paladin already. Holy Bulwark goes to a tank first; the Sacred
    /// Weapon a paladin casts on itself (\a ownCast) to another healer, else a damage dealer, a free one to anyone.
    Unit* ArmamentAlly(Unit* paladin, uint32 buffId, bool ownCast)
    {
        std::vector<Unit*> const allies = PartyAllies(paladin, HolyPaladinRules::ARMAMENT_RANGE, false);
        std::vector<Unit*> best;
        int bestRank = 0;
        for (Unit* ally : allies)
        {
            ChrSpecializationEntry const* spec = ally->ToPlayer()->GetPrimarySpecializationEntry();
            int const rank = HolyPaladinRules::ArmamentAllyRank(buffId == SPELL_HOLY_BULWARK_BUFF, ownCast, ally->HasAura(buffId, paladin->GetGUID()),
                spec && spec->GetRole() == ChrSpecializationRole::Tank, spec && spec->GetRole() == ChrSpecializationRole::Healer);
            if (best.empty() || rank > bestRank)
            {
                best.clear();
                bestRank = rank;
            }
            if (rank == bestRank)
                best.push_back(ally);
        }
        return best.empty() ? nullptr : Trinity::Containers::SelectRandomContainerElement(best);
    }

    // Holy Armaments' Solidarity: the armament buff also lands on the paladin (cast on an ally) or on a nearby ally (cast on self).
    void ShareArmament(Unit* paladin, Unit* explicitTarget, uint32 buffId)
    {
        if (!TalentAmount(paladin, SPELL_SOLIDARITY, EFFECT_0))
            return;

        bool const onAlly = explicitTarget && explicitTarget != paladin;
        if (Unit* other = onAlly ? paladin : ArmamentAlly(paladin, buffId, true))
            paladin->CastSpell(other, buffId, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    // Divine Guidance: the paladin's next Consecration (a hand cast or Righteous Judgment's) spends the 460822 stacks, deals
    // stacks x <holy> split across the enemies standing in it that area damage reaches, and heals up to e2 allies for a share of the undivided damage.
    void ConsumeDivineGuidance(Unit* paladin, WorldObject* center)
    {
        Aura* stacks = paladin->GetAura(SPELL_DIVINE_GUIDANCE_STACKS);
        if (!stacks)
            return;

        Optional<int32> const coefficient = TalentAmount(paladin, SPELL_DIVINE_GUIDANCE, EFFECT_0);
        Optional<int32> const maxAllies = TalentAmount(paladin, SPELL_DIVINE_GUIDANCE, EFFECT_2);
        Optional<int32> const healPct = TalentAmount(paladin, SPELL_DIVINE_GUIDANCE, EFFECT_4);
        uint8 const count = stacks->GetStackAmount();
        paladin->RemoveAurasDueToSpell(SPELL_DIVINE_GUIDANCE_STACKS);
        if (!coefficient || !maxAllies || !healPct)
            return;

        // $holy = ($SP * 433106s1 / 10) * (1 + versatility) * (1 + 137029s1 / 100): versatility and the passive ride the damage and the
        // heal pipeline (137029's spell modifiers match both spells)
        int32 const spellPower = paladin->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY);
        int32 const perStack = int32(float(spellPower) * float(*coefficient) / 10.0f);
        int32 const total = perStack * count;

        struct EnemyCheck
        {
            Unit const* Caster; WorldObject const* Center; float Range;
            bool operator()(Unit const* unit) const
            {
                return unit->IsAlive() && unit->IsWithinDist(Center, Range, true) && Caster->IsValidAttackTarget(unit)
                    && !unit->GetSpellOtherImmunityMask().HasFlag(SpellOtherImmunity::AoETarget);
            }
        } check{ paladin, center, 8.0f };
        std::vector<Unit*> enemies;
        Trinity::UnitListSearcher searcher(center, enemies, check);
        Cell::VisitAllObjects(center, searcher, check.Range);

        // the heal does not need an enemy there
        int32 const share = enemies.empty() ? 0 : total / int32(enemies.size());
        for (Unit* enemy : enemies)
            paladin->CastSpell(enemy, SPELL_DIVINE_GUIDANCE_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, share));

        // The logged heal of a member is 0.567 of the damage of the same spend, neither critical: 0.632 of e4 before the modifiers of both
        // spells. No client data holds this share.
        int32 const heal = int32(CalculatePct(float(total), *healPct) * 0.632f);
        paladin->CastSpell(paladin, SPELL_DIVINE_GUIDANCE_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, heal).AddSpellMod(SPELLVALUE_MAX_TARGETS, *maxAllies));
    }
}

using namespace Paladin1169;

// 469411 - A Just Reward
class spell_pal_a_just_reward : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_A_JUST_REWARD_HEAL });
    }

    static void HandleEffectProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_PALADIN_A_JUST_REWARD_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_a_just_reward::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 469413 - A Just Reward: its healing times the talent's effect 0, one a rank. A triggered heal, no beacon copies it.
class spell_pal_a_just_reward_heal : public SpellScript
{
    static constexpr uint32 Talent = 469411;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { Talent, EFFECT_0 } });
    }

    void CalculateHealing(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* talent = GetCaster()->GetAuraEffect(Talent, EFFECT_0))
            pctMod *= talent->GetAmount();
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_pal_a_just_reward_heal::CalculateHealing);
    }
};

// 31850 - Ardent Defender
class spell_pal_ardent_defender : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_ARDENT_DEFENDER_HEAL })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleAbsorb(AuraEffect const* aurEff, DamageInfo const& dmgInfo, uint32& absorbAmount)
    {
        PreventDefaultAction();

        SpellEffectValue targetHealthPercent = GetEffectInfo(EFFECT_1).CalcValue(GetTarget());
        uint64 targetHealth = int32(GetTarget()->CountPctFromMaxHealth(targetHealthPercent));
        if (GetTarget()->HealthBelowPct(targetHealthPercent))
        {
            // we are currently below desired health
            // absorb everything and heal up
            GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_ARDENT_DEFENDER_HEAL,
                CastSpellExtraArgs(aurEff)
                .AddSpellMod(SPELLVALUE_BASE_POINT0, int32(targetHealth - GetTarget()->GetHealth())));
        }
        else
        {
            // we are currently above desired health
            // just absorb enough to reach that percentage
            absorbAmount = dmgInfo.GetDamage() - int32(GetTarget()->GetHealth() - targetHealth);
        }

        Remove();
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbOverkillFn(spell_pal_ardent_defender::HandleAbsorb, EFFECT_2);
    }
};

// 406064 - Art of War
// EFFECT_0: base proc chance on a melee auto attack, EFFECT_1: chance added on a critical hit.
// Blade of Justice uses charges (ChargeCategory), so RestoreCharge replaces ResetCooldown. The proc applies the reset buff
// 406086, which Light Within 1261113 turns into a Blade of Justice damage bonus (its spell label modifiers add 80 to eff0
// and one maximum stack); spell_pal_blade_of_justice_art_of_war spends it.
class spell_pal_art_of_war : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_ART_OF_WAR_RESET, SPELL_PALADIN_BLADE_OF_JUSTICE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        // auto attacks only: no proc spell, or the Crusading Strikes swing
        if (SpellInfo const* procSpell = eventInfo.GetSpellInfo())
            if (procSpell->Id != SPELL_PALADIN_CRUSADING_STRIKES_DAMAGE)
                return false;

        // Blessed Champion makes one swing strike several enemies; the swing rolls once, on the enemy it is aimed at
        if (Spell const* swing = eventInfo.GetProcSpell())
            if (Unit const* aimedAt = swing->m_targets.GetUnitTarget(); aimedAt && aimedAt != eventInfo.GetActionTarget())
                return false;

        int32 chance = aurEff->GetAmountAsInt();
        bool crit = (eventInfo.GetHitMask() & PROC_HIT_CRITICAL) != 0;
        if (crit)
            if (AuraEffect const* critBonus = GetEffect(EFFECT_1))
                chance += critBonus->GetAmountAsInt();

        return roll_chance(chance);
    }

    bool CheckCritBonus(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        // EFFECT_1 only adds crit chance; it never counts as the proccing effect
        return false;
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        SpellHistory* history = target->GetSpellHistory();
        uint32 category = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_BLADE_OF_JUSTICE, GetCastDifficulty())->ChargeCategoryId;
        history->RestoreCharge(category);

        target->CastSpell(target, SPELL_PALADIN_ART_OF_WAR_RESET, CastSpellExtraArgsInit
        {
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_art_of_war::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_art_of_war::CheckCritBonus, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_art_of_war::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 19042 - Ashen Hallow
struct areatrigger_pal_ashen_hallow : AreaTriggerAI
{
    areatrigger_pal_ashen_hallow(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) {}

    void RefreshPeriod()
    {
        if (Unit* caster = at->GetCaster())
        {
            if (AuraEffect const* ashen = caster->GetAuraEffect(SPELL_PALADIN_ASHEN_HALLOW, EFFECT_1))
                _period = Milliseconds(ashen->GetPeriod());
        }
    }

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        RefreshPeriod();
        _refreshTimer = _period;
    }

    void OnUpdate(uint32 diff) override
    {
        _refreshTimer -= Milliseconds(diff);

        while (_refreshTimer <= 0s)
        {
            if (Unit* caster = at->GetCaster())
            {
                caster->CastSpell(at->GetPosition(), SPELL_PALADIN_ASHEN_HALLOW_HEAL);
                caster->CastSpell(at->GetPosition(), SPELL_PALADIN_ASHEN_HALLOW_DAMAGE);
            }

            RefreshPeriod();

            _refreshTimer += _period;
        }
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->GetGUID() == at->GetCasterGuid())
            unit->CastSpell(unit, SPELL_PALADIN_ASHEN_HALLOW_ALLOW_HAMMER, true);
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        if (unit->GetGUID() == at->GetCasterGuid())
            unit->RemoveAura(SPELL_PALADIN_ASHEN_HALLOW_ALLOW_HAMMER);
    }

private:
    Milliseconds _refreshTimer;
    Milliseconds _period;
};

// 248033 - Awakening
class spell_pal_awakening : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AVENGING_WRATH })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        return roll_chance(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Milliseconds extraDuration = 0ms;
        if (AuraEffect const* durationEffect = GetEffect(EFFECT_1))
            extraDuration = duration_cast<Milliseconds>(FloatSeconds(durationEffect->GetAmount()));

        if (Aura* avengingWrath = GetTarget()->GetAura(SPELL_PALADIN_AVENGING_WRATH))
        {
            avengingWrath->SetDuration(avengingWrath->GetDuration() + extraDuration.count());
            avengingWrath->SetMaxDuration(avengingWrath->GetMaxDuration() + extraDuration.count());
        }
        else
            GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_AVENGING_WRATH,
                CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD)
                    .SetTriggeringSpell(eventInfo.GetProcSpell())
                    .AddSpellMod(SPELLVALUE_DURATION, extraDuration.count()));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_awakening::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_awakening::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// Called by 184575 - Blade of Justice
class spell_pal_blade_of_vengeance : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_BLADE_OF_VENGEANCE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } })
            && spellInfo->GetEffect(EFFECT_2).IsEffect(SPELL_EFFECT_TRIGGER_SPELL);
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_PALADIN_BLADE_OF_VENGEANCE);
    }

    static void PreventProc(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_pal_blade_of_vengeance::PreventProc, EFFECT_2, TARGET_UNIT_TARGET_ENEMY);
    }
};

// 404358 - Blade of Justice
class spell_pal_blade_of_vengeance_aoe_target_selector : public SpellScript
{
    void RemoveExplicitTarget(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetWorldObject());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_blade_of_vengeance_aoe_target_selector::RemoveExplicitTarget, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 1022 - Blessing of Protection
// 204018 - Blessing of Spellwarding
class spell_pal_blessing_of_protection : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_FORBEARANCE,
            SPELL_PALADIN_IMMUNE_SHIELD_MARKER
        }) && spellInfo->ExcludeTargetAuraSpell == SPELL_PALADIN_IMMUNE_SHIELD_MARKER;
    }

    void TriggerForbearance() const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_FORBEARANCE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_blessing_of_protection::TriggerForbearance);
    }
};

// 115750 - Blinding Light
class spell_pal_blinding_light : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_BLINDING_LIGHT_EFFECT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_BLINDING_LIGHT_EFFECT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_blinding_light::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 26573 - Consecration
class spell_pal_consecration : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_CONSECRATION_DAMAGE,
            // validate for areatrigger_pal_consecration
            SPELL_PALADIN_CONSECRATION_PROTECTION_AURA,
            SPELL_PALADIN_CONSECRATION_DEBUFF
        });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        // Righteous Judgment's areas strike on their own
        for (AreaTrigger* at : GetTarget()->GetAreaTriggers(SPELL_PALADIN_CONSECRATION))
        {
            if (at->AI()->GetData(DATA_PALADIN_CONSECRATION_OWN_TICKS))
                continue;

            GetTarget()->CastSpell(at->GetPosition(), SPELL_PALADIN_CONSECRATION_DAMAGE);
            break;
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_consecration::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 26573 - Consecration
//  9228 - AreaTriggerId
struct areatrigger_pal_consecration : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    // Talents proc from the strikes (Solace).
    static constexpr TriggerCastFlags CONSECRATION_TICK_FLAGS = TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DISALLOW_PROC_EVENTS);

    uint32 GetData(uint32 id) const override
    {
        return id == DATA_PALADIN_CONSECRATION_OWN_TICKS && _ownTicks ? 1 : 0;
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (id != DATA_PALADIN_CONSECRATION_OWN_TICKS || !value || _ownTicks)
            return;

        _ownTicks = true;
        if (Unit* const paladin = at->GetCaster())
            for (uint32 i = 0; i < HolyPaladinRules::CONSECRATION_START_STRIKES; ++i)
                paladin->CastSpell(at->GetPosition(), SPELL_PALADIN_CONSECRATION_DAMAGE, CONSECRATION_TICK_FLAGS);
        ScheduleTick();
    }

    void ScheduleTick()
    {
        Unit const* const caster = at->GetCaster();
        if (!caster)
            return;

        uint32 const period = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_CONSECRATION, DIFFICULTY_NONE)->GetEffect(EFFECT_0).ApplyAuraPeriod;
        at->m_Events.AddEventAtOffset([this]
        {
            if (Unit* const paladin = at->GetCaster())
                paladin->CastSpell(at->GetPosition(), SPELL_PALADIN_CONSECRATION_DAMAGE, CONSECRATION_TICK_FLAGS);
            ScheduleTick();
        }, Milliseconds(HolyPaladinRules::ConsecrationPeriodMs(period, caster->m_unitData->ModCastingSpeed)));
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            // 243597 is also being cast as protection, but CreateObject is not sent, either serverside areatrigger for this aura or unused - also no visual is seen
            if (unit == caster && caster->IsPlayer() && caster->ToPlayer()->GetPrimarySpecialization() == ChrSpecialization::PaladinProtection)
                caster->CastSpell(caster, SPELL_PALADIN_CONSECRATION_PROTECTION_AURA);

            // 204054 - Consecrated Ground slow is handled by DBC and needs no further checks
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_PALADIN_CONSECRATION_DEBUFF);
        }
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        // still inside another of the paladin's Consecrations
        if (Unit const* const caster = at->GetCaster())
            for (AreaTrigger const* other : caster->GetAreaTriggers(SPELL_PALADIN_CONSECRATION))
                if (other != at && other->GetInsideUnits().contains(unit->GetGUID()))
                    return;

        if (at->GetCasterGuid() == unit->GetGUID())
            unit->RemoveAurasDueToSpell(SPELL_PALADIN_CONSECRATION_PROTECTION_AURA, at->GetCasterGuid());

        unit->RemoveOwnedAura(SPELL_PALADIN_CONSECRATION_DEBUFF, at->GetCasterGuid());
    }

private:
    bool _ownTicks = false;
};

// 204019 - Blessed Hammer
//   6006 - AreaTriggerCreatePropertiesId (spiral spline, see docs/evidence/paladin636/NOTES.md)
struct areatrigger_pal_blessed_hammer : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    // the hammer spirals out ~3 times: every pass through a target re-enters it and hits again
    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsValidAttackTarget(unit))
            return;

        caster->CastSpell(unit, SPELL_PALADIN_BLESSED_HAMMER_DAMAGE, TRIGGERED_FULL_MASK);
    }
};

// 204301 - Blessed Hammer (damage + eff1 dummy on the enemy)
// eff1 budget = $AP * 204019 $s1 / 100; Unit::CalcAbsorbResist spends it on the enemy's damage to the caster
class spell_pal_blessed_hammer : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PALADIN_BLESSED_HAMMER, EFFECT_0 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        float attackPower = caster->GetTotalAttackPowerValue(BASE_ATTACK);
        SpellEffectValue pct = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_BLESSED_HAMMER, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(caster);
        amount = std::floor(CalculatePct(attackPower, pct));
        TC_LOG_DEBUG("spells.aura", "BlessedHammerBudget: caster {} target {} AP {} pct {} budget {}",
            caster->GetName(), GetUnitOwner()->GetName(), attackPower, pct, int32(amount));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_blessed_hammer::CalculateAmount, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 196926 - Crusader's Might: Holy Shock (effect 0) and Crusader Strike (effect 1) shorten the recovery of Judgment, whose charge Hammer of Wrath shares.
class spell_pal_crusader_might : public AuraScript
{
    // Holy Shock 20473 raises no proc of its own; its hit 25912 and heal 25914 do
    static constexpr uint32 SPELL_HOLY_SHOCK_HIT = 25912;
    static constexpr uint32 SPELL_HOLY_SHOCK_HEAL = 25914;
    static constexpr uint32 SPELL_CRUSADER_STRIKE = 35395;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_JUDGMENT_HOLY });
    }

    bool CheckHolyShock(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_HOLY_SHOCK_HIT || spellInfo->Id == SPELL_HOLY_SHOCK_HEAL);
    }

    bool CheckCrusaderStrike(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_CRUSADER_STRIKE;
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        SpellInfo const* judgment = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_JUDGMENT_HOLY, GetCastDifficulty());
        GetTarget()->GetSpellHistory()->ModifyChargeRecoveryTime(judgment->ChargeCategoryId, Milliseconds(aurEff->GetAmountAsInt()));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_crusader_might::CheckHolyShock, EFFECT_0, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_crusader_might::CheckCrusaderStrike, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_crusader_might::HandleEffectProc, EFFECT_ALL, SPELL_AURA_DUMMY);
    }
};

// 408385 - Crusading Strikes (the swing); EFFECT_1 (DUMMY) gives 1 Holy Power every second hit.
// 406833 is the marker aura: the first hit applies it, the second consumes it.
class spell_pal_crusading_strikes : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_CRUSADING_STRIKES_MARKER, SPELL_PALADIN_CRUSADING_STRIKES_ENERGIZE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        CastSpellExtraArgs args(CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR });
        if (caster->HasAura(SPELL_PALADIN_CRUSADING_STRIKES_MARKER))
        {
            caster->CastSpell(caster, SPELL_PALADIN_CRUSADING_STRIKES_ENERGIZE, args);
            caster->RemoveAurasDueToSpell(SPELL_PALADIN_CRUSADING_STRIKES_MARKER);
        }
        else
        {
            caster->CastSpell(caster, SPELL_PALADIN_CRUSADING_STRIKES_MARKER, args);
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_pal_crusading_strikes::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 406833 - Crusading Strikes marker: other melee hits must not consume its proc charges
class spell_pal_crusading_strikes_marker : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_crusading_strikes_marker::CheckProc);
    }
};

// 406158 - Divine Auxiliary (attached to 343721 - Final Reckoning and 343527 - Execution Sentence)
class spell_pal_divine_auxiliary : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_DIVINE_AUXILIARY_ENERGIZE, SPELL_PALADIN_DIVINE_AUXILIARY_TALENT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_PALADIN_DIVINE_AUXILIARY_TALENT);
    }

    void HandleEnergize() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_PALADIN_DIVINE_AUXILIARY_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_divine_auxiliary::HandleEnergize);
    }
};

// 408458 - Divine Purpose (Retribution free-spender buff), 223819 - Divine Purpose (Holy, Protection): logs each application
// and removal on the owner, the player-visible fact that the roll of spell_pal_divine_purpose became the buff.
// 408458's charge drops only on a Holy Power spender: its effect 1 damage modifier (class mask word 4 0x18000) also matches
// Hammer of Light's cleave 429826 (word 4 0x10000), which has no Holy Power cost and would otherwise consume a buff its own
// driver 427453 just rolled (SimulationCraft hammer_of_light_cleave_t: doesnt_consume_dp, "The driver consumes DP").
class spell_pal_divine_purpose_buff : public AuraScript
{
    bool CheckSpenderProc(ProcEventInfo& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (procSpell && procSpell->HasPowerTypeCost(POWER_HOLY_POWER))
            return true;

        TC_LOG_DEBUG("spells.paladin", "Divine Purpose buff {}: {} kept on spell {} (no Holy Power cost)", GetId(),
            GetTarget()->GetName(), eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0);
        return false;
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        TC_LOG_DEBUG("spells.paladin", "Divine Purpose buff {}: {} applied (charges {})", GetId(), GetTarget()->GetName(), GetCharges());
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        TC_LOG_DEBUG("spells.paladin", "Divine Purpose buff {}: {} removed (mode {})", GetId(), GetTarget()->GetName(), uint32(GetTargetApplication()->GetRemoveMode()));
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_PALADIN_CRUSADE_DIVINE_PURPOSE_BUFF)
            DoCheckProc += AuraCheckProcFn(spell_pal_divine_purpose_buff::CheckSpenderProc);
        AfterEffectApply += AuraEffectApplyFn(spell_pal_divine_purpose_buff::OnApply, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_divine_purpose_buff::OnRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 223817 - Divine Purpose (Holy, Protection; free-spender buff 223819)
// 408459 - Divine Purpose (Retribution, base 10; free-spender buff 408458)
class spell_pal_divine_purpose : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_DIVINE_PURPOSE_TRIGGERED, SPELL_PALADIN_CRUSADE_DIVINE_PURPOSE_BUFF });
    }

    static uint32 TriggeredSpellId(AuraEffect const* aurEff)
    {
        return aurEff->GetId() == SPELL_PALADIN_RETRIBUTION_DIVINE_PURPOSE ? SPELL_PALADIN_CRUSADE_DIVINE_PURPOSE_BUFF : SPELL_PALADIN_DIVINE_PURPOSE_TRIGGERED;
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return false;

        if (!procSpell->HasPowerTypeCost(POWER_HOLY_POWER))
            return false;

        if (aurEff->GetId() == SPELL_PALADIN_RETRIBUTION_DIVINE_PURPOSE)
        {
            bool const rolled = roll_chance(aurEff->GetAmount());
            bool free = false;
            for (Aura const* mod : procSpell->m_appliedMods)
                if (mod->GetId() == SPELL_PALADIN_DIVINE_PURPOSE_TRIGGERED || mod->GetId() == SPELL_PALADIN_CRUSADE_DIVINE_PURPOSE_BUFF)
                    free = true;
            Optional<int32> const paid = procSpell->GetPowerTypeCostAmount(POWER_HOLY_POWER);
            TC_LOG_DEBUG("spells.paladin", "Divine Purpose {}: {} spell {} paid {} (free {}) chance {} proc {}", aurEff->GetId(),
                eventInfo.GetActor()->GetName(), procSpell->GetSpellInfo()->Id, paid.value_or(0),
                free ? "yes" : "no", aurEff->GetAmount(), rolled ? "yes" : "no");
            return rolled;
        }

        // Pseudo-random: the chance grows with the spenders since the last Divine Purpose and averages the talent's percent. In logged Lightsmith
        // keys Divine Purpose follows 17, 36, 57, 62 and 77 percent of the Shields of the Righteous 1 to 5 spenders after the last one.
        bool rolled = roll_chance(float(aurEff->GetAmount()), _chance);

        // Shining Righteousness (414443): Holy's Shield of the Righteous has a second chance of its own to activate Divine Purpose.
        if (procSpell->GetSpellInfo()->Id == SPELL_HOLY_SHIELD_OF_THE_RIGHTEOUS)
            if (Optional<int32> const shining = TalentAmount(eventInfo.GetActor(), SPELL_SHINING_RIGHTEOUSNESS, EFFECT_0))
                rolled |= roll_chance(float(*shining), _shiningChance);

        // Either one starts both over.
        if (rolled)
        {
            _chance.Reset();
            _shiningChance.Reset();
        }
        return rolled;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), TriggeredSpellId(aurEff),
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetTriggeringSpell(eventInfo.GetProcSpell()));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_divine_purpose::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_divine_purpose::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    PseudoRandomDistributionState _chance;
    PseudoRandomDistributionState _shiningChance;
};

namespace PaladinClassSet121
{
    enum Spells : uint32
    {
        RET_2PC              = 1296660,
        RET_4PC              = 1296661,
        DIVINE_POWER         = 1305230,
        DIVINE_ARBITER       = 1306923,
        TEMPLARS_VERDICT     = 85256,
        FINAL_VERDICT        = 383328,
        DIVINE_STORM         = 53385,
        HOLY_2PC             = 1296656,
        HOLY_4PC             = 1296657,
        HOLY_JUDGMENT        = 275773,
    };

    // The spender that a Divine Purpose buff (408458 Retribution, 223819 Holy/Protection) made free: the buff is one of the
    // spell's applied modifiers.
    inline bool ConsumedDivinePurpose(Spell const* spell)
    {
        for (Aura const* mod : spell->m_appliedMods)
            if (mod->GetId() == SPELL_PALADIN_DIVINE_PURPOSE_TRIGGERED || mod->GetId() == SPELL_PALADIN_CRUSADE_DIVINE_PURPOSE_BUFF)
                return true;
        return false;
    }

    // Divine Arbiter's two spender groups: a Verdict and Divine Storm empower each other, any other spender is its own group.
    inline uint8 SpenderGroup(uint32 spellId)
    {
        switch (spellId)
        {
            case TEMPLARS_VERDICT:
            case FINAL_VERDICT:
                return 1;
            case DIVINE_STORM:
                return 2;
            default:
                return 3;
        }
    }
}

// 1296660 - Paladin Retribution 12.1 Class Set 2pc: effect 0 (a flat modifier by spell label) adds its chance to Divine Purpose
// 408459; effect 1 is the dummy this script answers: a Holy Power spender that consumes Divine Purpose grants Divine Power 1305230.
class spell_pal_retribution_12_1_class_set_2pc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ PaladinClassSet121::DIVINE_POWER });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        return procSpell && procSpell->HasPowerTypeCost(POWER_HOLY_POWER) && PaladinClassSet121::ConsumedDivinePurpose(procSpell);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* paladin = eventInfo.GetActor();
        paladin->CastSpell(paladin, PaladinClassSet121::DIVINE_POWER, CastSpellExtraArgs(aurEff).SetTriggerFlags(TRIGGERED_FULL_MASK));
        TC_LOG_DEBUG("spells.paladin", "Retribution 12.1 2pc: {} spell {} consumed Divine Purpose -> Divine Power {}", paladin->GetName(),
            eventInfo.GetProcSpell()->GetSpellInfo()->Id, uint32(PaladinClassSet121::DIVINE_POWER));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_retribution_12_1_class_set_2pc::CheckProc, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_retribution_12_1_class_set_2pc::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 1296661 - Paladin Retribution 12.1 Class Set 4pc: consuming Divine Purpose grants Divine Arbiter, so that the next Holy Power
// spender of the other group (a Verdict after a free Divine Storm, Divine Storm after a free Verdict) unleashes 1306923 at its
// primary target; no new Divine Arbiter while one is waiting. The waiting state has no client aura: it is the set aura's stack
// amount (1 none, 1 + the consuming spender's group otherwise), which the rotation reads through aura_stacks(1296661).
class spell_pal_retribution_12_1_class_set_4pc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ PaladinClassSet121::DIVINE_ARBITER });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        return procSpell && procSpell->HasPowerTypeCost(POWER_HOLY_POWER);
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Spell const* procSpell = eventInfo.GetProcSpell();
        Unit* paladin = eventInfo.GetActor();
        uint8 const group = PaladinClassSet121::SpenderGroup(procSpell->GetSpellInfo()->Id);
        uint8 const waiting = GetStackAmount() > 1 ? uint8(GetStackAmount() - 1) : 0;

        if (waiting && waiting != group)
        {
            Unit* target = procSpell->m_targets.GetUnitTarget();
            if (!target || !paladin->IsValidAttackTarget(target))
                target = paladin->GetVictim();
            if (target && paladin->IsValidAttackTarget(target))
            {
                paladin->CastSpell(target, PaladinClassSet121::DIVINE_ARBITER, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = procSpell
                });
                TC_LOG_DEBUG("spells.paladin", "Retribution 12.1 4pc: {} spell {} unleashes Divine Arbiter {} on {}", paladin->GetName(),
                    procSpell->GetSpellInfo()->Id, uint32(PaladinClassSet121::DIVINE_ARBITER), target->GetName());
            }
            GetAura()->SetStackAmount(1);
            return;
        }

        if (!waiting && PaladinClassSet121::ConsumedDivinePurpose(procSpell))
        {
            GetAura()->SetStackAmount(uint8(1 + group));
            TC_LOG_DEBUG("spells.paladin", "Retribution 12.1 4pc: {} spell {} consumed Divine Purpose -> Divine Arbiter waits for group != {}",
                paladin->GetName(), procSpell->GetSpellInfo()->Id, group);
        }
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_retribution_12_1_class_set_4pc::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_retribution_12_1_class_set_4pc::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1306923 - Divine Arbiter (Paladin Retribution 12.1 Class Set 4pc): effect 0 strikes the primary target, effect 1 the enemies
// within 8 yards of it; the primary target is not one of them (retail raid finder logs: a mean hit of 1.65 Final Verdicts).
class spell_pal_divine_arbiter_12_1 : public SpellScript
{
    void RemoveExplicitTarget(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetWorldObject());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_divine_arbiter_12_1::RemoveExplicitTarget, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 1296657 - Paladin Holy 12.1 Class Set 4pc: Judgment 275773 has an effect 0 percent chance and Holy Light 82326 an effect 1
// percent chance to grant Infusion of Light 54149 (effect 2, the Holy Light mana cost modifier, is the core's).
class spell_pal_holy_12_1_class_set_4pc : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_INFUSION_OF_LIGHT }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;
        if (spellInfo->Id == PaladinClassSet121::HOLY_JUDGMENT)
            return roll_chance(GetEffect(EFFECT_0)->GetAmount());
        if (spellInfo->Id == SPELL_PALADIN_HOLY_LIGHT)
            return roll_chance(GetEffect(EFFECT_1)->GetAmount());
        return false;
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* paladin = eventInfo.GetActor();
        paladin->CastSpell(paladin, SPELL_PALADIN_INFUSION_OF_LIGHT, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        TC_LOG_DEBUG("spells.paladin", "Holy 12.1 4pc: {} spell {} grants Infusion of Light {}", paladin->GetName(),
            eventInfo.GetSpellInfo()->Id, uint32(SPELL_PALADIN_INFUSION_OF_LIGHT));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_holy_12_1_class_set_4pc::CheckProc);
        OnProc += AuraProcFn(spell_pal_holy_12_1_class_set_4pc::HandleProc);
    }
};

// 642 - Divine Shield
class spell_pal_divine_shield : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_FINAL_STAND,
            SPELL_PALADIN_FINAL_STAND_EFFECT,
            SPELL_PALADIN_DIVINE_SHIELD,
            SPELL_PALADIN_FORBEARANCE,
            SPELL_PALADIN_IMMUNE_SHIELD_MARKER
        }) && spellInfo->ExcludeCasterAuraSpell == SPELL_PALADIN_IMMUNE_SHIELD_MARKER;
    }

    static constexpr Milliseconds FINAL_STAND_INTERVAL = 500ms;

    // The effect has a single target: it is cast on each creature that fights the paladin within the talent's range, and on those that come
    // into it while the shield lasts.
    static void TauntAround(Unit* caster)
    {
        AuraEffect const* const talent = caster->GetAuraEffect(SPELL_PALADIN_FINAL_STAND, EFFECT_0);
        if (!talent || !caster->IsAlive() || !caster->HasAura(SPELL_PALADIN_DIVINE_SHIELD))
            return;

        std::vector<Creature*> taunted;
        for (auto const& [guid, reference] : caster->GetCombatManager().GetPvECombatRefs())
            if (Creature* const creature = Object::ToCreature(reference->GetOther(caster)); creature && creature->IsAlive()
                && creature->IsWithinDist(caster, float(talent->GetAmount())) && caster->IsValidAttackTarget(creature)
                && !creature->HasAura(SPELL_PALADIN_FINAL_STAND_EFFECT, caster->GetGUID()))
                taunted.push_back(creature);
        for (Creature* const creature : taunted)
            caster->CastSpell(creature, SPELL_PALADIN_FINAL_STAND_EFFECT, true);

        caster->m_Events.AddEventAtOffset([caster] { TauntAround(caster); }, FINAL_STAND_INTERVAL);
    }

    void HandleFinalStand()
    {
        TauntAround(GetCaster());
    }

    void TriggerForbearance() const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_FORBEARANCE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_divine_shield::HandleFinalStand);
        AfterHit += SpellHitFn(spell_pal_divine_shield::TriggerForbearance);
    }
};

// 190784 - Divine Steed
class spell_pal_divine_steed : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_DIVINE_STEED_HUMAN,
            SPELL_PALADIN_DIVINE_STEED_DWARF,
            SPELL_PALADIN_DIVINE_STEED_DRAENEI,
            SPELL_PALADIN_DIVINE_STEED_DARK_IRON_DWARF,
            SPELL_PALADIN_DIVINE_STEED_BLOODELF,
            SPELL_PALADIN_DIVINE_STEED_TAUREN,
            SPELL_PALADIN_DIVINE_STEED_ZANDALARI_TROLL,
            SPELL_PALADIN_DIVINE_STEED_LF_DRAENEI
        });
    }

    void HandleOnCast()
    {
        Unit* caster = GetCaster();

        uint32 spellId = SPELL_PALADIN_DIVINE_STEED_HUMAN;
        switch (caster->GetRace())
        {
            case RACE_HUMAN:
                spellId = SPELL_PALADIN_DIVINE_STEED_HUMAN;
                break;
            case RACE_DWARF:
                spellId = SPELL_PALADIN_DIVINE_STEED_DWARF;
                break;
            case RACE_DRAENEI:
                spellId = SPELL_PALADIN_DIVINE_STEED_DRAENEI;
                break;
            case RACE_LIGHTFORGED_DRAENEI:
                spellId = SPELL_PALADIN_DIVINE_STEED_LF_DRAENEI;
                break;
            case RACE_DARK_IRON_DWARF:
                spellId = SPELL_PALADIN_DIVINE_STEED_DARK_IRON_DWARF;
                break;
            case RACE_BLOODELF:
                spellId = SPELL_PALADIN_DIVINE_STEED_BLOODELF;
                break;
            case RACE_TAUREN:
                spellId = SPELL_PALADIN_DIVINE_STEED_TAUREN;
                break;
            case RACE_ZANDALARI_TROLL:
                spellId = SPELL_PALADIN_DIVINE_STEED_ZANDALARI_TROLL;
                break;
            default:
                break;
        }

        caster->CastSpell(caster, spellId, true);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_pal_divine_steed::HandleOnCast);
    }
};

// Empyrean Legacy (387170 / 387178): the bonus percent carried by the empowered Divine Storm cast (Spell::m_customArg)
struct EmpyreanLegacyDivineStormData
{
    int32 BonusPct = 0;
};

// Tempest of the Lightbringer 383396: the percent of Divine Storm's damage its wave 224239 deals (Spell::m_customArg)
struct TempestOfTheLightbringerData
{
    float Pct = 0.0f;
};

static constexpr uint32 SPELL_PALADIN_TEMPEST_OF_THE_LIGHTBRINGER = 383396;

// Second Sunrise 431474: the percent of its damage a repeated Divine Storm or Hammer of Wrath deals (Spell::m_customArg)
struct SecondSunriseData
{
    float Pct = 0.0f;
};

// Divine Resonance (Retribution): "After casting Divine Toll, your next $1266308u Judgments cast again at $1266308s2% effectiveness."
namespace PaladinDivineResonance
{
    constexpr uint32 PASSIVE = 384028;
    constexpr uint32 JUDGMENTS = 1266308;       // a stack for each Judgment left, effect 1: the repeat's percent
    constexpr uint32 JUDGMENT = 20271;
    constexpr uint32 HAMMER_OF_WRATH = 24275;
    constexpr Milliseconds REPEAT_DELAY = 300ms;
}

// The enemies in the fight within `range` yards of `center`.
static std::vector<Unit*> EnemiesWithin(Unit* paladin, WorldObject* center, float range)
{
    std::vector<Unit*> enemies;
    auto check = [&](Unit* unit)
    {
        return unit->IsAlive() && unit->IsWithinDist(center, range) && paladin->IsValidAttackTarget(unit) && unit->IsInCombatWith(paladin);
    };
    Trinity::UnitListSearcher searcher(center, enemies, check);
    Cell::VisitAllObjects(center, searcher, range + EXTRA_CELL_SEARCH_RADIUS);
    return enemies;
}

// 53385 - Divine Storm
class spell_pal_divine_storm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return sSpellVisualKitStore.HasRecord(PALADIN_VISUAL_KIT_DIVINE_STORM);
    }

    void HandleOnCast()
    {
        GetCaster()->SendPlaySpellVisualKit(PALADIN_VISUAL_KIT_DIVINE_STORM, 0, 0);
    }

    void HandleDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (EmpyreanLegacyDivineStormData const* data = std::any_cast<EmpyreanLegacyDivineStormData>(&GetSpell()->m_customArg))
        {
            float const before = pctMod;
            AddPct(pctMod, data->BonusPct);
            TC_LOG_DEBUG("spells.paladin", "Empyrean Legacy 387178: Divine Storm 53385 damage bonus {} pctMod {} -> {}", data->BonusPct, before, pctMod);
        }
    }

    void LogHit() const
    {
        bool const empowered = std::any_cast<EmpyreanLegacyDivineStormData>(&GetSpell()->m_customArg) != nullptr;
        TC_LOG_DEBUG("spells.paladin", "Divine Storm 53385 hit: caster {} target {} damage {} empyrean_legacy {}", GetCaster()->GetName(),
            GetHitUnit()->GetGUID().ToString(), GetHitDamage(), empowered ? 1 : 0);
    }

    // Tempest of the Lightbringer 383396: "Divine Storm projects an additional wave of light, striking all enemies up to $s1 yds in
    // front of you for $s2% of Divine Storm's damage."
    void TempestOfTheLightbringer() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* range = caster->GetAuraEffect(SPELL_PALADIN_TEMPEST_OF_THE_LIGHTBRINGER, EFFECT_0);
        AuraEffect const* pct = caster->GetAuraEffect(SPELL_PALADIN_TEMPEST_OF_THE_LIGHTBRINGER, EFFECT_1);
        if (!range || !pct)
            return;
        float percent = pct->GetAmount();
        if (SecondSunriseData const* echo = std::any_cast<SecondSunriseData>(&GetSpell()->m_customArg))
            ApplyPct(percent, echo->Pct);
        for (Unit* target : EnemiesWithin(caster, caster, range->GetAmount()))
            if (caster->isInFront(target))
                caster->CastSpell(target, SPELL_PALADIN_DIVINE_STORM_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                    .SetTriggeringSpell(GetSpell()).SetCustomArg(TempestOfTheLightbringerData{ .Pct = percent }));
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_pal_divine_storm::HandleOnCast);
        AfterCast += SpellCastFn(spell_pal_divine_storm::TempestOfTheLightbringer);
        AfterHit += SpellHitFn(spell_pal_divine_storm::LogHit);
        CalcDamage += SpellCalcDamageFn(spell_pal_divine_storm::HandleDamage);
    }
};

// 224239 - Divine Storm (the Tempest of the Lightbringer wave): it carries Divine Storm's attack power coefficient; the wave deals
// Tempest of the Lightbringer's percent of it.
class spell_pal_tempest_of_the_lightbringer_wave : public SpellScript
{
    void HandleDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (TempestOfTheLightbringerData const* data = std::any_cast<TempestOfTheLightbringerData>(&GetSpell()->m_customArg))
            pctMod *= data->Pct / 100.0f;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_pal_tempest_of_the_lightbringer_wave::HandleDamage);
    }
};

// 85673 - Word of Glory
class spell_pal_word_of_glory : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_WORD_OF_GLORY_RANK_2 });
    }

    void CalculateHealing(SpellEffectInfo const& /*effectInfo*/, Unit const* victim, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        // Blessed Word: the critical strike chance it does not have raises the heal
        if (Player const* paladin = caster->ToPlayer(); paladin && caster->HasAura(SPELL_PALADIN_BLESSED_WORD))
            AddPct(pctMod, float(*paladin->m_activePlayerData->SpellCritPercentage));

        if (victim != caster)
            return;

        if (AuraEffect const* bonus = caster->GetAuraEffect(SPELL_PALADIN_WORD_OF_GLORY_RANK_2, EFFECT_0))
            if (caster->GetMaxHealth())
            {
                float missingFraction = float(caster->GetMaxHealth() - std::min(caster->GetHealth(), caster->GetMaxHealth())) / float(caster->GetMaxHealth());
                AddPct(pctMod, bonus->GetAmount() * missingFraction);
            }

        // Guided Prayer: the free cast it triggers heals for its effectiveness percent of the whole heal
        if (SpellInfo const* guidedPrayer = sSpellMgr->GetSpellInfo(SPELL_PALADIN_GUIDED_PRAYER, DIFFICULTY_NONE))
            if (GetSpell()->IsTriggeredByAura(guidedPrayer))
                if (AuraEffect const* gp = caster->GetAuraEffect(SPELL_PALADIN_GUIDED_PRAYER, EFFECT_1))
                    ApplyPct(pctMod, gp->GetAmount());
    }

    // Rank 2 (Protection) makes a self-cast free of mana. OnCast runs after target selection and before
    // TakePower/SendSpellGo, so the mana is never taken (no refund: the client showed the take and the
    // refund out of order, a 1-2 s dip).
    void RemoveSelfCastManaCost() const
    {
        Unit* caster = GetCaster();
        if (!GetSpell()->IsUnitTargetOf(caster->GetGUID(), EFFECT_0))
            return;

        AuraEffect const* free = caster->GetAuraEffect(SPELL_PALADIN_WORD_OF_GLORY_RANK_2, EFFECT_1);
        if (!free)
            return;

        GetSpell()->ReducePowerCost(POWER_MANA, free->GetAmount());
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_pal_word_of_glory::CalculateHealing);
        OnCast += SpellCastFn(spell_pal_word_of_glory::RemoveSelfCastManaCost);
    }
};

// 404357 - Guided Prayer
class spell_pal_guided_prayer : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_WORD_OF_GLORY })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 }, { spellInfo->Id, EFFECT_1 } });
    }

    // Aura-level check: the proc cooldown starts when the aura-level checks pass, before the effect-level ones,
    // so a damage-taken event above the threshold must not reach it.
    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        AuraEffect const* threshold = GetEffect(EFFECT_0);
        return threshold && GetTarget()->HealthBelowPct(threshold->GetAmount());
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        // CastSpellExtraArgs(aurEff) keeps TRIGGERED_FULL_MASK: no Holy Power cost, cast time or global cooldown
        target->CastSpell(target, SPELL_PALADIN_WORD_OF_GLORY, CastSpellExtraArgs(aurEff));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_guided_prayer::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_guided_prayer::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 156322 - Eternal Flame
class spell_pal_eternal_flame : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalculateHealing(SpellEffectInfo const& /*effectInfo*/, Unit const* victim, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (victim == caster)
            AddPct(pctMod, GetEffectInfo(EFFECT_2).CalcValue(caster));
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_pal_eternal_flame::CalculateHealing);
    }
};

class spell_pal_eternal_flame_aura : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalculateHealing(AuraEffect const* /*aurEff*/, Unit const* victim, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (victim == caster)
            AddPct(pctMod, GetEffectInfo(EFFECT_2).CalcValue(caster));
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_pal_eternal_flame_aura::CalculateHealing, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }
};

// 343527 - Execution Sentence
class spell_pal_execution_sentence : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_EXECUTION_SENTENCE_DAMAGE,
            SPELL_PALADIN_EXECUTIONERS_WILL,
            SPELL_PALADIN_EXECUTION_SENTENCE_11_SECONDS,
            SPELL_PALADIN_EXECUTION_SENTENCE_8_SECONDS
        });
    }

    void HandleVisual(SpellEffIndex /*effIndex*/) const
    {
        uint32 visualSpellId = GetCaster()->HasAura(SPELL_PALADIN_EXECUTIONERS_WILL)
            ? SPELL_PALADIN_EXECUTION_SENTENCE_11_SECONDS
            : SPELL_PALADIN_EXECUTION_SENTENCE_8_SECONDS;
        GetCaster()->CastSpell(GetHitUnit(), visualSpellId,
            CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_execution_sentence::HandleVisual, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// The sentenced enemy's aura holds what 387113 deals as it expires; the paladin's 1234189 adds to it.
class spell_pal_execution_sentence_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_EXECUTION_SENTENCE_DAMAGE });
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        SpellEffectValue amount = aurEff->GetAmount();
        if (!amount || GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_PALADIN_EXECUTION_SENTENCE_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
            });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_execution_sentence_aura::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1234189 - Execution Sentence (on the paladin)
// "After $d, they suffer $s2% of the Holy damage you dealt to all targets affected by the initial blast during that time": the paladin's
// damage, physical apart, to every enemy that carries the blast's 1260251 adds eff1 percent of itself to the sentenced enemy's aura.
class spell_pal_execution_sentence_gather : public AuraScript
{
    static constexpr uint32 SPELL_EXECUTION_SENTENCE = 343527;
    static constexpr uint32 SPELL_EXECUTION_SENTENCE_BLAST = 1260251;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_EXECUTION_SENTENCE_DAMAGE, SPELL_EXECUTION_SENTENCE_BLAST })
            && ValidateSpellEffect({ { SPELL_EXECUTION_SENTENCE, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        Unit const* target = eventInfo.GetActionTarget();
        if (!damageInfo || !damageInfo->GetDamage() || !target || (damageInfo->GetSchoolMask() & ~SPELL_SCHOOL_MASK_NORMAL) == 0)
            return false;

        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id != SPELL_PALADIN_EXECUTION_SENTENCE_DAMAGE
            && target->HasAura(SPELL_EXECUTION_SENTENCE_BLAST, GetTarget()->GetGUID());
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        Unit* paladin = GetTarget();
        if (_sentenced.IsEmpty())
            for (Unit const* enemy : EnemiesWithin(paladin, paladin, 100.0f))
                if (enemy->HasAura(SPELL_EXECUTION_SENTENCE, paladin->GetGUID()))
                    _sentenced = enemy->GetGUID();

        Unit* sentenced = ObjectAccessor::GetUnit(*paladin, _sentenced);
        Aura* sentence = sentenced ? sentenced->GetAura(SPELL_EXECUTION_SENTENCE, paladin->GetGUID()) : nullptr;
        if (!sentence || !sentence->GetEffect(EFFECT_0) || !sentence->GetEffect(EFFECT_1))
            return;
        AuraEffect* gathered = sentence->GetEffect(EFFECT_0);
        gathered->ChangeAmount(gathered->GetAmount() + CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), sentence->GetEffect(EFFECT_1)->GetAmount()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_execution_sentence_gather::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_execution_sentence_gather::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    ObjectGuid _sentenced;
};

// 403530 - Punishment: "Successfully interrupting an enemy with Rebuke or Avenger's Shield casts an extra Blessed Hammer / Hammer of
// the Righteous / Holy Shock / Crusader Strike" (the text's choice follows the known talent or passive, in that order).
// The spell_proc row gates it on PROC_HIT_INTERRUPT, which EffectInterruptCast sets on the target's ProcHitMask only when it stops a
// cast (the effects run before TargetInfo::DoDamageAndTriggers builds the proc event); the spell id check keeps other interrupts out.
// Effect 1 (PROC_TRIGGER_SPELL, TriggerSpell 0) is a placeholder and is swallowed.
class spell_pal_punishment : public AuraScript
{
    static constexpr uint32 SPELL_REBUKE = 96231;
    static constexpr uint32 SPELL_HAMMER_OF_THE_RIGHTEOUS = 53595;
    static constexpr uint32 SPELL_CRUSADER_STRIKE = 35395;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_REBUKE, SPELL_PALADIN_AVENGERS_SHIELD, SPELL_PALADIN_BLESSED_HAMMER, SPELL_HAMMER_OF_THE_RIGHTEOUS,
            SPELL_PALADIN_HOLY_SHOCK, SPELL_CRUSADER_STRIKE });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_REBUKE || spellInfo->Id == SPELL_PALADIN_AVENGERS_SHIELD);
    }

    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();
        if (!caster || !target)
            return;

        Player const* player = caster->ToPlayer();
        uint32 spellId = SPELL_CRUSADER_STRIKE;
        if (player && player->HasSpell(SPELL_PALADIN_BLESSED_HAMMER))
            spellId = SPELL_PALADIN_BLESSED_HAMMER;
        else if (player && player->HasSpell(SPELL_HAMMER_OF_THE_RIGHTEOUS))
            spellId = SPELL_HAMMER_OF_THE_RIGHTEOUS;
        else if (player && player->HasSpell(SPELL_HOLY_PALADIN_PASSIVE))
            spellId = SPELL_PALADIN_HOLY_SHOCK;

        int32 const before = caster->GetPower(POWER_HOLY_POWER);
        caster->CastSpell(target, spellId, CastSpellExtraArgs(aurEff));
        TC_LOG_INFO("spells.paladin", "Punishment 403530: {} interrupted {} with {}, cast {}, Holy Power {} -> {}", caster->GetName(),
            target->GetName(), eventInfo.GetSpellInfo()->Id, spellId, before, caster->GetPower(POWER_HOLY_POWER));
    }

    static void HandlePlaceholder(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/)
    {
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_punishment::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_punishment::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_punishment::HandlePlaceholder, EFFECT_1, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 383344 - Expurgation
class spell_pal_expurgation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_EXPURGATION });
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_PALADIN_EXPURGATION, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_expurgation::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 205191 - Eye for an Eye
class spell_pal_eye_for_an_eye : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_EYE_FOR_AN_EYE_TRIGGERED });
    }

    void HandleEffectProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        GetTarget()->CastSpell(eventInfo.GetActor(), SPELL_PALADIN_EYE_FOR_AN_EYE_TRIGGERED, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_eye_for_an_eye::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 383328 - Final Verdict
class spell_pal_final_verdict : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_FINAL_VERDICT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        if (!roll_chance(GetEffectValue()))
            return;

        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_PALADIN_FINAL_VERDICT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_final_verdict::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 234299 - Fist of Justice
class spell_pal_fist_of_justice : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_HAMMER_OF_JUSTICE });
    }

    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        if (Spell const* procSpell = eventInfo.GetProcSpell())
            return procSpell->HasPowerTypeCost(POWER_HOLY_POWER);

        return false;
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& /*procInfo*/)
    {
        int32 value = aurEff->GetAmount() / 10;

        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_PALADIN_HAMMER_OF_JUSTICE, Seconds(-value));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_fist_of_justice::CheckEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_fist_of_justice::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 406101 - Faith's Armor
// Tooltip: "Shield of the Righteous (Protection) / Word of Glory (other specs) grants 20% bonus armor for 4.5 sec."
// Reference: SimulationCraft midnight holy_power_consumer (buffs.faiths_armor on the paladin itself).
// The aura is SPELL_AURA_DUMMY with no triggered spell; the buff 379017 is cast on the paladin, also when Word of Glory heals another.
// Protection gets 5%: the Protection Paladin spec aura 137028 effect 14 (flat -15 to PointsIndex0, label 2603) lowers 379017's 20.
class spell_pal_faiths_armor : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS, SPELL_PALADIN_WORD_OF_GLORY, SPELL_PALADIN_FAITHS_ARMOR_BUFF });
    }

    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        if (!procSpell)
            return false;

        Player const* player = GetTarget()->ToPlayer();
        bool const protection = player && player->GetPrimarySpecialization() == ChrSpecialization::PaladinProtection;
        return procSpell->Id == (protection ? SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS : SPELL_PALADIN_WORD_OF_GLORY);
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        uint32 armorBefore = target->GetArmor();
        target->CastSpell(target, SPELL_PALADIN_FAITHS_ARMOR_BUFF, CastSpellExtraArgs(aurEff).SetTriggeringSpell(eventInfo.GetProcSpell()));

        Player const* player = target->ToPlayer();
        AuraEffect const* buff = target->GetAuraEffect(SPELL_PALADIN_FAITHS_ARMOR_BUFF, EFFECT_0);
        TC_LOG_DEBUG("spells.paladin", "Faith's Armor 406101: caster {} spec {} proc spell {} armor {} -> {}, buff 379017 on caster: {} (amount {}, base amount {})",
            target->GetName(), player ? uint32(player->GetPrimarySpecialization()) : 0, eventInfo.GetSpellInfo()->Id,
            armorBefore, target->GetArmor(), buff != nullptr, buff ? buff->GetAmount() : 0, buff ? buff->GetBaseAmount() : 0);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_faiths_armor::CheckEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_faiths_armor::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 392928 - Tirion's Devotion
// Lay on Hands' cooldown is reduced by the aura amount (ms) per Holy Power actually paid (a free spender pays 0)
class spell_pal_tirions_devotion : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_LAY_ON_HANDS });
    }

    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        _spent = 0;
        if (Spell const* procSpell = eventInfo.GetProcSpell())
            _spent = procSpell->GetPowerTypeCostAmount(POWER_HOLY_POWER).value_or(0);

        return _spent > 0;
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        Unit* target = GetTarget();
        SpellInfo const* layOnHands = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_LAY_ON_HANDS, DIFFICULTY_NONE);
        int64 before = target->GetSpellHistory()->GetRemainingCooldown(layOnHands).count();

        target->GetSpellHistory()->ModifyCooldown(layOnHands, Milliseconds(-aurEff->GetAmountAsInt() * _spent));

        int64 after = target->GetSpellHistory()->GetRemainingCooldown(layOnHands).count();
        TC_LOG_DEBUG("spells.paladin", "Tirion's Devotion 392928: caster {} spell {} spent {} Holy Power, Lay on Hands 633 cooldown {} -> {} ms",
            target->GetName(), eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0, _spent, before, after);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_tirions_devotion::CheckEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_tirions_devotion::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    int32 _spent = 0;
};

// Grand Crusader (85043): 15% (eff0 amount) to reset Avenger's Shield and apply the 85416 glow buff
static void TryGrandCrusaderProc(Unit* caster, char const* source)
{
    if (!caster || caster->GetTypeId() != TYPEID_PLAYER)
        return;

    AuraEffect const* aurEff = caster->GetAuraEffect(SPELL_PALADIN_GRAND_CRUSADER, EFFECT_0);
    if (!aurEff)
        return;

    bool const hit = roll_chance(float(aurEff->GetAmount()));
    TC_LOG_INFO("server.worldserver", "GrandCrusader roll: {} source {} chance {} result {}", caster->GetName(), source, aurEff->GetAmount(), hit ? "proc" : "none");
    if (!hit)
        return;

    SpellHistory* gcdiagHistory = caster->GetSpellHistory(); // GCDiag
    bool const gcdiagHadCd = gcdiagHistory->HasCooldown(SPELL_PALADIN_AVENGERS_SHIELD); // GCDiag
    int64 const gcdiagRemBefore = std::chrono::duration_cast<Milliseconds>(gcdiagHistory->GetRemainingCooldown(sSpellMgr->AssertSpellInfo(SPELL_PALADIN_AVENGERS_SHIELD, DIFFICULTY_NONE))).count(); // GCDiag
    caster->GetSpellHistory()->ResetCooldown(SPELL_PALADIN_AVENGERS_SHIELD, true);
    bool const gcdiagHasCdAfter = gcdiagHistory->HasCooldown(SPELL_PALADIN_AVENGERS_SHIELD); // GCDiag
    int64 const gcdiagRemAfter = std::chrono::duration_cast<Milliseconds>(gcdiagHistory->GetRemainingCooldown(sSpellMgr->AssertSpellInfo(SPELL_PALADIN_AVENGERS_SHIELD, DIFFICULTY_NONE))).count(); // GCDiag
    caster->CastSpell(caster, SPELL_PALADIN_GRAND_CRUSADER_BUFF, TRIGGERED_FULL_MASK);
    TC_LOG_INFO("server.worldserver", "GCDiag reset: {} source {} before hasCd {} remMs {} after hasCd {} remMs {} aura85416 {} onHold {}", caster->GetName(), source, gcdiagHadCd, gcdiagRemBefore, gcdiagHasCdAfter, gcdiagRemAfter, caster->HasAura(SPELL_PALADIN_GRAND_CRUSADER_BUFF), gcdiagHistory->HasCooldownOnHold(SPELL_PALADIN_AVENGERS_SHIELD)); // GCDiag
    TC_LOG_INFO("server.worldserver", "GrandCrusader proc: {} source {}", caster->GetName(), source);
}

// 85043 - Grand Crusader (avoided melee attack: dodge/parry/miss, see spell_proc)
class spell_pal_grand_crusader : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AVENGERS_SHIELD, SPELL_PALADIN_GRAND_CRUSADER_BUFF });
    }

    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        return GetTarget()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleEffectProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        TryGrandCrusaderProc(GetTarget(), "avoid");
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_grand_crusader::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_grand_crusader::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 85416 - Grand Crusader buff (GCDiag: log how it goes away; the charge is dropped by the spell_proc row)
class spell_pal_grand_crusader_buff : public AuraScript
{
    void HandleAfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Aura const* aura = GetAura();
        int32 const elapsed = aura->GetMaxDuration() - aura->GetDuration();
        char const* modeName = "default";
        switch (GetTargetApplication()->GetRemoveMode())
        {
            case AURA_REMOVE_BY_EXPIRE: modeName = "expire"; break;
            case AURA_REMOVE_BY_CANCEL: modeName = "cancel"; break;
            case AURA_REMOVE_BY_ENEMY_SPELL: modeName = "enemy"; break;
            default: break;
        }
        TC_LOG_INFO("server.worldserver", "GCDiag aura85416 removed: {} mode {} msSinceApply {}", GetTarget()->GetName(), modeName, elapsed); // GCDiag
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_grand_crusader_buff::HandleAfterRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 204019 - Blessed Hammer, 35395 - Crusader Strike: one Grand Crusader roll per cast
class spell_pal_grand_crusader_cast : public SpellScript
{
    void HandleAfterCast()
    {
        TryGrandCrusaderProc(GetCaster(), GetSpellInfo()->Id == 204019 ? "blessed hammer" : "crusader strike");
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_grand_crusader_cast::HandleAfterCast);
    }
};

// 54968 - Glyph of Holy Light
class spell_pal_glyph_of_holy_light : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        uint32 const maxTargets = GetSpellInfo()->MaxAffectedTargets;

        if (targets.size() > maxTargets)
        {
            targets.sort(Trinity::Predicates::HealthPctOrderPred());
            targets.resize(maxTargets);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_glyph_of_holy_light::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 85222 - Light of Dawn
// Heals up to effect 1 injured allies in the radius, the most injured first.
class spell_pal_light_of_dawn : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove_if([](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || unit->IsFullHealth();
        });

        uint32 const maxTargets = uint32(GetEffectInfo(EFFECT_1).CalcValue(GetCaster()));
        if (targets.size() > maxTargets)
        {
            targets.sort(Trinity::Predicates::HealthPctOrderPred());
            targets.resize(maxTargets);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_light_of_dawn::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 377128 - Golden Path (attached to 26573 - Consecration)
class spell_pal_golden_path : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_GOLDEN_PATH_TALENT, SPELL_PALADIN_GOLDEN_PATH_HEAL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_PALADIN_GOLDEN_PATH_TALENT);
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/) const
    {
        for (AreaTrigger const* at : GetTarget()->GetAreaTriggers(SPELL_PALADIN_CONSECRATION))
            GetTarget()->CastSpell(at->GetPosition(), SPELL_PALADIN_GOLDEN_PATH_HEAL, TRIGGERED_FULL_MASK & ~TRIGGERED_CAST_DIRECTLY);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_golden_path::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 377129 - Golden Path: "heals you and $377128s2 allies within it"
class spell_pal_golden_path_target_selector : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PALADIN_GOLDEN_PATH_TALENT, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* caster = GetCaster();
        Trinity::Containers::Lists::RemoveUnique(targets, caster);
        if (AuraEffect const* maxTargets = caster->GetAuraEffect(SPELL_PALADIN_GOLDEN_PATH_TALENT, EFFECT_1))
            Trinity::Containers::RandomResize(targets, maxTargets->GetAmountAsInt());

        targets.push_front(caster);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_golden_path_target_selector::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 53595 - Hammer of the Righteous
struct spell_pal_hammer_of_the_righteous : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_CONSECRATION_PROTECTION_AURA,
            SPELL_PALADIN_HAMMER_OF_THE_RIGHTEOUS_AOE
        });
    }

    void HandleAfterCast()
    {
        TryGrandCrusaderProc(GetCaster(), "hammer of the righteous");
    }

    void HandleAoEHit(SpellEffIndex /*effIndex*/)
    {
        if (GetCaster()->HasAura(SPELL_PALADIN_CONSECRATION_PROTECTION_AURA))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_HAMMER_OF_THE_RIGHTEOUS_AOE);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_hammer_of_the_righteous::HandleAfterCast);
        OnEffectHitTarget += SpellEffectFn(spell_pal_hammer_of_the_righteous::HandleAoEHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Hammer of Wrath (1241288, Retribution and Holy class talent): Hammer of Wrath 24275 is never learned; it is Judgment's override
// while wings are up. The client data's override aura 1241410 (OVERRIDE_ACTIONBAR_SPELLS: Judgment 20271 -> 24275,
// 275773 -> 24275, 275773 -> 1241413, 406957 -> 1279408) is applied by nothing, so it is applied here while any of the
// wings auras is on a Retribution or Holy paladin with the talent. Each wings aura also carries ABILITY_IGNORE_AURASTATE on 24275's
// class mask, which lifts its target-below-20% requirement for the window.
enum PaladinHammerOfWrath
{
    SPELL_PALADIN_HOW_TALENT                     = 1241288,
    SPELL_PALADIN_HOW_OVERRIDE                   = 1241410,
    SPELL_PALADIN_HOW_HAMMER_OF_WRATH            = 24275,
    SPELL_PALADIN_HOW_CRUSADE                    = 231895,
    SPELL_PALADIN_HOW_RADIANT_GLORY_WRATH        = 454351,
    SPELL_PALADIN_HOW_RADIANT_GLORY_CRUSADE      = 454373
};

// 31884 - Avenging Wrath
// Seek Deliverance 1271016 rides on two Avenging Wrath effects no client spell modifies: effect 9 (SPELL_AURA_MASTERY, base 0)
// takes Seek Deliverance's effect 2 as a malus cancelling its effect 0 mastery, effect 12 (SPELL_AURA_MOD_SPEED_ALWAYS, base 30)
// is Seek Deliverance's effect 1 movement speed. Without the talent both are 0.
class spell_pal_avenging_wrath_seek_deliverance : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { SPELL_PALADIN_SEEK_DELIVERANCE, EFFECT_2 }, { spellInfo->Id, EFFECT_12 } })
            && spellInfo->GetEffect(EFFECT_9).IsAura(SPELL_AURA_MASTERY)
            && spellInfo->GetEffect(EFFECT_12).IsAura(SPELL_AURA_MOD_SPEED_ALWAYS);
    }

    void CalcMastery(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        AuraEffect const* seek = GetUnitOwner()->GetAuraEffect(SPELL_PALADIN_SEEK_DELIVERANCE, EFFECT_2);
        amount = seek ? -seek->GetAmount() : 0;
    }

    void CalcSpeed(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        AuraEffect const* seek = GetUnitOwner()->GetAuraEffect(SPELL_PALADIN_SEEK_DELIVERANCE, EFFECT_1);
        amount = seek ? seek->GetAmount() : 0;
    }

    void LogState(AuraEffect const* /*aurEff*/, AuraEffectHandleModes mode) const
    {
        // effects apply/unapply in index order, so at effect 12 both 9 and 12 are in place (apply) or gone (remove)
        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return;
        TC_LOG_INFO("spells.paladin", "Seek Deliverance 1271016: {} Avenging Wrath {} -> talent {} mastery effect {} speed effect {} Mastery {:.2f} run speed rate {:.2f}",
            player->GetName(), (mode & AURA_EFFECT_HANDLE_REAL) && !GetAura()->IsRemoved() && player->HasAura(GetId()) ? "on" : "off", player->HasAura(SPELL_PALADIN_SEEK_DELIVERANCE),
            GetEffect(EFFECT_9) ? GetEffect(EFFECT_9)->GetAmount() : 0, GetEffect(EFFECT_12) ? GetEffect(EFFECT_12)->GetAmount() : 0,
            float(player->m_activePlayerData->Mastery), player->GetSpeedRate(MOVE_RUN));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_avenging_wrath_seek_deliverance::CalcMastery, EFFECT_9, SPELL_AURA_MASTERY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_avenging_wrath_seek_deliverance::CalcSpeed, EFFECT_12, SPELL_AURA_MOD_SPEED_ALWAYS);
        AfterEffectApply += AuraEffectApplyFn(spell_pal_avenging_wrath_seek_deliverance::LogState, EFFECT_12, SPELL_AURA_MOD_SPEED_ALWAYS, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_avenging_wrath_seek_deliverance::LogState, EFFECT_12, SPELL_AURA_MOD_SPEED_ALWAYS, AURA_EFFECT_HANDLE_REAL);
    }
};

// Crusade 1253598 (Retribution talent): "Avenging Wrath now grants you $s1% Haste. Each Holy Power spent during Avenging Wrath
// increases Haste by an additional $s1%, up to $s2%." Avenging Wrath 31884 and Radiant Glory's Avenging Wrath 454351 carry that
// haste on effect 10 (SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE, base 3), which no client spell modifies and whose tooltip shows
// it only with Crusade. Without Crusade effect 10 is 0; with Crusade it starts at Crusade effect 0 and spell_pal_crusade_haste
// raises it by Crusade effect 0 per Holy Power spent, capped at Crusade effect 1.
enum PaladinCrusadeHaste
{
    SPELL_PALADIN_CRUSADE_HASTE_TALENT           = 1253598,
    SPELL_PALADIN_CRUSADE_HASTE_RADIANT_GLORY_AW = 454351
};

// A spender made free (Divine Purpose, Empyrean Power, Shining Light) pays 0 Holy Power but counts as its base 3; a Hammer of
// Light made free by Light's Deliverance 433732 alone counts 0 (SimulationCraft holy_power_consumer_t: num_hopo_spent)
static constexpr int32 CRUSADE_FREE_SPENDER_HOLY_POWER = 3;

static AuraEffect* GetCrusadeWingsHasteEffect(Unit const* unit)
{
    for (uint32 wings : { uint32(SPELL_PALADIN_AVENGING_WRATH), uint32(SPELL_PALADIN_CRUSADE_HASTE_RADIANT_GLORY_AW) })
        if (AuraEffect* haste = unit->GetAuraEffect(wings, EFFECT_10))
            return haste;
    return nullptr;
}

// ModHaste is the melee attack-time multiplier (1 / (1 + haste)); the percent is what the character sheet shows
static float CrusadeHastePct(Unit const* unit)
{
    float const modHaste = unit->m_unitData->ModHaste;
    return modHaste > 0.0f ? (1.0f / modHaste - 1.0f) * 100.0f : 0.0f;
}

// 31884 - Avenging Wrath, 454351 - Avenging Wrath (Radiant Glory)
class spell_pal_avenging_wrath_crusade_haste : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { SPELL_PALADIN_CRUSADE_HASTE_TALENT, EFFECT_1 }, { spellInfo->Id, EFFECT_10 } })
            && spellInfo->GetEffect(EFFECT_10).IsAura(SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE);
    }

    void CalcHaste(AuraEffect const* aurEff, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        // Re-applying the active aura (Radiant Glory re-triggering 454351, a recast) runs Aura::SetStackAmount, which recalculates
        // every effect regardless of canBeRecalculated: keep the haste the Holy Power spent so far has built
        if (_initialized)
        {
            amount = aurEff->GetAmount();
            return;
        }

        _initialized = true;
        AuraEffect const* crusade = GetUnitOwner()->GetAuraEffect(SPELL_PALADIN_CRUSADE_HASTE_TALENT, EFFECT_0);
        amount = crusade ? crusade->GetAmount() : 0;
    }

    void CaptureHasteBefore(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _modHasteBefore = GetTarget()->m_unitData->ModHaste;
        _hastePctBefore = CrusadeHastePct(GetTarget());
    }

    void LogApply(AuraEffect const* aurEff, AuraEffectHandleModes mode) const
    {
        Unit* target = GetTarget();
        if (mode & AURA_EFFECT_HANDLE_REAL)
            TC_LOG_INFO("spells.paladin", "Crusade 1253598: {} wings {} applied, Crusade {}, haste effect {} ModHaste {:.4f} -> {:.4f} haste {:.2f}% -> {:.2f}%",
                target->GetName(), GetId(), target->HasAura(SPELL_PALADIN_CRUSADE_HASTE_TALENT) ? "yes" : "no", aurEff->GetAmountAsInt(),
                _modHasteBefore, float(target->m_unitData->ModHaste), _hastePctBefore, CrusadeHastePct(target));
        else
            TC_LOG_INFO("spells.paladin", "Crusade 1253598: {} wings {} re-applied, duration {} ms, haste effect kept {} ModHaste {:.4f} haste {:.2f}%",
                target->GetName(), GetId(), GetDuration(), aurEff->GetAmountAsInt(), float(target->m_unitData->ModHaste), CrusadeHastePct(target));
    }

    void LogRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        TC_LOG_INFO("spells.paladin", "Crusade 1253598: {} wings {} removed, haste effect {} ModHaste {:.4f} haste {:.2f}%",
            target->GetName(), GetId(), aurEff->GetAmountAsInt(), float(target->m_unitData->ModHaste), CrusadeHastePct(target));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_avenging_wrath_crusade_haste::CalcHaste, EFFECT_10, SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE);
        OnEffectApply += AuraEffectApplyFn(spell_pal_avenging_wrath_crusade_haste::CaptureHasteBefore, EFFECT_10, SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectApply += AuraEffectApplyFn(spell_pal_avenging_wrath_crusade_haste::LogApply, EFFECT_10, SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_avenging_wrath_crusade_haste::LogRemove, EFFECT_10, SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE, AURA_EFFECT_HANDLE_REAL);
    }

    bool _initialized = false;
    float _modHasteBefore = 0.0f;
    float _hastePctBefore = 0.0f;
};

// 1253598 - Crusade
// Procs on every successful cast (DB2 ProcTypeMask2 PROC_FLAG_2_CAST_SUCCESSFUL); acts on a cast with a Holy Power cost while the
// owner has Avenging Wrath 31884 or 454351. The Holy Power spent is what the spender paid, 3 for a spender made free, 0 for a
// Hammer of Light made free by Light's Deliverance.
class spell_pal_crusade_haste : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AVENGING_WRATH, SPELL_PALADIN_CRUSADE_HASTE_RADIANT_GLORY_AW })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    // Holy Power the cast spent: absent for a spell without a Holy Power cost (Hammer of Light's cleave); a cost present but 0 is a
    // spender made free. Read from the event in both hooks: a cast triggered while another aura's proc runs re-enters
    // CheckEffectProc for its own event before this aura's OnEffectProc, so a value kept between the two would be the wrong cast's.
    static Optional<int32> HolyPowerSpent(ProcEventInfo const& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return {};

        Optional<int32> const cost = procSpell->GetPowerTypeCostAmount(POWER_HOLY_POWER);
        if (!cost || *cost < 0)
            return {};

        if (*cost > 0)
            return *cost;

        return IsLightsDeliveranceFree(procSpell) ? 0 : CRUSADE_FREE_SPENDER_HOLY_POWER;
    }

    // The cost modifiers that applied to the cast are in Spell::m_appliedMods (Player::ApplyModToSpell from CalcPowerCost); the
    // 433732 aura may already be gone from the owner, its charge dropped in this same cast-phase proc pass
    static bool IsLightsDeliveranceFree(Spell const* procSpell)
    {
        bool lightsDeliverance = false;
        for (Aura const* mod : procSpell->m_appliedMods)
        {
            if (mod->GetId() == SPELL_PALADIN_DIVINE_PURPOSE_TRIGGERED || mod->GetId() == SPELL_PALADIN_CRUSADE_DIVINE_PURPOSE_BUFF)
                return false;
            if (mod->GetId() == SPELL_PALADIN_LIGHTS_DELIVERANCE_FREE)
                lightsDeliverance = true;
        }
        return lightsDeliverance;
    }

    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        return HolyPowerSpent(eventInfo).has_value() && GetCrusadeWingsHasteEffect(GetTarget());
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        Unit* target = GetTarget();
        AuraEffect* haste = GetCrusadeWingsHasteEffect(target);
        Optional<int32> const spent = HolyPowerSpent(eventInfo);
        if (!haste || !spent)
            return;

        bool const free = eventInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_HOLY_POWER).value_or(0) == 0;
        bool const lightsDeliverance = free && *spent == 0;
        int32 const cap = GetEffect(EFFECT_1) ? GetEffect(EFFECT_1)->GetAmountAsInt() : 0;
        int32 const before = haste->GetAmountAsInt();
        int32 const after = std::min(before + aurEff->GetAmountAsInt() * *spent, std::max(cap, before));
        float const modHasteBefore = target->m_unitData->ModHaste;
        float const hastePctBefore = CrusadeHastePct(target);
        if (after != before)
            haste->ChangeAmount(after);

        TC_LOG_INFO("spells.paladin", "Crusade 1253598: {} wings {} spell {} spent {}{} haste effect {} -> {} (cap {}) ModHaste {:.4f} -> {:.4f} haste {:.2f}% -> {:.2f}%",
            target->GetName(), haste->GetId(), eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0, *spent, lightsDeliverance ? " (free, Light's Deliverance)" : free ? " (free)" : "",
            before, haste->GetAmountAsInt(), cap, modHasteBefore, float(target->m_unitData->ModHaste), hastePctBefore, CrusadeHastePct(target));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_crusade_haste::CheckEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_crusade_haste::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 31884 - Avenging Wrath, 231895 - Crusade, 454351 / 454373 - Avenging Wrath / Crusade (Radiant Glory)
class spell_pal_hammer_of_wrath_wings : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_HOW_TALENT,
            SPELL_PALADIN_HOW_OVERRIDE,
            SPELL_PALADIN_HOW_HAMMER_OF_WRATH,
            SPELL_PALADIN_AVENGING_WRATH,
            SPELL_PALADIN_HOW_CRUSADE,
            SPELL_PALADIN_HOW_RADIANT_GLORY_WRATH,
            SPELL_PALADIN_HOW_RADIANT_GLORY_CRUSADE
        });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || (player->GetPrimarySpecialization() != ChrSpecialization::PaladinRetribution
            && player->GetPrimarySpecialization() != ChrSpecialization::PaladinHoly))
            return;

        if (!player->HasSpell(SPELL_PALADIN_HOW_TALENT))
        {
            TC_LOG_DEBUG("spells.paladin", "Hammer of Wrath 1241288: caster {} wings {} -> no talent (HasSpell {} HasAura {})", player->GetName(),
                GetId(), player->HasSpell(SPELL_PALADIN_HOW_TALENT), player->HasAura(SPELL_PALADIN_HOW_TALENT));
            return;
        }

        if (player->HasAura(SPELL_PALADIN_HOW_OVERRIDE))
            return;

        player->CastSpell(player, SPELL_PALADIN_HOW_OVERRIDE, TRIGGERED_FULL_MASK);
        TC_LOG_INFO("spells.paladin", "Hammer of Wrath 1241288: caster {} wings {} -> override 1241410 applied", player->GetName(), GetId());
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        if (!target->HasAura(SPELL_PALADIN_HOW_OVERRIDE))
            return;

        for (uint32 wings : { uint32(SPELL_PALADIN_AVENGING_WRATH), uint32(SPELL_PALADIN_HOW_CRUSADE),
            uint32(SPELL_PALADIN_HOW_RADIANT_GLORY_WRATH), uint32(SPELL_PALADIN_HOW_RADIANT_GLORY_CRUSADE) })
        {
            Aura const* other = target->GetAura(wings);
            if (other && other != GetAura() && !other->IsRemoved())
                return;
        }

        target->RemoveAurasDueToSpell(SPELL_PALADIN_HOW_OVERRIDE);
        TC_LOG_INFO("spells.paladin", "Hammer of Wrath 1241288: caster {} wings {} -> override 1241410 removed", target->GetName(), GetId());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pal_hammer_of_wrath_wings::HandleApply, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_hammer_of_wrath_wings::HandleRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1241410 - Hammer of Wrath override
// The aura effects are walked newest-first (Unit::_RegisterAuraEffect push_front), so Holy's Judgment 275773 would resolve
// through effect 2 (-> 24275, Retribution's hammer) before effect 0 (-> 1241413). Outside Retribution effect 2 takes
// effect 0's replacement.
class spell_pal_hammer_of_wrath_override : public AuraScript
{
    void CalculateHolyReplacement(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        Unit* owner = GetUnitOwner();
        Player* player = owner ? owner->ToPlayer() : nullptr;
        if (!player || player->GetPrimarySpecialization() == ChrSpecialization::PaladinRetribution)
            return;

        if (AuraEffect const* holy = GetEffect(EFFECT_0))
            amount = holy->GetAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_hammer_of_wrath_override::CalculateHolyReplacement, EFFECT_2, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS);
    }
};

// 24275 - Hammer of Wrath
class spell_pal_hammer_of_wrath : public SpellScript
{
    void HandleCast() const
    {
        Unit* target = GetExplTargetUnit();
        TC_LOG_DEBUG("spells.paladin", "Hammer of Wrath 24275 cast: caster {} target {} hp {:.1f}%", GetCaster()->GetName(),
            target ? target->GetName() : "none", target ? target->GetHealthPct() : 0.0f);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_pal_hammer_of_wrath::HandleCast);
    }
};

namespace PaladinBlessedChampion
{
    constexpr uint32 TALENT = 403010;

    // Effect 3 more targets, the nearest to the strike's own; without the talent it strikes that one only
    void LimitTargets(Unit const* paladin, Unit* primary, std::list<WorldObject*>& targets)
    {
        targets.remove(primary);
        AuraEffect const* talent = paladin->GetAuraEffect(TALENT, EFFECT_3);
        uint32 const count = GatheredHitRules::SecondaryTargets(uint32(targets.size()), talent ? talent->GetAmountAsInt() : 0);
        if (primary)
            targets.sort(Trinity::ObjectDistanceOrderPred(primary));
        targets.resize(count);
    }
}

// 20271 - Judgment, 24275 - Hammer of Wrath: effect 2, whose coefficient holds the reduction, is Blessed Champion's area
class spell_pal_blessed_champion_area : public SpellScript
{
    void LimitTargets(std::list<WorldObject*>& targets) const
    {
        PaladinBlessedChampion::LimitTargets(GetCaster(), GetExplTargetUnit(), targets);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_blessed_champion_area::LimitTargets, EFFECT_2, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 35395 - Crusader Strike, 408385 - Crusading Strikes: Blessed Champion adds chain targets, which take effect 2 percent less damage
class spell_pal_blessed_champion_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { PaladinBlessedChampion::TALENT, EFFECT_3 } });
    }

    void LimitTargets(std::list<WorldObject*>& targets) const
    {
        PaladinBlessedChampion::LimitTargets(GetCaster(), GetExplTargetUnit(), targets);
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (victim != GetExplTargetUnit())
            AddPct(pctMod, -sSpellMgr->AssertSpellInfo(PaladinBlessedChampion::TALENT, DIFFICULTY_NONE)->GetEffect(EFFECT_2).CalcValue(GetCaster()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_blessed_champion_strike::LimitTargets, EFFECT_0, TARGET_UNIT_TARGET_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_pal_blessed_champion_strike::CalculateDamage);
    }
};

// 6940 - Blessing of Sacrifice
// Ends when a redirected hit would take the paladin below effect 2 percent of its health (`BlessingOfSacrifice::Ends`); an immune paladin
// takes none and the blessing stays.
class spell_pal_hand_of_sacrifice : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void Split(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& splitAmount)
    {
        Unit* paladin = GetCaster();
        if (!paladin || paladin->IsImmunedToDamage(dmgInfo.GetSchoolMask()))
            return;

        uint64 absorb = 0;
        for (AuraEffect const* shield : paladin->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
            if ((shield->GetMiscValue() & dmgInfo.GetSchoolMask()) && shield->GetAmount() > 0)
                absorb += uint64(shield->GetAmount());

        if (!BlessingOfSacrifice::Ends(paladin->GetHealth(), paladin->GetMaxHealth(), splitAmount, absorb, float(GetEffectInfo(EFFECT_2).CalcValue(paladin))))
            return;

        dmgInfo.AbsorbDamage(splitAmount);
        splitAmount = 0;
        Remove();
    }

    void Register() override
    {
        OnEffectSplit += AuraEffectSplitFn(spell_pal_hand_of_sacrifice::Split, EFFECT_0);
    }
};

// 54149 - Infusion of Light
// One charge (Inflorescence of the Sunwell 392907 adds one through SpellModOp::ProcCharges); each consumer takes one.
// Consumers: Flash of Light, whose cast carries the aura's modifiers (effects 0, 2 and 7: healing, power cost, cast
// time), and Judgment 275773 / Hammer of Wrath 1241413, which no effect's class mask covers (the spell_proc row's family
// mask lets them reach the aura): effect 5 is the empowered Judgment's additional Holy Power, and Divine Revelations
// 387808 refunds effect 0 / 1000 percent of maximum mana through 387812 on that consumption only. Holy Light 82326 does
// not consume it (effect 1 and its energize 356717 are not used). Effect 3 is Greater Judgment's extra prevention
// (spell_pal_greater_judgment); effects 4 and 6 have no handler.
class spell_pal_infusion_of_light : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_DIVINE_REVELATIONS_ENERGIZE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_7 }, { SPELL_PALADIN_DIVINE_REVELATIONS, EFFECT_0 } });
    }

    static bool IsJudgmentConsumer(ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_PALADIN_JUDGMENT_HOLY || spellInfo->Id == SPELL_PALADIN_HAMMER_OF_WRATH_HOLY);
    }

    bool IsFlashOfLightConsumer(ProcEventInfo const& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        return procSpell && procSpell->m_appliedMods.contains(GetAura());
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return IsFlashOfLightConsumer(eventInfo) || IsJudgmentConsumer(eventInfo);
    }

    bool CheckFlashOfLightProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        return IsFlashOfLightConsumer(eventInfo);
    }

    bool CheckJudgmentProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        return IsJudgmentConsumer(eventInfo);
    }

    bool CheckNoProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        return false;
    }

    void HandleJudgmentProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        Unit* caster = GetTarget();

        caster->EnergizeBySpell(caster, GetSpellInfo(), aurEff->GetAmountAsInt(), POWER_HOLY_POWER);

        if (AuraEffect const* revelations = caster->GetAuraEffect(SPELL_PALADIN_DIVINE_REVELATIONS, EFFECT_0))
            caster->CastSpell(caster, SPELL_PALADIN_DIVINE_REVELATIONS_ENERGIZE, CastSpellExtraArgs(aurEff)
                .AddSpellBP0(revelations->GetAmount() / 1000.0));
    }

    // Valiance (432919): each Infusion of Light consumed takes e0 ms off Holy Armaments' charge recovery
    void HandleValiance(ProcEventInfo& /*eventInfo*/)
    {
        Unit* paladin = GetTarget();
        Optional<int32> const valiance = TalentAmount(paladin, SPELL_VALIANCE, EFFECT_0);
        if (!valiance)
            return;

        SpellInfo const* bulwark = sSpellMgr->GetSpellInfo(SPELL_HOLY_BULWARK, GetCastDifficulty());
        if (!bulwark || !bulwark->ChargeCategoryId)
            return;

        SpellHistory* history = paladin->GetSpellHistory();
        history->ModifyChargeRecoveryTime(bulwark->ChargeCategoryId, Milliseconds(-*valiance));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_infusion_of_light::CheckProc);
        AfterProc += AuraProcFn(spell_pal_infusion_of_light::HandleValiance);

        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_infusion_of_light::CheckFlashOfLightProc, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_infusion_of_light::CheckFlashOfLightProc, EFFECT_2, SPELL_AURA_ADD_FLAT_MODIFIER);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_infusion_of_light::CheckFlashOfLightProc, EFFECT_7, SPELL_AURA_ADD_PCT_MODIFIER);

        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_infusion_of_light::CheckNoProc, EFFECT_1, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_infusion_of_light::CheckNoProc, EFFECT_3, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_infusion_of_light::CheckNoProc, EFFECT_4, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_infusion_of_light::CheckNoProc, EFFECT_6, SPELL_AURA_DUMMY);

        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_infusion_of_light::CheckJudgmentProc, EFFECT_5, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_infusion_of_light::HandleJudgmentProc, EFFECT_5, SPELL_AURA_DUMMY);
    }
};

// 387808 - Divine Revelations
// Effect 0 is a SPELL_AURA_DUMMY carrying TriggerSpell 387812, which the core's dummy-proc path would cast on every
// spell and melee ability the aura's ProcTypeMask covers. The refund belongs to Infusion of Light's Judgment / Hammer
// of Wrath consumption only (spell_pal_infusion_of_light casts 387812 there), so this aura never procs on its own.
// Effect 1 (Flash of Light's additional healing while empowered) belongs to spell_pal_holy_light_heals.
class spell_pal_divine_revelations : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_divine_revelations::CheckProc);
    }
};

// 327193 - Moment of Glory
class spell_pal_moment_of_glory : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AVENGERS_SHIELD });
    }

    void HandleOnHit()
    {
        GetCaster()->GetSpellHistory()->ResetCooldown(SPELL_PALADIN_AVENGERS_SHIELD);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_pal_moment_of_glory::HandleOnHit);
    }
};

// 20271/275779/275773/406957 - Judgement (Retribution/Protection/Holy/Retribution Divine Toll)
class spell_pal_judgment : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_JUDGMENT_RANK_3,
            SPELL_PALADIN_JUDGMENT_GAIN_HOLY_POWER
        });
    }

    bool Load() override
    {
        return GetCaster()->HasSpell(SPELL_PALADIN_JUDGMENT_RANK_3);
    }

    void HandleOnCast() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_PALADIN_JUDGMENT_GAIN_HOLY_POWER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_pal_judgment::HandleOnCast);
    }
};

enum PaladinRetributionGreaterJudgment
{
    SPELL_PALADIN_GREATER_JUDGMENT_RET           = 231663,
    SPELL_PALADIN_JUDGMENT_DEBUFF                = 197277,
    SPELL_PALADIN_HIGHLORDS_WRATH                = 404512
};

// 20271 - Judgment (Retribution), 406957 - Judgment (Divine Toll), 24275 / 1279408 - Hammer of Wrath, which replaces them; on every enemy struck
// Greater Judgment 231663: "Judgment causes the target to take $s1% increased damage from your next Holy Power ability.
// Multiple applications may overlap." The talent is a dummy aura; the hit applies 197277 (SPELL_AURA_MOD_SPELL_DAMAGE_FROM_CASTER,
// the Holy Power spenders' class mask) to the target. Highlord's Wrath 404512: "Judgment applies an additional stack of Greater
// Judgment if it is known." Each spender that hits consumes one stack (spell_proc PROC_ATTR_USE_STACKS_FOR_CHARGES); effect 0
// carries SuppressPointsStacking, so the bonus does not grow with the stacks.
class spell_pal_greater_judgment_ret : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_GREATER_JUDGMENT_RET, SPELL_PALADIN_JUDGMENT_DEBUFF, SPELL_PALADIN_HIGHLORDS_WRATH });
    }

    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !caster->HasAura(SPELL_PALADIN_GREATER_JUDGMENT_RET))
            return;

        int32 const stacks = caster->HasAura(SPELL_PALADIN_HIGHLORDS_WRATH) ? 2 : 1;
        caster->CastSpell(target, SPELL_PALADIN_JUDGMENT_DEBUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_AURA_STACK, stacks } }
        });

        Aura const* debuff = target->GetAura(SPELL_PALADIN_JUDGMENT_DEBUFF, caster->GetGUID());
        TC_LOG_DEBUG("spells.paladin", "Greater Judgment 231663: {} Judgment {} on {}: 197277 stacks {} (+{})", caster->GetName(),
            GetSpellInfo()->Id, target->GetName(), debuff ? int32(debuff->GetStackAmount()) : 0, stacks);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_greater_judgment_ret::HandleHit, EFFECT_ALL, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 197277 - Judgment (the Greater Judgment debuff): logs each spender that consumes a stack.
class spell_pal_judgment_debuff : public AuraScript
{
    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        TC_LOG_DEBUG("spells.paladin", "Greater Judgment 231663: {} spent a stack on {} with {}, stacks before {}",
            eventInfo.GetActor() ? eventInfo.GetActor()->GetName() : "?", GetTarget()->GetName(),
            eventInfo.GetSpellInfo() ? int32(eventInfo.GetSpellInfo()->Id) : 0, int32(aurEff->GetBase()->GetStackAmount()));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_judgment_debuff::HandleProc, EFFECT_0, SPELL_AURA_MOD_SPELL_DAMAGE_FROM_CASTER);
    }
};

// 31884 - Avenging Wrath, 454351 - Avenging Wrath (Radiant Glory), 1316624 - Avenging Wrath
// Light Within 1261111 (Retribution talent, a dummy aura of base 10): "Avenging Wrath further increases the damage of Final
// Verdict and Divine Storm by $s1%." The wings carry that on effect 11 (SPELL_AURA_ADD_PCT_MODIFIER on Final Verdict and
// Divine Storm, base 0), which no client spell modifies: the talent's amount is set there.
class spell_pal_avenging_wrath_light_within : public AuraScript
{
    static constexpr uint32 SPELL_PALADIN_LIGHT_WITHIN = 1261111;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_LIGHT_WITHIN })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_11 } })
            && spellInfo->GetEffect(EFFECT_11).IsAura(SPELL_AURA_ADD_PCT_MODIFIER);
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (AuraEffect const* lightWithin = GetUnitOwner()->GetAuraEffect(SPELL_PALADIN_LIGHT_WITHIN, EFFECT_0))
            amount = lightWithin->GetAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_avenging_wrath_light_within::CalcAmount, EFFECT_11, SPELL_AURA_ADD_PCT_MODIFIER);
    }
};

// Consecration 26573's areatrigger at `target`, striking on its own timer.
static AreaTrigger* CreateConsecrationAt(Unit* paladin, Unit const* target)
{
    SpellInfo const* const consecration = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_CONSECRATION, paladin->GetMap()->GetDifficultyID());
    AreaTriggerCreatePropertiesId const createPropertiesId = { uint32(consecration->GetEffect(EFFECT_1).MiscValue), false };
    AreaTrigger* const at = AreaTrigger::CreateAreaTrigger(createPropertiesId, target->GetPosition(), consecration->CalcDuration(paladin),
        paladin, nullptr, { 0, 0 }, consecration);
    if (at)
        at->AI()->SetData(DATA_PALADIN_CONSECRATION_OWN_TICKS, 1);
    return at;
}

// 414113 - Righteous Judgment (attached to 275773 - Judgment (Holy))
// The talent is a dummy aura with no effect of its own: "Judgment casts Consecration at the target's location."
// Consecration 26573 is self-centred (RangeIndex 1): a triggered cast of it at the target is refused
// SPELL_FAILED_OUT_OF_RANGE (`Spell::CheckRange` checks triggered casts too). So the hit builds the same Consecration
// the hand cast does, at the target: 26573's areatrigger (effect 1's create properties) owned by the paladin and
// carrying spell id 26573. "The limit on Consecration does not apply to this effect": the areas overlap, and each strikes
// 81297 on its own hasted timer (`areatrigger_pal_consecration`). The Consecration creature 43499 (effect 2) is not summoned.
// 1309127 "Consecration" carries only the unhandled SPELL_EFFECT_324 and is not used.
// Hammer of Wrath 1241413, Judgment's override in the wings, does the same (logged keys: a Consecration on each cast).
class spell_pal_righteous_judgment : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_RIGHTEOUS_JUDGMENT })
            && ValidateSpellEffect({ { SPELL_PALADIN_CONSECRATION, EFFECT_1 } })
            && sSpellMgr->AssertSpellInfo(SPELL_PALADIN_CONSECRATION, DIFFICULTY_NONE)->GetEffect(EFFECT_1).IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER);
    }

    bool Load() override
    {
        // A talent spell the player knows (the trait applies no aura it can be read from on every core path).
        Unit* const caster = GetCaster();
        return caster->HasAura(SPELL_PALADIN_RIGHTEOUS_JUDGMENT)
            || (caster->IsPlayer() && caster->ToPlayer()->HasSpell(SPELL_PALADIN_RIGHTEOUS_JUDGMENT));
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* const caster = GetCaster();
        Unit* const target = GetHitUnit();
        if (!target)
            return;

        AreaTrigger* const at = CreateConsecrationAt(caster, target);

        TC_LOG_DEBUG("spells.paladin", "Righteous Judgment: {} Consecration at ({:.1f}, {:.1f}, {:.1f}) on {}'s hit: areatrigger {}, standing {}",
            caster->GetName(), target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), target->GetName(),
            at ? 1 : 0, caster->GetAreaTriggers(SPELL_PALADIN_CONSECRATION).size());

        ConsumeDivineGuidance(caster, target);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_righteous_judgment::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 184575 - Blade of Justice
// Consecrated Blade 404834 (a dummy aura): "Blade of Justice casts Consecration at the target's location. This effect can only occur every 10 sec."
class spell_pal_consecrated_blade : public SpellScript
{
    static constexpr uint32 SPELL_PALADIN_CONSECRATED_BLADE = 404834;
    static constexpr Milliseconds Recovery = 10s;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_CONSECRATED_BLADE })
            && ValidateSpellEffect({ { SPELL_PALADIN_CONSECRATION, EFFECT_1 } })
            && sSpellMgr->AssertSpellInfo(SPELL_PALADIN_CONSECRATION, DIFFICULTY_NONE)->GetEffect(EFFECT_1).IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER);
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_PALADIN_CONSECRATED_BLADE);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* const paladin = GetCaster();
        if (paladin->GetSpellHistory()->HasCooldown(SPELL_PALADIN_CONSECRATED_BLADE))
            return;
        paladin->GetSpellHistory()->AddCooldown(SPELL_PALADIN_CONSECRATED_BLADE, 0, Recovery);
        CreateConsecrationAt(paladin, GetHitUnit());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_consecrated_blade::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 403495 - Judgment of Justice (attached to 20271 - Judgment and 406957 - Divine Toll Judgment)
class spell_pal_judgment_of_justice : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_JUDGMENT_OF_JUSTICE_TALENT, SPELL_PALADIN_JUDGMENT_OF_JUSTICE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spellInfo->GetEffect(EFFECT_1).IsEffect(SPELL_EFFECT_APPLY_AURA);
    }

    void PreventSpeed(WorldObject*& target) const
    {
        if (!GetCaster()->HasAura(SPELL_PALADIN_JUDGMENT_OF_JUSTICE_TALENT))
            target = nullptr;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();

        if (caster->HasAura(SPELL_PALADIN_JUDGMENT_OF_JUSTICE_TALENT))
            caster->CastSpell(GetHitUnit(), SPELL_PALADIN_JUDGMENT_OF_JUSTICE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_pal_judgment_of_justice::PreventSpeed, EFFECT_1, TARGET_UNIT_CASTER);
        OnEffectHitTarget += SpellEffectFn(spell_pal_judgment_of_justice::HandleDummy, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 215661 - Justicar's Vengeance
class spell_pal_justicars_vengeance : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (victim->HasUnitState(UNIT_STATE_STUNNED))
            AddPct(pctMod, GetEffectInfo(EFFECT_1).CalcValue(GetCaster()));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_pal_justicars_vengeance::HandleDamage);
    }
};

// 114165 - Holy Prism
class spell_pal_holy_prism : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY, SPELL_PALADIN_HOLY_PRISM_TARGET_ENEMY, SPELL_PALADIN_HOLY_PRISM_TARGET_BEAM_VISUAL });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (GetCaster()->IsFriendlyTo(GetHitUnit()))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY, true);
        else
            GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_HOLY_PRISM_TARGET_ENEMY , true);

        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_HOLY_PRISM_TARGET_BEAM_VISUAL, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_holy_prism::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 114852 - Holy Prism (Damage)
// 114871 - Holy Prism (Heal)
class spell_pal_holy_prism_selector : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY, SPELL_PALADIN_HOLY_PRISM_AREA_BEAM_VISUAL });
    }

    void SaveTargetGuid(SpellEffIndex /*effIndex*/)
    {
        _targetGUID = GetHitUnit()->GetGUID();
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        uint8 const maxTargets = 5;

        if (targets.size() > maxTargets)
        {
            if (GetSpellInfo()->Id == SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY)
            {
                targets.sort(Trinity::Predicates::HealthPctOrderPred());
                targets.resize(maxTargets);
            }
            else
                Trinity::Containers::RandomResize(targets, maxTargets);
        }

        _sharedTargets = targets;
    }

    void ShareTargets(std::list<WorldObject*>& targets)
    {
        targets = _sharedTargets;
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Unit* initialTarget = ObjectAccessor::GetUnit(*GetCaster(), _targetGUID))
            initialTarget->CastSpell(GetHitUnit(), SPELL_PALADIN_HOLY_PRISM_AREA_BEAM_VISUAL, true);
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_PALADIN_HOLY_PRISM_TARGET_ENEMY)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_holy_prism_selector::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
        else if (m_scriptSpellId == SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_holy_prism_selector::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);

        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_holy_prism_selector::ShareTargets, EFFECT_2, TARGET_UNIT_DEST_AREA_ENTRY);

        OnEffectHitTarget += SpellEffectFn(spell_pal_holy_prism_selector::SaveTargetGuid, EFFECT_0, SPELL_EFFECT_ANY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_holy_prism_selector::HandleScript, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }

private:
    std::list<WorldObject*> _sharedTargets;
    ObjectGuid _targetGUID;
};

// 199422 - Holy Ritual (attached to 6940 - Blessing of Sacrifice and 1022 - Blessing of Protection)
class spell_pal_holy_ritual : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_HOLY_RITUAL_TALENT,SPELL_PALADIN_HOLY_RITUAL_HEAL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_PALADIN_HOLY_RITUAL_TALENT);
    }

    void HandleHeal(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_HOLY_RITUAL_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_holy_ritual::HandleHeal, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 20473 - Holy Shock
class spell_pal_holy_shock : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_HOLY_SHOCK,
            SPELL_PALADIN_HOLY_SHOCK_HEALING,
            SPELL_PALADIN_HOLY_SHOCK_DAMAGE
        });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();

        if (Unit* target = GetExplTargetUnit())
        {
            if (!caster->IsFriendlyTo(target))
            {
                if (!caster->IsValidAttackTarget(target))
                    return SPELL_FAILED_BAD_TARGETS;

                if (!caster->isInFront(target))
                    return SPELL_FAILED_UNIT_NOT_INFRONT;
            }
        }
        else
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        if (Unit* unitTarget = GetHitUnit())
        {
            if (caster->IsFriendlyTo(unitTarget))
                caster->CastSpell(unitTarget, SPELL_PALADIN_HOLY_SHOCK_HEALING, GetSpell());
            else
            {
                caster->CastSpell(unitTarget, SPELL_PALADIN_HOLY_SHOCK_DAMAGE, GetSpell());

                // Light's Conviction (414073 e1): a Holy Shock cast on an enemy refunds that percent of its mana cost
                if (Optional<int32> const refundPct = TalentAmount(caster, SPELL_LIGHTS_CONVICTION, EFFECT_1))
                    if (Optional<int32> const cost = GetSpell()->GetPowerTypeCostAmount(POWER_MANA))
                    {
                        int32 const refund = CalculatePct(*cost, *refundPct);
                        caster->EnergizeBySpell(caster, GetSpellInfo(), refund, POWER_MANA);
                    }
            }
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_pal_holy_shock::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_pal_holy_shock::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 25912 - Holy Shock
class spell_pal_holy_shock_damage_visual : public SpellScript
{
    bool Validate(SpellInfo const*) override
    {
        return sSpellVisualStore.HasRecord(PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE)
            && sSpellVisualStore.HasRecord(PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE_CRIT);
    }

    void PlayVisual()
    {
        GetCaster()->SendPlaySpellVisual(GetHitUnit(), IsHitCrit() ? PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE_CRIT : PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE, 0, 0, 0.0f, false);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_holy_shock_damage_visual::PlayVisual);
    }
};

// 25914 - Holy Shock
class spell_pal_holy_shock_heal_visual : public SpellScript
{
    bool Validate(SpellInfo const*) override
    {
        return sSpellVisualStore.HasRecord(PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL)
            && sSpellVisualStore.HasRecord(PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL_CRIT);
    }

    void PlayVisual()
    {
        GetCaster()->SendPlaySpellVisual(GetHitUnit(), IsHitCrit() ? PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL_CRIT : PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL, 0, 0, 0.0f, false);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_holy_shock_heal_visual::PlayVisual);
    }
};

// 37705 - Healing Discount
class spell_pal_item_healing_discount : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_ITEM_HEALING_TRANCE });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_ITEM_HEALING_TRANCE, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_item_healing_discount::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 40470 - Paladin Tier 6 Trinket
class spell_pal_item_t6_trinket : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_ENDURING_LIGHT,
            SPELL_PALADIN_ENDURING_JUDGEMENT
        });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        // Holy Light & Flash of Light
        if (spellInfo->SpellFamilyFlags[0] & 0xC0000000)
        {
            if (!roll_chance(15))
                return false;

            _triggeredSpellId = SPELL_PALADIN_ENDURING_LIGHT;
            return true;
        }
        // Judgements
        else if (spellInfo->SpellFamilyFlags[0] & 0x00800000)
        {
            if (!roll_chance(50))
                return false;

            _triggeredSpellId = SPELL_PALADIN_ENDURING_JUDGEMENT;
            return true;
        }

        return false;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), _triggeredSpellId, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_item_t6_trinket::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_item_t6_trinket::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    uint32 _triggeredSpellId = 0;
};

// 633 - Lay on Hands
// 471195 - Lay on Hands (from 387791 - Empyreal Ward)
// Effect 0 heals for the paladin's maximum health, which no healing bonus changes; effect 1 holds the percentage of the tooltip.
class spell_pal_lay_on_hands : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_FORBEARANCE })
            && spellInfo->ExcludeTargetAuraSpell == SPELL_PALADIN_IMMUNE_SHIELD_MARKER
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void PreventTooltipHeal(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void TriggerForbearance() const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_FORBEARANCE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_lay_on_hands::PreventTooltipHeal, EFFECT_1, SPELL_EFFECT_HEAL_PCT);
        AfterHit += SpellHitFn(spell_pal_lay_on_hands::TriggerForbearance);
    }
};

/// \a unit carries \a paladin's Beacon of Light or Beacon of Faith.
static bool HasBeaconOf(Unit const* unit, Unit const* paladin)
{
    return unit->HasAura(SPELL_PALADIN_BEACON_OF_LIGHT, paladin->GetGUID()) || unit->HasAura(SPELL_PALADIN_BEACON_OF_FAITH, paladin->GetGUID());
}

// 53651 - Light's Beacon: a heal reaches the paladin's Beacon of Light, and its Beacon of Faith 156910, both effect 3 percent weaker while that one is out.
class spell_pal_light_s_beacon : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_BEACON_OF_LIGHT, SPELL_PALADIN_BEACON_OF_LIGHT_HEAL })
            && ValidateSpellEffect({ { SPELL_PALADIN_BEACON_OF_FAITH, EFFECT_3 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetActionTarget() && Paladin1169::IsCopiedByBeacons(eventInfo);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        std::vector<Unit*> bearers;
        double pct = aurEff->GetAmount();
        for (Aura const* aura : GetCaster()->GetSingleCastAuras())
        {
            if (aura->GetId() != SPELL_PALADIN_BEACON_OF_LIGHT && aura->GetId() != SPELL_PALADIN_BEACON_OF_FAITH)
                continue;
            std::vector<AuraApplication*> applications;
            aura->GetApplicationVector(applications);
            if (applications.empty())
                continue;
            if (aura->GetId() == SPELL_PALADIN_BEACON_OF_FAITH)
                pct = HolyPaladinRules::TwoBeaconsPct(pct, aura->GetSpellInfo()->GetEffect(EFFECT_3).CalcValue(GetCaster()));
            bearers.push_back(applications.front()->GetTarget());
        }

        // the heal reaches the other beacon, never the one it already landed on
        SpellEffectValue const heal = CalculatePct(double(eventInfo.GetHealInfo()->GetHeal()), pct);
        for (Unit* bearer : bearers)
            if (bearer != eventInfo.GetActionTarget())
                eventInfo.GetActor()->CastSpell(bearer, SPELL_PALADIN_BEACON_OF_LIGHT_HEAL, CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, heal));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_light_s_beacon::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_light_s_beacon::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// Light's Deliverance (425518): at max stacks of 433674, trade them for one free Hammer of Light - 433732 (free cost, consumed by
// 427453 through its spell_proc row) plus the spec's "ready" aura that lets Hammer of Light be cast. Shared by the periodic
// consumer on 425518 and by the 427453 AfterCast.
static bool IsProtectionPaladin(Unit const* unit)
{
    Player const* player = unit->ToPlayer();
    return player && player->GetPrimarySpecialization() == ChrSpecialization::PaladinProtection;
}

static bool TryGrantFreeHammerOfLight(Unit* caster, char const* path)
{
    Aura const* stacks = caster->GetAura(SPELL_PALADIN_LIGHTS_DELIVERANCE_STACKS);
    if (!stacks || stacks->GetStackAmount() < stacks->CalcMaxStackAmount() || caster->HasAura(SPELL_PALADIN_LIGHTS_DELIVERANCE_FREE))
        return false;

    uint8 const traded = stacks->GetStackAmount();
    caster->RemoveAurasDueToSpell(SPELL_PALADIN_LIGHTS_DELIVERANCE_STACKS);
    CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
    caster->CastSpell(caster, SPELL_PALADIN_LIGHTS_DELIVERANCE_FREE, args);
    caster->CastSpell(caster, IsProtectionPaladin(caster) ? SPELL_PALADIN_HAMMER_OF_LIGHT_READY_PROT : SPELL_PALADIN_HAMMER_OF_LIGHT_READY_RET, args);
    TC_LOG_DEBUG("spells.paladin", "Light's Deliverance 425518: {} traded {} stacks for a free Hammer of Light path {}", caster->GetName(), traded, path);
    return true;
}

// Sacrosanct Crusade (Templar, 431730): "Divine Toll (Protection) / Wake of Ashes (Retribution) surrounds you with a Holy
// barrier for eff0/eff3 % of your maximum health. Hammer of Light heals you for eff1/eff4 % of your maximum health, increased
// by eff2/eff5 % for each additional target hit. Any overhealing done with this effect gets converted into a Holy barrier."
// The six 431730 effects are DUMMY auras with no trigger spell; the percentages are read from them. Each Hammer of Light hit
// casts the area hammer 429826 at the primary target 600 ms later (primary excluded, at most 427453 eff1 = 7 other enemies),
// and the heal 461885 follows once that cleave resolved. 461926 (learned with 431730) turns the heal's overheal into barrier.
enum PaladinSacrosanctCrusade
{
    SPELL_PALADIN_SACROSANCT_CRUSADE             = 431730,
    SPELL_PALADIN_SACROSANCT_CRUSADE_OVERHEAL    = 461926,
    SPELL_PALADIN_SACROSANCT_CRUSADE_BARRIER     = 461867,
    SPELL_PALADIN_SACROSANCT_CRUSADE_HEAL        = 461885,
    SPELL_PALADIN_HAMMER_OF_LIGHT                = 427453,
    SPELL_PALADIN_HAMMER_OF_LIGHT_CLEAVE         = 429826
};

static constexpr Milliseconds HammerOfLightCleaveDelay = 600ms;
static constexpr uint32 SacrosanctCrusadeMaxExtraTargets = 5;

static bool IsRetributionPaladin(Unit const* unit)
{
    Player const* player = unit->ToPlayer();
    return player && player->GetPrimarySpecialization() == ChrSpecialization::PaladinRetribution;
}

// Adds `add` to what is left of the paladin's 461867 barrier and resets its duration (one cast of 461867 with the summed amount).
// The caller passes the already-scaled amount (the Wake of Ashes / Divine Toll part takes absorb modifiers; the Hammer of Light
// overheal is added unscaled). The sum is set exactly: absorb bonuses would otherwise scale the remaining part a second time.
// Returns the amount read back from the aura effect.
static int32 AddSacrosanctCrusadeBarrier(Unit* paladin, int32 add)
{
    AuraEffect const* current = paladin->GetAuraEffect(SPELL_PALADIN_SACROSANCT_CRUSADE_BARRIER, EFFECT_0, paladin->GetGUID());
    int32 const total = (current ? current->GetAmountAsInt() : 0) + add;
    paladin->CastSpell(paladin, SPELL_PALADIN_SACROSANCT_CRUSADE_BARRIER, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(total));
    AuraEffect* barrier = paladin->GetAuraEffect(SPELL_PALADIN_SACROSANCT_CRUSADE_BARRIER, EFFECT_0, paladin->GetGUID());
    if (!barrier)
        return 0;
    if (barrier->GetAmountAsInt() != total)
        barrier->ChangeAmount(total);
    return barrier->GetAmountAsInt();
}

static int32 ReadSacrosanctCrusadeBarrier(Unit const* paladin)
{
    AuraEffect const* barrier = paladin->GetAuraEffect(SPELL_PALADIN_SACROSANCT_CRUSADE_BARRIER, EFFECT_0, paladin->GetGUID());
    return barrier ? barrier->GetAmountAsInt() : 0;
}

// 431730 - Sacrosanct Crusade (Templar talent)
// DB2 procs it on every successful cast; the spell_proc row narrows it to SpellFamilyMask0 0x08000000 (Divine Toll, Wake of
// Ashes, Hammer of Light and its cleave) with no proc cooldown, and this script keeps the spec's barrier trigger only.
class spell_pal_sacrosanct_crusade : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PALADIN_SACROSANCT_CRUSADE, EFFECT_5 } })
            && ValidateSpellInfo({ SPELL_PALADIN_SACROSANCT_CRUSADE_BARRIER, SPELL_PALADIN_DIVINE_TOLL, SPELL_PALADIN_WAKE_OF_ASHES });
    }

    static uint32 BarrierTrigger(Unit const* paladin)
    {
        if (IsProtectionPaladin(paladin))
            return SPELL_PALADIN_DIVINE_TOLL;
        if (IsRetributionPaladin(paladin))
            return SPELL_PALADIN_WAKE_OF_ASHES;
        return 0;
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        uint32 const trigger = BarrierTrigger(GetTarget());
        return spellInfo && trigger && spellInfo->Id == trigger;
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* paladin = GetTarget();
        AuraEffect const* pctEffect = GetEffect(IsProtectionPaladin(paladin) ? EFFECT_0 : EFFECT_3);
        if (!pctEffect)
            return;

        int32 const pct = pctEffect->GetAmountAsInt();
        int32 const base = int32(paladin->CountPctFromMaxHealth(float(pct)));
        // 461867 is a plain absorb aura: the new part takes the caster's absorb modifiers (versatility, absorb done/taken pct).
        SpellInfo const* barrierInfo = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_SACROSANCT_CRUSADE_BARRIER, paladin->GetMap()->GetDifficultyID());
        float const mod = paladin->SpellAbsorbPctDone(paladin, barrierInfo);
        int32 add = paladin->SpellAbsorbBonusDone(paladin, barrierInfo, base, barrierInfo->GetEffect(EFFECT_0));
        add = paladin->SpellAbsorbBonusTaken(paladin, barrierInfo, add);
        int32 const total = AddSacrosanctCrusadeBarrier(paladin, add);
        TC_LOG_DEBUG("spells.paladin", "Sacrosanct Crusade barrier: caster {} spell {} maxhp {} pct {} base {} mod {:.4f} add {} total {}", paladin->GetName(),
            eventInfo.GetSpellInfo()->Id, paladin->GetMaxHealth(), pct, base, mod, add, total);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_sacrosanct_crusade::CheckProc);
        OnProc += AuraProcFn(spell_pal_sacrosanct_crusade::HandleProc);
    }
};

// 461926 - Sacrosanct Crusade (hidden passive learned with 431730)
// DB2 procs it on every helpful spell; the spell_proc row keeps heals at hit (triggered included, no proc cooldown) and this
// script keeps the Sacrosanct Crusade heal 461885 only: it records the heal and its overheal for the caller's log line and
// adds the overheal to the 461867 barrier.
class spell_pal_sacrosanct_crusade_overheal : public AuraScript
{
public:
    void BeginHeal()
    {
        _heal = 0;
        _overheal = 0;
    }

    uint32 GetLastHeal() const { return _heal; }
    uint32 GetLastOverheal() const { return _overheal; }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SACROSANCT_CRUSADE_BARRIER, SPELL_PALADIN_SACROSANCT_CRUSADE_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_PALADIN_SACROSANCT_CRUSADE_HEAL && eventInfo.GetHealInfo();
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        HealInfo const* healInfo = eventInfo.GetHealInfo();
        _heal = healInfo->GetHeal();
        _overheal = healInfo->GetHeal() - healInfo->GetEffectiveHeal();
        if (_overheal > 0)
            AddSacrosanctCrusadeBarrier(GetTarget(), int32(_overheal));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_sacrosanct_crusade_overheal::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_sacrosanct_crusade_overheal::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    uint32 _heal = 0;
    uint32 _overheal = 0;
};

// The Hammer of Light heal: base + per-target x min(extra, 5) percent of maximum health, extra = enemies the cleave hit.
static void CastSacrosanctCrusadeHeal(Unit* paladin, uint32 extra)
{
    Aura const* talent = paladin->GetAura(SPELL_PALADIN_SACROSANCT_CRUSADE, paladin->GetGUID());
    bool const prot = IsProtectionPaladin(paladin);
    if (!talent || (!prot && !IsRetributionPaladin(paladin)))
        return;

    AuraEffect const* baseEffect = talent->GetEffect(prot ? EFFECT_1 : EFFECT_4);
    AuraEffect const* perEffect = talent->GetEffect(prot ? EFFECT_2 : EFFECT_5);
    if (!baseEffect || !perEffect)
        return;

    int32 const pct = baseEffect->GetAmountAsInt() + perEffect->GetAmountAsInt() * int32(std::min(extra, SacrosanctCrusadeMaxExtraTargets));
    uint64 const base = paladin->CountPctFromMaxHealth(float(pct));

    spell_pal_sacrosanct_crusade_overheal* tracker = nullptr;
    if (Aura* passive = paladin->GetAura(SPELL_PALADIN_SACROSANCT_CRUSADE_OVERHEAL, paladin->GetGUID()))
        tracker = passive->GetScript<spell_pal_sacrosanct_crusade_overheal>();
    if (tracker)
        tracker->BeginHeal();

    // triggered, but its heal procs 461926 (the overheal step)
    paladin->CastSpell(paladin, SPELL_PALADIN_SACROSANCT_CRUSADE_HEAL,
        CastSpellExtraArgs(TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DISALLOW_PROC_EVENTS)).AddSpellBP0(pct));

    TC_LOG_DEBUG("spells.paladin", "Sacrosanct Crusade heal: caster {} extra {} pct {} base {} heal {} overheal {} barrier {}", paladin->GetName(),
        extra, pct, base, tracker ? tracker->GetLastHeal() : 0, tracker ? tracker->GetLastOverheal() : 0, ReadSacrosanctCrusadeBarrier(paladin));
}

// Each Hammer of Light hit: the area hammer 429826 at the primary target 600 ms later, then the Sacrosanct Crusade heal with the
// number of enemies it hit. The event lives on the caster's event processor (dropped with the caster); a primary that is gone
// by then gets no cleave and the heal counts no extra target.
static void ScheduleHammerOfLightCleave(Unit* caster, Unit* primary)
{
    ObjectGuid const primaryGuid = primary->GetGUID();
    caster->m_Events.AddEventAtOffset([caster, primaryGuid]()
    {
        if (!caster->IsInWorld())
            return;

        uint32 hits = 0;
        SpellCastResult result = SPELL_FAILED_BAD_TARGETS;
        Unit* primary = ObjectAccessor::GetUnit(*caster, primaryGuid);
        bool const cast = primary && primary->IsInWorld();
        if (cast)
        {
            std::shared_ptr<uint32> counter = std::make_shared<uint32>(0);
            result = caster->CastSpell(primary, SPELL_PALADIN_HAMMER_OF_LIGHT_CLEAVE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(counter));
            hits = *counter;
        }
        TC_LOG_DEBUG("spells.paladin", "Hammer of Light 429826 cleave: caster {} primary {} hits {} result {}{}", caster->GetName(),
            primaryGuid.ToString(), hits, uint32(result), cast ? "" : " (primary gone, not cast)");

        CastSacrosanctCrusadeHeal(caster, hits);
    }, HammerOfLightCleaveDelay);
}

// 429826 - Hammer of Light (area hammer at the primary target)
// DB2 has no target cap: the primary target is dropped and at most 427453 eff1 base points (7) other enemies, nearest to the
// primary first, are hit. The caller passes a shared counter as the cast's custom argument; each hit increments it.
class spell_pal_hammer_of_light_cleave : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PALADIN_HAMMER_OF_LIGHT, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        WorldObject* primary = GetExplTargetUnit();
        std::erase_if(targets, [primary](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return target == primary || !unit || !unit->IsAlive();
        });

        int32 const cap = int32(sSpellMgr->AssertSpellInfo(SPELL_PALADIN_HAMMER_OF_LIGHT, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(GetCaster()));
        if (cap <= 0 || targets.size() <= size_t(cap))
            return;

        WorldObject const* center = primary ? primary : GetCaster();
        targets.sort([center](WorldObject const* a, WorldObject const* b) { return center->GetExactDistSq(a) < center->GetExactDistSq(b); });
        targets.resize(cap);
    }

    void CountHit(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        TC_LOG_DEBUG("spells.paladin", "Hammer of Light 429826 hit: caster {} target {} {} alive {} damage {}", GetCaster()->GetName(),
            target ? target->GetName() : "none", target ? target->GetGUID().ToString() : "", target && target->IsAlive(), GetHitDamage());
        if (std::shared_ptr<uint32> const* counter = std::any_cast<std::shared_ptr<uint32>>(&GetSpell()->m_customArg))
            ++**counter;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_hammer_of_light_cleave::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_hammer_of_light_cleave::CountHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 427453 - Hammer of Light
// The hit is logged at DEBUG on `spells.paladin` (off unless Logger.spells.paladin is configured) to prove the damage
// server-side (the client hides target health and the combat log from addon code in combat). AfterCast: Light's
// Deliverance at max stacks activates another Hammer of Light for free.
class spell_pal_hammer_of_light : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_LIGHTS_DELIVERANCE_STACKS, SPELL_PALADIN_LIGHTS_DELIVERANCE_FREE,
            SPELL_PALADIN_HAMMER_OF_LIGHT_READY_PROT, SPELL_PALADIN_HAMMER_OF_LIGHT_READY_RET });
    }

    void LogHit()
    {
        // eff1 (TRIGGER_SPELL 1217116) also hits the paladin: only the enemy hit by the hammer counts
        Unit* target = GetHitUnit();
        if (target && target != GetCaster())
        {
            TC_LOG_DEBUG("spells.paladin", "Hammer of Light 427453 hit: caster {} target {} (entry {}) damage {}",
                GetCaster()->GetName(), target->GetName(), target->GetEntry(), GetHitDamage());
            ScheduleHammerOfLightCleave(GetCaster(), target);

            // Light's Guidance 427445: "Additionally, calls down Empyrean Hammers from the sky to strike $427445s2 nearby
            // enemies" (eff1); Zealous Vindication 431463: "Hammer of Light instantly calls down $s1 Empyrean Hammers on your
            // target". Both land on the Hammer of Light target.
            int32 hammers = 0;
            if (AuraEffect const* guidance = GetCaster()->GetAuraEffect(SPELL_PALADIN_LIGHTS_GUIDANCE, EFFECT_1))
                hammers += guidance->GetAmountAsInt();
            if (AuraEffect const* vindication = GetCaster()->GetAuraEffect(SPELL_PALADIN_ZEALOUS_VINDICATION, EFFECT_0))
                hammers += vindication->GetAmountAsInt();
            for (int32 i = 0; i < hammers; ++i)
                GetCaster()->CastSpell(target, SPELL_PALADIN_SHAKE_THE_HEAVENS_HAMMER, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });
        }
    }

    void ReadBefore()
    {
        Unit* caster = GetCaster();
        _hpBefore = caster->GetPower(POWER_HOLY_POWER);
        _free = caster->HasAura(SPELL_PALADIN_LIGHTS_DELIVERANCE_FREE);
    }

    void GrantFree()
    {
        Unit* caster = GetCaster();
        TC_LOG_DEBUG("spells.paladin", "Hammer of Light 427453 cast: caster {} holypower {}->{} free433732 {}",
            caster->GetName(), _hpBefore, caster->GetPower(POWER_HOLY_POWER), _free);
        TryGrantFreeHammerOfLight(caster, "aftercast");
    }

    int32 _hpBefore = 0;
    bool _free = false;

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_pal_hammer_of_light::ReadBefore);
        AfterHit += SpellHitFn(spell_pal_hammer_of_light::LogHit);
        AfterCast += SpellCastFn(spell_pal_hammer_of_light::GrantFree);
    }
};

// 425518 - Light's Deliverance
// eff1 is a 1 s periodic dummy: while Wake of Ashes (Ret) / Divine Toll (Prot) and Hammer of Light are unavailable, 60 stacks
// of 433674 are consumed for a free Hammer of Light.
class spell_pal_lights_deliverance : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_LIGHTS_DELIVERANCE_STACKS, SPELL_PALADIN_LIGHTS_DELIVERANCE_FREE,
            SPELL_PALADIN_HAMMER_OF_LIGHT_READY_PROT, SPELL_PALADIN_HAMMER_OF_LIGHT_READY_RET, SPELL_PALADIN_WAKE_OF_ASHES, SPELL_PALADIN_DIVINE_TOLL });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_PALADIN_HAMMER_OF_LIGHT_READY_PROT) || target->HasAura(SPELL_PALADIN_HAMMER_OF_LIGHT_READY_RET))
            return;

        // the opener is "unavailable" on a plain cooldown or, for a charge spell (Wake of Ashes), with no charge banked
        SpellInfo const* opener = sSpellMgr->GetSpellInfo(IsProtectionPaladin(target) ? SPELL_PALADIN_DIVINE_TOLL : SPELL_PALADIN_WAKE_OF_ASHES, DIFFICULTY_NONE);
        if (!opener)
            return;
        SpellHistory const* history = target->GetSpellHistory();
        bool const unavailable = history->HasCooldown(opener) || (opener->ChargeCategoryId && !history->HasCharge(opener->ChargeCategoryId));
        if (Aura const* stacks = target->GetAura(SPELL_PALADIN_LIGHTS_DELIVERANCE_STACKS))
            TC_LOG_DEBUG("spells.paladin", "Light's Deliverance 425518 tick: {} stacks {}/{} opener {} unavailable {}", target->GetName(),
                stacks->GetStackAmount(), stacks->CalcMaxStackAmount(), opener->Id, unavailable);
        if (!unavailable)
            return;

        TryGrantFreeHammerOfLight(target, "tick");
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_lights_deliverance::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 431533 - Shake the Heavens (Templar)
// "After casting Hammer of Light, you call down an Empyrean Hammer on a nearby target every 2 sec, for 8 sec."
// eff0 is a PROC_TRIGGER_SPELL with no trigger spell in DB2; the spell_proc row limits it to Hammer of Light 427453
// and this script applies the 431536 periodic on the paladin.
class spell_pal_shake_the_heavens : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SHAKE_THE_HEAVENS_PERIODIC });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = GetTarget();
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        TC_LOG_DEBUG("spells.paladin", "Shake the Heavens 431533 proc: caster {} spell {}", caster->GetName(), procSpell ? procSpell->Id : 0);
        // a Hammer of Light inside a Shake the Heavens that Higher Calling extended past its base duration keeps the longer one
        int32 const remaining = [caster] { Aura const* active = caster->GetAura(SPELL_PALADIN_SHAKE_THE_HEAVENS_PERIODIC); return active ? active->GetDuration() : 0; }();
        caster->CastSpell(caster, SPELL_PALADIN_SHAKE_THE_HEAVENS_PERIODIC, CastSpellExtraArgs(aurEff).SetTriggerFlags(TRIGGERED_FULL_MASK));
        if (Aura* active = caster->GetAura(SPELL_PALADIN_SHAKE_THE_HEAVENS_PERIODIC); active && remaining > active->GetDuration())
        {
            active->SetMaxDuration(remaining);
            active->SetDuration(remaining);
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_shake_the_heavens::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 431536 - Shake the Heavens (periodic, 2 s for 8 s)
// eff0 is a PERIODIC_TRIGGER_SPELL with no trigger spell in DB2. Each tick calls down Empyrean Hammer 431398 on the
// paladin's current target when it is a live valid enemy, otherwise on the closest live enemy in combat with the paladin
// within 30 yd and in line of sight; with neither the tick does nothing.
class spell_pal_shake_the_heavens_periodic : public AuraScript
{
    static constexpr float FallbackRange = 30.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SHAKE_THE_HEAVENS_HAMMER });
    }

    static bool IsUsable(Unit* caster, Unit* candidate)
    {
        return candidate && candidate->IsAlive() && candidate->IsInWorld() && candidate->GetMap() == caster->GetMap()
            && caster->IsValidAttackTarget(candidate);
    }

    static Unit* PickClosestInCombat(Unit* caster)
    {
        Unit* best = nullptr;
        float bestDist = FallbackRange;
        auto consider = [&](Unit* other)
        {
            if (!IsUsable(caster, other) || !caster->IsWithinDist(other, bestDist) || !caster->IsWithinLOSInMap(other))
                return;
            bestDist = caster->GetDistance(other);
            best = other;
        };
        for (auto const& [guid, ref] : caster->GetCombatManager().GetPvECombatRefs())
            consider(ref->GetOther(caster));
        for (auto const& [guid, ref] : caster->GetCombatManager().GetPvPCombatRefs())
            consider(ref->GetOther(caster));
        return best;
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* caster = GetTarget();

        Unit* current = nullptr;
        if (Player* player = caster->ToPlayer())
            current = player->GetSelectedUnit();
        else
            current = caster->GetVictim();

        char const* pick = "none";
        Unit* target = nullptr;
        if (IsUsable(caster, current))
        {
            target = current;
            pick = "target";
        }
        else if ((target = PickClosestInCombat(caster)))
            pick = "closest";

        TC_LOG_DEBUG("spells.paladin", "Shake the Heavens 431536 tick: caster {} target {} (entry {}) pick {}", caster->GetName(),
            target ? target->GetName() : "none", target ? target->GetEntry() : 0, pick);
        if (!target)
            return;
        SpellCastResult const result = caster->CastSpell(target, SPELL_PALADIN_SHAKE_THE_HEAVENS_HAMMER,
            CastSpellExtraArgs(aurEff).SetTriggerFlags(TRIGGERED_FULL_MASK));
        TC_LOG_DEBUG("spells.paladin", "Shake the Heavens 431398 cast: caster {} target {} result {}", caster->GetName(), target->GetName(), uint32(result));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_shake_the_heavens_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 431687 - Higher Calling (Templar)
// "Crusader Strike, Hammer of Wrath and Blade of Justice extend the duration of Shake the Heavens by $s1 sec." Crusader Strike
// covers its Retribution replacements Templar Strike, Templar Slash and the Crusading Strikes swing. eff0 is a
// PROC_TRIGGER_SPELL with no trigger spell; the spell_proc row procs it on a successful cast, triggered casts included.
class spell_pal_higher_calling : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SHAKE_THE_HEAVENS_PERIODIC });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        switch (spellInfo->Id)
        {
            case 35395:   // Crusader Strike
            case 407480:  // Templar Strike
            case 406647:  // Templar Slash
            case SPELL_PALADIN_CRUSADING_STRIKES_DAMAGE:
            case 24275:   // Hammer of Wrath
            case 1279408: // Hammer of Wrath
            case SPELL_PALADIN_BLADE_OF_JUSTICE:
                return true;
            default:
                return false;
        }
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = GetTarget();
        Aura* heavens = caster->GetAura(SPELL_PALADIN_SHAKE_THE_HEAVENS_PERIODIC);
        if (!heavens)
            return;

        int32 const duration = heavens->GetDuration() + aurEff->GetAmountAsInt() * IN_MILLISECONDS;
        if (duration > heavens->GetMaxDuration())
            heavens->SetMaxDuration(duration);
        heavens->SetDuration(duration);
        TC_LOG_DEBUG("spells.paladin", "Higher Calling 431687 proc: caster {} spell {} Shake the Heavens remaining {} ms", caster->GetName(),
            eventInfo.GetSpellInfo()->Id, duration);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_higher_calling::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_higher_calling::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 427445 - Light's Guidance
// DB2 procs it on any successful cast (ProcTypeMask2=4, no class mask) and its dummy effect triggers 427441, the
// Retribution "Hammer of Light" override (class mask -> Wake of Ashes). Protection gets 1246643 instead (override of
// Divine Toll 375576 by spell id); each spec only procs off its own opener.
class spell_pal_lights_guidance : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_HAMMER_OF_LIGHT_READY_PROT, SPELL_PALADIN_HAMMER_OF_LIGHT_READY_RET });
    }

    static bool IsProtection(Unit const* unit)
    {
        Player const* player = unit->ToPlayer();
        return player && player->GetPrimarySpecialization() == ChrSpecialization::PaladinProtection;
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        return spellInfo->Id == (IsProtection(GetTarget()) ? SPELL_PALADIN_DIVINE_TOLL : SPELL_PALADIN_WAKE_OF_ASHES);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        target->CastSpell(target, IsProtection(target) ? SPELL_PALADIN_HAMMER_OF_LIGHT_READY_PROT : SPELL_PALADIN_HAMMER_OF_LIGHT_READY_RET,
            CastSpellExtraArgs(aurEff).SetTriggerFlags(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_lights_guidance::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_lights_guidance::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 122773 - Light's Hammer
class spell_pal_light_hammer_init_summon : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_LIGHT_HAMMER_COSMETIC,
            SPELL_PALADIN_LIGHT_HAMMER_PERIODIC
        });
    }

    void InitSummon()
    {
         for (SpellLogEffectGenericVictimParams const& summonedObject : GetSpell()->GetExecuteLogEffectTargets(SPELL_EFFECT_SUMMON, &SpellLogEffect::GenericVictimTargets))
         {
             if (Unit* hammer = ObjectAccessor::GetUnit(*GetCaster(), summonedObject.Victim))
             {
                 hammer->CastSpell(hammer, SPELL_PALADIN_LIGHT_HAMMER_COSMETIC,
                     CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetTriggeringSpell(GetSpell()));
                 hammer->CastSpell(hammer, SPELL_PALADIN_LIGHT_HAMMER_PERIODIC,
                     CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetTriggeringSpell(GetSpell()));
             }
         }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_light_hammer_init_summon::InitSummon);
    }
};

// 114918 - Light's Hammer (Periodic)
class spell_pal_light_hammer_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_LIGHT_HAMMER_HEALING,
            SPELL_PALADIN_LIGHT_HAMMER_DAMAGE
        });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* lightHammer = GetTarget();
        if (Unit* originalCaster = lightHammer->GetOwner())
        {
            originalCaster->CastSpell(lightHammer->GetPosition(), SPELL_PALADIN_LIGHT_HAMMER_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
            originalCaster->CastSpell(lightHammer->GetPosition(), SPELL_PALADIN_LIGHT_HAMMER_HEALING, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_light_hammer_periodic::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 183997 - Mastery: Lightbringer
class spell_pal_mastery_lightbringer : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_BEACON_OF_THE_LIGHTBRINGER });
    }

    void CalcHealingDone(AuraEffect const* aurEff, Unit* victim, SpellInfo const* /*spellInfo*/, SpellEffectInfo const& spellEffectInfo, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (spellEffectInfo.IsAura(SPELL_AURA_SCHOOL_ABSORB))
            return;

        float distance = GetDistanceToClosestSource(GetUnitOwner(), victim);
        float effectiveness = 1.0f - std::clamp((distance - FullEffectDistance) / (NoEffectDistance - FullEffectDistance), 0.0f, 1.0f);
        AddPct(pctMod, aurEff->GetAmount() * effectiveness);
    }

    void Register() override
    {
        DoEffectCalcHealingDone += AuraEffectCalcHealingDoneFn(spell_pal_mastery_lightbringer::CalcHealingDone, EFFECT_0, SPELL_AURA_DUMMY);
    }

    static constexpr float FullEffectDistance = 10.0f;
    static constexpr float NoEffectDistance = 40.0f;
    static constexpr flag128 BeaconClassMask = { 0x0, 0x01000000, 0x0, 0x0 };

    static float GetDistanceToClosestSource(Unit const* paladin, Unit const* target)
    {
        float distance = paladin->GetDistance(target);
        if (distance <= FullEffectDistance || !paladin->HasAura(SPELL_PALADIN_BEACON_OF_THE_LIGHTBRINGER))
            return distance;

        // Beacon of Virtue auras are not tracked by the paladin, look for beacons around the target
        float searchRange = std::min(distance, NoEffectDistance);
        Unit* closestBeacon = nullptr;
        auto isCloserBeacon = [&](Unit const* unit)
        {
            if (!target->IsWithinDist(unit, searchRange) || !unit->GetAuraEffect(SPELL_AURA_DUMMY, SPELLFAMILY_PALADIN, BeaconClassMask, paladin->GetGUID()))
                return false;

            searchRange = target->GetDistance(unit);
            return true;
        };

        Trinity::UnitLastSearcher searcher(target, closestBeacon, isCloserBeacon);
        Cell::VisitAllObjects(target, searcher, searchRange);
        return closestBeacon ? searchRange : distance;
    }
};

// 204074 - Righteous Protector
class spell_pal_righteous_protector : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AVENGING_WRATH, SPELL_PALADIN_GUARDIAN_OF_ANCIENT_KINGS });
    }

    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        if (SpellInfo const* procSpell = eventInfo.GetSpellInfo())
            _baseHolyPowerCost = procSpell->CalcPowerCost(POWER_HOLY_POWER, false, eventInfo.GetActor(), eventInfo.GetSchoolMask());
        else
            _baseHolyPowerCost.reset();

        return _baseHolyPowerCost.has_value();
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        int32 value = aurEff->GetAmountAsInt() * 100 * _baseHolyPowerCost->Amount;

        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_PALADIN_AVENGING_WRATH, Milliseconds(-value));
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_PALADIN_GUARDIAN_OF_ANCIENT_KINGS, Milliseconds(-value));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_righteous_protector::CheckEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_righteous_protector::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    Optional<SpellPowerCost> _baseHolyPowerCost;
};

// 267610 - Righteous Verdict
class spell_pal_righteous_verdict : public AuraScript
{
    bool Validate(SpellInfo const* /*spellEntry*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_RIGHTEOUS_VERDICT_AURA });
    }

    void HandleEffectProc(AuraEffect* /*aurEff*/, ProcEventInfo& procInfo)
    {
        procInfo.GetActor()->CastSpell(procInfo.GetActor(), SPELL_PALADIN_RIGHTEOUS_VERDICT_AURA, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_righteous_verdict::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// Sanctification (Templar): "Casting Judgment increases the damage of Empyrean Hammer by 5% for 10 sec. Multiple
// applications may overlap."
static constexpr uint32 SPELL_PALADIN_SANCTIFICATION_BUFF = 433671;

// 433671 - Sanctification (buff, 10 s, up to 20 stacks)
// Each stack keeps its own 10 s timer: SpellMgr::LoadSpellInfoCorrections sets SPELL_ATTR15_AURA_HAS_SEPARATE_STACK_DURATIONS
// on 433671, so Aura::ModStackAmount records one drop time per added stack (at the 20-stack cap the oldest stack's time is
// dropped for the new one), the aura duration follows the newest stack, and Aura::Update removes each stack when its own
// time passes. This script keeps each stack's add time only to log the stack changes (DEBUG, logger spells.paladin).
class spell_pal_sanctification_buff : public AuraScript
{
public:
    // called by spell_pal_sanctification after its cast added (or, at the cap, replaced) a stack
    void NoteStackAdded(uint32 procSpellId)
    {
        TimePoint const now = GameTime::Now();
        _addTimes.push_back(now);
        while (_addTimes.size() > GetStackAmount())
        {
            int64 const age = AgeMs(_addTimes.front(), now);
            _addTimes.erase(_addTimes.begin());
            TC_LOG_DEBUG("spells.paladin", "Sanctification 433671 stack replaced at cap: caster {} stacks {} age {}", OwnerName(), GetStackAmount(), age);
        }
        TC_LOG_DEBUG("spells.paladin", "Sanctification 433671 stack add: caster {} spell {} stacks {}", OwnerName(), procSpellId, GetStackAmount());
    }

private:
    bool Validate(SpellInfo const* spellInfo) override
    {
        return spellInfo->HasAttribute(SPELL_ATTR15_AURA_HAS_SEPARATE_STACK_DURATIONS);
    }

    static int64 AgeMs(TimePoint added, TimePoint now)
    {
        return std::chrono::duration_cast<Milliseconds>(now - added).count();
    }

    std::string OwnerName() const
    {
        return GetUnitOwner()->GetName();
    }

    void LogExpired(uint8 remaining)
    {
        TimePoint const now = GameTime::Now();
        while (_addTimes.size() > remaining)
        {
            int64 const age = AgeMs(_addTimes.front(), now);
            _addTimes.erase(_addTimes.begin());
            TC_LOG_DEBUG("spells.paladin", "Sanctification 433671 stack expire: caster {} stacks {} age {}", OwnerName(), _addTimes.size(), age);
        }
    }

    // a stack change: when the core dropped the oldest stack the stack count is below the recorded add times; an add
    // (count above the records) is recorded by NoteStackAdded right after
    void HandleStackChange(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        LogExpired(GetStackAmount());
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            LogExpired(0);
        else
            TC_LOG_DEBUG("spells.paladin", "Sanctification 433671 removed: caster {} stacks {} mode {}", OwnerName(), GetStackAmount(),
                uint32(GetTargetApplication()->GetRemoveMode()));
        _addTimes.clear();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pal_sanctification_buff::HandleStackChange, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER_BY_SPELL_LABEL, AURA_EFFECT_HANDLE_REAPPLY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_sanctification_buff::HandleRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER_BY_SPELL_LABEL, AURA_EFFECT_HANDLE_REAL);
    }

    std::vector<TimePoint> _addTimes;
};

// 432977 - Sanctification (Templar talent)
// eff0 is a PROC_TRIGGER_SPELL with no trigger spell in DB2. The spell_proc row (family 10, SpellFamilyMask0 0x00080000,
// set only by the Judgment spells 20271/275773/275779/406957; SpellFamilyMask1 0x00000080 is set only by Hammer of
// Wrath 24275/1241413/1279408/1291678) limits the proc to Judgment and Hammer of Wrath; AttributesMask 0x2
// (PROC_ATTR_TRIGGERED_CAN_PROC) lets the triggered Divine Toll Judgments proc. This script applies one stack of 433671
// per Judgment or Hammer of Wrath.
class spell_pal_sanctification : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SANCTIFICATION_BUFF });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = GetTarget();
        caster->CastSpell(caster, SPELL_PALADIN_SANCTIFICATION_BUFF, CastSpellExtraArgs(aurEff).SetTriggeringSpell(eventInfo.GetProcSpell()));

        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        if (Aura* buff = caster->GetAura(SPELL_PALADIN_SANCTIFICATION_BUFF, caster->GetGUID()))
            if (spell_pal_sanctification_buff* stacks = buff->GetScript<spell_pal_sanctification_buff>())
                stacks->NoteStackAdded(procSpell ? procSpell->Id : 0);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_sanctification::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 1267203 - Glory of the Vanguard (Protection apex talent, rank 1)
// Both effects are DUMMY with no class mask, and DB2 procs the aura on every successful cast (ProcTypeMask2 4). The spell_proc
// row (family 10, SpellFamilyMask0 0x00080000 = only the Judgment spells 20271/275773/275779/406957; AttributesMask 0x2 lets the
// triggered Divine Toll Judgments proc, as Sanctification does) limits it to Judgment. Each Judgment has a 20% chance (the
// number is not in the spell data) to give a stack of Glory of the Vanguard 1268810 (CumulativeAura 5).
static constexpr uint32 GloryOfTheVanguardProcChance = 20;
static constexpr Milliseconds GloryOfTheVanguardBoltDelay = 300ms;
static constexpr float GloryOfTheVanguardLineHalfWidth = 2.5f;
static constexpr int32 GloryOfTheVanguardSecondaryPct = 50;

class spell_pal_glory_of_the_vanguard : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BUFF });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        if (aurEff->GetEffIndex() != EFFECT_0)
            return;

        Unit* caster = GetTarget();
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        uint32 const roll = urand(1, 100);
        bool const granted = roll <= GloryOfTheVanguardProcChance;
        if (granted)
            caster->CastSpell(caster, SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(eventInfo.GetProcSpell()));

        Aura const* buff = caster->GetAura(SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BUFF);
        TC_LOG_DEBUG("spells.paladin", "Glory of the Vanguard proc: caster {} spell {} roll {} (needs <= {}) granted {} stacks {}",
            caster->GetName(), procSpell ? procSpell->Id : 0, roll, GloryOfTheVanguardProcChance, granted, buff ? buff->GetStackAmount() : 0);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_glory_of_the_vanguard::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_glory_of_the_vanguard::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 389539 - Sentinel: 15 stacks of maximum health and damage reduction, one lost a second once EFFECT_13 ms have passed
class spell_pal_sentinel : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        SetStackAmount(uint8(GetSpellInfo()->StackAmount));
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        if (AuraEffect const* delay = GetEffect(EFFECT_13))
            if (SpellEffectValue(aurEff->GetTickNumber()) * aurEff->GetPeriod() > delay->GetAmount() && GetStackAmount() > 1)
                ModStackAmount(-1);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pal_sentinel::HandleApply, EFFECT_11, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_sentinel::HandlePeriodic, EFFECT_9, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// The wings aura of a Protection paladin: Avenging Wrath 31884 or Sentinel 389539 (what the talent resolves the button to)
static bool GloryOfTheVanguardWings(Unit const* caster)
{
    return caster->HasAura(SPELL_PALADIN_AVENGING_WRATH) || caster->HasAura(SPELL_PALADIN_SENTINEL);
}

// 300 ms after Avenger's Shield hit its primary target: the bolt 1269175 at the primary with floor(eff0 % of the shield's
// damage), and at every other living enemy inside the 5 yd wide line between the paladin and the primary with half of that;
// then the Holy Power of 1267211 and the Valor 1269179 of 1267215.
static void ScheduleGloryOfTheVanguardBolt(Unit* caster, Unit* primary, int32 shieldDamage, bool wings, bool consumed)
{
    int32 const pct = caster->GetAuraEffect(SPELL_PALADIN_GLORY_OF_THE_VANGUARD, EFFECT_0)->GetAmountAsInt();
    int32 const primaryAmount = CalculatePct(shieldDamage, pct);
    TC_LOG_DEBUG("spells.paladin", "Glory of the Vanguard bolt scheduled: caster {} primary {} shield damage {} pct {} primary bolt amount {} wings {} consumed {} stacks left {}",
        caster->GetName(), primary->GetGUID().ToString(), shieldDamage, pct, primaryAmount, wings, consumed,
        caster->GetAura(SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BUFF) ? caster->GetAura(SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BUFF)->GetStackAmount() : 0);

    ObjectGuid const primaryGuid = primary->GetGUID();
    caster->m_Events.AddEventAtOffset([caster, primaryGuid, primaryAmount]()
    {
        if (!caster->IsInWorld())
            return;

        Unit* primary = ObjectAccessor::GetUnit(*caster, primaryGuid);
        if (!primary || !primary->IsInWorld())
        {
            TC_LOG_DEBUG("spells.paladin", "Glory of the Vanguard bolt: caster {} primary {} gone, not cast", caster->GetName(), primaryGuid.ToString());
            return;
        }

        SpellCastResult const result = caster->CastSpell(primary, SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BOLT,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(primaryAmount));
        TC_LOG_DEBUG("spells.paladin", "Glory of the Vanguard bolt: caster {} primary {} amount {} result {}", caster->GetName(),
            primaryGuid.ToString(), primaryAmount, uint32(result));

        // the enemies in the line between the paladin and the primary
        int32 const secondaryAmount = CalculatePct(primaryAmount, GloryOfTheVanguardSecondaryPct);
        float const dx = primary->GetPositionX() - caster->GetPositionX();
        float const dy = primary->GetPositionY() - caster->GetPositionY();
        float const length = std::sqrt(dx * dx + dy * dy);
        if (length > 0.01f)
        {
            struct LineCandidates
            {
                Unit const* Caster; Unit const* Primary; float Range;
                bool operator()(Unit const* candidate) const
                {
                    return candidate != Primary && candidate->IsAlive() && candidate->IsWithinDist(Caster, Range, true) && Caster->IsValidAttackTarget(candidate);
                }
            } check{ caster, primary, length + 10.0f };
            std::vector<Unit*> candidates;
            Trinity::UnitListSearcher searcher(caster, candidates, check);
            Cell::VisitAllObjects(caster, searcher, check.Range);

            for (Unit* candidate : candidates)
            {
                float const cx = candidate->GetPositionX() - caster->GetPositionX();
                float const cy = candidate->GetPositionY() - caster->GetPositionY();
                float const along = (cx * dx + cy * dy) / length;
                float const perpendicular = std::fabs(cx * dy - cy * dx) / length;
                float const limit = GloryOfTheVanguardLineHalfWidth + candidate->GetCombatReach();
                bool const inLine = along > 0.0f && along < length && perpendicular <= limit;
                SpellCastResult secondaryResult = SPELL_FAILED_DONT_REPORT;
                if (inLine)
                    secondaryResult = caster->CastSpell(candidate, SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BOLT,
                        CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(secondaryAmount));
                TC_LOG_DEBUG("spells.paladin", "Glory of the Vanguard line: caster {} candidate {} (entry {}) along {:.2f} of {:.2f} perpendicular {:.2f} limit {:.2f} {} amount {} result {}",
                    caster->GetName(), candidate->GetGUID().ToString(), candidate->GetEntry(), along, length, perpendicular, limit,
                    inLine ? "IN" : "OUT", inLine ? secondaryAmount : 0, inLine ? uint32(secondaryResult) : 0);
            }
        }

        if (AuraEffect const* holyPower = caster->GetAuraEffect(SPELL_PALADIN_GLORY_OF_THE_VANGUARD_HOLY_POWER_TALENT, EFFECT_1))
        {
            int32 const gain = holyPower->GetAmountAsInt();
            int32 const before = caster->GetPower(POWER_HOLY_POWER);
            caster->CastSpell(caster, SPELL_PALADIN_GLORY_OF_THE_VANGUARD_ENERGIZE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(gain));
            TC_LOG_DEBUG("spells.paladin", "Glory of the Vanguard holy power: caster {} gain {} (1267211 eff1 amount {}, stacks {}) holypower {}->{}",
                caster->GetName(), gain, gain, holyPower->GetBase()->GetStackAmount(), before, caster->GetPower(POWER_HOLY_POWER));
        }

        if (caster->HasAura(SPELL_PALADIN_GLORY_OF_THE_VANGUARD_VALOR_TALENT))
        {
            // each bolt adds a stack of Valor (DB2 CumulativeAura 5; the tooltip's $s1~% and simc's effectN(1) x stack()):
            // the next Shield of the Righteous gets eff0 % per stack, the aura amount already scaled by the stacks
            caster->CastSpell(caster, SPELL_PALADIN_GLORY_OF_THE_VANGUARD_VALOR, TRIGGERED_FULL_MASK);
            Aura const* valor = caster->GetAura(SPELL_PALADIN_GLORY_OF_THE_VANGUARD_VALOR);
            TC_LOG_DEBUG("spells.paladin", "Glory of the Vanguard valor: caster {} Valor 1269179 applied {} stacks {}", caster->GetName(),
                valor != nullptr, valor ? valor->GetStackAmount() : 0);
        }
    }, GloryOfTheVanguardBoltDelay);
}

// 31935 - Avenger's Shield
// Hit on the primary (explicit) target only, not the chain jumps. With Glory of the Vanguard and a stack of 1268810 (or Rank 4
// and Avenging Wrath, which needs and consumes no stack) the bolt follows 300 ms later. A shield from the Divine Resonance
// pulse 386731 neither fires the bolt nor consumes a stack; a Divine Toll 375576 shield does.
class spell_pal_avengers_shield_glory : public SpellScript
{
    void HandleHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target != GetExplTargetUnit() || !caster->HasAura(SPELL_PALADIN_GLORY_OF_THE_VANGUARD))
            return;

        if (uint32 const* source = std::any_cast<uint32>(&GetSpell()->m_customArg); source && *source == SPELL_PALADIN_DIVINE_RESONANCE_PULSE)
        {
            TC_LOG_DEBUG("spells.paladin", "Glory of the Vanguard: caster {} Avenger's Shield from Divine Resonance 386731, no bolt", caster->GetName());
            return;
        }

        Aura* buff = caster->GetAura(SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BUFF);
        bool const wings = caster->HasAura(SPELL_PALADIN_GLORY_OF_THE_VANGUARD_VALOR_TALENT) && GloryOfTheVanguardWings(caster);
        if (!buff && !wings)
            return;

        int32 const damage = GetHitDamage();
        bool consumed = false;
        if (!wings && buff)
        {
            buff->ModStackAmount(-1);
            consumed = true;
        }
        ScheduleGloryOfTheVanguardBolt(caster, target, damage, wings, consumed);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_avengers_shield_glory::HandleHit);
    }
};

// 1269175 - Glory of the Vanguard bolt (the damage the target took, for the log)
class spell_pal_glory_of_the_vanguard_bolt : public SpellScript
{
    void LogHit()
    {
        Unit* target = GetHitUnit();
        TC_LOG_DEBUG("spells.paladin", "Glory of the Vanguard bolt 1269175 hit: caster {} target {} {} damage {}", GetCaster()->GetName(),
            target ? target->GetName() : "none", target ? target->GetGUID().ToString() : "", GetHitDamage());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_glory_of_the_vanguard_bolt::LogHit);
    }
};

// 1269224 - Blaze of Glory: the primary is dropped and at most 1267215 eff0 (4) other enemies, nearest to the primary, are hit
class spell_pal_glory_of_the_vanguard_blaze : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        WorldObject* primary = GetExplTargetUnit();
        std::erase_if(targets, [primary](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return target == primary || !unit || !unit->IsAlive();
        });

        AuraEffect const* cap = GetCaster()->GetAuraEffect(SPELL_PALADIN_GLORY_OF_THE_VANGUARD_VALOR_TALENT, EFFECT_0);
        int32 const max = cap ? cap->GetAmountAsInt() : 4;
        if (targets.size() <= size_t(max))
            return;

        WorldObject const* center = primary ? primary : GetCaster();
        targets.sort([center](WorldObject const* a, WorldObject const* b) { return center->GetExactDistSq(a) < center->GetExactDistSq(b); });
        targets.resize(max);
    }

    void LogHit(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        TC_LOG_DEBUG("spells.paladin", "Blaze of Glory 1269224 hit: caster {} target {} {} primary {} damage {}", GetCaster()->GetName(),
            target ? target->GetName() : "none", target ? target->GetGUID().ToString() : "",
            target && target == GetExplTargetUnit(), GetHitDamage());
        if (std::shared_ptr<uint32> const* counter = std::any_cast<std::shared_ptr<uint32>>(&GetSpell()->m_customArg))
            ++**counter;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_glory_of_the_vanguard_blaze::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_glory_of_the_vanguard_blaze::LogHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 85804 - Selfless Healer
class spell_pal_selfless_healer : public AuraScript
{
    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        if (Spell const* procSpell = eventInfo.GetProcSpell())
            return procSpell->HasPowerTypeCost(POWER_HOLY_POWER);

        return false;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_selfless_healer::CheckEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 53600 - Shield of the Righteous
// Valor 1269179 (Glory of the Vanguard rank 4): +eff0 % damage to the primary (explicit) target, then Blaze of Glory 1269224
// on up to 4 other enemies around it, and the aura is removed.
class spell_pal_shield_of_the_righteous : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS_ARMOR, SPELL_PALADIN_GLORY_OF_THE_VANGUARD_VALOR,
            SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BLAZE });
    }

    // the primary target of the cone: the explicit enemy, else the paladin's victim, else the nearest enemy hit
    void PickPrimary(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        WorldObject* primary = nullptr;
        Unit* explicitTarget = GetExplTargetUnit();
        for (WorldObject* target : targets)
        {
            if (target == explicitTarget)
            {
                primary = target;
                break;
            }
            if (target == caster->GetVictim())
                primary = target;
        }
        if (!primary)
            for (WorldObject* target : targets)
                if (!primary || caster->GetExactDistSq(target) < caster->GetExactDistSq(primary))
                    primary = target;

        _primary = primary ? primary->GetGUID() : ObjectGuid::Empty;
        TC_LOG_DEBUG("spells.paladin", "Shield of the Righteous 53600 targets: caster {} hit {} primary {} (explicit {})", caster->GetName(),
            targets.size(), _primary.ToString(), explicitTarget ? explicitTarget->GetGUID().ToString() : "none");
    }

    void CalcValor(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32 const& damage, int32 const& flatMod, float& pctMod)
    {
        AuraEffect const* valor = GetCaster()->GetAuraEffect(SPELL_PALADIN_GLORY_OF_THE_VANGUARD_VALOR, EFFECT_0);
        if (!valor || victim->GetGUID() != _primary)
            return;

        float const before = pctMod;
        pctMod *= 1.0f + float(valor->GetAmountAsInt()) / 100.0f;
        _valorUsed = true;
        TC_LOG_DEBUG("spells.paladin", "Shield of the Righteous 53600 valor: caster {} primary {} base {} flat {} without {:.0f} with {:.0f} (bonus {}%)",
            GetCaster()->GetName(), victim->GetGUID().ToString(), damage, flatMod, float(damage + flatMod) * before,
            float(damage + flatMod) * pctMod, valor->GetAmountAsInt());
    }

    void LogHit()
    {
        Unit* target = GetHitUnit();
        if (!target || target->GetGUID() != _primary)
            return;

        _primaryHit = true;
        TC_LOG_DEBUG("spells.paladin", "Shield of the Righteous 53600 hit: caster {} primary {} damage {} valor {}", GetCaster()->GetName(),
            target->GetGUID().ToString(), GetHitDamage(), _valorUsed);
    }

    void HandleArmor()
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS_ARMOR, true);

        if (!_valorUsed || !_primaryHit)
            return;

        if (Unit* primary = ObjectAccessor::GetUnit(*caster, _primary))
        {
            std::shared_ptr<uint32> counter = std::make_shared<uint32>(0);
            SpellCastResult const result = caster->CastSpell(primary, SPELL_PALADIN_GLORY_OF_THE_VANGUARD_BLAZE,
                CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(counter));
            TC_LOG_DEBUG("spells.paladin", "Blaze of Glory 1269224 cast: caster {} primary {} hits {} result {}", caster->GetName(),
                primary->GetGUID().ToString(), *counter, uint32(result));
        }
        caster->RemoveAurasDueToSpell(SPELL_PALADIN_GLORY_OF_THE_VANGUARD_VALOR);
    }

    ObjectGuid _primary;
    bool _valorUsed = false;
    bool _primaryHit = false;

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_shield_of_the_righteous::PickPrimary, EFFECT_0, TARGET_UNIT_CONE_ENEMY_24);
        CalcDamage += SpellCalcDamageFn(spell_pal_shield_of_the_righteous::CalcValor);
        AfterHit += SpellHitFn(spell_pal_shield_of_the_righteous::LogHit);
        AfterCast += SpellCastFn(spell_pal_shield_of_the_righteous::HandleArmor);
    }
};

// 415091 - Shield of the Righteous (Holy): returns mana through 1270617 (ENERGIZE mana, scaling class -2), once per cast,
// and effect 3 (SPELL_EFFECT_DUMMY, no target) moves Holy Shock 20473's cooldown by its amount in milliseconds (2000):
// SpellHistory::ModifyCooldown shifts the charge recovery of its charge category 2179 as well as any spell cooldown
class spell_pal_holy_shield_of_the_righteous : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_HOLY_SHIELD_OF_THE_RIGHTEOUS_MANA, SPELL_PALADIN_HOLY_SHOCK })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } })
            && spellInfo->GetEffect(EFFECT_3).IsEffect(SPELL_EFFECT_DUMMY);
    }

    // Shining Righteousness (414443): Shield of the Righteous deals 414448 damage to its first target struck
    void HandleFirstTarget(SpellEffIndex /*effIndex*/)
    {
        if (_firstStruck)
            return;
        _firstStruck = true;

        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !TalentAmount(caster, SPELL_SHINING_RIGHTEOUSNESS, EFFECT_0))
            return;

        caster->CastSpell(target, SPELL_SHINING_RIGHTEOUSNESS_DAMAGE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    bool _firstStruck = false;

    void ReduceHolyShockCooldown() const
    {
        Unit* caster = GetCaster();
        int32 const reductionMs = int32(GetEffectInfo(EFFECT_3).CalcValue(caster));
        caster->GetSpellHistory()->ModifyCooldown(SPELL_PALADIN_HOLY_SHOCK, Milliseconds(-reductionMs));
    }

    void ReturnMana()
    {
        Unit* caster = GetCaster();
        int32 const before = caster->GetPower(POWER_MANA);
        // 1270617 keeps its own client value: ScalingClass -2 reads the Consumable column of SpellScaling (7000 at level 22,
        // 225000 at level 90) times Coefficient 0.02, so 140 mana at level 22 and 4500 at level 90 (retail's 1.5 percent is the
        // maximum-level ratio)
        SpellCastResult const result = caster->CastSpell(caster, SPELL_PALADIN_HOLY_SHIELD_OF_THE_RIGHTEOUS_MANA, TRIGGERED_FULL_MASK);
        TC_LOG_DEBUG("spells.paladin", "Shield of the Righteous 415091 mana: caster {} cast 1270617 result {} mana {} -> {} (max {}, {:.2f}% of max)",
            caster->GetName(), uint32(result), before, caster->GetPower(POWER_MANA), caster->GetMaxPower(POWER_MANA),
            caster->GetMaxPower(POWER_MANA) ? 100.0f * float(caster->GetPower(POWER_MANA) - before) / float(caster->GetMaxPower(POWER_MANA)) : 0.0f);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_holy_shield_of_the_righteous::HandleFirstTarget, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_pal_holy_shield_of_the_righteous::ReturnMana);
        AfterCast += SpellCastFn(spell_pal_holy_shield_of_the_righteous::ReduceHolyShockCooldown);
    }
};

// 184662 - Shield of Vengeance
class spell_pal_shield_of_vengeance : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SHIELD_OF_VENGEANCE_DAMAGE }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount = CalculatePct(GetUnitOwner()->GetMaxHealth(), GetEffectInfo(EFFECT_1).CalcValue());
        if (Player const* player = GetUnitOwner()->ToPlayer())
            AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));

        _initialAmount = amount;
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_SHIELD_OF_VENGEANCE_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, _initialAmount - aurEff->GetAmount()));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_shield_of_vengeance::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectRemove += AuraEffectApplyFn(spell_pal_shield_of_vengeance::HandleRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }

    SpellEffectValue _initialAmount = 0;
};

// 403876 - Divine Protection (Retribution)
// Shield of Vengeance 1261562: "Divine Protection ... casts Shield of Vengeance."
class spell_pal_divine_protection_shield_of_vengeance : public SpellScript
{
    static constexpr uint32 SPELL_PALADIN_SHIELD_OF_VENGEANCE_TALENT = 1261562;
    static constexpr uint32 SPELL_PALADIN_SHIELD_OF_VENGEANCE = 184662;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SHIELD_OF_VENGEANCE_TALENT, SPELL_PALADIN_SHIELD_OF_VENGEANCE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_PALADIN_SHIELD_OF_VENGEANCE_TALENT);
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_PALADIN_SHIELD_OF_VENGEANCE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_divine_protection_shield_of_vengeance::HandleAfterCast);
    }
};

// Charge categories shared with Blessing of the Bronze (381732..381758, SPELL_AURA_CHARGE_RECOVERY_MULTIPLIER)
constexpr uint32 LeadTheChargeChargeCategories[] = { 1941, 1545, 1553, 2448, 1948, 1446, 1632, 1365, 1662, 2308, 1211 };
// SpellLabel of the plain-cooldown major movement abilities (Blessing of the Bronze aura 218 MiscValueB)
constexpr uint32 LEAD_THE_CHARGE_LABEL = 1381;
// 190784 Divine Steed and its race variants
constexpr uint32 LeadTheChargeSteedSpells[] =
{
    190784, SPELL_PALADIN_DIVINE_STEED_HUMAN, SPELL_PALADIN_DIVINE_STEED_DWARF, SPELL_PALADIN_DIVINE_STEED_DRAENEI,
    SPELL_PALADIN_DIVINE_STEED_DARK_IRON_DWARF, SPELL_PALADIN_DIVINE_STEED_BLOODELF, SPELL_PALADIN_DIVINE_STEED_TAUREN,
    SPELL_PALADIN_DIVINE_STEED_ZANDALARI_TROLL, SPELL_PALADIN_DIVINE_STEED_LF_DRAENEI
};

// 469780 - Lead the Charge
// Divine Steed (spell_proc mask) reduces the movement cooldowns of the eff0 nearest valid players within eff2 yards (the paladin's raid first) by eff1 ms
class spell_pal_lead_the_charge : public AuraScript
{
    // Divine Steed 190784 casts its race steed spell (221883 etc., the same class mask) triggered from spell_pal_divine_steed's
    // OnCast, before 190784's own proc runs; that triggered cast takes the proc (ProcCategoryRecovery then swallows 190784's own),
    // so the race steed spells count as the Divine Steed proc and nothing else does
    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        for (uint32 steedSpellId : LeadTheChargeSteedSpells)
            if (spellInfo->Id == steedSpellId)
                return true;
        return false;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        Unit* paladin = GetTarget();
        Player* player = paladin->ToPlayer();
        if (!player)
            return;

        uint32 maxTargets = uint32(GetEffect(EFFECT_0)->GetAmountAsInt());
        int32 reductionMs = GetEffect(EFFECT_1)->GetAmountAsInt();
        float radius = float(GetEffect(EFFECT_2)->GetAmountAsInt());

        std::vector<Player*> nearby;
        player->GetPlayerListInGrid(nearby, radius, true);
        std::string rejected;
        std::vector<Player*> candidates;
        for (Player* member : nearby)
        {
            if (!member || member == player || !member->IsAlive() || !member->IsInMap(player) || !player->IsValidAssistTarget(member))
                continue;

            SpellHistory const* memberHistory = member->GetSpellHistory();
            bool onCooldown = memberHistory->HasCooldownMatching([](SpellHistory::CooldownEntry const& entry)
            {
                SpellInfo const* info = sSpellMgr->GetSpellInfo(entry.SpellId, DIFFICULTY_NONE);
                return info && info->HasLabel(LEAD_THE_CHARGE_LABEL);
            });
            for (uint32 category : LeadTheChargeChargeCategories)
                if (!onCooldown && memberHistory->GetChargeRecoveryRemaining(category) > 0)
                    onCooldown = true;

            if (!onCooldown)
            {
                rejected += Trinity::StringFormat("{}({:.1f}yd: no movement cooldown) ", member->GetName(), player->GetExactDist(member));
                continue;
            }
            candidates.push_back(member);
        }

        // the paladin's group/raid first, then everyone else, nearest first within each
        std::sort(candidates.begin(), candidates.end(), [player](Player* l, Player* r)
        {
            bool lg = player->IsInSameRaidWith(l), rg = player->IsInSameRaidWith(r);
            if (lg != rg)
                return lg;
            return player->GetExactDistSq(l) < player->GetExactDistSq(r);
        });

        std::string list;
        for (Player* t : candidates)
            list += Trinity::StringFormat("{}({:.1f}yd,{}) ", t->GetName(), player->GetExactDist(t), player->IsInSameRaidWith(t) ? "group" : "non-group");
        uint32 candidateCount = candidates.size();
        if (candidates.size() > maxTargets)
            candidates.resize(maxTargets);
        std::string chosen;
        for (Player* t : candidates)
            chosen += t->GetName() + " ";
        TC_LOG_DEBUG("spells.paladin", "Lead the Charge 469780: caster {} proc spell {} candidates {} [{}] rejected [{}] chosen {} ({})",
            paladin->GetName(), eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0, candidateCount, list, rejected, candidates.size(), chosen);

        for (Player* target : candidates)
        {
            SpellHistory* history = target->GetSpellHistory();
            Milliseconds const mod(reductionMs);

            std::vector<std::pair<uint32, int64>> cooldownsBefore;
            history->ModifyCoooldowns([&](SpellHistory::CooldownEntry const& entry)
            {
                SpellInfo const* info = sSpellMgr->GetSpellInfo(entry.SpellId, DIFFICULTY_NONE);
                if (!info || !info->HasLabel(LEAD_THE_CHARGE_LABEL))
                    return false;
                cooldownsBefore.emplace_back(entry.SpellId, std::chrono::duration_cast<Milliseconds>(entry.CooldownEnd - GameTime::GetTime<std::chrono::system_clock>()).count());
                return true;
            }, mod);
            for (auto const& [spellId, before] : cooldownsBefore)
            {
                int64 after = history->GetRemainingCooldown(sSpellMgr->AssertSpellInfo(spellId, DIFFICULTY_NONE)).count();
                TC_LOG_DEBUG("spells.paladin", "Lead the Charge 469780: target {} class {} spell {} cooldown {} -> {} ms",
                    target->GetName(), uint32(target->GetClass()), spellId, before, after);
            }

            for (uint32 category : LeadTheChargeChargeCategories)
            {
                int32 before = history->GetChargeRecoveryRemaining(category);
                if (!before)
                    continue;
                history->ModifyChargeRecoveryTime(category, mod);
                TC_LOG_DEBUG("spells.paladin", "Lead the Charge 469780: target {} class {} charge category {} recovery {} -> {} ms",
                    target->GetName(), uint32(target->GetClass()), category, before, history->GetChargeRecoveryRemaining(category));
            }
        }
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_lead_the_charge::CheckEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_lead_the_charge::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 469304 - Steed of Liberty
class spell_pal_steed_of_liberty : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_BLESSING_OF_FREEDOM });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_PALADIN_BLESSING_OF_FREEDOM, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, aurEff->GetAmountAsInt() } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_steed_of_liberty::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 85256 - Templar's Verdict
class spell_pal_templar_s_verdict : public SpellScript
{
    bool Validate(SpellInfo const* /*spellEntry*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_TEMPLAR_VERDICT_DAMAGE });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_TEMPLAR_VERDICT_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_templar_s_verdict::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 28789 - Holy Power
class spell_pal_t3_6p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_HOLY_POWER_ARMOR,
            SPELL_PALADIN_HOLY_POWER_ATTACK_POWER,
            SPELL_PALADIN_HOLY_POWER_SPELL_POWER,
            SPELL_PALADIN_HOLY_POWER_MP5
        });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        uint32 spellId;
        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();

        switch (target->GetClass())
        {
            case CLASS_PALADIN:
            case CLASS_PRIEST:
            case CLASS_SHAMAN:
            case CLASS_DRUID:
                spellId = SPELL_PALADIN_HOLY_POWER_MP5;
                break;
            case CLASS_MAGE:
            case CLASS_WARLOCK:
                spellId = SPELL_PALADIN_HOLY_POWER_SPELL_POWER;
                break;
            case CLASS_HUNTER:
            case CLASS_ROGUE:
                spellId = SPELL_PALADIN_HOLY_POWER_ATTACK_POWER;
                break;
            case CLASS_WARRIOR:
                spellId = SPELL_PALADIN_HOLY_POWER_ARMOR;
                break;
            default:
                return;
        }

        caster->CastSpell(target, spellId, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_t3_6p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 64890 - Item - Paladin T8 Holy 2P Bonus
class spell_pal_t8_2p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PALADIN_HOLY_MENDING, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_PALADIN_HOLY_MENDING, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        HealInfo* healInfo = eventInfo.GetHealInfo();
        return healInfo && healInfo->GetHeal();
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();

        SpellEffectInfo const& hotEffect = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_HOLY_MENDING, GetCastDifficulty())->GetEffect(EFFECT_0);
        SpellEffectValue amount = CalculatePct(static_cast<SpellEffectValue>(eventInfo.GetHealInfo()->GetHeal()), aurEff->GetAmount());

        amount /= hotEffect.GetPeriodicTickCount();

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(amount);
        caster->CastSpell(target, SPELL_PALADIN_HOLY_MENDING, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_t8_2p_bonus::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_t8_2p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 378405 - Light of the Titans (Protection): Word of Glory heals for an additional effect 0 percent over 10 sec through 378412,
// increased by effect 1 percent when cast on the paladin while it is afflicted by a harmful damage over time effect.
class spell_pal_light_of_the_titans : public AuraScript
{
    static constexpr uint32 SPELL_LIGHT_OF_THE_TITANS_HOT = 378412;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_WORD_OF_GLORY })
            && ValidateSpellEffect({ { SPELL_LIGHT_OF_THE_TITANS_HOT, EFFECT_0 }, { spellInfo->Id, EFFECT_1 } })
            && sSpellMgr->AssertSpellInfo(SPELL_LIGHT_OF_THE_TITANS_HOT, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        HealInfo const* healInfo = eventInfo.GetHealInfo();
        return procSpell && procSpell->Id == SPELL_PALADIN_WORD_OF_GLORY && healInfo && healInfo->GetHeal() > 0
            && eventInfo.GetActor() && eventInfo.GetActionTarget();
    }

    static bool HasHarmfulDot(Unit const* unit)
    {
        for (AuraType type : { SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_DAMAGE_PERCENT, SPELL_AURA_PERIODIC_LEECH })
            for (AuraEffect const* effect : unit->GetAuraEffectsByType(type))
                if (!effect->GetSpellInfo()->IsPositive())
                    return true;
        return false;
    }

    void HandleHotProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();
        uint32 const rawHeal = eventInfo.GetHealInfo()->GetHeal();

        int32 percent = aurEff->GetAmount();
        bool dotBonus = false;
        if (caster == target && HasHarmfulDot(caster))
        {
            percent += CalculatePct(percent, GetEffect(EFFECT_1)->GetAmount());
            dotBonus = true;
        }

        SpellEffectInfo const& hotEffect = sSpellMgr->AssertSpellInfo(SPELL_LIGHT_OF_THE_TITANS_HOT, GetCastDifficulty())->GetEffect(EFFECT_0);
        SpellEffectValue const total = CalculatePct(static_cast<SpellEffectValue>(rawHeal), percent);
        SpellEffectValue const perTick = total / hotEffect.GetPeriodicTickCount();

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(perTick);
        caster->CastSpell(target, SPELL_LIGHT_OF_THE_TITANS_HOT, args);
        TC_LOG_DEBUG("spells.paladin", "Light of the Titans: {} on {} Word of Glory raw heal {} percent {} total {} per tick {} dot bonus {}",
            caster->GetName(), target->GetName(), rawHeal, percent, total, perTick, dotBonus ? 1 : 0);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_light_of_the_titans::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_light_of_the_titans::HandleHotProc, EFFECT_0, SPELL_AURA_DUMMY);
        // effect 1 only carries the damage over time bonus read by effect 0
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_light_of_the_titans::CheckNever, EFFECT_1, SPELL_AURA_DUMMY);
    }

    bool CheckNever(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/) { return false; }
};

// 378412 - Light of the Titans (heal over time)
class spell_pal_light_of_the_titans_hot : public AuraScript
{
    void HandleTick(AuraEffect const* aurEff)
    {
        TC_LOG_DEBUG("spells.paladin", "Light of the Titans: tick {} on {} amount {}", aurEff->GetTickNumber(), GetTarget()->GetName(),
            aurEff->GetAmount());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_light_of_the_titans_hot::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }
};

// 321136 - Shining Light (Protection): every effect 0 casts of Shield of the Righteous, counted by 182104, make a Word of Glory free (327510)
class spell_pal_shining_light : public AuraScript
{
    static constexpr uint32 SPELL_SHINING_LIGHT_COUNT = 182104;
    static constexpr uint32 SPELL_SHINING_LIGHT_FREE = 327510;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS, SPELL_SHINING_LIGHT_COUNT, SPELL_SHINING_LIGHT_FREE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        return procSpell && procSpell->Id == SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        Unit* paladin = GetTarget();
        Aura* count = paladin->GetAura(SPELL_SHINING_LIGHT_COUNT);
        if ((count ? count->GetStackAmount() : 0) + 1 < aurEff->GetAmountAsInt())
        {
            paladin->CastSpell(paladin, SPELL_SHINING_LIGHT_COUNT, CastSpellExtraArgs(aurEff));
            return;
        }
        if (count)
            count->Remove();
        paladin->CastSpell(paladin, SPELL_SHINING_LIGHT_FREE, CastSpellExtraArgs(aurEff));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_shining_light::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_shining_light::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1245891 - Solace (Protection): Consecration heals the paladin for effect 0 percent of the damage it deals
class spell_pal_solace : public AuraScript
{
    static constexpr uint32 SPELL_SOLACE_HEAL = 1245923;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_CONSECRATION_DAMAGE, SPELL_SOLACE_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        return procSpell && procSpell->Id == SPELL_PALADIN_CONSECRATION_DAMAGE && eventInfo.GetDamageInfo() && eventInfo.GetDamageInfo()->GetDamage();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        SpellEffectValue const heal = CalculatePct(SpellEffectValue(eventInfo.GetDamageInfo()->GetDamage()), aurEff->GetAmount());
        GetTarget()->CastSpell(GetTarget(), SPELL_SOLACE_HEAL, CastSpellExtraArgs(aurEff).AddSpellBP0(heal));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_solace::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_solace::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 209389 - Bulwark of Order (Protection): Avenger's Shield shields the paladin (209388) for effect 0 percent of the damage it dealt, up to effect 1
// percent of its maximum health. Each target struck adds to the shield.
class spell_pal_bulwark_of_order : public AuraScript
{
    static constexpr uint32 SPELL_BULWARK_OF_ORDER_ABSORB = 209388;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AVENGERS_SHIELD }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_BULWARK_OF_ORDER_ABSORB, EFFECT_0 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        return procSpell && procSpell->Id == SPELL_PALADIN_AVENGERS_SHIELD && eventInfo.GetDamageInfo() && eventInfo.GetDamageInfo()->GetDamage();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* paladin = GetTarget();
        SpellEffectValue absorb = CalculatePct(SpellEffectValue(eventInfo.GetDamageInfo()->GetDamage()), aurEff->GetAmount());
        if (AuraEffect const* shield = paladin->GetAuraEffect(SPELL_BULWARK_OF_ORDER_ABSORB, EFFECT_0, paladin->GetGUID()))
            absorb += shield->GetAmount();
        absorb = std::min(absorb, SpellEffectValue(paladin->CountPctFromMaxHealth(float(GetEffect(EFFECT_1)->GetAmount()))));
        // The absorb takes the place of the one before it: an added stack would multiply the sum.
        paladin->RemoveAurasDueToSpell(SPELL_BULWARK_OF_ORDER_ABSORB, paladin->GetGUID());
        paladin->CastSpell(paladin, SPELL_BULWARK_OF_ORDER_ABSORB, CastSpellExtraArgs(aurEff).AddSpellBP0(absorb));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_bulwark_of_order::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_bulwark_of_order::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1301732 - Blessed Word (Protection): effect 1 percent of Word of Glory's overhealing becomes an absorb (1301739) on its target. That it does not
// critically strike is effect 0; the critical strike chance it heals more for instead is in spell_pal_word_of_glory.
class spell_pal_blessed_word : public AuraScript
{
    static constexpr uint32 SPELL_BLESSED_WORD_ABSORB = 1301739;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_WORD_OF_GLORY, SPELL_BLESSED_WORD_ABSORB }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        HealInfo const* healInfo = eventInfo.GetHealInfo();
        return procSpell && procSpell->Id == SPELL_PALADIN_WORD_OF_GLORY && healInfo && healInfo->GetHeal() > healInfo->GetEffectiveHeal() && eventInfo.GetActionTarget();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        HealInfo const* healInfo = eventInfo.GetHealInfo();
        SpellEffectValue const absorb = CalculatePct(SpellEffectValue(healInfo->GetHeal() - healInfo->GetEffectiveHeal()), aurEff->GetAmount());
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), SPELL_BLESSED_WORD_ABSORB, CastSpellExtraArgs(aurEff).AddSpellBP0(absorb));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_blessed_word::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_blessed_word::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 31935 - Avenger's Shield: what each target struck gives a Protection paladin with the talent
class spell_pal_avengers_shield_talents : public SpellScript
{
    static constexpr uint32 SPELL_STRENGTH_IN_ADVERSITY = 393071;
    static constexpr uint32 SPELL_STRENGTH_IN_ADVERSITY_PARRY = 393038;
    static constexpr uint32 SPELL_BULWARK_OF_RIGHTEOUS_FURY = 386653;
    static constexpr uint32 SPELL_BULWARK_OF_RIGHTEOUS_FURY_DAMAGE = 386652;
    static constexpr uint32 SPELL_GIFT_OF_THE_GOLDEN_VALKYR = 378279;
    static constexpr uint32 SPELL_GUARDIAN_OF_ANCIENT_KINGS = 86659;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_STRENGTH_IN_ADVERSITY_PARRY, SPELL_BULWARK_OF_RIGHTEOUS_FURY_DAMAGE, SPELL_GUARDIAN_OF_ANCIENT_KINGS });
    }

    void HandleHit()
    {
        Unit* caster = GetCaster();
        if (!GetHitUnit())
            return;

        if (caster->HasAura(SPELL_STRENGTH_IN_ADVERSITY))
            caster->CastSpell(caster, SPELL_STRENGTH_IN_ADVERSITY_PARRY, TRIGGERED_FULL_MASK);
        if (caster->HasAura(SPELL_BULWARK_OF_RIGHTEOUS_FURY))
            caster->CastSpell(caster, SPELL_BULWARK_OF_RIGHTEOUS_FURY_DAMAGE, TRIGGERED_FULL_MASK);
        if (AuraEffect const* gift = caster->GetAuraEffect(SPELL_GIFT_OF_THE_GOLDEN_VALKYR, EFFECT_0))
            caster->GetSpellHistory()->ModifyCooldown(SPELL_GUARDIAN_OF_ANCIENT_KINGS, -Milliseconds(gift->GetAmountAsInt()));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_avengers_shield_talents::HandleHit);
    }
};

// 35395 - Crusader Strike
// 53595 - Hammer of the Righteous
// 204301 - Blessed Hammer
// Seal of Reprisal 377053 (Protection): enemies struck deal less damage to the paladin (1302139)
class spell_pal_seal_of_reprisal : public SpellScript
{
    static constexpr uint32 SPELL_SEAL_OF_REPRISAL = 377053;
    static constexpr uint32 SPELL_SEAL_OF_REPRISAL_DEBUFF = 1302139;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SEAL_OF_REPRISAL_DEBUFF });
    }

    void HandleHit()
    {
        Unit* caster = GetCaster();
        if (Unit* target = GetHitUnit(); target && caster->HasAura(SPELL_SEAL_OF_REPRISAL))
            caster->CastSpell(target, SPELL_SEAL_OF_REPRISAL_DEBUFF, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_seal_of_reprisal::HandleHit);
    }
};

// 405547 - Paladin Protection 10.1 Class Set 2pc
class spell_pal_t30_2p_protection_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PALADIN_T30_2P_HEARTFIRE_DAMAGE, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_PALADIN_T30_2P_HEARTFIRE_DAMAGE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
    {
        PreventDefaultAction();

        Unit* caster = procInfo.GetActor();
        uint32 ticks = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_T30_2P_HEARTFIRE_DAMAGE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount();
        SpellEffectValue damage = CalculatePct(procInfo.GetDamageInfo()->GetOriginalDamage(), aurEff->GetAmount()) / ticks;

        caster->CastSpell(procInfo.GetActionTarget(), SPELL_PALADIN_T30_2P_HEARTFIRE_DAMAGE, CastSpellExtraArgs(aurEff)
            .SetTriggeringSpell(procInfo.GetProcSpell())
            .AddSpellMod(SPELLVALUE_BASE_POINT0, damage));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_t30_2p_protection_bonus::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 408461 - Heartfire
class spell_pal_t30_2p_protection_bonus_heal : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_T30_2P_HEARTFIRE_HEAL });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& procInfo)
    {
        return procInfo.GetDamageInfo() && procInfo.GetSpellInfo() && procInfo.GetSpellInfo()->HasLabel(SPELL_LABEL_PALADIN_T30_2P_HEARTFIRE);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_T30_2P_HEARTFIRE_HEAL, CastSpellExtraArgs(aurEff)
            .SetTriggeringSpell(procInfo.GetProcSpell())
            .AddSpellMod(SPELLVALUE_BASE_POINT0, procInfo.GetDamageInfo()->GetOriginalDamage()));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_t30_2p_protection_bonus_heal::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_t30_2p_protection_bonus_heal::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// Radiant Glory (458359, Retribution talent): "Avenging Wrath is replaced with Radiant Glory. Wake of Ashes activates Avenging
// Wrath (Crusade) for 8 sec." The talent's two DB2 effects are OVERRIDE_ACTIONBAR_SPELLS (Avenging Wrath 31884 -> the passive
// 462048, Crusade 231895 -> 454353), which are not proc auras, so the talent's own any-cast proc never fires; the Avenging
// Wrath part is applied here, from each Wake of Ashes 255937 cast (not its Hammer of Light 427453 override), before the
// damage: 454351, or 454373 for a caster with Crusade, on the caster, triggered (no GCD, cost or cooldown).
enum PaladinRadiantGlory
{
    SPELL_PALADIN_RADIANT_GLORY                  = 458359,
    SPELL_PALADIN_CRUSADE                        = 231895,
    SPELL_PALADIN_RADIANT_GLORY_AVENGING_WRATH   = 454351,
    SPELL_PALADIN_RADIANT_GLORY_CRUSADE          = 454373
};

static void ApplyRadiantGloryAvengingWrath(Unit* caster, Spell* wakeOfAshes)
{
    if (!caster->HasAura(SPELL_PALADIN_RADIANT_GLORY))
        return;

    uint32 const spellId = caster->HasSpell(SPELL_PALADIN_CRUSADE) ? SPELL_PALADIN_RADIANT_GLORY_CRUSADE : SPELL_PALADIN_RADIANT_GLORY_AVENGING_WRATH;
    caster->CastSpell(caster, spellId, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_FULL_MASK,
        .TriggeringSpell = wakeOfAshes
    });
    Aura const* const applied = caster->GetAura(spellId, caster->GetGUID());
    TC_LOG_DEBUG("spells.paladin", "Radiant Glory 458359: caster {} Wake of Ashes -> Avenging Wrath {} duration {}", caster->GetName(), spellId,
        applied ? applied->GetDuration() : 0);
}

// Empyrean Legacy (387170, Retribution talent): "Avenging Wrath empowers your next damage dealing single target Holy Power ability
// to automatically activate Divine Storm with 25% increased effectiveness." DB2 procs 387170 on every successful cast
// (ProcTypeMask2 CAST_SUCCESSFUL, PROC_TRIGGER_SPELL -> 387178); the script keeps only the Avenging Wrath casts, with the
// 387441 marker (20 s) as the internal cooldown. The buff 387178 (one charge, procs on melee spell and magic spell hits)
// is consumed by Templar's Verdict / Final Verdict / Justicar's Vengeance, which casts Divine Storm triggered.
enum PaladinEmpyreanLegacy
{
    SPELL_PALADIN_EMPYREAN_LEGACY_BUFF           = 387178,
    SPELL_PALADIN_EMPYREAN_LEGACY_COOLDOWN       = 387441,
    SPELL_PALADIN_TEMPLARS_VERDICT_CAST          = 85256,
    SPELL_PALADIN_FINAL_VERDICT_CAST             = 383328,
    SPELL_PALADIN_JUSTICARS_VENGEANCE_CAST       = 215661,
    SPELL_PALADIN_DIVINE_STORM_CAST              = 53385,
    SPELL_PALADIN_RADIANT_GLORY_CRUSADE_AW       = 454373
};

// 387170 - Empyrean Legacy
class spell_pal_empyrean_legacy : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_EMPYREAN_LEGACY_BUFF, SPELL_PALADIN_EMPYREAN_LEGACY_COOLDOWN });
    }

    static bool IsAvengingWrath(uint32 spellId)
    {
        return spellId == SPELL_PALADIN_AVENGING_WRATH || spellId == SPELL_PALADIN_RADIANT_GLORY_AVENGING_WRATH
            || spellId == SPELL_PALADIN_CRUSADE || spellId == SPELL_PALADIN_RADIANT_GLORY_CRUSADE_AW;
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !IsAvengingWrath(spellInfo->Id))
            return false;

        Unit* caster = eventInfo.GetActor();
        return caster && !caster->HasAura(SPELL_PALADIN_EMPYREAN_LEGACY_COOLDOWN);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = eventInfo.GetActor();
        caster->CastSpell(caster, SPELL_PALADIN_EMPYREAN_LEGACY_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
        caster->CastSpell(caster, SPELL_PALADIN_EMPYREAN_LEGACY_COOLDOWN, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
        TC_LOG_DEBUG("spells.paladin", "Empyrean Legacy 387170 proc: caster {} Avenging Wrath {} -> 387178 applied {}", caster->GetName(),
            eventInfo.GetSpellInfo()->Id, caster->HasAura(SPELL_PALADIN_EMPYREAN_LEGACY_BUFF));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_empyrean_legacy::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_empyrean_legacy::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 387178 - Empyrean Legacy (buff)
class spell_pal_empyrean_legacy_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_DIVINE_STORM_CAST });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!procSpell || !spellInfo || !procSpell->HasPowerTypeCost(POWER_HOLY_POWER))
            return false;

        return spellInfo->Id == SPELL_PALADIN_TEMPLARS_VERDICT_CAST || spellInfo->Id == SPELL_PALADIN_FINAL_VERDICT_CAST
            || spellInfo->Id == SPELL_PALADIN_JUSTICARS_VENGEANCE_CAST;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = eventInfo.GetActor();
        int32 const bonusPct = aurEff->GetAmount();
        caster->CastSpell(caster, SPELL_PALADIN_DIVINE_STORM_CAST, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = eventInfo.GetProcSpell(),
            .CustomArg = EmpyreanLegacyDivineStormData{ .BonusPct = bonusPct }
        });
        TC_LOG_DEBUG("spells.paladin", "Empyrean Legacy 387178 consumed: caster {} spender {} -> Divine Storm 53385 cast, bonus {}", caster->GetName(),
            eventInfo.GetSpellInfo()->Id, bonusPct);
        Remove();
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_empyrean_legacy_buff::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_empyrean_legacy_buff::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// Dawnlight (431377, Herald of the Sun keystone): "Casting Wake of Ashes or Divine Toll causes your next 2 Holy Power spending
// abilities to apply Dawnlight on your target, dealing Radiant damage or healing over 8 sec." Every DB2 effect of 431377 is a
// dummy, so the charges are applied from the Wake of Ashes and Divine Toll scripts: 431522 on the caster with the talent's
// effect 0 stacks. Each Holy Power spender hit consumes one stack and applies the damage 431380 to an enemy target or the
// healing 431381 to an ally.
enum PaladinDawnlight
{
    SPELL_PALADIN_DAWNLIGHT_TALENT               = 431377,
    SPELL_PALADIN_DAWNLIGHT_CHARGES              = 431522,
    SPELL_PALADIN_DAWNLIGHT_DAMAGE               = 431380,
    SPELL_PALADIN_DAWNLIGHT_HEAL                 = 431381
};

static void ApplyDawnlightCharges(Unit* caster, Spell* source)
{
    AuraEffect const* talent = caster->GetAuraEffect(SPELL_PALADIN_DAWNLIGHT_TALENT, EFFECT_0);
    if (!talent)
        return;

    int32 const stacks = std::max(1, talent->GetAmountAsInt());
    caster->CastSpell(caster, SPELL_PALADIN_DAWNLIGHT_CHARGES, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
        .SetTriggeringSpell(source));
    // A fresh application starts at the aura's maximum stack count; the talent sets how many spenders it lasts.
    Aura* const charges = caster->GetAura(SPELL_PALADIN_DAWNLIGHT_CHARGES, caster->GetGUID());
    if (charges)
        charges->SetStackAmount(uint8(std::min<int32>(stacks, charges->CalcMaxStackAmount())));
    TC_LOG_DEBUG("spells.paladin", "Dawnlight 431377: caster {} {} -> 431522 stacks {}", caster->GetName(),
        source ? source->GetSpellInfo()->Id : 0, charges ? charges->GetStackAmount() : 0);
}

// 431522 - Dawnlight (charges)
class spell_pal_dawnlight_charges : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_DAWNLIGHT_DAMAGE, SPELL_PALADIN_DAWNLIGHT_HEAL });
    }

    // Checked for the whole aura: effect 1 is a dummy too, and its proc alone would start the proc cooldown. The aura's proc
    // cooldown (900 ms) makes it one charge per spender. A harmful spender's event on a friendly unit (Final Verdict's
    // effect on the paladin) is not the spender's target. An enemy that carries this paladin's Dawnlight passes the charge
    // to another enemy within the spender's area that has none; when every one has it, the first target's Dawnlight is
    // extended by its full duration (SimulationCraft holy_power_consumer_t::impact, dawnlight_t DOT_EXTEND).
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        _target = nullptr;
        Spell const* procSpell = eventInfo.GetProcSpell();
        Unit* target = eventInfo.GetActionTarget();
        if (!procSpell || !procSpell->HasPowerTypeCost(POWER_HOLY_POWER) || !target)
            return false;

        Unit* caster = eventInfo.GetActor();
        if (caster->IsFriendlyTo(target))
        {
            if (!procSpell->GetSpellInfo()->IsPositive())
                return false;
            _target = target;
            return true;
        }

        _target = target;
        if (!target->HasAura(SPELL_PALADIN_DAWNLIGHT_DAMAGE, caster->GetGUID()))
            return true;

        SpellInfo const* spellInfo = procSpell->GetSpellInfo();
        SpellRange radius;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.IsTargetingArea())
                radius.Max = std::max(radius.Max, effect.CalcRadius(caster).Max);
        if (radius.Max <= 0.0f)
            return true;

        // The spender's own area check, so the enemies are the ones its area strikes.
        Trinity::WorldObjectSpellAreaTargetCheck check(radius, caster, caster, caster, spellInfo, TARGET_CHECK_ENEMY, nullptr,
            TARGET_OBJECT_TYPE_UNIT);
        std::vector<Unit*> candidates;
        Trinity::UnitListSearcher searcher(caster, candidates, check);
        Spell::SearchTargets(searcher, GRID_MAP_TYPE_MASK_CREATURE | GRID_MAP_TYPE_MASK_PLAYER, caster, caster,
            radius.Max + EXTRA_CELL_SEARCH_RADIUS);
        std::erase_if(candidates, [caster](Unit const* candidate)
        {
            return !candidate->IsAlive() || !caster->IsInCombatWith(candidate)
                || candidate->HasAura(SPELL_PALADIN_DAWNLIGHT_DAMAGE, caster->GetGUID());
        });
        if (!candidates.empty())
            _target = candidates.front();
        return true;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = eventInfo.GetActor();
        Unit* target = _target ? _target : eventInfo.GetActionTarget();
        uint32 const spellId = caster->IsFriendlyTo(target) ? SPELL_PALADIN_DAWNLIGHT_HEAL : SPELL_PALADIN_DAWNLIGHT_DAMAGE;
        Aura* existing = target->GetAura(spellId, caster->GetGUID());
        if (existing)
        {
            // The periodic effect ticks maximum duration / period times, so the maximum duration grows with the duration.
            int32 const extension = existing->GetSpellInfo()->GetMaxDuration();
            existing->SetMaxDuration(existing->GetMaxDuration() + extension);
            existing->SetDuration(existing->GetDuration() + extension);
        }
        else
            caster->CastSpell(target, spellId, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = eventInfo.GetProcSpell()
            });
        TC_LOG_DEBUG("spells.paladin", "Dawnlight 431522 consumed: caster {} spender {} -> {} on {}{}", caster->GetName(),
            eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0, spellId, target->GetName(),
            existing ? Trinity::StringFormat(" extended to {} ms", existing->GetDuration()) : std::string());
        ModStackAmount(-1);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_dawnlight_charges::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_dawnlight_charges::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    Unit* _target = nullptr;
};

// 255937 - Wake of Ashes
class spell_pal_wake_of_ashes : public SpellScript
{
    static constexpr uint32 SPELL_PALADIN_AURORA = 439760;
    static constexpr uint32 SPELL_PALADIN_AURORA_DIVINE_PURPOSE = 408458;

    bool Validate(SpellInfo const* /*spellEntry*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_WAKE_OF_ASHES_STUN, SPELL_PALADIN_RADIANT_GLORY_AVENGING_WRATH, SPELL_PALADIN_RADIANT_GLORY_CRUSADE,
            SPELL_PALADIN_AURORA_DIVINE_PURPOSE });
    }

    void HandleRadiantGlory() const
    {
        ApplyRadiantGloryAvengingWrath(GetCaster(), GetSpell());
        ApplyDawnlightCharges(GetCaster(), GetSpell());
        // Aurora 439760: "After you cast Wake of Ashes, gain Divine Purpose."
        if (GetCaster()->HasAura(SPELL_PALADIN_AURORA))
            GetCaster()->CastSpell(GetCaster(), SPELL_PALADIN_AURORA_DIVINE_PURPOSE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        Unit* target = GetHitUnit();

        if (target->GetCreatureType() == CREATURE_TYPE_DEMON || target->GetCreatureType() == CREATURE_TYPE_UNDEAD)
            GetCaster()->CastSpell(target, SPELL_PALADIN_WAKE_OF_ASHES_STUN, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
    }

    void LogCast() const
    {
        TC_LOG_DEBUG("spells.paladin", "Wake of Ashes 255937 cast: caster {}", GetCaster()->GetName());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_wake_of_ashes::HandleHitTarget, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnCast += SpellCastFn(spell_pal_wake_of_ashes::HandleRadiantGlory);
        AfterCast += SpellCastFn(spell_pal_wake_of_ashes::LogCast);
    }
};

// 255937, 405345, 405350 - Wake of Ashes
// Seething Flames 405355: "Wake of Ashes deals significantly reduced damage to secondary targets": every enemy but the paladin's target
class spell_pal_seething_flames : public SpellScript
{
    static constexpr uint32 SPELL_PALADIN_SEETHING_FLAMES = 405355;
    // The client data holds no number: in logged fights a secondary target takes 0.6 of what the target does
    static constexpr float SecondaryTarget = 0.6f;

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_PALADIN_SEETHING_FLAMES);
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (victim != GetCaster()->GetVictim())
            pctMod *= SecondaryTarget;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_pal_seething_flames::CalculateDamage);
    }
};

// 269569 - Zeal
class spell_pal_zeal : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_ZEAL_AURA });
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& /*procInfo*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_PALADIN_ZEAL_AURA, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_AURA_STACK, aurEff->GetAmountAsInt()));

        PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_zeal::HandleEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 375576 - Divine Toll / 386731 - Divine Resonance pulse: both are all-DUMMY spells; cast the paladin's spec spell
// (Protection Avenger's Shield, Retribution Judgment, Holy Shock for Holy) for free, with no cooldown or charge used.
class spell_pal_divine_toll : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AVENGERS_SHIELD, SPELL_PALADIN_JUDGMENT_RET, SPELL_PALADIN_JUDGMENT_RET_DIVINE_TOLL, SPELL_PALADIN_HOLY_SHOCK,
            SPELL_PALADIN_HOW_OVERRIDE_DIVINE_TOLL_SOURCE, SPELL_PALADIN_HOW_DIVINE_TOLL });
    }

    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    // Retribution Divine Toll casts Judgment 406957; the Divine Resonance pulse casts Judgment 20271
    static uint32 GetSpecSpell(Player const* caster, uint32 sourceSpellId)
    {
        switch (caster->GetPrimarySpecialization())
        {
            case ChrSpecialization::PaladinProtection: return SPELL_PALADIN_AVENGERS_SHIELD;
            case ChrSpecialization::PaladinHoly:       return SPELL_PALADIN_HOLY_SHOCK;
            default:                                   return sourceSpellId == SPELL_PALADIN_DIVINE_TOLL ? SPELL_PALADIN_JUDGMENT_RET_DIVINE_TOLL : SPELL_PALADIN_JUDGMENT_RET;
        }
    }

    void CollectTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        // The enemy and ally effects sit on different indices per spell, so classify the hit unit by relation.
        if (caster->IsFriendlyTo(target))
        {
            if (std::ranges::find(_allies, target) == _allies.end())
                _allies.push_back(target);
        }
        else if (caster->IsValidAttackTarget(target) && std::ranges::find(_enemies, target) == _enemies.end())
            _enemies.push_back(target);
    }

    void CastAt(Player* caster, uint32 spellId, Unit* target)
    {
        // the source spell id rides on the cast so spell_pal_avengers_shield_glory can tell a Divine Resonance shield
        // (no Glory of the Vanguard bolt) from a Divine Toll one
        SpellCastResult const result = caster->CastSpell(target, spellId,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(GetSpellInfo()->Id));
        if (caster->GetSession() && caster->GetSession()->IsBotSession())
            BotEvent("Combat", "rotation", "divine_toll").Bot(caster).Str("what", "cast").UInt("source_spell", GetSpellInfo()->Id)
            .UInt("spell", spellId).Str("target", target->GetGUID().ToString()).UInt("result", uint32(result)).Emit();
    }

    void DispatchToll(Player* caster)
    {
        uint32 spellId = GetSpecSpell(caster, GetSpellInfo()->Id);
        // the Hammer of Wrath override 1241410 (applied while wings are up) turns Divine Toll's Judgment 406957 into 1279408
        if (spellId == SPELL_PALADIN_JUDGMENT_RET_DIVINE_TOLL && caster->HasAura(SPELL_PALADIN_HOW_OVERRIDE_DIVINE_TOLL_SOURCE))
            spellId = SPELL_PALADIN_HOW_DIVINE_TOLL;
        bool const holy = caster->GetPrimarySpecialization() == ChrSpecialization::PaladinHoly;
        int32 cap = GetEffectInfo(EFFECT_0).CalcValue(caster);
        if (cap <= 0)
            cap = 5;

        // Holy's Holy Shocks heal: the injured allies in range come first, the most injured first, and enemies take
        // only the shocks left over; the other specs' Avenger's Shield and Judgment strike enemies.
        std::vector<Unit*> targets;
        if (holy)
        {
            for (Unit* ally : _allies)
                if (!ally->IsFullHealth())
                    targets.push_back(ally);
            std::ranges::sort(targets, [](Unit const* a, Unit const* b) { return a->GetHealthPct() < b->GetHealthPct(); });
        }
        targets.insert(targets.end(), _enemies.begin(), _enemies.end());

        if (targets.size() > uint32(cap))
            targets.resize(cap);

        if (caster->GetPrimarySpecialization() == ChrSpecialization::PaladinRetribution && caster->HasAura(PaladinDivineResonance::PASSIVE))
            if (SpellInfo const* judgments = sSpellMgr->GetSpellInfo(PaladinDivineResonance::JUDGMENTS, GetCastDifficulty()))
                caster->CastSpell(caster, PaladinDivineResonance::JUDGMENTS, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                    .AddSpellMod(SPELLVALUE_AURA_STACK, int32(judgments->StackAmount)));

        uint32 const powerBefore = caster->GetPower(POWER_HOLY_POWER);
        int32 const holyPower = IsProtectionPaladin(caster) ? GetEffectInfo(EFFECT_4).CalcValue(caster) : 0;
        for (Unit* target : targets)
        {
            CastAt(caster, spellId, target);
            if (holyPower > 0)
                caster->ModifyPower(POWER_HOLY_POWER, holyPower);
        }
        if (holyPower > 0 && caster->GetSession() && caster->GetSession()->IsBotSession())
            BotEvent("Combat", "rotation", "divine_toll").Bot(caster).Str("what", "power").UInt("targets", targets.size())
                .Int("holy_power_from", powerBefore).Int("holy_power_to", caster->GetPower(POWER_HOLY_POWER)).Emit();
    }

    void DispatchPulse(Player* caster)
    {
        uint32 const spellId = GetSpecSpell(caster, GetSpellInfo()->Id);
        Unit* target = nullptr;
        if (spellId == SPELL_PALADIN_HOLY_SHOCK)
        {
            Unit* expl = GetExplTargetUnit();
            if (expl && caster->IsValidAttackTarget(expl))
                target = expl;
            else if (!_enemies.empty())
                target = _enemies.front();
            else
            {
                for (Unit* ally : _allies)
                    if (!ally->IsFullHealth() && (!target || ally->GetHealthPct() < target->GetHealthPct()))
                        target = ally;
            }
        }
        else
        {
            Unit* victim = caster->GetVictim();
            if (victim && std::ranges::find(_enemies, victim) != _enemies.end())
                target = victim;
            else
            {
                for (Unit* enemy : _enemies)
                    if (!target || caster->GetDistance(enemy) < caster->GetDistance(target))
                        target = enemy;
            }
        }

        if (target)
            CastAt(caster, spellId, target);
    }

    void HandleAfterCast()
    {
        Player* caster = GetCaster()->ToPlayer();
        TC_LOG_DEBUG("spells.paladin", "Divine Toll {} cast: caster {}", GetSpellInfo()->Id, caster->GetName());
        if (GetSpellInfo()->Id == SPELL_PALADIN_DIVINE_RESONANCE_PULSE)
            DispatchPulse(caster);
        else
        {
            // Dawnlight: "Casting Holy Prism or Divine Toll" for Holy, Wake of Ashes alone for Retribution.
            if (caster->GetPrimarySpecialization() == ChrSpecialization::PaladinHoly)
                ApplyDawnlightCharges(caster, GetSpell());
            DispatchToll(caster);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_divine_toll::CollectTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_divine_toll::CollectTarget, EFFECT_1, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_divine_toll::CollectTarget, EFFECT_2, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_pal_divine_toll::HandleAfterCast);
    }

private:
    std::vector<Unit*> _enemies;
    std::vector<Unit*> _allies;
};

// Holy Armaments (Lightsmith; TraitDefinition 141558, talent passive 1289728 = one DUMMY aura, visible spell
// Holy Bulwark 432459). Nothing in the client data teaches the button or swaps it; retail does it server-side with the
// "Holy Armament(s) Override" auras (SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS): in the Holy Bulwark state 1289890 / 1289892
// put Holy Bulwark on Divine Toll 375576 / Holy Prism 114165; in the Sacred Weapon state 1289922 / 1289943 put Sacred
// Weapon 432472 on them and 432478 puts it on Holy Bulwark itself. A cast of either armament swaps the state; both share
// charge category 2220 (2 charges, 60 s), which the core's charge history already handles.
namespace HolyArmaments
{
    constexpr uint32 SPELL_HOLY_BULWARK = 432459;
    constexpr uint32 SPELL_SACRED_WEAPON = 432472;
    constexpr uint32 SPELL_SACRED_WEAPON_ON_BULWARK = 432478;
    constexpr std::array<uint32, 2> BulwarkStateOverrides = { 1289890, 1289892 };
    constexpr std::array<uint32, 3> SacredStateOverrides = { 1289922, 1289943, SPELL_SACRED_WEAPON_ON_BULWARK };

    void SetState(Unit* paladin, bool sacredWeaponNext)
    {
        for (uint32 spellId : sacredWeaponNext ? std::span<uint32 const>(BulwarkStateOverrides) : std::span<uint32 const>(SacredStateOverrides))
            paladin->RemoveAurasDueToSpell(spellId);
        for (uint32 spellId : sacredWeaponNext ? std::span<uint32 const>(SacredStateOverrides) : std::span<uint32 const>(BulwarkStateOverrides))
            if (!paladin->HasAura(spellId))
                paladin->CastSpell(paladin, spellId, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        TC_LOG_DEBUG("spells.paladin", "Holy Armaments: {} next cast is {}", paladin->GetName(),
            sacredWeaponNext ? SPELL_SACRED_WEAPON : SPELL_HOLY_BULWARK);
    }

    void ClearState(Unit* paladin)
    {
        for (uint32 spellId : BulwarkStateOverrides)
            paladin->RemoveAurasDueToSpell(spellId);
        for (uint32 spellId : SacredStateOverrides)
            paladin->RemoveAurasDueToSpell(spellId);
    }
}

// 1289728 - Holy Armaments (talent passive): teaches the Holy Bulwark button and keeps one armament state; the state
// auras are saved with the character, so a relog keeps the next armament.
class spell_pal_holy_armaments_talent : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HolyArmaments::SPELL_HOLY_BULWARK, HolyArmaments::SPELL_SACRED_WEAPON })
            && ValidateSpellInfo(HolyArmaments::BulwarkStateOverrides)
            && ValidateSpellInfo(HolyArmaments::SacredStateOverrides);
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Player* paladin = GetTarget()->ToPlayer();
        if (!paladin)
            return;

        paladin->AddTemporarySpell(HolyArmaments::SPELL_HOLY_BULWARK);
        HolyArmaments::SetState(paladin, paladin->HasAura(HolyArmaments::SPELL_SACRED_WEAPON_ON_BULWARK));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Player* paladin = GetTarget()->ToPlayer();
        if (!paladin)
            return;

        paladin->RemoveTemporarySpell(HolyArmaments::SPELL_HOLY_BULWARK);
        // A logout removes every aura after the save: keep the saved state for the next login.
        if (paladin->GetSession() && paladin->GetSession()->PlayerLogout())
            return;
        HolyArmaments::ClearState(paladin);
        TC_LOG_DEBUG("spells.paladin", "Holy Armaments: {} lost the talent, armament overrides removed", paladin->GetName());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pal_holy_armaments_talent::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_holy_armaments_talent::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 432459 - Holy Bulwark: the next armament is Sacred Weapon.
class spell_pal_holy_bulwark_cast : public SpellScript
{
    void HandleAfterCast()
    {
        HolyArmaments::SetState(GetCaster(), true);
        ShareArmament(GetCaster(), GetExplTargetUnit(), SPELL_HOLY_BULWARK_BUFF);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_holy_bulwark_cast::HandleAfterCast);
    }
};

// 432472 - Sacred Weapon: the next armament is Holy Bulwark.
class spell_pal_sacred_weapon_cast : public SpellScript
{
    void HandleAfterCast()
    {
        HolyArmaments::SetState(GetCaster(), false);
        ShareArmament(GetCaster(), GetExplTargetUnit(), SPELL_SACRED_WEAPON_BUFF);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_sacred_weapon_cast::HandleAfterCast);
    }
};

// ----------------------------------------------------------------------------------------------------------------

// 1244878 - Beacon of the Savior (talent passive). e0 = 30 yd, e1 = 10 percent, e2 = PERIODIC_DUMMY every 2 s, e3 = LINKED_2 to
// 1270083 (trigger on health percent, e1's "below 50 percent"). Every tick, in combat, the paladin keeps one 1244893 on the party
// member with the lowest health within 30 yd: it is applied when none is held (or the holder died or left the range), and moved
// to the lowest member when one drops below 50 percent health. e1's percent of the paladin's direct heals on others heals the
// holder through 53652 (as 53651 does for Beacon of Light); a transfer that heals past the holder's maximum health moves it.
class spell_pal_beacon_of_the_savior : public AuraScript
{
    static constexpr float Range = 30.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BEACON_OF_THE_SAVIOR, SPELL_PALADIN_BEACON_OF_LIGHT_HEAL })
            && ValidateSpellEffect({ { SPELL_BEACON_OF_THE_SAVIOR_TALENT, EFFECT_2 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Unit* target = eventInfo.GetActionTarget();
        if (!target || !IsCopiedByBeacons(eventInfo))
            return false;
        Unit* holder = FindSaviorHolder(GetTarget());
        return holder && holder != target;
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* paladin = GetTarget();
        Unit* holder = FindSaviorHolder(paladin);
        AuraEffect const* percent = GetEffect(EFFECT_1);
        if (!holder || !percent)
            return;

        int32 const sourceHeal = int32(eventInfo.GetHealInfo()->GetHeal());
        int32 const amount = CalculatePct(sourceHeal, percent->GetAmount());
        uint32 const missing = holder->GetMaxHealth() - holder->GetHealth();
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, amount);
        paladin->CastSpell(holder, SPELL_PALADIN_BEACON_OF_LIGHT_HEAL, args);

        // "transfers ... if it heals a target past maximum health"
        if (uint32(amount) > missing)
            if (Unit* lowest = LowestHealth(PartyAllies(paladin, Range, true)); lowest && lowest != holder && lowest->GetHealthPct() < holder->GetHealthPct())
                MoveSavior(paladin, holder, lowest);
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Unit* paladin = GetTarget();
        if (!paladin->IsAlive() || !paladin->IsInCombat())
        {
            // "While in combat": the beacon (and its transfers) end with the paladin's combat
            if (Unit* holder = FindSaviorHolder(paladin))
                holder->RemoveAurasDueToSpell(SPELL_BEACON_OF_THE_SAVIOR, paladin->GetGUID());
            return;
        }

        std::vector<Unit*> const allies = PartyAllies(paladin, Range, true);
        Unit* lowest = LowestHealth(allies);
        if (!lowest)
            return;

        Unit* holder = FindSaviorHolder(paladin);
        bool const holderValid = holder && holder->IsAlive() && paladin->IsWithinDist(holder, Range);
        if (!holderValid)
            MoveSavior(paladin, holder, lowest);
        else if (lowest != holder && lowest->GetHealthPct() < 50.0f)
            MoveSavior(paladin, holder, lowest);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_beacon_of_the_savior::CheckProc);
        OnProc += AuraProcFn(spell_pal_beacon_of_the_savior::HandleProc);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_beacon_of_the_savior::HandleTick, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1245368 - Beacon of the Savior (absorb): every 8 s in combat the holder receives the 1245369 absorb. The beacon also follows the target of
// Flash of Light and Holy Light, as often as the talent's proc cooldown allows.
class spell_pal_beacon_of_the_savior_absorb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BEACON_OF_THE_SAVIOR_ABSORB, SPELL_BEACON_OF_THE_SAVIOR });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        Unit const* target = eventInfo.GetActionTarget();
        return spellInfo && (spellInfo->Id == SPELL_FLASH_OF_LIGHT || spellInfo->Id == SPELL_PALADIN_HOLY_LIGHT) && target && target->IsAlive()
            && GetTarget()->IsInCombat() && GetTarget()->IsInRaidWith(target);
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* target = eventInfo.GetActionTarget();
        if (Unit* holder = FindSaviorHolder(GetTarget()); holder != target)
            MoveSavior(GetTarget(), holder, target);
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Unit* paladin = GetTarget();
        if (!paladin->IsAlive() || !paladin->IsInCombat())
            return;
        Unit* holder = FindSaviorHolder(paladin);
        if (!holder || !holder->IsAlive())
            return;

        paladin->CastSpell(holder, SPELL_BEACON_OF_THE_SAVIOR_ABSORB, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_beacon_of_the_savior_absorb::CheckProc);
        OnProc += AuraProcFn(spell_pal_beacon_of_the_savior_absorb::HandleProc);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_beacon_of_the_savior_absorb::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 19750 - Flash of Light / 82326 - Holy Light
// Selfless Healer (469434): e0 percent more effective on allies (not on self-casts). The live aura amounts are what a Holy
// paladin gets (spec modifiers bring 30/40 down to 10/10), so they are read from the aura. Moment of Compassion (387786): Flash
// of Light heals for e0 percent more on a target carrying any of the paladin's beacons, Beacon of the Savior included. Divine Revelations (387808): Flash of
// Light empowered by Infusion of Light heals for e1 percent more.
class spell_pal_holy_light_heals : public SpellScript
{
    void CalcBonus(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*heal*/, int32& /*flatMod*/, float& pctMod)
    {
        Unit* caster = GetCaster();

        if (victim != caster)
            if (Optional<int32> const selfless = TalentAmount(caster, SPELL_SELFLESS_HEALER_HOLY, EFFECT_0))
                pctMod *= 1.0f + float(*selfless) / 100.0f;

        if (GetSpellInfo()->Id == SPELL_FLASH_OF_LIGHT)
        {
            if (Optional<int32> const compassion = TalentAmount(caster, SPELL_MOMENT_OF_COMPASSION, EFFECT_0))
                if (HasBeaconOf(victim, caster) || victim->HasAura(SPELL_BEACON_OF_THE_SAVIOR, caster->GetGUID()))
                    pctMod *= 1.0f + float(*compassion) / 100.0f;

            if (Optional<int32> const revelations = TalentAmount(caster, SPELL_PALADIN_DIVINE_REVELATIONS, EFFECT_1))
                if (caster->HasAura(SPELL_PALADIN_INFUSION_OF_LIGHT))
                    pctMod *= 1.0f + float(*revelations) / 100.0f;
        }
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_pal_holy_light_heals::CalcBonus);
    }
};

// 469434 - Selfless Healer (Holy): e1 percent of a Flash of Light / Holy Light heal on an ally also heals the paladin through
// 469435. The share is of the heal before overhealing, crits included (retail: 469435 is 10.2% of the raw Flash of Light / Holy
// Light healing on others in all 10 Warcraft Logs runs), so it is read from the proc's HealInfo, not the spell's effective heal.
class spell_pal_selfless_healer_holy : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SELFLESS_HEALER_HEAL })
            && ValidateSpellEffect({ { SPELL_SELFLESS_HEALER_HOLY, EFFECT_1 } });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        HealInfo const* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetHeal() || !healInfo->GetSpellInfo())
            return false;
        uint32 const spellId = healInfo->GetSpellInfo()->Id;
        if (spellId != SPELL_FLASH_OF_LIGHT && spellId != SPELL_PALADIN_HOLY_LIGHT)
            return false;
        return eventInfo.GetActionTarget() && eventInfo.GetActionTarget() != eventInfo.GetActor();
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* paladin = eventInfo.GetActor();
        int32 const selfHeal = CalculatePct(int32(eventInfo.GetHealInfo()->GetHeal()), aurEff->GetAmount());
        if (selfHeal <= 0)
            return;
        paladin->CastSpell(paladin, SPELL_SELFLESS_HEALER_HEAL, CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, selfHeal));
        TC_LOG_DEBUG("spells.paladin", "Selfless Healer: {} 469435 self heal {} = {}% of spell {} raw heal {} on {}", paladin->GetName(),
            selfHeal, aurEff->GetAmount(), eventInfo.GetHealInfo()->GetSpellInfo()->Id, eventInfo.GetHealInfo()->GetHeal(),
            eventInfo.GetActionTarget()->GetName());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_selfless_healer_holy::CheckProc, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_selfless_healer_holy::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 231642 - Tower of Radiance: casting Flash of Light or Holy Light grants e0 Holy Power. Retail grants it through 88852 (an
// energize on the caster), once per cast whatever the heal does (overheals and any target count), so the proc is the cast phase.
class spell_pal_tower_of_radiance : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOWER_OF_RADIANCE_ENERGIZE });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_FLASH_OF_LIGHT || spellInfo->Id == SPELL_PALADIN_HOLY_LIGHT);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* paladin = eventInfo.GetActor();
        paladin->CastSpell(paladin, SPELL_TOWER_OF_RADIANCE_ENERGIZE, CastSpellExtraArgs(aurEff).SetTriggerFlags(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_tower_of_radiance::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_tower_of_radiance::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 275773 - Judgment (Holy), 1241413 - Hammer of Wrath (Holy), which replaces it. Greater Judgment (231644): the judged enemy's next <shield> damage
// dealt is prevented (414019 on it); what is left of the last one adds to it.
class spell_pal_greater_judgment : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GREATER_JUDGMENT_SHIELD });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !TalentAmount(caster, SPELL_GREATER_JUDGMENT, EFFECT_0))
            return;

        AuraEffect const* const standing = target->GetAuraEffect(SPELL_GREATER_JUDGMENT_SHIELD, EFFECT_0, caster->GetGUID());
        double const left = standing ? std::max<double>(standing->GetAmount(), 0.0) : 0.0;
        Aura* shield = caster->AddAura(SPELL_GREATER_JUDGMENT_SHIELD, target);
        AuraEffect* effect = shield ? shield->GetEffect(EFFECT_0) : nullptr;
        // The Infusion of Light this Judgment spends is still on the paladin. The shield rolls its own critical strike.
        AuraEffect const* const infusion = caster->GetAuraEffect(SPELL_PALADIN_INFUSION_OF_LIGHT, EFFECT_3);
        Player const* const player = caster->ToPlayer();
        bool const critical = player && roll_chance(*player->m_activePlayerData->SpellCritPercentage);
        if (effect)
            effect->ChangeAmount(left + HolyPaladinRules::GreaterJudgmentShield(effect->GetAmount(), infusion ? infusion->GetAmount() : 0.0, critical));
        TC_LOG_DEBUG("spells.paladin", "Greater Judgment: {} Judgment on {}: 414019 held {} shield {} infusion {} critical {}", caster->GetName(), target->GetName(),
            target->HasAura(SPELL_GREATER_JUDGMENT_SHIELD, caster->GetGUID()) ? 1 : 0, effect ? effect->GetAmountAsInt() : -1, infusion ? 1 : 0, critical ? 1 : 0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_greater_judgment::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 414019 - Greater Judgment: SPELL_AURA_SCHOOL_ABSORB on the judged enemy (effect 0 is made SPELL_EFFECT_APPLY_AURA in
// SpellMgr::LoadSpellInfoCorrections). Its budget is spent by the damage the enemy DEALS (Unit::CalcAbsorbResist's attacker-side
// block, as Blessed Hammer's 204301 budget); it absorbs nothing the enemy takes.
class spell_pal_greater_judgment_shield : public AuraScript
{
    // $shield = $SPH * 231644s1 / 100 * (1 + versatility)
    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        Unit* caster = GetCaster();
        if (!caster)
            return;
        Optional<int32> const percent = TalentAmount(caster, SPELL_GREATER_JUDGMENT, EFFECT_0);
        amount = CalculatePct(caster->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), percent.value_or(0));
        if (Player const* player = caster->ToPlayer())
            AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));
    }

    void NoVictimAbsorb(AuraEffect* /*aurEff*/, DamageInfo& /*dmgInfo*/, uint32& absorbAmount)
    {
        PreventDefaultAction();
        absorbAmount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_greater_judgment_shield::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pal_greater_judgment_shield::NoVictimAbsorb, EFFECT_0);
    }
};

// 433106 - Divine Guidance: each Holy Power spender cast adds a 460822 stack; the next Consecration spends them
// (ConsumeDivineGuidance, called from Righteous Judgment's hit and from the Consecration cast below).
class spell_pal_divine_guidance : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DIVINE_GUIDANCE_STACKS, SPELL_DIVINE_GUIDANCE_DAMAGE, SPELL_DIVINE_GUIDANCE_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        return procSpell && procSpell->HasPowerTypeCost(POWER_HOLY_POWER);
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        Unit* paladin = GetTarget();
        paladin->CastSpell(paladin, SPELL_DIVINE_GUIDANCE_STACKS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_divine_guidance::CheckProc);
        OnProc += AuraProcFn(spell_pal_divine_guidance::HandleProc);
    }
};

// 1310389 - Divine Guidance (heal): injured allies only.
class spell_pal_divine_guidance_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove_if([](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || unit->IsFullHealth();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_divine_guidance_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 26573 - Consecration (the hand cast): Divine Guidance spends its stacks
class spell_pal_divine_guidance_consecration : public SpellScript
{
    void HandleAfterCast()
    {
        ConsumeDivineGuidance(GetCaster(), GetCaster());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_divine_guidance_consecration::HandleAfterCast);
    }
};

// 403460 - Lightforged Blessing, 1265595 - Brought to Light
// Both heal TARGET_UNIT_DEST_AREA_ALLY around the paladin. The paladin always receives the heal; up to a talent's amount of other
// living members of the paladin's group (the paladin alone when ungrouped) share it, injured members first, full-health members fill
// the rest. Lightforged Blessing (talent 406468, "heals you and up to $s3 nearby allies") heals nobody without the talent and gives
// every target the full amount. Brought to Light (talent 1265549, "healing up to $s1 nearby allies and yourself ... split evenly
// among them") divides the amount by the final target count.
class spell_pal_group_heal_cap : public SpellScript
{
    static constexpr uint32 LIGHTFORGED_BLESSING_HEAL = 403460;
    static constexpr uint32 LIGHTFORGED_BLESSING_TALENT = 406468;
    static constexpr uint32 BROUGHT_TO_LIGHT_TALENT = 1265549;

    bool IsLightforged() const { return GetSpellInfo()->Id == LIGHTFORGED_BLESSING_HEAL; }

    uint32 TalentId() const { return IsLightforged() ? LIGHTFORGED_BLESSING_TALENT : BROUGHT_TO_LIGHT_TALENT; }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        _candidates = uint32(targets.size());
        _talent = caster->HasAura(TalentId());
        if (!_talent && IsLightforged())
        {
            targets.clear();
            _targets = 0;
            return;
        }

        SpellInfo const* talentInfo = sSpellMgr->GetSpellInfo(TalentId(), DIFFICULTY_NONE);
        uint32 const others = talentInfo ? uint32(std::max<int32>(talentInfo->GetEffect(IsLightforged() ? EFFECT_2 : EFFECT_0).CalcValue(caster), 0)) : 0;

        bool const grouped = caster->IsPlayer() && caster->ToPlayer()->GetGroup();
        targets.remove_if([caster, grouped](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            if (!unit || !unit->IsAlive() || unit == caster)
                return true;
            return !grouped || !unit->IsInRaidWith(caster);
        });
        if (targets.size() > others)
        {
            Trinity::SelectRandomInjuredTargets(targets, others, true, caster);
            Trinity::Containers::RandomResize(targets, others);
        }
        targets.push_front(caster);
        _targets = uint32(targets.size());
    }

    void SplitHeal()
    {
        if (!IsLightforged() && _targets > 1)
            SetHitHeal(GetHitHeal() / int32(_targets));
        _healed += GetHitHeal();
    }

    void LogTargets() const
    {
        TC_LOG_INFO("spells.cast", "PaladinHealCap: heal {} of {} talent {} candidates {} final targets {} per target {} (before crit and healing taken)",
            GetSpellInfo()->Id, GetCaster()->GetName(), _talent ? "yes" : "no", _candidates, _targets, _targets ? _healed / int32(_targets) : 0);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_group_heal_cap::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
        OnHit += SpellHitFn(spell_pal_group_heal_cap::SplitHeal);
        AfterCast += SpellCastFn(spell_pal_group_heal_cap::LogTargets);
    }

    uint32 _candidates = 0;
    uint32 _targets = 0;
    int32 _healed = 0;
    bool _talent = false;
};

// 406646 - Templar Strikes (no proc: Templar Strike 407480 applies 406648 through its own effect 2; the talent's dummy
//          proc applied it once or twice more per Templar Strike)
// 406157 - Judge, Jury and Executioner (procs on Execution Sentence 343527 only)
// 1263920 - Born in Sunlight (procs on Avenging Wrath 31884 / 454351 and Crusade 231895 only)
// 431460 - Dawnlight (procs on Holy Prism 114165 and Barrier of Faith 148039 only; Wake of Ashes and Divine Toll apply
//          Dawnlight through ApplyDawnlightCharges)
// The DB2 proc of each has no class mask: without this check it procs on every melee ability or every cast.
class spell_pal_proc_from_spells : public AuraScript
{
public:
    explicit spell_pal_proc_from_spells(std::vector<uint32> spells) : _spells(std::move(spells)) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(_spells);
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && std::ranges::find(_spells, spellInfo->Id) != _spells.end();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_proc_from_spells::CheckProc);
    }

    std::vector<uint32> _spells;
};

// 407067 - Rush of Light
// "The critical strikes of your Holy Power generating abilities grant you Haste": a critical hit of a spell that gives Holy
// Power (an energize effect of it, or Judgment 20271, whose Holy Power comes from the triggered 220637).
class spell_pal_rush_of_light : public AuraScript
{
    static constexpr uint32 SPELL_PALADIN_JUDGMENT_RETRIBUTION = 20271;

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        if (!(eventInfo.GetHitMask() & PROC_HIT_CRITICAL))
            return false;
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;
        if (spellInfo->Id == SPELL_PALADIN_JUDGMENT_RETRIBUTION)
            return true;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_ENERGIZE) && effect.MiscValue == POWER_HOLY_POWER)
                return true;
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_rush_of_light::CheckProc);
    }
};

// 431406 - Will of the Dawn
// Effect 2: when the paladin's health is brought below its amount (35%) by a hit, 431752 for 5 s; not again while the
// lockout 456779 (60 s) is on.
class spell_pal_will_of_the_dawn : public AuraScript
{
    static constexpr uint32 SPELL_PALADIN_WILL_OF_THE_DAWN_LOCKOUT = 456779;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_WILL_OF_THE_DAWN_LOCKOUT }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        Unit* target = GetTarget();
        DamageInfo const* damage = eventInfo.GetDamageInfo();
        return eventInfo.GetActionTarget() == target && damage && damage->GetDamage() > 0
            && target->HealthBelowPct(aurEff->GetAmountAsInt()) && !target->HasAura(SPELL_PALADIN_WILL_OF_THE_DAWN_LOCKOUT);
    }

    void AfterProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/) const
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_WILL_OF_THE_DAWN_LOCKOUT, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_will_of_the_dawn::CheckProc, EFFECT_2, SPELL_AURA_PROC_TRIGGER_SPELL);
        AfterEffectProc += AuraEffectProcFn(spell_pal_will_of_the_dawn::AfterProc, EFFECT_2, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 406647 - Templar Slash
// Casting Templar Slash ends Templar Strikes 406648, the override that turns Templar Strike into Templar Slash: one Slash
// per Templar Strike. It always critically strikes.
class spell_pal_templar_slash : public SpellScript
{
    static constexpr uint32 SPELL_PALADIN_TEMPLAR_STRIKES_OVERRIDE = 406648;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_TEMPLAR_STRIKES_OVERRIDE });
    }

    void HandleAfterCast() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_PALADIN_TEMPLAR_STRIKES_OVERRIDE);
    }

    // "Templar Slash always critically strikes."
    void CalcCritChance(Unit const* /*victim*/, float& critChance) const
    {
        critChance = 100.0f;
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_templar_slash::HandleAfterCast);
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_pal_templar_slash::CalcCritChance);
    }
};

// 184575 - Blade of Justice
// Art of War 406086 (a spell modifier aura, which the proc system never spends) gives the Blade of Justice cast during it the
// Light Within 1261113 bonus; after that cast's hit one stack is removed. With Light Within 1261159 the same cast unleashes
// 1261160, a 60 degree cone in front of the paladin aimed at the primary target.
class spell_pal_blade_of_justice_art_of_war : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_ART_OF_WAR_RESET, SPELL_PALADIN_LIGHT_WITHIN_WAVE_TALENT, SPELL_PALADIN_LIGHT_WITHIN_WAVE });
    }

    void ReadBefore()
    {
        _empowered = GetCaster()->HasAura(SPELL_PALADIN_ART_OF_WAR_RESET);
    }

    void SpendArtOfWar()
    {
        if (!_empowered)
            return;

        Unit* caster = GetCaster();
        Unit* primary = GetExplTargetUnit();
        if (primary && primary->IsAlive() && caster->HasAura(SPELL_PALADIN_LIGHT_WITHIN_WAVE_TALENT))
            caster->CastSpell(primary->GetPosition(), SPELL_PALADIN_LIGHT_WITHIN_WAVE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell(),
                .CustomArg = primary->GetGUID()
            });

        if (Aura* artOfWar = caster->GetAura(SPELL_PALADIN_ART_OF_WAR_RESET))
            artOfWar->ModStackAmount(-1);
    }

    bool _empowered = false;

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_pal_blade_of_justice_art_of_war::ReadBefore);
        AfterCast += SpellCastFn(spell_pal_blade_of_justice_art_of_war::SpendArtOfWar);
    }
};

// 1261160 - Light Within (the Blade of Justice wave)
// The cone follows the paladin's facing; the Blade of Justice target (the cast's custom argument) is always hit and takes
// Light Within 1261159 eff0 percent more damage ("$1261160s1*$<mult>" to the primary target).
class spell_pal_light_within_wave : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_LIGHT_WITHIN_WAVE_TALENT });
    }

    Unit* GetPrimary() const
    {
        if (ObjectGuid const* guid = std::any_cast<ObjectGuid>(&GetSpell()->m_customArg))
            return ObjectAccessor::GetUnit(*GetCaster(), *guid);
        return nullptr;
    }

    void AddPrimary(std::list<WorldObject*>& targets)
    {
        Unit* primary = GetPrimary();
        if (primary && primary->IsAlive() && std::ranges::find(targets, primary) == targets.end())
            targets.push_back(primary);
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (GetHitUnit() != GetPrimary())
            return;

        if (AuraEffect const* talent = GetCaster()->GetAuraEffect(SPELL_PALADIN_LIGHT_WITHIN_WAVE_TALENT, EFFECT_0))
            SetHitDamage(GetHitDamage() + CalculatePct(GetHitDamage(), talent->GetAmount()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_light_within_wave::AddPrimary, EFFECT_0, TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_light_within_wave::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 20271 - Judgment, 406957 - Judgment (Divine Toll), 24275 / 1279408 - Hammer of Wrath
// Mastery: Highlord's Judgment 267316: "Judgment has a ($s1/2)% chance to blast the target with the Light, dealing $383921s1
// Holy damage" (eff3 is the dummy that carries it; nothing else triggers it). Boundless Judgment 405278 raises the chance by
// 50%; Highlord's Wrath 404512 makes it 50% more effective and extends it to Hammer of Wrath. Each enemy struck rolls it.
class spell_pal_highlords_judgment : public SpellScript
{
    static constexpr float BoundlessJudgmentBonus = 50.0f;
    static constexpr float HighlordsWrathBonus = 50.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_HIGHLORDS_JUDGMENT_MASTERY, SPELL_PALADIN_HIGHLORDS_JUDGMENT_DAMAGE,
            SPELL_PALADIN_BOUNDLESS_JUDGMENT, SPELL_PALADIN_HIGHLORDS_WRATH });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_PALADIN_HIGHLORDS_JUDGMENT_MASTERY);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target == caster)
            return;

        bool const highlordsWrath = caster->HasAura(SPELL_PALADIN_HIGHLORDS_WRATH);
        bool const isJudgment = GetSpellInfo()->Id == 20271 || GetSpellInfo()->Id == 406957;
        if (!isJudgment && !highlordsWrath)
            return;

        AuraEffect const* mastery = caster->GetAuraEffect(SPELL_PALADIN_HIGHLORDS_JUDGMENT_MASTERY, EFFECT_0);
        if (!mastery)
            return;

        float chance = mastery->GetAmount() / 2.0f;
        if (isJudgment && caster->HasAura(SPELL_PALADIN_BOUNDLESS_JUDGMENT))
            AddPct(chance, BoundlessJudgmentBonus);
        if (highlordsWrath)
            AddPct(chance, HighlordsWrathBonus);

        if (!roll_chance(chance))
            return;

        caster->CastSpell(target, SPELL_PALADIN_HIGHLORDS_JUDGMENT_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_highlords_judgment::HandleHit, EFFECT_ALL, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Empyrean Hammer 431398 target for Hammerfall: the given enemy when it is a live valid target, else the paladin's
// selection, else the closest live enemy in combat with the paladin within 30 yd and in line of sight.
static Unit* SelectEmpyreanHammerTarget(Unit* caster, Unit* preferred)
{
    auto usable = [caster](Unit* candidate)
    {
        return candidate && candidate != caster && candidate->IsAlive() && candidate->IsInWorld() && candidate->GetMap() == caster->GetMap()
            && caster->IsValidAttackTarget(candidate);
    };

    if (usable(preferred))
        return preferred;

    if (Player* player = caster->ToPlayer())
        if (Unit* selected = player->GetSelectedUnit(); usable(selected))
            return selected;

    Unit* best = nullptr;
    float bestDist = 30.0f;
    for (auto const& [guid, ref] : caster->GetCombatManager().GetPvECombatRefs())
    {
        Unit* other = ref->GetOther(caster);
        if (!usable(other) || !caster->IsWithinDist(other, bestDist) || !caster->IsWithinLOSInMap(other))
            continue;
        bestDist = caster->GetDistance(other);
        best = other;
    }
    return best;
}

// 432463 - Hammerfall (Templar)
// "Final Verdict and Divine Storm (Retribution) / Shield of the Righteous and Word of Glory (Protection) call down an Empyrean
// Hammer on a nearby enemy. While Shake the Heavens is active, this effect calls down an additional Empyrean Hammer."
// eff0 is a PROC_TRIGGER_SPELL with no trigger spell; DB2 procs it on any ability with a 100 ms proc cooldown.
class spell_pal_hammerfall : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SHAKE_THE_HEAVENS_HAMMER, SPELL_PALADIN_SHAKE_THE_HEAVENS_PERIODIC });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        switch (spellInfo->Id)
        {
            case 383328: // Final Verdict
            case 85256:  // Templar's Verdict
            case 53385:  // Divine Storm
            case SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS:
            case SPELL_PALADIN_WORD_OF_GLORY:
                return true;
            default:
                return false;
        }
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = GetTarget();
        Unit* preferred = eventInfo.GetActionTarget();
        if (preferred && !caster->IsValidAttackTarget(preferred))
            preferred = nullptr;

        Unit* target = SelectEmpyreanHammerTarget(caster, preferred);
        if (!target)
            return;

        uint32 const hammers = caster->HasAura(SPELL_PALADIN_SHAKE_THE_HEAVENS_PERIODIC) ? 2 : 1;
        for (uint32 i = 0; i < hammers; ++i)
            caster->CastSpell(target, SPELL_PALADIN_SHAKE_THE_HEAVENS_HAMMER, CastSpellExtraArgs(aurEff).SetTriggerFlags(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_hammerfall::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_hammerfall::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

namespace PaladinHeraldOfTheSun
{
    enum Spells : uint32
    {
        ENDLESS_GLEAM            = 1263787,
        WALK_INTO_LIGHT          = 1263782,
        BLESSING_OF_ANSHE        = 445200,
        BLESSING_OF_ANSHE_BUFF   = 445206,
        DAWNLIGHT_DAMAGE         = 431380,
        BLADE_OF_JUSTICE         = 184575,
        DIVINE_STORM             = 53385,
        AVENGING_WRATH           = 31884,
        CRUSADE                  = 231895,
        RADIANT_GLORY_WRATH      = 454351,
        RADIANT_GLORY_CRUSADE    = 454373
    };

    // A periodic effect ticks maximum duration / period times, so the maximum duration grows with the duration.
    inline void ExtendAura(Aura* aura, int32 ms)
    {
        aura->SetMaxDuration(aura->GetMaxDuration() + ms);
        aura->SetDuration(aura->GetDuration() + ms);
    }

    inline bool HasWings(Unit const* paladin)
    {
        for (uint32 wings : { uint32(AVENGING_WRATH), uint32(CRUSADE), uint32(RADIANT_GLORY_WRATH), uint32(RADIANT_GLORY_CRUSADE) })
            if (paladin->HasAura(wings))
                return true;
        return false;
    }
}

// 53385 - Divine Storm, 383328 - Final Verdict, 85256 - Templar's Verdict
// Endless Gleam 1263787 (Herald of the Sun): "Dawnlight's duration is increased by $s2 ms whenever struck by Divine Storm or
// Templar's Verdict. When 2 Dawnlights are struck by Divine Storm, their durations are extended by an additional $s3 ms." The
// talent is a dummy aura: each hit extends the paladin's Dawnlight 431380 on the struck enemy by effect 1; a Divine Storm that
// strikes two or more of them extends each by effect 2 as well (SimulationCraft holy_power_consumer_t triggers_endless_gleam).
class spell_pal_endless_gleam : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { PaladinHeraldOfTheSun::ENDLESS_GLEAM, EFFECT_2 } })
            && ValidateSpellInfo({ PaladinHeraldOfTheSun::DAWNLIGHT_DAMAGE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(PaladinHeraldOfTheSun::ENDLESS_GLEAM);
    }

    void HandleHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        AuraEffect const* perHit = caster->GetAuraEffect(PaladinHeraldOfTheSun::ENDLESS_GLEAM, EFFECT_1);
        Aura* dawnlight = target ? target->GetAura(PaladinHeraldOfTheSun::DAWNLIGHT_DAMAGE, caster->GetGUID()) : nullptr;
        if (!perHit || !dawnlight)
            return;
        PaladinHeraldOfTheSun::ExtendAura(dawnlight, perHit->GetAmountAsInt());
        _struck.push_back(target->GetGUID());
        TC_LOG_DEBUG("spells.paladin", "Endless Gleam 1263787: {} spell {} extends Dawnlight on {} by {} ms -> {} ms", caster->GetName(),
            GetSpellInfo()->Id, target->GetName(), perHit->GetAmountAsInt(), dawnlight->GetDuration());
    }

    void HandleAfterCast() const
    {
        if (GetSpellInfo()->Id != PaladinHeraldOfTheSun::DIVINE_STORM || _struck.size() < 2)
            return;
        Unit* caster = GetCaster();
        AuraEffect const* pair = caster->GetAuraEffect(PaladinHeraldOfTheSun::ENDLESS_GLEAM, EFFECT_2);
        if (!pair)
            return;
        for (ObjectGuid const& guid : _struck)
            if (Unit* target = ObjectAccessor::GetUnit(*caster, guid))
                if (Aura* dawnlight = target->GetAura(PaladinHeraldOfTheSun::DAWNLIGHT_DAMAGE, caster->GetGUID()))
                    PaladinHeraldOfTheSun::ExtendAura(dawnlight, pair->GetAmountAsInt());
        TC_LOG_DEBUG("spells.paladin", "Endless Gleam 1263787: {} Divine Storm struck {} Dawnlights, each +{} ms", caster->GetName(),
            uint32(_struck.size()), pair->GetAmountAsInt());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_endless_gleam::HandleHit);
        AfterCast += SpellCastFn(spell_pal_endless_gleam::HandleAfterCast);
    }

    std::vector<ObjectGuid> _struck;
};

// 431380 - Dawnlight (damage)
// Sun's Avatar 431425: "You link to your Dawnlights within $s8 yds, causing $431911s1 Radiant damage to enemies that pass
// through the beams": each tick strikes the enemies along the beam from the paladin with 431911.
class spell_pal_dawnlight_damage : public AuraScript
{
    static constexpr uint32 SPELL_SUNS_AVATAR = 431425;
    static constexpr uint32 SPELL_SUNS_AVATAR_DAMAGE = 431911;
    static constexpr float BEAM_REACH = 5.0f;       // the radius of Sun's Avatar 463075 around the paladin

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUNS_AVATAR_DAMAGE }) && ValidateSpellEffect({ { SPELL_SUNS_AVATAR, EFFECT_7 } });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* paladin = GetCaster();
        Unit* target = GetTarget();
        if (!paladin || !paladin->IsInMap(target))
            return;

        AuraEffect const* reach = paladin->GetAuraEffect(SPELL_SUNS_AVATAR, EFFECT_7);
        if (!reach || !paladin->IsWithinDist(target, reach->GetAmount()))
            return;
        paladin->CastSpell(target->GetPosition(), SPELL_SUNS_AVATAR_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_dawnlight_damage::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }

public:
    // Whether `unit` touches the beam from `paladin` to `end`.
    static bool TouchesBeam(Unit const* paladin, Position const& end, WorldObject const* unit)
    {
        float const dx = end.GetPositionX() - paladin->GetPositionX();
        float const dy = end.GetPositionY() - paladin->GetPositionY();
        float const vx = unit->GetPositionX() - paladin->GetPositionX();
        float const vy = unit->GetPositionY() - paladin->GetPositionY();
        float const length2 = dx * dx + dy * dy;
        float const along = length2 > 0.01f ? std::clamp((vx * dx + vy * dy) / length2, 0.0f, 1.0f) : 0.0f;
        return std::hypot(vx - along * dx, vy - along * dy) <= BEAM_REACH + unit->GetCombatReach();
    }
};

// 431581 - Dawnlight: "$431581s1% of Dawnlight's damage radiates to nearby enemies". The hidden aura (linked to the talent 431377) procs on
// the paladin's dealt periodic damage: 431399 deals effect 0 percent of the tick as it was dealt to the other enemies around its target.
class spell_pal_dawnlight_radiance : public AuraScript
{
    static constexpr uint32 SPELL_DAWNLIGHT_AREA = 431399;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DAWNLIGHT_AREA });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_PALADIN_DAWNLIGHT_DAMAGE && eventInfo.GetActionTarget()
            && eventInfo.GetDamageInfo() && eventInfo.GetDamageInfo()->GetDamage();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* target = eventInfo.GetActionTarget();
        GetTarget()->CastSpell(target->GetPosition(), SPELL_DAWNLIGHT_AREA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount())) } },
            .CustomArg = target->GetGUID()
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_dawnlight_radiance::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_dawnlight_radiance::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 431399 - Dawnlight (area): the tick's own target took the tick
class spell_pal_dawnlight_area : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        if (ObjectGuid const* source = std::any_cast<ObjectGuid>(&GetSpell()->m_customArg))
            targets.remove_if([source](WorldObject const* target) { return target->GetGUID() == *source; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_dawnlight_area::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 431911 - Sun's Avatar: the enemies that touch the beam from the paladin to the Dawnlight
class spell_pal_suns_avatar_damage : public SpellScript
{
    void SelectBeam(std::list<WorldObject*>& targets) const
    {
        Unit* paladin = GetCaster();
        WorldLocation const* end = GetExplTargetDest();
        if (!end)
            return;
        targets.clear();
        for (Unit* enemy : EnemiesWithin(paladin, paladin, paladin->GetExactDist2d(*end) + 10.0f))
            if (spell_pal_dawnlight_damage::TouchesBeam(paladin, *end, enemy))
                targets.push_back(enemy);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_suns_avatar_damage::SelectBeam, EFFECT_0, TARGET_UNIT_RECT_CASTER_TO_DEST_ENEMY);
    }
};

// 53385 - Divine Storm, 24275 / 1279408 - Hammer of Wrath
// Sun Sear 431413: "Hammer of Wrath and Divine Storm critical strikes cause the target to burn for an additional $431414o1 Radiant damage."
// Second Sunrise 431474: "Divine Storm and Hammer of Wrath have a $s1% chance to cast again at $s2% effectiveness."
class spell_pal_herald_strikes : public SpellScript
{
    static constexpr uint32 SPELL_SUN_SEAR = 431413;
    static constexpr uint32 SPELL_SUN_SEAR_DAMAGE = 431414;
    static constexpr uint32 SPELL_SECOND_SUNRISE = 431474;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUN_SEAR, SPELL_SUN_SEAR_DAMAGE }) && ValidateSpellEffect({ { SPELL_SECOND_SUNRISE, EFFECT_1 } });
    }

    void HandleDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (SecondSunriseData const* echo = std::any_cast<SecondSunriseData>(&GetSpell()->m_customArg))
            ApplyPct(pctMod, echo->Pct);
    }

    void HandleHit() const
    {
        Unit* target = GetHitUnit();
        if (target && target != GetCaster() && target->IsAlive() && IsHitCrit() && GetCaster()->HasAura(SPELL_SUN_SEAR))
            GetCaster()->CastSpell(target, SPELL_SUN_SEAR_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* chance = caster->GetAuraEffect(SPELL_SECOND_SUNRISE, EFFECT_0);
        AuraEffect const* pct = caster->GetAuraEffect(SPELL_SECOND_SUNRISE, EFFECT_1);
        if (!chance || !pct || std::any_cast<SecondSunriseData>(&GetSpell()->m_customArg) || !roll_chance(chance->GetAmount()))
            return;
        Unit* target = GetExplTargetUnit() ? GetExplTargetUnit() : caster;
        caster->CastSpell(target, GetSpellInfo()->Id, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell())
            .SetCustomArg(SecondSunriseData{ .Pct = float(pct->GetAmount()) }));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_pal_herald_strikes::HandleDamage);
        AfterHit += SpellHitFn(spell_pal_herald_strikes::HandleHit);
        AfterCast += SpellCastFn(spell_pal_herald_strikes::HandleAfterCast);
    }
};

// 1266308 - Divine Resonance: "Your next $w1 Judgments casts again at $w2% effectiveness." Its spell_proc row spends a stack for each
// Judgment or Hammer of Wrath the paladin casts himself.
class spell_pal_divine_resonance_judgments : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == PaladinDivineResonance::JUDGMENT || spellInfo->Id == PaladinDivineResonance::HAMMER_OF_WRATH)
            && eventInfo.GetProcSpell() && eventInfo.GetProcSpell()->m_targets.GetUnitTarget();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* paladin = GetTarget();
        // The repeat carries Second Sunrise's mark, so that it is not repeated once more
        SecondSunriseData const repeat{ .Pct = float(aurEff->GetAmount()) };
        paladin->m_Events.AddEventAtOffset([paladin, enemyGuid = eventInfo.GetProcSpell()->m_targets.GetUnitTarget()->GetGUID(),
            spellId = eventInfo.GetSpellInfo()->Id, repeat]()
        {
            if (Unit* enemy = ObjectAccessor::GetUnit(*paladin, enemyGuid); enemy && enemy->IsAlive() && paladin->IsAlive())
                paladin->CastSpell(enemy, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(repeat));
        }, PaladinDivineResonance::REPEAT_DELAY);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_divine_resonance_judgments::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_divine_resonance_judgments::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 446663 - Burn to Ash
// "When Truth's Wake critically strikes, its duration is extended by $s1 sec." The spell_proc row procs it on Truth's Wake 403695's critical ticks.
class spell_pal_burn_to_ash : public AuraScript
{
    static constexpr uint32 SPELL_TRUTHS_WAKE = 403695;

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_TRUTHS_WAKE;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* target = eventInfo.GetActionTarget();
        if (Aura* burn = target ? target->GetAura(SPELL_TRUTHS_WAKE, GetTarget()->GetGUID()) : nullptr; burn && burn->GetDuration() > 0)
            PaladinHeraldOfTheSun::ExtendAura(burn, aurEff->GetAmountAsInt() * IN_MILLISECONDS);
    }

    static void HandlePlaceholder(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) { }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_burn_to_ash::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_burn_to_ash::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_burn_to_ash::HandlePlaceholder, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 24275 - Hammer of Wrath
// Walk Into Light 1263782 (Herald of the Sun, Retribution): "During Avenging Wrath, Hammer of Wrath casts Blade of Justice at
// $s3% effectiveness." The talent is a dummy aura: a Hammer of Wrath cast during the wings casts Blade of Justice at its target,
// once per the talent's proc recovery (1 s; SimulationCraft walk_into_light_icd). The triggered Blade of Justice uses no charge.
class spell_pal_walk_into_light_hammer : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ PaladinHeraldOfTheSun::WALK_INTO_LIGHT, PaladinHeraldOfTheSun::BLADE_OF_JUSTICE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(PaladinHeraldOfTheSun::WALK_INTO_LIGHT);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target || !target->IsAlive() || !PaladinHeraldOfTheSun::HasWings(caster))
            return;
        SpellInfo const* talent = sSpellMgr->AssertSpellInfo(PaladinHeraldOfTheSun::WALK_INTO_LIGHT, GetCastDifficulty());
        if (caster->GetSpellHistory()->HasCooldown(talent->Id))
            return;
        caster->GetSpellHistory()->AddCooldown(talent->Id, 0, Milliseconds(std::max<uint32>(talent->ProcCooldown, 1000)));
        caster->CastSpell(target, PaladinHeraldOfTheSun::BLADE_OF_JUSTICE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        TC_LOG_DEBUG("spells.paladin", "Walk Into Light 1263782: {} Hammer of Wrath during wings -> Blade of Justice at {}", caster->GetName(),
            target->GetName());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_walk_into_light_hammer::HandleAfterCast);
    }
};

// 31884 - Avenging Wrath, 231895 - Crusade
// Walk Into Light 1263782: "You have a $s1% chance to gain Blessing of An'she and generate $s2 Holy Power after casting Avenging
// Wrath." (SimulationCraft avenging_wrath_t::execute)
class spell_pal_walk_into_light_wings : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { PaladinHeraldOfTheSun::WALK_INTO_LIGHT, EFFECT_1 } })
            && ValidateSpellInfo({ PaladinHeraldOfTheSun::BLESSING_OF_ANSHE_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(PaladinHeraldOfTheSun::WALK_INTO_LIGHT);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* chance = caster->GetAuraEffect(PaladinHeraldOfTheSun::WALK_INTO_LIGHT, EFFECT_0);
        AuraEffect const* holyPower = caster->GetAuraEffect(PaladinHeraldOfTheSun::WALK_INTO_LIGHT, EFFECT_1);
        if (!chance || !holyPower || !roll_chance(chance->GetAmount()))
            return;
        caster->EnergizeBySpell(caster, sSpellMgr->AssertSpellInfo(PaladinHeraldOfTheSun::WALK_INTO_LIGHT, GetCastDifficulty()),
            holyPower->GetAmountAsInt(), POWER_HOLY_POWER);
        caster->CastSpell(caster, PaladinHeraldOfTheSun::BLESSING_OF_ANSHE_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        TC_LOG_DEBUG("spells.paladin", "Walk Into Light 1263782: {} wings {} -> {} Holy Power and Blessing of An'she", caster->GetName(),
            GetSpellInfo()->Id, holyPower->GetAmountAsInt());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_walk_into_light_wings::HandleAfterCast);
    }
};

// 445200 - Blessing of An'she (Herald of the Sun): Retribution: "Your damage and healing over time effects have a chance to
// increase the damage of your next Judgment by $445206s1%." Effect 0 is Holy's Holy Shock modifier; the periodic proc (the
// client data's procs per minute) applies 445206 to a Retribution paladin.
class spell_pal_blessing_of_anshe : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ PaladinHeraldOfTheSun::BLESSING_OF_ANSHE_BUFF });
    }

    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        Player const* player = GetTarget()->ToPlayer();
        return player && player->GetPrimarySpecialization() == ChrSpecialization::PaladinRetribution;
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/) const
    {
        Unit* paladin = GetTarget();
        paladin->CastSpell(paladin, PaladinHeraldOfTheSun::BLESSING_OF_ANSHE_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK
        });
        TC_LOG_DEBUG("spells.paladin", "Blessing of An'she 445200: {} periodic proc -> 445206", paladin->GetName());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_blessing_of_anshe::CheckProc);
        OnProc += AuraProcFn(spell_pal_blessing_of_anshe::HandleProc);
    }
};

enum PaladinCleanseSpells
{
    SPELL_PALADIN_IMPROVED_CLEANSE = 393024
};

// 4987 - Cleanse: its Poison and Disease dispel effects carry no points; Improved Cleanse (393024, a dummy aura) gives them the
// cure's full dispel count
class spell_pal_cleanse : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_IMPROVED_CLEANSE });
    }

    void CompleteDispel(SpellEffIndex /*effIndex*/)
    {
        if (GetEffectValue() <= 0.0 && GetCaster()->HasAura(SPELL_PALADIN_IMPROVED_CLEANSE))
            SetEffectValue(100.0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_cleanse::CompleteDispel, EFFECT_ALL, SPELL_EFFECT_DISPEL);
    }
};

// Holy (Lightsmith) effects whose client data holds only values: the text of each talent names the trigger.
namespace HolyLightsmith
{
    constexpr uint32 SPELL_BLESSING_OF_THE_FORGE         = 433011;
    constexpr uint32 SPELL_BLESSING_OF_THE_FORGE_SUMMON  = 434132;
    constexpr uint32 SPELL_BLESSING_OF_THE_FORGE_ACTIVE  = 434255;
    constexpr uint32 SPELL_FORGES_RECKONING              = 447258;
    constexpr uint32 SPELL_SACRED_WORD                   = 447246;
    constexpr uint32 SPELL_RADIANT_AURA                  = 447250;
    constexpr uint32 SPELL_HAMMER_AND_ANVIL              = 433718;
    constexpr uint32 SPELL_HAMMER_AND_ANVIL_DAMAGE       = 433717;
    constexpr uint32 SPELL_HAMMER_AND_ANVIL_HEAL         = 433722;
    constexpr uint32 SPELL_RESOUNDING_STRIKE             = 1271553;
    constexpr uint32 SPELL_MASTERWORK                    = 1271387;
    constexpr uint32 SPELL_MASTERWORK_BULWARK            = 1271383;
    constexpr uint32 SPELL_MASTERWORK_WEAPON             = 1271436;
    constexpr uint32 SPELL_LESSER_WEAPON_DAMAGE          = 1239282;
    constexpr uint32 SPELL_LESSER_WEAPON_HEAL            = 1239276;
    constexpr uint32 SPELL_REFLECTION_OF_RADIANCE        = 1271466;
    constexpr uint32 SPELL_AWAKENING_READY               = 414193;
    constexpr uint32 SPELL_LAYING_DOWN_ARMS              = 432866;
    constexpr uint32 SPELL_LAY_ON_HANDS                  = 633;
    constexpr uint32 SPELL_INFUSION_OF_LIGHT             = 54149;
    constexpr uint32 SPELL_HAND_OF_DIVINITY              = 1242008;
    constexpr uint32 SPELL_HAND_OF_DIVINITY_BUFF         = 414273;
    constexpr uint32 SPELL_EMPYREAN_LEGACY_HOLY          = 1241358;
    constexpr uint32 SPELL_EMPYREAN_LEGACY_READY         = 387178;
    constexpr uint32 SPELL_LIGHT_OF_DAWN                 = 85222;
    constexpr uint32 SPELL_WORD_OF_GLORY                 = 85673;
    constexpr uint32 SPELL_AFTERIMAGE                    = 385414;
    constexpr uint32 SPELL_AFTERIMAGE_COUNT              = 400745;
    constexpr uint32 SPELL_EXTRICATION                   = 461278;
    constexpr uint32 SPELL_VENGEFUL_WRATH                = 1241958;
    constexpr uint32 SPELL_GLISTENING_RADIANCE           = 1241805;
    constexpr uint32 SPELL_GLISTENING_RADIANCE_ABSORB    = 1241866;
    constexpr uint32 SPELL_LIGHTS_PROTECTION             = 461243;
    constexpr uint32 SPELL_SAVED_BY_THE_LIGHT            = 157047;
    constexpr uint32 SPELL_SAVED_BY_THE_LIGHT_ABSORB     = 157128;
    constexpr uint32 SPELL_SHARED_RESOLVE                = 432821;
    constexpr uint32 SPELL_DEVOTION_AURA                 = 465;
    constexpr uint32 SPELL_CLEANSE                       = 4987;
    constexpr uint32 SPELL_REBUKE                        = 96231;
    constexpr uint32 SPELL_UNBOUND_FREEDOM               = 305394;
    constexpr uint32 SPELL_BLESSING_OF_FREEDOM           = 1044;
    /// The charges of a Lesser Weapon; not in the client data, from the logged stack changes.
    constexpr int32 LESSER_WEAPON_CHARGES                = 5;

    CastSpellExtraArgs Triggered() { return CastSpellExtraArgs(TRIGGERED_FULL_MASK); }

    double MissingHealth(Unit const* unit) { return HolyPaladinRules::MissingHealth(unit->GetHealthPct()); }

    /// Reflection of Radiance 1271466 readies Awakening: \a chance percent for a strike of the Sacred Weapon, effect 0 percent for a hit a Holy
    /// Bulwark absorbs.
    void ReflectionOfRadiance(Unit* paladin, Optional<double> chance = {})
    {
        AuraEffect const* reflection = paladin->GetAuraEffect(SPELL_REFLECTION_OF_RADIANCE, EFFECT_0);
        if (reflection && paladin->HasAura(Paladin1169::SPELL_HOLY_PALADIN_PASSIVE) && roll_chance(float(chance.value_or(reflection->GetAmount()))))
            paladin->CastSpell(paladin, SPELL_AWAKENING_READY, Triggered());
    }

    /// Masterwork 1271387: a Holy Armament readies effect 0 Lesser Armaments of its kind (\a readied).
    void ReadyMasterwork(Unit* paladin, uint32 readied)
    {
        if (AuraEffect const* masterwork = paladin->GetAuraEffect(SPELL_MASTERWORK, EFFECT_0))
            paladin->CastSpell(paladin, readied, Triggered().AddSpellMod(SPELLVALUE_AURA_STACK, masterwork->GetAmountAsInt()));
    }

    /// The shockwave around \a center: Holy heals injured allies, the other specializations strike the enemies there.
    void HammerAndAnvil(Unit* paladin, Unit* center)
    {
        if (!paladin->HasAura(SPELL_HAMMER_AND_ANVIL))
            return;
        paladin->CastSpell(center, paladin->HasAura(Paladin1169::SPELL_HOLY_PALADIN_PASSIVE) ? SPELL_HAMMER_AND_ANVIL_HEAL : SPELL_HAMMER_AND_ANVIL_DAMAGE, Triggered());
    }
}

// 31884 - Avenging Wrath: Blessing of the Forge 433011 summons a Sacred Weapon, whose echoes 434255 (no duration of its own) end with it, and arms the paladin and an
// ally with one, a Holy Armament that readies Masterwork like a cast one; Hand of Divinity 1242008 readies effect 0 instant Holy Lights.
class spell_pal_holy_avenging_wrath : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace HolyLightsmith;
        return ValidateSpellInfo({ SPELL_BLESSING_OF_THE_FORGE_SUMMON, SPELL_HAND_OF_DIVINITY_BUFF });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        using namespace HolyLightsmith;
        Unit* paladin = GetTarget();
        if (paladin->HasAura(SPELL_BLESSING_OF_THE_FORGE))
        {
            paladin->CastSpell(paladin, SPELL_BLESSING_OF_THE_FORGE_SUMMON, Triggered());
            paladin->CastSpell(paladin, Paladin1169::SPELL_SACRED_WEAPON_BUFF, Triggered());
            if (paladin->HasAura(Paladin1169::SPELL_SOLIDARITY))
                if (Unit* ally = Paladin1169::ArmamentAlly(paladin, Paladin1169::SPELL_SACRED_WEAPON_BUFF, false))
                    paladin->CastSpell(ally, Paladin1169::SPELL_SACRED_WEAPON_BUFF, Triggered());
            ReadyMasterwork(paladin, SPELL_MASTERWORK_WEAPON);
        }
        if (AuraEffect const* hand = paladin->GetAuraEffect(SPELL_HAND_OF_DIVINITY, EFFECT_0))
            paladin->CastSpell(paladin, SPELL_HAND_OF_DIVINITY_BUFF, Triggered().AddSpellMod(SPELLVALUE_AURA_STACK, hand->GetAmountAsInt()));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(HolyLightsmith::SPELL_BLESSING_OF_THE_FORGE_ACTIVE);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pal_holy_avenging_wrath::HandleApply, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_holy_avenging_wrath::HandleRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 415091 - Shield of the Righteous: the Sacred Weapon of Blessing of the Forge echoes it as Forge's Reckoning.
class spell_pal_forges_reckoning : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HolyLightsmith::SPELL_FORGES_RECKONING });
    }

    void HandleAfterCast()
    {
        Unit* paladin = GetCaster();
        if (!paladin->HasAura(HolyLightsmith::SPELL_BLESSING_OF_THE_FORGE_ACTIVE))
            return;
        Unit* target = GetExplTargetUnit() ? GetExplTargetUnit() : paladin->GetVictim();
        if (target && target->IsAlive())
            paladin->CastSpell(target, HolyLightsmith::SPELL_FORGES_RECKONING, HolyLightsmith::Triggered());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_forges_reckoning::HandleAfterCast);
    }
};

// 447258 - Forge's Reckoning, 447246 - Sacred Word, 447250 - Radiant Aura: the summoned Sacred Weapon strikes and heals harder than the paladin's own
// power gives. The factors are not in the client data: the strike's is from logged hits on up to five targets, the heals' from logged heals.
class spell_pal_forge_echo : public SpellScript
{
    static constexpr float STRIKE_FACTOR = 2.2f;
    static constexpr float HEAL_FACTOR = 2.45f;

    void CalcStrike(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32& /*amount*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= STRIKE_FACTOR;
    }

    void CalcHeal(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32& /*amount*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= HEAL_FACTOR;
    }

    void Register() override
    {
        if (m_scriptSpellId == HolyLightsmith::SPELL_FORGES_RECKONING)
            CalcDamage += SpellCalcDamageFn(spell_pal_forge_echo::CalcStrike);
        else
            CalcHealing += SpellCalcHealingFn(spell_pal_forge_echo::CalcHeal);
    }
};

// 85673 - Word of Glory, 85222 - Light of Dawn: Extrication's critical chance, the echoes of Blessing of the Forge, Empyrean Legacy and Afterimage.
// A triggered echo carries its percent in the custom argument.
class spell_pal_holy_power_heals : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace HolyLightsmith;
        return ValidateSpellInfo({ SPELL_SACRED_WORD, SPELL_RADIANT_AURA, SPELL_LIGHT_OF_DAWN, SPELL_WORD_OF_GLORY, SPELL_AFTERIMAGE_COUNT })
            && ValidateSpellEffect({ { SPELL_EMPYREAN_LEGACY_HOLY, EFFECT_1 }, { SPELL_AFTERIMAGE, EFFECT_2 } });
    }

    bool IsWordOfGlory() const { return GetSpellInfo()->Id == HolyLightsmith::SPELL_WORD_OF_GLORY; }
    int32 const* EchoPct() const { return std::any_cast<int32>(&GetSpell()->m_customArg); }

    void CalcCrit(Unit const* victim, float& chance)
    {
        if (AuraEffect const* extrication = GetCaster()->GetAuraEffect(HolyLightsmith::SPELL_EXTRICATION, EFFECT_0))
            chance += float(extrication->GetAmount() * HolyLightsmith::MissingHealth(victim));
    }

    void CalcEcho(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (int32 const* pct = EchoPct())
            ApplyPct(pctMod, *pct);
    }

    void HandleHit()
    {
        using namespace HolyLightsmith;
        Unit* paladin = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || _echoed || !paladin->HasAura(SPELL_BLESSING_OF_THE_FORGE_ACTIVE))
            return;
        _echoed = true;
        paladin->CastSpell(target, IsWordOfGlory() ? SPELL_SACRED_WORD : SPELL_RADIANT_AURA, Triggered());
    }

    void HandleAfterCast()
    {
        using namespace HolyLightsmith;
        if (!IsWordOfGlory() || EchoPct())
            return;
        Unit* paladin = GetCaster();
        Unit* target = GetExplTargetUnit() ? GetExplTargetUnit() : paladin;

        if (paladin->HasAura(SPELL_EMPYREAN_LEGACY_HOLY))
            if (Aura* ready = paladin->GetAura(SPELL_EMPYREAN_LEGACY_READY))
            {
                ready->ModStackAmount(-1);
                int32 const pct = sSpellMgr->AssertSpellInfo(SPELL_EMPYREAN_LEGACY_HOLY, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValueAsInt(paladin);
                paladin->CastSpell(paladin, SPELL_LIGHT_OF_DAWN, Triggered().SetCustomArg(pct));
            }

        AuraEffect const* afterimage = paladin->GetAuraEffect(SPELL_AFTERIMAGE, EFFECT_0);
        AuraEffect const* spent = paladin->GetAuraEffect(SPELL_AFTERIMAGE, EFFECT_2);
        Aura* count = paladin->GetAura(SPELL_AFTERIMAGE_COUNT);
        if (!afterimage || !spent || !count || count->GetStackAmount() < spent->GetAmountAsInt())
            return;
        std::vector<Unit*> allies = Paladin1169::PartyAllies(paladin, 40.0f, true);
        std::erase(allies, target);
        if (Unit* ally = Paladin1169::LowestHealth(allies))
        {
            count->ModStackAmount(-spent->GetAmountAsInt());
            paladin->CastSpell(ally, SPELL_WORD_OF_GLORY, Triggered().SetCustomArg(afterimage->GetAmountAsInt()));
        }
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_pal_holy_power_heals::CalcCrit);
        CalcHealing += SpellCalcHealingFn(spell_pal_holy_power_heals::CalcEcho);
        AfterHit += SpellHitFn(spell_pal_holy_power_heals::HandleHit);
        AfterCast += SpellCastFn(spell_pal_holy_power_heals::HandleAfterCast);
    }

    bool _echoed = false;
};

// 385414 - Afterimage: counts the Holy Power each cast spends in the stacks of 400745.
class spell_pal_afterimage : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HolyLightsmith::SPELL_AFTERIMAGE_COUNT });
    }

    static int32 Spent(ProcEventInfo const& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        return spell ? spell->GetPowerTypeCostAmount(POWER_HOLY_POWER).value_or(0) : 0;
    }

    bool CheckProc(ProcEventInfo& eventInfo) { return Spent(eventInfo) > 0; }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        GetTarget()->CastSpell(GetTarget(), HolyLightsmith::SPELL_AFTERIMAGE_COUNT, HolyLightsmith::Triggered().AddSpellMod(SPELLVALUE_AURA_STACK, Spent(eventInfo)));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_afterimage::CheckProc);
        OnProc += AuraProcFn(spell_pal_afterimage::HandleProc);
    }
};

// 433718 - Hammer and Anvil, 1241358 - Empyrean Legacy: a critical strike of Judgment, or of the Hammer of Wrath that replaces it, triggers them.
class spell_pal_judgment_crit_talents : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace HolyLightsmith;
        return ValidateSpellInfo({ SPELL_HAMMER_AND_ANVIL_HEAL, SPELL_HAMMER_AND_ANVIL_DAMAGE, SPELL_EMPYREAN_LEGACY_READY });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        static constexpr std::array<uint32, 7> Judgments = { 20271, 275773, 275779, 24275, 1241413, 1279408, 406957 };
        return eventInfo.GetSpellInfo() && eventInfo.GetActionTarget() && std::ranges::find(Judgments, eventInfo.GetSpellInfo()->Id) != Judgments.end();
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        if (GetId() == HolyLightsmith::SPELL_HAMMER_AND_ANVIL)
            HolyLightsmith::HammerAndAnvil(GetTarget(), eventInfo.GetActionTarget());
        else
            GetTarget()->CastSpell(GetTarget(), HolyLightsmith::SPELL_EMPYREAN_LEGACY_READY, HolyLightsmith::Triggered());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_judgment_crit_talents::CheckProc);
        OnProc += AuraProcFn(spell_pal_judgment_crit_talents::HandleProc);
    }
};

// 433722 - Hammer and Anvil (heal): up to effect 2 of the talent injured allies.
class spell_pal_hammer_and_anvil_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        AuraEffect const* count = GetCaster()->GetAuraEffect(HolyLightsmith::SPELL_HAMMER_AND_ANVIL, EFFECT_2);
        Trinity::SelectRandomInjuredTargets(targets, count ? count->GetAmountAsInt() : 5, true, GetCaster());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_hammer_and_anvil_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 432496 - Holy Bulwark, 432502 - Sacred Weapon: each that lands sounds Hammer and Anvil (Resounding Strike 1271553); one that fades from the paladin,
// or is replaced on it by the same kind, takes effect 0 of Laying Down Arms 432866 off Lay on Hands and grants Infusion of Light. Effect 0 raises the wielder's own Devotion Aura, which would
// reach its whole party; Shared Resolve 432821 raises it on the wielder only, through effect 2 (a damage taken modifier, SpellMgr::LoadSpellInfoCorrections).
class spell_pal_armament_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HolyLightsmith::SPELL_INFUSION_OF_LIGHT, HolyLightsmith::SPELL_LAY_ON_HANDS })
            && ValidateSpellEffect({ { HolyLightsmith::SPELL_DEVOTION_AURA, EFFECT_0 } });
    }

    void CalcAuraModifier(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) { amount = 0.0; }

    void CalcSharedResolve(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        Unit* paladin = GetCaster();
        AuraEffect const* devotion = paladin && paladin->HasAura(HolyLightsmith::SPELL_SHARED_RESOLVE)
            ? GetUnitOwner()->GetAuraEffect(HolyLightsmith::SPELL_DEVOTION_AURA, EFFECT_0, paladin->GetGUID()) : nullptr;
        amount = devotion ? HolyPaladinRules::SharedResolvePct(devotion->GetAmount(), GetSpellInfo()->GetEffect(EFFECT_0).CalcValue(paladin)) : 0.0;
        if (devotion)
            TC_LOG_DEBUG("spells.paladin", "Shared Resolve 432821: {} takes {:.2f} percent damage more under {}", GetUnitOwner()->GetName(), amount, GetId());
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes mode)
    {
        Unit* paladin = GetCaster();
        if (paladin && paladin->HasAura(HolyLightsmith::SPELL_RESOUNDING_STRIKE) && paladin->HasAura(Paladin1169::SPELL_HOLY_PALADIN_PASSIVE))
            HolyLightsmith::HammerAndAnvil(paladin, GetTarget());
        // an armament that replaces the same one counts as faded
        if (mode & AURA_EFFECT_HANDLE_REAPPLY)
            LayDownArms();
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            LayDownArms();
    }

    void LayDownArms() const
    {
        Unit* paladin = GetTarget();
        AuraEffect const* layingDown = GetCasterGUID() == paladin->GetGUID() ? paladin->GetAuraEffect(HolyLightsmith::SPELL_LAYING_DOWN_ARMS, EFFECT_0) : nullptr;
        if (!layingDown)
            return;
        paladin->GetSpellHistory()->ModifyCooldown(HolyLightsmith::SPELL_LAY_ON_HANDS, -Milliseconds(layingDown->GetAmountAsInt()));
        if (paladin->HasAura(Paladin1169::SPELL_HOLY_PALADIN_PASSIVE))
            paladin->CastSpell(paladin, HolyLightsmith::SPELL_INFUSION_OF_LIGHT, HolyLightsmith::Triggered());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_armament_buff::CalcAuraModifier, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_armament_buff::CalcSharedResolve, EFFECT_2, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN);
        AfterEffectApply += AuraEffectApplyFn(spell_pal_armament_buff::HandleApply, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_armament_buff::HandleRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 432496 - Holy Bulwark: an absorb of effect 1, in tenths of a percent of maximum health, and effect 3 more with each of its ticks. What the
// bearer still holds of the absorb grows by that, to effect 4 percent of its maximum health.
class spell_pal_holy_bulwark_absorb : public AuraScript
{
    static constexpr uint32 SPELL_ABSORB = 432607;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_ABSORB }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_4 }, { SPELL_ABSORB, EFFECT_0 } });
    }

    void Shield(SpellEffIndex effect)
    {
        Unit* target = GetTarget();
        Unit* paladin = GetCaster();
        if (!paladin)
            return;
        double const maxHealth = double(target->GetMaxHealth());
        double const tenths = GetSpellInfo()->GetEffect(effect).CalcValue(paladin);
        if (AuraEffect* const standing = target->GetAuraEffect(SPELL_ABSORB, EFFECT_0, paladin->GetGUID()); standing && standing->GetAmount() > 0)
        {
            standing->ChangeAmount(HolyPaladinRules::BulwarkGrown(standing->GetAmount(), maxHealth, tenths, GetSpellInfo()->GetEffect(EFFECT_4).CalcValue(paladin)));
            standing->GetBase()->RefreshDuration();
            return;
        }
        paladin->CastSpell(target, SPELL_ABSORB, HolyLightsmith::Triggered().AddSpellMod(SPELLVALUE_BASE_POINT0, HolyPaladinRules::BulwarkShield(maxHealth, tenths)));
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) { Shield(EFFECT_1); }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
        Shield(EFFECT_3);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pal_holy_bulwark_absorb::HandleApply, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_holy_bulwark_absorb::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 432607 - Holy Bulwark (absorb): Reflection of Radiance on each hit it absorbs.
class spell_pal_holy_bulwark_shield : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HolyLightsmith::SPELL_AWAKENING_READY });
    }

    void HandleAfterAbsorb(AuraEffect const* /*aurEff*/, DamageInfo& /*dmgInfo*/, uint32& /*absorbAmount*/)
    {
        if (Unit* paladin = GetCaster())
            HolyLightsmith::ReflectionOfRadiance(paladin);
    }

    void Register() override
    {
        AfterEffectAbsorb += AuraEffectAbsorbFn(spell_pal_holy_bulwark_shield::HandleAfterAbsorb, EFFECT_0);
    }
};

// 432502 - Sacred Weapon: the wielder's spells and abilities have a chance (the client data's procs per minute) to deal 432616 around an enemy or
// 441590 around an ally, from the paladin.
class spell_pal_sacred_weapon : public AuraScript
{
    static constexpr uint32 SPELL_DAMAGE = 432616;
    static constexpr uint32 SPELL_HEAL = 441590;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DAMAGE, SPELL_HEAL });
    }

    // The chance counts from the moment the weapon is wielded: a fresh one brings no strike with the wielder's first ability.
    bool Load() override
    {
        GetAura()->SetLastProcAttemptTime(GameTime::Now());
        GetAura()->SetLastProcSuccessTime(GameTime::Now());
        return true;
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id != SPELL_DAMAGE && spellInfo->Id != SPELL_HEAL && eventInfo.GetActionTarget() && eventInfo.GetActionTarget()->IsAlive();
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* target = eventInfo.GetActionTarget();
        if (Unit* paladin = GetCaster())
            paladin->CastSpell(target, paladin->IsValidAttackTarget(target) ? SPELL_DAMAGE : SPELL_HEAL, HolyLightsmith::Triggered());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_sacred_weapon::CheckProc);
        OnProc += AuraProcFn(spell_pal_sacred_weapon::HandleProc);
    }
};

// 432459 - Holy Bulwark, 432472 - Sacred Weapon: Masterwork 1271387 readies effect 0 Lesser Armaments of the same kind.
class spell_pal_masterwork : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HolyLightsmith::SPELL_MASTERWORK_BULWARK, HolyLightsmith::SPELL_MASTERWORK_WEAPON });
    }

    void HandleAfterCast()
    {
        using namespace HolyLightsmith;
        ReadyMasterwork(GetCaster(), GetSpellInfo()->Id == Paladin1169::SPELL_HOLY_BULWARK ? SPELL_MASTERWORK_BULWARK : SPELL_MASTERWORK_WEAPON);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_masterwork::HandleAfterCast);
    }
};

// 1271383, 1271436 - Masterwork: Holy Shock or Crusader Strike (Blessed Hammer, Hammer of the Righteous) spends a stack on a Lesser Armament.
class spell_pal_masterwork_ready : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        // Holy Shock 20473 raises no proc of its own; its hit 25912 and heal 25914 do
        static constexpr std::array<uint32, 5> Strikes = { 25912, 25914, 35395, 204019, 53595 };
        return eventInfo.GetSpellInfo() && std::ranges::find(Strikes, eventInfo.GetSpellInfo()->Id) != Strikes.end();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        Unit* paladin = GetTarget();
        paladin->CastSpell(paladin, aurEff->GetSpellEffectInfo().TriggerSpell, HolyLightsmith::Triggered());
        ModStackAmount(-1);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_masterwork_ready::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_masterwork_ready::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 1239002 - Lesser Bulwark, 1239091 - Lesser Weapon: one nearby ally.
class spell_pal_lesser_armament : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* paladin = GetCaster();
        targets.remove_if([&](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            return !unit || !unit->IsPlayer() || unit == paladin || !unit->IsInRaidWith(paladin) || unit->HasAura(GetSpellInfo()->Id, paladin->GetGUID());
        });
        Trinity::Containers::RandomResize(targets, 1);
        if (targets.empty())
            targets.push_back(paladin);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_lesser_armament::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 1239091 - Lesser Weapon: the wielder's spells and abilities spend a charge each on damage or healing dealt by the paladin.
class spell_pal_lesser_weapon : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HolyLightsmith::SPELL_LESSER_WEAPON_DAMAGE, HolyLightsmith::SPELL_LESSER_WEAPON_HEAL });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        SetStackAmount(HolyLightsmith::LESSER_WEAPON_CHARGES);
    }

    bool CheckProc(ProcEventInfo& eventInfo) { return eventInfo.GetActionTarget() && eventInfo.GetActionTarget()->IsAlive(); }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* target = eventInfo.GetActionTarget();
        if (Unit* paladin = GetCaster())
            paladin->CastSpell(target, paladin->IsValidAttackTarget(target) ? HolyLightsmith::SPELL_LESSER_WEAPON_DAMAGE : HolyLightsmith::SPELL_LESSER_WEAPON_HEAL,
                HolyLightsmith::Triggered());
        ModStackAmount(-1);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pal_lesser_weapon::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        DoCheckProc += AuraCheckProcFn(spell_pal_lesser_weapon::CheckProc);
        OnProc += AuraProcFn(spell_pal_lesser_weapon::HandleProc);
    }
};

// 432616, 441590 - Sacred Weapon (damage, heal): the damage half as much again and the heal twice as much on a single target (SimulationCraft), and Reflection of Radiance,
// rolled once for the strike and not for each target.
class spell_pal_sacred_weapon_strike : public SpellScript
{
    static constexpr uint32 SPELL_DAMAGE = 432616;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HolyLightsmith::SPELL_AWAKENING_READY });
    }

    void CalcSingleTarget(SpellEffectInfo const& effectInfo, Unit const* /*victim*/, int32& /*amount*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (GetUnitTargetCountForEffect(effectInfo.EffectIndex) == 1)
            AddPct(pctMod, effectInfo.IsEffect(SPELL_EFFECT_HEAL) ? 100 : 50);
    }

    void HandleOnCast()
    {
        HolyLightsmith::ReflectionOfRadiance(GetCaster(), HolyPaladinRules::REFLECTION_STRIKE_CHANCE);
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_DAMAGE)
            CalcDamage += SpellCalcDamageFn(spell_pal_sacred_weapon_strike::CalcSingleTarget);
        else
            CalcHealing += SpellCalcHealingFn(spell_pal_sacred_weapon_strike::CalcSingleTarget);
        OnCast += SpellCastFn(spell_pal_sacred_weapon_strike::HandleOnCast);
    }
};

// 414193 - Awakening: spent by the Judgment it empowers.
class spell_pal_awakening_ready : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetProcSpell() && eventInfo.GetProcSpell()->m_appliedMods.contains(GetAura());
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/) { ModStackAmount(-1); }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_awakening_ready::CheckProc);
        OnProc += AuraProcFn(spell_pal_awakening_ready::HandleProc);
    }
};

// 432964 - Divine Inspiration: an armament for a nearby ally (ArmamentAlly), the two kinds in turn, by the time since the last attempt: a chance on
// each hit would grant one for every target of an area strike.
class spell_pal_divine_inspiration : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        TimePoint const now = GameTime::Now();
        double const sinceSec = duration_cast<FloatSeconds>(now - _lastAttempt).count();
        _lastAttempt = now;
        return roll_chance(float(HolyPaladinRules::TimedProcChance(GetTarget()->HasAura(Paladin1169::SPELL_HOLY_PALADIN_PASSIVE)
            ? HolyPaladinRules::DIVINE_INSPIRATION_HOLY : HolyPaladinRules::DIVINE_INSPIRATION_PROTECTION, sinceSec)));
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        Unit* paladin = GetTarget();
        uint32 const buff = _bulwarkNext ? Paladin1169::SPELL_HOLY_BULWARK_BUFF : Paladin1169::SPELL_SACRED_WEAPON_BUFF;
        _bulwarkNext = !_bulwarkNext;
        Unit* ally = Paladin1169::ArmamentAlly(paladin, buff, false);
        paladin->CastSpell(ally ? ally : paladin, buff, HolyLightsmith::Triggered());
        if (ally)
            Paladin1169::ShareArmament(paladin, ally, buff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_divine_inspiration::CheckProc);
        OnProc += AuraProcFn(spell_pal_divine_inspiration::HandleProc);
    }

    TimePoint _lastAttempt = GameTime::Now();
    bool _bulwarkNext = roll_chance(50.0f);
};

// 53563 - Beacon of Light, 156910 - Beacon of Faith, 1244893 - Beacon of the Savior: the damage reduction belongs to Light's Protection 461243; the last
// effect's period feeds Glistening Radiance 1241805, an absorb of its effect 0 percent of maximum health while the ally is at full health, up to its
// effect 1 percent. No talent in the client data names the periodic heal, and a logged paladin's beacons never tick it. On the same period Beacon of
// the Savior leaves a bearer at full health for the ally with the lowest.
class spell_pal_holy_beacon_talents : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HolyLightsmith::SPELL_GLISTENING_RADIANCE_ABSORB });
    }

    void CalcReduction(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        Unit* paladin = GetCaster();
        AuraEffect const* protection = paladin ? paladin->GetAuraEffect(HolyLightsmith::SPELL_LIGHTS_PROTECTION, EFFECT_0) : nullptr;
        amount = protection ? -protection->GetAmount() : 0.0;
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* ally = GetTarget();
        Unit* paladin = GetCaster();
        AuraEffect const* glistening = paladin && ally->IsFullHealth() ? paladin->GetAuraEffect(HolyLightsmith::SPELL_GLISTENING_RADIANCE, EFFECT_0) : nullptr;
        if (glistening)
            paladin->CastSpell(ally, HolyLightsmith::SPELL_GLISTENING_RADIANCE_ABSORB,
                HolyLightsmith::Triggered().AddSpellMod(SPELLVALUE_BASE_POINT0, CalculatePct(double(ally->GetMaxHealth()), glistening->GetAmount())));

        if (GetId() != Paladin1169::SPELL_BEACON_OF_THE_SAVIOR || !paladin || !paladin->IsInCombat())
            return;
        Unit* lowest = Paladin1169::LowestHealth(Paladin1169::PartyAllies(paladin, 30.0f, true));
        if (lowest && lowest != ally && HolyPaladinRules::SaviorLeaves(ally->GetHealthPct(), lowest->GetHealthPct()))
            Paladin1169::MoveSavior(paladin, ally, lowest);
    }

    void PreventHeal(AuraEffect const* /*aurEff*/) { PreventDefaultAction(); }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_holy_beacon_talents::CalcReduction, EFFECT_ALL, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_holy_beacon_talents::HandlePeriodic, EFFECT_ALL, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_holy_beacon_talents::PreventHeal, EFFECT_ALL, SPELL_AURA_PERIODIC_HEAL);
    }
};

// 53563 - Beacon of Light, 156910 - Beacon of Faith, 1244893 - Beacon of the Savior: their client data procs on damage taken, once a second; with Saved by
// the Light 157047 the paladin shields the bearer with 157128.
class spell_pal_saved_by_the_light : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HolyLightsmith::SPELL_SAVED_BY_THE_LIGHT_ABSORB });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Unit const* paladin = GetCaster();
        return paladin && paladin->HasAura(HolyLightsmith::SPELL_SAVED_BY_THE_LIGHT) && GetTarget()->IsAlive()
            && eventInfo.GetDamageInfo() && eventInfo.GetDamageInfo()->GetDamage();
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetCaster()->CastSpell(GetTarget(), HolyLightsmith::SPELL_SAVED_BY_THE_LIGHT_ABSORB, HolyLightsmith::Triggered());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_saved_by_the_light::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_saved_by_the_light::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 157128 - Saved by the Light: up to effect 0 of the talent, in percent, more absorb by the ally's missing health.
class spell_pal_saved_by_the_light_absorb : public AuraScript
{
    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        Unit* paladin = GetCaster();
        if (AuraEffect const* talent = paladin ? paladin->GetAuraEffect(HolyLightsmith::SPELL_SAVED_BY_THE_LIGHT, EFFECT_0) : nullptr)
            amount = HolyPaladinRules::SavedByTheLight(amount, GetUnitOwner()->GetHealthPct(), talent->GetAmount());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_saved_by_the_light_absorb::CalcAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 1277443 - Armory of Light: with a shield an effect 1 percent chance to block a spell for effect 2 percent of its damage, without one an effect 3
// percent chance to parry a melee attack for effect 4 percent, both of the hit before other absorbs. Periodic damage is never blocked.
class spell_pal_armory_of_light : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_4 } });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        // no budget of its own: the handler names each hit's part
        amount = -1.0;
        canBeRecalculated = false;
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = 0;
        Player const* paladin = GetTarget()->ToPlayer();
        if (!paladin)
            return;
        Item const* offHand = paladin->GetUseableItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
        bool const shield = offHand && offHand->GetTemplate()->GetInventoryType() == INVTYPE_SHIELD;
        if (dmgInfo.GetDamageType() != (shield ? SPELL_DIRECT_DAMAGE : DIRECT_DAMAGE))
            return;
        AuraEffect const* chance = GetEffect(shield ? EFFECT_1 : EFFECT_3);
        AuraEffect const* part = GetEffect(shield ? EFFECT_2 : EFFECT_4);
        if (chance && part && roll_chance(float(chance->GetAmount())))
            absorbAmount = uint32(CalculatePct(double(dmgInfo.GetDamage() + dmgInfo.GetAbsorb()), part->GetAmount()));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_armory_of_light::CalcAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pal_armory_of_light::HandleAbsorb, EFFECT_0);
    }
};

// 469886 - Authoritative Rebuke: a dispel with Cleanse takes effect 2, an interrupt with Rebuke effect 0 milliseconds off that spell's cooldown,
// effect 1 percent more while the paladin wields an armament.
class spell_pal_authoritative_rebuke : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ HolyLightsmith::SPELL_CLEANSE, HolyLightsmith::SPELL_REBUKE }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == HolyLightsmith::SPELL_CLEANSE || spellInfo->Id == HolyLightsmith::SPELL_REBUKE);
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* paladin = GetTarget();
        uint32 const spellId = eventInfo.GetSpellInfo()->Id;
        double reduction = GetEffect(spellId == HolyLightsmith::SPELL_CLEANSE ? EFFECT_2 : EFFECT_0)->GetAmount();
        bool const wields = paladin->HasAura(Paladin1169::SPELL_HOLY_BULWARK_BUFF) || paladin->HasAura(Paladin1169::SPELL_SACRED_WEAPON_BUFF);
        if (wields)
            AddPct(reduction, GetEffect(EFFECT_1)->GetAmount());
        paladin->GetSpellHistory()->ModifyCooldown(spellId, -Milliseconds(int64(reduction)));
        TC_LOG_DEBUG("spells.paladin", "Authoritative Rebuke 469886: {} takes {:.0f} ms off {}{}", paladin->GetName(), reduction, spellId, wields ? ", wielding" : "");
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_authoritative_rebuke::CheckProc);
        OnProc += AuraProcFn(spell_pal_authoritative_rebuke::HandleProc);
    }
};

// 1241866 - Glistening Radiance: what is left of the last one adds up to effect 1 of the talent, in percent of maximum health.
class spell_pal_glistening_radiance_absorb : public AuraScript
{
    void CapAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        // the client data does not mark the effect as one whose points add up
        amount += std::max<SpellEffectValue>(aurEff->GetAmount(), 0);
        Unit* paladin = GetCaster();
        if (AuraEffect const* cap = paladin ? paladin->GetAuraEffect(HolyLightsmith::SPELL_GLISTENING_RADIANCE, EFFECT_1) : nullptr)
            amount = HolyPaladinRules::GlisteningAbsorb(amount, double(GetUnitOwner()->GetMaxHealth()), cap->GetAmount());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_glistening_radiance_absorb::CapAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 1277651 - Rising Sunlight: up to effect 1 percent more healing by the average health of the allies with Beacon of Light.
class spell_pal_rising_sunlight : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* paladin = GetTarget();
        double sum = 0.0;
        uint32 count = 0;
        for (Unit* ally : Paladin1169::PartyAllies(paladin, 100.0f, true))
            if (HasBeaconOf(ally, paladin))
            {
                sum += ally->GetHealthPct();
                ++count;
            }
        int32 const bonus = int32(std::lround(HolyPaladinRules::RisingSunlightPct(aurEff->GetAmount(), sum, count)));
        for (SpellEffIndex index : { EFFECT_0, EFFECT_2 })
            if (AuraEffect* healing = GetEffect(index); healing && healing->GetAmountAsInt() != bonus)
                healing->ChangeAmount(bonus);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_rising_sunlight::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1241945 - Blessing of Dusk: up to effect 0 percent less damage taken by missing health.
class spell_pal_blessing_of_dusk : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        int32 const reduction = -int32(std::lround(aurEff->GetAmount() * HolyLightsmith::MissingHealth(GetTarget())));
        if (AuraEffect* taken = GetEffect(EFFECT_1); taken && taken->GetAmountAsInt() != reduction)
            taken->ChangeAmount(reduction);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_blessing_of_dusk::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1241413, 24275, 1279408 - Hammer of Wrath: Vengeful Wrath 1241958 adds up to its effect 0 percent damage by the target's missing health.
class spell_pal_vengeful_wrath : public SpellScript
{
    void CalcMissingHealth(SpellEffectInfo const& /*effectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* vengeful = GetCaster()->GetAuraEffect(HolyLightsmith::SPELL_VENGEFUL_WRATH, EFFECT_0))
            AddPct(pctMod, vengeful->GetAmount() * HolyLightsmith::MissingHealth(victim));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_pal_vengeful_wrath::CalcMissingHealth);
    }
};

// 1044 - Blessing of Freedom: with Unbound Freedom 305394 the paladin receives it as well when it goes to another.
class spell_pal_unbound_freedom : public SpellScript
{
    void HandleAfterCast()
    {
        Unit* paladin = GetCaster();
        if (GetExplTargetUnit() && GetExplTargetUnit() != paladin && paladin->HasAura(HolyLightsmith::SPELL_UNBOUND_FREEDOM))
            paladin->CastSpell(paladin, HolyLightsmith::SPELL_BLESSING_OF_FREEDOM, HolyLightsmith::Triggered());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_unbound_freedom::HandleAfterCast);
    }
};

void AddSC_paladin_spell_scripts()
{
    RegisterSpellScript(spell_pal_cleanse);
    RegisterSpellScript(spell_pal_endless_gleam);
    RegisterSpellScript(spell_pal_dawnlight_damage);
    RegisterSpellScript(spell_pal_dawnlight_radiance);
    RegisterSpellScript(spell_pal_dawnlight_area);
    RegisterSpellScript(spell_pal_suns_avatar_damage);
    RegisterSpellScript(spell_pal_herald_strikes);
    RegisterSpellScript(spell_pal_burn_to_ash);
    RegisterSpellScript(spell_pal_divine_resonance_judgments);
    RegisterSpellScript(spell_pal_walk_into_light_hammer);
    RegisterSpellScript(spell_pal_walk_into_light_wings);
    RegisterSpellScript(spell_pal_blessing_of_anshe);
    RegisterSpellScript(spell_pal_a_just_reward);
    RegisterSpellScript(spell_pal_a_just_reward_heal);
    RegisterSpellScript(spell_pal_tirions_devotion);
    RegisterSpellScript(spell_pal_faiths_armor);
    RegisterSpellScript(spell_pal_divine_toll);
    RegisterSpellScript(spell_pal_ardent_defender);
    RegisterSpellScript(spell_pal_art_of_war);
    RegisterSpellScript(spell_pal_blade_of_justice_art_of_war);
    RegisterSpellScript(spell_pal_light_within_wave);
    RegisterSpellScript(spell_pal_highlords_judgment);
    RegisterSpellScript(spell_pal_hammerfall);
    RegisterAreaTriggerAI(areatrigger_pal_ashen_hallow);
    RegisterAreaTriggerAI(areatrigger_pal_blessed_hammer);
    RegisterSpellScript(spell_pal_blessed_hammer);
    RegisterSpellScript(spell_pal_awakening);
    RegisterSpellScript(spell_pal_blade_of_vengeance);
    RegisterSpellScript(spell_pal_blade_of_vengeance_aoe_target_selector);
    RegisterSpellScript(spell_pal_blessing_of_protection);
    RegisterSpellScript(spell_pal_blinding_light);
    RegisterSpellScript(spell_pal_crusader_might);
    RegisterSpellScript(spell_pal_crusading_strikes);
    RegisterSpellScript(spell_pal_crusading_strikes_marker);
    RegisterSpellScript(spell_pal_consecration);
    RegisterAreaTriggerAI(areatrigger_pal_consecration);
    RegisterSpellScript(spell_pal_divine_auxiliary);
    RegisterSpellScript(spell_pal_divine_purpose);
    RegisterSpellScript(spell_pal_divine_purpose_buff);
    RegisterSpellScript(spell_pal_retribution_12_1_class_set_2pc);
    RegisterSpellScript(spell_pal_retribution_12_1_class_set_4pc);
    RegisterSpellScript(spell_pal_holy_12_1_class_set_4pc);
    RegisterSpellScript(spell_pal_divine_arbiter_12_1);
    RegisterSpellScript(spell_pal_divine_shield);
    RegisterSpellScript(spell_pal_divine_steed);
    RegisterSpellScript(spell_pal_divine_storm);
    RegisterSpellScript(spell_pal_tempest_of_the_lightbringer_wave);
    RegisterSpellScript(spell_pal_empyrean_legacy);
    RegisterSpellScript(spell_pal_empyrean_legacy_buff);
    RegisterSpellAndAuraScriptPair(spell_pal_eternal_flame, spell_pal_eternal_flame_aura);
    RegisterSpellScript(spell_pal_word_of_glory);
    RegisterSpellScript(spell_pal_guided_prayer);
    RegisterSpellAndAuraScriptPair(spell_pal_execution_sentence, spell_pal_execution_sentence_aura);
    RegisterSpellScript(spell_pal_execution_sentence_gather);
    RegisterSpellScript(spell_pal_expurgation);
    RegisterSpellScript(spell_pal_eye_for_an_eye);
    RegisterSpellScript(spell_pal_final_verdict);
    RegisterSpellScript(spell_pal_fist_of_justice);
    RegisterSpellScript(spell_pal_glyph_of_holy_light);
    RegisterSpellScript(spell_pal_light_of_dawn);
    RegisterSpellScript(spell_pal_golden_path);
    RegisterSpellScript(spell_pal_golden_path_target_selector);
    RegisterSpellScript(spell_pal_grand_crusader);
    RegisterSpellScript(spell_pal_grand_crusader_cast);
    RegisterSpellScript(spell_pal_grand_crusader_buff);
    RegisterSpellScript(spell_pal_hammer_of_the_righteous);
    RegisterSpellScript(spell_pal_hammer_of_wrath_wings);
    RegisterSpellScript(spell_pal_avenging_wrath_seek_deliverance);
    RegisterSpellScript(spell_pal_avenging_wrath_crusade_haste);
    RegisterSpellScript(spell_pal_crusade_haste);
    RegisterSpellScript(spell_pal_hammer_of_wrath_override);
    RegisterSpellScript(spell_pal_hammer_of_wrath);
    RegisterSpellScript(spell_pal_hand_of_sacrifice);
    RegisterSpellScript(spell_pal_infusion_of_light);
    RegisterSpellScript(spell_pal_divine_revelations);
    RegisterSpellScript(spell_pal_moment_of_glory);
    RegisterSpellScript(spell_pal_judgment);
    RegisterSpellScript(spell_pal_greater_judgment_ret);
    RegisterSpellScript(spell_pal_blessed_champion_area);
    RegisterSpellScript(spell_pal_blessed_champion_strike);
    RegisterSpellScript(spell_pal_consecrated_blade);
    RegisterSpellScript(spell_pal_divine_protection_shield_of_vengeance);
    RegisterSpellScript(spell_pal_seething_flames);
    RegisterSpellScript(spell_pal_judgment_debuff);
    RegisterSpellScript(spell_pal_avenging_wrath_light_within);
    RegisterSpellScript(spell_pal_judgment_of_justice);
    RegisterSpellScript(spell_pal_righteous_judgment);
    RegisterSpellScript(spell_pal_justicars_vengeance);
    RegisterSpellScript(spell_pal_holy_prism);
    RegisterSpellScript(spell_pal_holy_prism_selector);
    RegisterSpellScript(spell_pal_holy_ritual);
    RegisterSpellScript(spell_pal_holy_shock);
    RegisterSpellScript(spell_pal_holy_shock_damage_visual);
    RegisterSpellScript(spell_pal_holy_shock_heal_visual);
    RegisterSpellScript(spell_pal_item_healing_discount);
    RegisterSpellScript(spell_pal_item_t6_trinket);
    RegisterSpellScript(spell_pal_lay_on_hands);
    RegisterSpellScript(spell_pal_light_s_beacon);
    RegisterSpellScript(spell_pal_hammer_of_light);
    RegisterSpellScript(spell_pal_hammer_of_light_cleave);
    RegisterSpellScript(spell_pal_sacrosanct_crusade);
    RegisterSpellScript(spell_pal_sacrosanct_crusade_overheal);
    RegisterSpellScript(spell_pal_shake_the_heavens);
    RegisterSpellScript(spell_pal_shake_the_heavens_periodic);
    RegisterSpellScript(spell_pal_lights_guidance);
    RegisterSpellScript(spell_pal_higher_calling);
    RegisterSpellScript(spell_pal_lights_deliverance);
    RegisterSpellScript(spell_pal_light_hammer_init_summon);
    RegisterSpellScript(spell_pal_light_hammer_periodic);
    RegisterSpellScript(spell_pal_mastery_lightbringer);
    RegisterSpellScript(spell_pal_righteous_protector);
    RegisterSpellScript(spell_pal_righteous_verdict);
    RegisterSpellScript(spell_pal_sanctification);
    RegisterSpellScript(spell_pal_glory_of_the_vanguard);
    RegisterSpellScript(spell_pal_avengers_shield_glory);
    RegisterSpellScript(spell_pal_glory_of_the_vanguard_bolt);
    RegisterSpellScript(spell_pal_glory_of_the_vanguard_blaze);
    RegisterSpellScript(spell_pal_sanctification_buff);
    RegisterSpellScript(spell_pal_selfless_healer);
    RegisterSpellScript(spell_pal_sentinel);
    RegisterSpellScript(spell_pal_shield_of_the_righteous);
    RegisterSpellScript(spell_pal_holy_shield_of_the_righteous);
    RegisterSpellScript(spell_pal_shield_of_vengeance);
    RegisterSpellScript(spell_pal_steed_of_liberty);
    RegisterSpellScript(spell_pal_lead_the_charge);
    RegisterSpellScript(spell_pal_templar_s_verdict);
    RegisterSpellScript(spell_pal_t3_6p_bonus);
    RegisterSpellScript(spell_pal_t8_2p_bonus);
    RegisterSpellScript(spell_pal_light_of_the_titans);
    RegisterSpellScript(spell_pal_light_of_the_titans_hot);
    RegisterSpellScript(spell_pal_shining_light);
    RegisterSpellScript(spell_pal_solace);
    RegisterSpellScript(spell_pal_bulwark_of_order);
    RegisterSpellScript(spell_pal_blessed_word);
    RegisterSpellScript(spell_pal_avengers_shield_talents);
    RegisterSpellScript(spell_pal_seal_of_reprisal);
    RegisterSpellScript(spell_pal_t30_2p_protection_bonus);
    RegisterSpellScript(spell_pal_t30_2p_protection_bonus_heal);
    RegisterSpellScript(spell_pal_wake_of_ashes);
    RegisterSpellScript(spell_pal_dawnlight_charges);
    RegisterSpellScript(spell_pal_zeal);
    RegisterSpellScript(spell_pal_holy_armaments_talent);
    RegisterSpellScript(spell_pal_holy_bulwark_cast);
    RegisterSpellScript(spell_pal_sacred_weapon_cast);
    RegisterSpellScript(spell_pal_beacon_of_the_savior);
    RegisterSpellScript(spell_pal_beacon_of_the_savior_absorb);
    RegisterSpellScript(spell_pal_holy_light_heals);
    RegisterSpellScript(spell_pal_selfless_healer_holy);
    RegisterSpellScript(spell_pal_tower_of_radiance);
    RegisterSpellScript(spell_pal_greater_judgment);
    RegisterSpellScript(spell_pal_greater_judgment_shield);
    RegisterSpellScript(spell_pal_divine_guidance);
    RegisterSpellScript(spell_pal_divine_guidance_consecration);
    RegisterSpellScript(spell_pal_divine_guidance_heal);
    RegisterSpellScript(spell_pal_punishment);
    RegisterSpellScript(spell_pal_group_heal_cap);
    RegisterSpellScriptWithArgs(spell_pal_proc_from_spells, "spell_pal_templar_strikes_proc", std::vector<uint32>{});
    RegisterSpellScriptWithArgs(spell_pal_proc_from_spells, "spell_pal_judge_jury_and_executioner_proc", std::vector<uint32>{ 343527 });
    RegisterSpellScriptWithArgs(spell_pal_proc_from_spells, "spell_pal_born_in_sunlight_proc", std::vector<uint32>{ 31884, 454351, 231895 });
    RegisterSpellScriptWithArgs(spell_pal_proc_from_spells, "spell_pal_dawnlight_proc", std::vector<uint32>{ 114165, 148039 });
    RegisterSpellScript(spell_pal_rush_of_light);
    RegisterSpellScript(spell_pal_will_of_the_dawn);
    RegisterSpellScript(spell_pal_templar_slash);
    RegisterSpellScript(spell_pal_holy_avenging_wrath);
    RegisterSpellScript(spell_pal_forges_reckoning);
    RegisterSpellScript(spell_pal_forge_echo);
    RegisterSpellScript(spell_pal_holy_power_heals);
    RegisterSpellScript(spell_pal_afterimage);
    RegisterSpellScript(spell_pal_judgment_crit_talents);
    RegisterSpellScript(spell_pal_hammer_and_anvil_heal);
    RegisterSpellScript(spell_pal_armament_buff);
    RegisterSpellScript(spell_pal_holy_bulwark_absorb);
    RegisterSpellScript(spell_pal_holy_bulwark_shield);
    RegisterSpellScript(spell_pal_sacred_weapon);
    RegisterSpellScript(spell_pal_masterwork);
    RegisterSpellScript(spell_pal_masterwork_ready);
    RegisterSpellScript(spell_pal_lesser_armament);
    RegisterSpellScript(spell_pal_lesser_weapon);
    RegisterSpellScript(spell_pal_sacred_weapon_strike);
    RegisterSpellScript(spell_pal_awakening_ready);
    RegisterSpellScript(spell_pal_divine_inspiration);
    RegisterSpellScript(spell_pal_holy_beacon_talents);
    RegisterSpellScript(spell_pal_saved_by_the_light);
    RegisterSpellScript(spell_pal_saved_by_the_light_absorb);
    RegisterSpellScript(spell_pal_armory_of_light);
    RegisterSpellScript(spell_pal_authoritative_rebuke);
    RegisterSpellScript(spell_pal_glistening_radiance_absorb);
    RegisterSpellScript(spell_pal_rising_sunlight);
    RegisterSpellScript(spell_pal_blessing_of_dusk);
    RegisterSpellScript(spell_pal_vengeful_wrath);
    RegisterSpellScript(spell_pal_unbound_freedom);
}
