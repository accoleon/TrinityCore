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

#include "Unit.h"
#include "DB2Stores.h"
#include "Item.h"
#include "Log.h"
#include "Player.h"
#include "Pet.h"
#include "GameTables.h"
#include "GameTime.h"
#include "GuardianStatRules.h"
#include "ObjectMgr.h"
#include "SharedDefines.h"
#include "SpellAuras.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "World.h"
#include <G3D/g3dmath.h>
#include <algorithm>
#include <iterator>
#include <numeric>

inline bool _ModifyUInt32(bool apply, uint32& baseValue, int32& amount)
{
    // If amount is negative, change sign and value of apply.
    if (amount < 0)
    {
        apply = !apply;
        amount = -amount;
    }
    if (apply)
        baseValue += amount;
    else
    {
        // Make sure we do not get uint32 overflow.
        if (amount > int32(baseValue))
            amount = baseValue;
        baseValue -= amount;
    }
    return apply;
}

/*#######################################
########                         ########
########    UNIT STAT SYSTEM     ########
########                         ########
#######################################*/

void Unit::UpdateAllResistances()
{
    for (uint8 i = SPELL_SCHOOL_NORMAL; i < MAX_SPELL_SCHOOL; ++i)
        UpdateResistances(i);
}

void Unit::UpdateDamagePhysical(WeaponAttackType attType)
{
    float minDamage = 0.0f;
    float maxDamage = 0.0f;

    CalculateMinMaxDamage(attType, false, true, minDamage, maxDamage);

    switch (attType)
    {
        case BASE_ATTACK:
        default:
            SetUpdateFieldStatValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::MinDamage), minDamage);
            SetUpdateFieldStatValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::MaxDamage), maxDamage);
            break;
        case OFF_ATTACK:
            SetUpdateFieldStatValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::MinOffHandDamage), minDamage);
            SetUpdateFieldStatValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::MaxOffHandDamage), maxDamage);
            break;
        case RANGED_ATTACK:
            SetUpdateFieldStatValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::MinRangedDamage), minDamage);
            SetUpdateFieldStatValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::MaxRangedDamage), maxDamage);
            break;
    }
}

int32 Unit::GetCreatePowerValue(Powers power) const
{
    if (power == POWER_MANA)
        return GetCreateMana();

    if (PowerTypeEntry const* powerType = sDB2Manager.GetPowerTypeEntry(power))
        return powerType->MaxBasePower;

    return 0;
}

/*#######################################
########                         ########
########   PLAYERS STAT SYSTEM   ########
########                         ########
#######################################*/

bool Player::UpdateStats(Stats stat)
{
    // value = (base_value * base_pct) * total_pct + total_value * total_pct
    float value  = GetTotalStatValue(stat);

    SetStat(stat, int32(value));
    UpdateStatBuffMod(stat);

    if (stat == STAT_STAMINA || stat == STAT_INTELLECT || stat == STAT_STRENGTH)
    {
        Pet* pet = GetPet();
        if (pet)
            pet->UpdateStats(stat);
    }

    switch (stat)
    {
        case STAT_AGILITY:
            UpdateAllCritPercentages();
            UpdateDodgePercentage();
            break;
        case STAT_STRENGTH:
            UpdateParryPercentage(); // parry per Strength (Paladin, Warrior, Death Knight)
            break;
        case STAT_STAMINA:
            UpdateMaxHealth();
            break;
        case STAT_INTELLECT:
            UpdateSpellCritChance();
            break;
        default:
            break;
    }

    if (stat == STAT_STRENGTH)
        UpdateAttackPowerAndDamage(false);
    else if (stat == STAT_AGILITY)
    {
        UpdateAttackPowerAndDamage(false);
        UpdateAttackPowerAndDamage(true);
    }

    UpdateArmor();
    UpdateSpellDamageAndHealingBonus();
    UpdatePowerRegen(POWER_MANA);
    return true;
}

void Player::ApplySpellPowerBonus(int32 amount, bool apply)
{
    if (HasAuraType(SPELL_AURA_OVERRIDE_SPELL_POWER_BY_AP_PCT))
        return;

    apply = _ModifyUInt32(apply, m_baseSpellPower, amount);

    // For speed just update for client
    ApplyModUpdateFieldValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::ModHealingDonePos), amount, apply);
    for (int i = SPELL_SCHOOL_HOLY; i < MAX_SPELL_SCHOOL; ++i)
        ApplyModDamageDonePos(SpellSchools(i), amount, apply);

    if (HasAuraType(SPELL_AURA_OVERRIDE_ATTACK_POWER_BY_SP_PCT))
    {
        UpdateAttackPowerAndDamage();
        UpdateAttackPowerAndDamage(true);
    }
}

void Player::UpdateSpellDamageAndHealingBonus()
{
    // Magic damage modifiers implemented in Unit::SpellDamageBonusDone
    // This information for client side use only
    // Get healing bonus for all schools
    SetUpdateFieldStatValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::ModHealingDonePos), SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_ALL));
    // Get damage bonus for all schools
    Unit::AuraEffectList const& modDamageAuras = GetAuraEffectsByType(SPELL_AURA_MOD_DAMAGE_DONE);
    for (uint16 i = SPELL_SCHOOL_HOLY; i < MAX_SPELL_SCHOOL; ++i)
    {
        SetUpdateFieldValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::ModDamageDoneNeg, i),
            std::accumulate(modDamageAuras.begin(), modDamageAuras.end(), 0, [i](SpellEffectValue negativeMod, AuraEffect const* aurEff)
        {
            if (aurEff->GetAmount() < 0 && aurEff->GetMiscValue() & (1 << i))
                negativeMod += aurEff->GetAmount();
            return negativeMod;
        }));
        SetUpdateFieldStatValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::ModDamageDonePos, i),
            SpellBaseDamageBonusDone(SpellSchoolMask(1 << i)) - m_activePlayerData->ModDamageDoneNeg[i]);
    }

    if (HasAuraType(SPELL_AURA_OVERRIDE_ATTACK_POWER_BY_SP_PCT))
    {
        UpdateAttackPowerAndDamage();
        UpdateAttackPowerAndDamage(true);
    }
}

bool Player::UpdateAllStats()
{
    for (uint8 i = STAT_STRENGTH; i < MAX_STATS; ++i)
    {
        float value = GetTotalStatValue(Stats(i));
        SetStat(Stats(i), int32(value));
        UpdateStatBuffMod(Stats(i));
    }

    UpdateArmor();
    // calls UpdateAttackPowerAndDamage() in UpdateArmor for SPELL_AURA_MOD_ATTACK_POWER_OF_ARMOR
    UpdateAttackPowerAndDamage(true);
    UpdateMaxHealth();

    for (Powers power : GetPowerTypes())
        UpdateMaxPower(power);

    UpdateAllRatings();
    UpdateAllCritPercentages();
    UpdateSpellCritChance();
    UpdateBlockPercentage();
    UpdateParryPercentage();
    UpdateDodgePercentage();
    UpdateSpellDamageAndHealingBonus();
    UpdatePowerRegen(POWER_MANA);
    UpdatePowerRegen(POWER_RAGE);
    UpdatePowerRegen(POWER_ENERGY);
    UpdatePowerRegen(POWER_RUNIC_POWER);
    UpdateExpertise(BASE_ATTACK);
    UpdateExpertise(OFF_ATTACK);
    RecalculateRating(CR_ARMOR_PENETRATION);
    UpdateAllResistances();

    return true;
}

void Player::ApplySpellPenetrationBonus(int32 amount, bool apply)
{
    ApplyModTargetResistance(-amount, apply);
    m_spellPenetrationItemMod += apply ? amount : -amount;
}

void Player::UpdateResistances(uint32 school)
{
    if (school > SPELL_SCHOOL_NORMAL)
    {
        Unit::UpdateResistances(school);

        Pet* pet = GetPet();
        if (pet)
            pet->UpdateResistances(school);
    }
    else
        UpdateArmor();
}

void Player::UpdateArmor()
{
    UnitMods unitMod = UNIT_MOD_ARMOR;

    float value = GetFlatModifierValue(unitMod, BASE_VALUE);    // base armor
    value *= GetPctModifierValue(unitMod, BASE_PCT);            // armor percent

    // SPELL_AURA_MOD_ARMOR_PCT_FROM_STAT counts as base armor
    GetTotalAuraModifier(SPELL_AURA_MOD_ARMOR_PCT_FROM_STAT, [this, &value](AuraEffect const* aurEff) {
        int32 miscValue = aurEff->GetMiscValue();
        Stats stat = (miscValue != -2) ? Stats(miscValue) : GetPrimaryStat();
        value += CalculatePct(float(GetStat(stat)), aurEff->GetAmount());
        return true;
    });

    float baseValue = value;

    value += GetFlatModifierValue(unitMod, TOTAL_VALUE);        // bonus armor from auras and items
    value *= GetPctModifierValue(unitMod, TOTAL_PCT);
    value *= GetTotalAuraMultiplier(SPELL_AURA_MOD_BONUS_ARMOR_PCT);

    SetArmor(int32(value), int32(value - baseValue));

    Pet* pet = GetPet();
    if (pet)
        pet->UpdateArmor();

    UpdateAttackPowerAndDamage();                           // armor dependent auras update for SPELL_AURA_MOD_ATTACK_POWER_OF_ARMOR
}

float Player::GetHealthBonusFromStamina() const
{
    // Taken from PaperDollFrame.lua - 6.0.3.19085
    float ratio = 10.0f;
    if (PlayerExpectedStatEntry const* playerExpectedStat = DB2Manager::GetPlayerExpectedStat(Classes(GetClass()), GetLevel()))
        ratio = playerExpectedStat->HPPerStamina;

    float stamina = GetStat(STAT_STAMINA);

    return stamina * ratio;
}

Stats Player::GetPrimaryStat() const
{
    uint8 primaryStatPriority = [&]() -> uint8
    {
        if (ChrSpecializationEntry const* specialization = GetPrimarySpecializationEntry())
            return specialization->PrimaryStatPriority;

        return sChrClassesStore.AssertEntry(GetClass())->PrimaryStatPriority;
    }();

    if (primaryStatPriority >= 4)
        return STAT_STRENGTH;

    if (primaryStatPriority >= 2)
        return STAT_AGILITY;

    return STAT_INTELLECT;
}

void Player::UpdateMaxHealth()
{
    UnitMods unitMod = UNIT_MOD_HEALTH;

    float value = GetFlatModifierValue(unitMod, BASE_VALUE) + GetCreateHealth();
    value *= GetPctModifierValue(unitMod, BASE_PCT);
    value += GetFlatModifierValue(unitMod, TOTAL_VALUE) + GetHealthBonusFromStamina();
    value *= GetPctModifierValue(unitMod, TOTAL_PCT);

    SetMaxHealth((uint32)value);

    if (Pet* pet = GetPet())
        if (pet->IsHunterPet())
            pet->UpdateMaxHealth();
}

uint32 Player::GetPowerIndex(Powers power) const
{
    return DB2Manager::GetPowerIndexByClass(power, GetClass());
}

ClassPowerTypes Player::GetPowerTypes() const
{
    return DB2Manager::GetPowerTypesByClass(GetClass());
}

void Player::UpdateMaxPower(Powers power)
{
    uint32 powerIndex = GetPowerIndex(power);
    if (powerIndex >= MAX_POWERS_PER_CLASS)
        return;

    UnitMods unitMod = UnitMods(UNIT_MOD_POWER_START + AsUnderlyingType(power));

    float value = GetFlatModifierValue(unitMod, BASE_VALUE) + GetCreatePowerValue(power);
    value *= GetPctModifierValue(unitMod, BASE_PCT);
    value += GetFlatModifierValue(unitMod, TOTAL_VALUE);
    value *= GetPctModifierValue(unitMod, TOTAL_PCT);

    SetMaxPower(power, (int32)std::lroundf(value));
}

void Player::UpdateAttackPowerAndDamage(bool ranged)
{
    float val2 = 0.0f;
    float level = float(GetLevel());

    ChrClassesEntry const* entry = sChrClassesStore.AssertEntry(GetClass());
    AttackPowerModIndex unitMod = ranged ? AttackPowerModIndex::Ranged : AttackPowerModIndex::Melee;

    if (!HasAuraType(SPELL_AURA_OVERRIDE_ATTACK_POWER_BY_SP_PCT))
    {
        if (!ranged)
        {
            float strengthValue = std::max(GetStat(STAT_STRENGTH) * entry->AttackPowerPerStrength, 0.0f);
            float agilityValue = std::max(GetStat(STAT_AGILITY) * entry->AttackPowerPerAgility, 0.0f);

            SpellShapeshiftFormEntry const* form = sSpellShapeshiftFormStore.LookupEntry(GetShapeshiftForm());
            // Directly taken from client, SHAPESHIFT_FLAG_AP_FROM_STRENGTH ?
            if (form && form->Flags & 0x20)
                agilityValue += std::max(GetStat(STAT_AGILITY) * entry->AttackPowerPerStrength, 0.0f);

            val2 = strengthValue + agilityValue;
        }
        else
            val2 = (level + std::max(GetStat(STAT_AGILITY), 0.0f)) * entry->RangedAttackPowerPerAgility;
    }
    else
    {
        int32 minSpellPower = m_activePlayerData->ModHealingDonePos;
        for (int i = SPELL_SCHOOL_HOLY; i < MAX_SPELL_SCHOOL; ++i)
            minSpellPower = std::min(minSpellPower, m_activePlayerData->ModDamageDonePos[i]);

        val2 = CalculatePct(float(minSpellPower), *m_activePlayerData->OverrideAPBySpellPowerPercent);
    }

    float baseAttackPower       = val2;
    float attackPowerModPos     = GetAttackPowerModifierValue(unitMod, AttackPowerModType::FlatPositive);
    float attackPowerModNeg     = GetAttackPowerModifierValue(unitMod, AttackPowerModType::FlatNegative);
    float attackPowerMultiplier = GetAttackPowerModifierValue(unitMod, AttackPowerModType::Pct) - 1.0f;

    if (ranged)
    {
        SetRangedAttackPower(int32(baseAttackPower));
        SetRangedAttackPowerModPos(int32(attackPowerModPos));
        SetRangedAttackPowerModNeg(int32(attackPowerModNeg));
        SetRangedAttackPowerMultiplier(attackPowerMultiplier);
    }
    else
    {
        SetAttackPower(int32(baseAttackPower));
        SetAttackPowerModPos(int32(attackPowerModPos));
        SetAttackPowerModNeg(int32(attackPowerModNeg));
        SetAttackPowerMultiplier(attackPowerMultiplier);
    }

    Pet* pet = GetPet();                                //update pet's AP
    Guardian* guardian = GetGuardianPet();
    //automatically update weapon damage after attack power modification
    if (ranged)
    {
        UpdateDamagePhysical(RANGED_ATTACK);
        if (pet && pet->IsHunterPet()) // At ranged attack change for hunter pet
            pet->UpdateAttackPowerAndDamage();
    }
    else
    {
        UpdateDamagePhysical(BASE_ATTACK);
        if (Item* offhand = GetWeaponForAttack(OFF_ATTACK, true))
            if (CanDualWield() || offhand->GetTemplate()->HasFlag(ITEM_FLAG3_ALWAYS_ALLOW_DUAL_WIELD))
                UpdateDamagePhysical(OFF_ATTACK);

        if (HasAuraType(SPELL_AURA_OVERRIDE_SPELL_POWER_BY_AP_PCT))
            UpdateSpellDamageAndHealingBonus();

        if (pet && pet->IsPetGhoul()) // At melee attack power change for DK pet
            pet->UpdateAttackPowerAndDamage();

        if (guardian && guardian->IsSpiritWolf()) // At melee attack power change for Shaman feral spirit
            guardian->UpdateAttackPowerAndDamage();
    }
}

void Player::CalculateMinMaxDamage(WeaponAttackType attType, bool normalized, bool addTotalPct, float& minDamage, float& maxDamage) const
{
    UnitMods unitMod;

    switch (attType)
    {
        case BASE_ATTACK:
        default:
            unitMod = UNIT_MOD_DAMAGE_MAINHAND;
            break;
        case OFF_ATTACK:
            unitMod = UNIT_MOD_DAMAGE_OFFHAND;
            break;
        case RANGED_ATTACK:
            unitMod = UNIT_MOD_DAMAGE_RANGED;
            break;
    }

    float attackPowerMod = std::max(GetAPMultiplier(attType, normalized), 0.25f);

    float baseValue  = GetFlatModifierValue(unitMod, BASE_VALUE) + GetTotalAttackPowerValue(attType, false) / 6.0f * attackPowerMod;
    float basePct    = GetPctModifierValue(unitMod, BASE_PCT);
    float totalValue = GetFlatModifierValue(unitMod, TOTAL_VALUE);
    float totalPct   = addTotalPct ? GetPctModifierValue(unitMod, TOTAL_PCT) : 1.0f;

    float weaponMinDamage = GetWeaponDamageRange(attType, MINDAMAGE);
    float weaponMaxDamage = GetWeaponDamageRange(attType, MAXDAMAGE);

    float versaDmgMod = 1.0f;

    AddPct(versaDmgMod, GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + float(GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY)));

    SpellShapeshiftFormEntry const* shapeshift = sSpellShapeshiftFormStore.LookupEntry(GetShapeshiftForm());
    if (shapeshift && shapeshift->CombatRoundTime)
    {
        // A form swings at its own round time with the weapon's damage per second: the weapon's damage range is per its
        // own delay. GetAPMultiplier returns the form's round time for a non-normalized attack, so it cannot stand for
        // the weapon's delay here.
        float weaponSpeed = attackPowerMod;
        if (Item const* weapon = GetWeaponForAttack(attType, false))
            if (uint32 const delay = weapon->GetTemplate()->GetDelay())
                weaponSpeed = delay / 1000.0f;
        weaponMinDamage = weaponMinDamage * shapeshift->CombatRoundTime / 1000.0f / weaponSpeed;
        weaponMaxDamage = weaponMaxDamage * shapeshift->CombatRoundTime / 1000.0f / weaponSpeed;
    }
    else if (!CanUseAttackType(attType)) // check if player not in form but still can't use (disarm case)
    {
        // cannot use ranged/off attack, set values to 0
        if (attType != BASE_ATTACK)
        {
            minDamage = 0;
            maxDamage = 0;
            return;
        }
        weaponMinDamage = BASE_MINDAMAGE;
        weaponMaxDamage = BASE_MAXDAMAGE;
    }

    minDamage = ((weaponMinDamage + baseValue) * basePct + totalValue) * totalPct * versaDmgMod;
    maxDamage = ((weaponMaxDamage + baseValue) * basePct + totalValue) * totalPct * versaDmgMod;
}

void Player::UpdateCritPercentage(WeaponAttackType attType)
{
    auto applyCritLimit = [](float value)
    {
        if (sWorld->getBoolConfig(CONFIG_STATS_LIMITS_ENABLE))
            value = value > sWorld->getFloatConfig(CONFIG_STATS_LIMITS_CRIT) ? sWorld->getFloatConfig(CONFIG_STATS_LIMITS_CRIT) : value;
        return value;
    };

    switch (attType)
    {
        case OFF_ATTACK:
            SetUpdateFieldStatValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::OffhandCritPercentage),
                applyCritLimit(GetBaseModValue(OFFHAND_CRIT_PERCENTAGE, FLAT_MOD) + GetBaseModValue(OFFHAND_CRIT_PERCENTAGE, PCT_MOD) + GetRatingBonusValue(CR_CRIT_MELEE)));
            break;
        case RANGED_ATTACK:
            SetUpdateFieldStatValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::RangedCritPercentage),
                applyCritLimit(GetBaseModValue(RANGED_CRIT_PERCENTAGE, FLAT_MOD) + GetBaseModValue(RANGED_CRIT_PERCENTAGE, PCT_MOD) + GetRatingBonusValue(CR_CRIT_RANGED)));
            break;
        case BASE_ATTACK:
        default:
            SetUpdateFieldStatValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::CritPercentage),
                applyCritLimit(GetBaseModValue(CRIT_PERCENTAGE, FLAT_MOD) + GetBaseModValue(CRIT_PERCENTAGE, PCT_MOD) + GetRatingBonusValue(CR_CRIT_MELEE)));
            break;
    }
}

void Player::UpdateAllCritPercentages()
{
    float value = GetMeleeCritFromAgility();

    SetBaseModPctValue(CRIT_PERCENTAGE, value);
    SetBaseModPctValue(OFFHAND_CRIT_PERCENTAGE, value);
    SetBaseModPctValue(RANGED_CRIT_PERCENTAGE, value);

    UpdateCritPercentage(BASE_ATTACK);
    UpdateCritPercentage(OFF_ATTACK);
    UpdateCritPercentage(RANGED_ATTACK);
}

void Player::UpdateMastery()
{
    if (!CanUseMastery())
    {
        SetUpdateFieldValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::Mastery), 0.0f);
        return;
    }

    float value = GetTotalAuraModifier(SPELL_AURA_MASTERY);
    value += GetRatingBonusValue(CR_MASTERY);
    SetUpdateFieldValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::Mastery), value);

    ChrSpecializationEntry const* chrSpec = GetPrimarySpecializationEntry();
    if (!chrSpec)
        return;

    for (auto const& [_, aura] : GetOwnedAuras())
        if (aura->GetCasterGUID() == GetGUID() && aura->GetSpellInfo()->HasAttribute(SPELL_ATTR8_MASTERY_AFFECTS_POINTS))
            for (AuraEffect* auraEff : aura->GetAuraEffects())
                if (G3D::fuzzyNe(auraEff->GetSpellEffectInfo().BonusCoefficient, 0.0f))
                    auraEff->RecalculateAmount(this);
}

void Player::UpdateVersatilityDamageDone()
{
    // No proof that CR_VERSATILITY_DAMAGE_DONE is allways = ActivePlayerData::Versatility
    SetUpdateFieldValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::Versatility), m_activePlayerData->CombatRatings[CR_VERSATILITY_DAMAGE_DONE]);

    if (GetClass() == CLASS_HUNTER)
        UpdateDamagePhysical(RANGED_ATTACK);
    else
        UpdateDamagePhysical(BASE_ATTACK);
}

float Player::GetLeechPct() const
{
    return std::max(0.0f, GetRatingBonusValue(CR_LIFESTEAL) + float(GetTotalAuraModifier(SPELL_AURA_MOD_LEECH)));
}

void Player::UpdateLeech()
{
    SetUpdateFieldValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::Lifesteal), GetLeechPct());
}

// Leech 143924: collects the leech percent of the damage, and of the healing on others, for the next pulse.
void Player::HandleLeech(uint32 amount)
{
    if (amount && IsAlive())
        m_leechPulse.Add(CalculatePct(double(amount), GetLeechPct()));
}

void Player::PulseLeech(uint32 diff)
{
    static constexpr uint32 SPELL_LEECH = 143924;
    if (!IsAlive())
        m_leechPulse.Clear();

    uint32 const heal = m_leechPulse.Update(diff, !IsFullHealth());
    if (!heal)
        return;

    SpellInfo const* leech = sSpellMgr->GetSpellInfo(SPELL_LEECH, DIFFICULTY_NONE);
    if (!leech)
        return;

    HealInfo healInfo(this, this, heal, leech, leech->GetSchoolMask());
    HealBySpell(healInfo);
}

void Player::UpdateHealingDonePercentMod()
{
    float value = 1.0f;

    AddPct(value, GetRatingBonusValue(CR_VERSATILITY_HEALING_DONE) + GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));

    for (AuraEffect const* auraEffect : GetAuraEffectsByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT))
        AddPct(value, auraEffect->GetAmount());

    for (uint32 i = 0; i < MAX_SPELL_SCHOOL; ++i)
        SetUpdateFieldStatValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::ModHealingDonePercent, i), value);
}

namespace
{
// Retail avoidance model (SimulationCraft engine/dbc/sc_extra_data.inc).
// Strength (parry classes) / Agility (dodge classes) per 1% avoidance, by level 1..120.
constexpr double AvoidPerStrAgiByLevel[120] =
{
   1/16.04048030,  1/16.04048174,  1/16.04047836,  1/16.04048090,  1/16.04048201, // 1-5
   1/16.04048397,  1/16.04048030,  1/16.04048564,  1/16.04048303,  1/16.04048154, // 6-10
   1/16.04048030,  1/16.04048240,  1/16.04048189,  1/16.04048090,  1/16.04048201, // 11-15
   1/16.04048058,  1/16.04048397,  1/16.65742567,  1/17.27436736,  1/17.89130905, // 16-20
   1/18.07618407,  1/18.26899392,  1/18.46995540,  1/18.67928401,  1/18.89720760, // 21-25
   1/19.12397442,  1/19.35983807,  1/19.60506246,  1/19.85992582,  1/20.12472721, // 26-30
   1/20.39976407,  1/20.68535814,  1/20.98185048,  1/21.28958016,  1/21.60892462, // 31-35
   1/21.94026619,  1/22.28399138,  1/22.64054366,  1/23.01033711,  1/23.39384147, // 36-40
   1/23.79153707,  1/24.20392645,  1/24.63152798,  1/25.07489315,  1/25.53459899, // 41-45
   1/26.01124137,  1/26.50545922,  1/27.01789453,  1/27.54925016,  1/28.10023039, // 46-50
   1/28.67160259,  1/29.26415205,  1/29.87869462,  1/30.51611224,  1/31.17729248, // 51-55
   1/31.86319076,  1/32.57480318,  1/33.31316572,  1/34.07936828,  1/34.87455424, // 56-60
   1/35.69991830,  1/36.55671789,  1/37.44626365,  1/38.36994416,  1/39.32918519, // 61-65
   1/40.32552472,  1/41.36055985,  1/42.43592403,  1/43.35844412,  1/43.48131646, // 66-70
   1/45.13340277,  1/45.55589989,  1/45.98235200,  1/46.41279652,  1/46.84725748, // 71-75
   1/47.28579037,  1/47.72843449,  1/48.17522843,  1/48.62620036,  1/49.08138040, // 76-80
   1/59.13534919,  1/67.37496172,  1/76.76264243,  1/87.45833414,  1/99.64429091, // 81-85
  1/113.52822569, 1/129.34663855, 1/147.36912101, 1/167.90275377, 1/191.29742347, // 86-90
  1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, // 91-95
  1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, // 96-100
  1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, // 101-105
  1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, // 106-110
  1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, // 111-115
  1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, 1/191.29742347, // 116-120
};

constexpr float AvoidanceBase = 3.0f;               // every class: 3% dodge, 3% parry (if it can parry), 3% block (if it can block)
constexpr double BlockVerticalStretch = 0.0067;     // __gt_BlockVerticalStretch, same for every class

// percent of avoidance per point of Strength/Agility at this level
double AvoidPerStatPoint(uint8 level)
{
    if (level < 1)
        level = 1;
    return AvoidPerStrAgiByLevel[std::min<uint32>(level, std::size(AvoidPerStrAgiByLevel)) - 1];
}

// __gt_VerticalStretch: Demon Hunter 0.02, everyone else 0.01
double AvoidanceVerticalStretch(uint8 playerClass)
{
    return playerClass == CLASS_DEMON_HUNTER ? 0.02 : 0.01;
}

// __gt_HorizontalShift: Druid 1/0.97, everyone else 1/0.94
double AvoidanceHorizontalShift(uint8 playerClass)
{
    return playerClass == CLASS_DRUID ? 1.0 / 0.97 : 1.0 / 0.94;
}

// diminished = x / (x * s + h), x in percent
float AvoidanceDiminishingReturns(float x, double verticalStretch, double horizontalShift)
{
    if (x == 0.0f)
        return 0.0f;
    return float(double(x) / (double(x) * verticalStretch + horizontalShift));
}

bool IsDodgePerAgilityClass(uint8 playerClass)
{
    switch (playerClass)
    {
        case CLASS_ROGUE: case CLASS_HUNTER: case CLASS_SHAMAN: case CLASS_MONK: case CLASS_DRUID: case CLASS_DEMON_HUNTER:
            return true;
        default:
            return false;
    }
}

bool IsParryPerStrengthClass(uint8 playerClass)
{
    switch (playerClass)
    {
        case CLASS_PALADIN: case CLASS_WARRIOR: case CLASS_DEATH_KNIGHT:
            return true;
        default:
            return false;
    }
}
}

void Player::UpdateBlockPercentage()
{
    // No block
    float value = 0.0f;
    float nondiminishing = 0.0f;
    float diminishing = 0.0f;
    if (CanBlock())
    {
        // Base value
        nondiminishing = AvoidanceBase;
        // SPELL_AURA_MOD_BLOCK_PERCENT: mastery-driven effects (Divine Bulwark, Critical Block) are diminished, the rest is not
        for (AuraEffect const* auraEff : GetAuraEffectsByType(SPELL_AURA_MOD_BLOCK_PERCENT))
        {
            if (auraEff->GetSpellInfo()->HasAttribute(SPELL_ATTR8_MASTERY_AFFECTS_POINTS) && G3D::fuzzyNe(auraEff->GetSpellEffectInfo().BonusCoefficient, 0.0f))
                diminishing += auraEff->GetAmount();
            else
                nondiminishing += auraEff->GetAmount();
        }
        // Increase from rating
        diminishing += GetRatingBonusValue(CR_BLOCK);

        value = nondiminishing + AvoidanceDiminishingReturns(diminishing, BlockVerticalStretch, AvoidanceHorizontalShift(GetClass()));

        if (sWorld->getBoolConfig(CONFIG_STATS_LIMITS_ENABLE))
             value = value > sWorld->getFloatConfig(CONFIG_STATS_LIMITS_BLOCK) ? sWorld->getFloatConfig(CONFIG_STATS_LIMITS_BLOCK) : value;
    }
    SetUpdateFieldStatValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::BlockPercentage), value);
    LogAvoidance("block", nondiminishing, diminishing, value);
}

void Player::LogAvoidance(char const* stat, float nonDiminishing, float diminishing, float result) const
{
    TC_LOG_DEBUG("entities.player.avoidance", "avoidance: {} class {} level {} {} nondr {:.4f} dr_in {:.4f} result {:.4f} str {:.0f}/{:.0f} agi {:.0f}/{:.0f}",
        GetName(), GetClass(), GetLevel(), stat, nonDiminishing, diminishing, result,
        GetCreateStat(STAT_STRENGTH), GetStat(STAT_STRENGTH), GetCreateStat(STAT_AGILITY), GetStat(STAT_AGILITY));
}

void Player::UpdateParryPercentage()
{
    // No parry
    float value = 0.0f;
    float nondiminishing = 0.0f;
    float diminishing = 0.0f;
    if (CanParry())
    {
        nondiminishing = AvoidanceBase;
        if (IsParryPerStrengthClass(GetClass()))
        {
            double const perPoint = AvoidPerStatPoint(GetLevel());
            // parry from base strength is not diminished, bonus strength is
            nondiminishing += float(GetCreateStat(STAT_STRENGTH) * perPoint);
            diminishing += float((GetStat(STAT_STRENGTH) - GetCreateStat(STAT_STRENGTH)) * perPoint);
        }
        // Parry from rating (Riposte's crit -> parry conversion arrives here as rating too)
        diminishing += GetRatingBonusValue(CR_PARRY);
        // Parry from SPELL_AURA_MOD_PARRY_PERCENT aura
        nondiminishing += GetTotalAuraModifier(SPELL_AURA_MOD_PARRY_PERCENT);

        value = nondiminishing + AvoidanceDiminishingReturns(diminishing, AvoidanceVerticalStretch(GetClass()), AvoidanceHorizontalShift(GetClass()));

        if (sWorld->getBoolConfig(CONFIG_STATS_LIMITS_ENABLE))
             value = value > sWorld->getFloatConfig(CONFIG_STATS_LIMITS_PARRY) ? sWorld->getFloatConfig(CONFIG_STATS_LIMITS_PARRY) : value;

    }
    SetUpdateFieldStatValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::ParryPercentage), value);
    LogAvoidance("parry", nondiminishing, diminishing, value);
}

void Player::GetDodgeFromAgility(float& diminishing, float& nondiminishing) const
{
    if (!IsDodgePerAgilityClass(GetClass()))
        return;

    double const perPoint = AvoidPerStatPoint(GetLevel());
    // dodge from base agility is not diminished, bonus agility is
    nondiminishing += float(GetCreateStat(STAT_AGILITY) * perPoint);
    diminishing += float((GetStat(STAT_AGILITY) - GetCreateStat(STAT_AGILITY)) * perPoint);
}

void Player::UpdateDodgePercentage()
{
    float diminishing = 0.0f, nondiminishing = AvoidanceBase;
    GetDodgeFromAgility(diminishing, nondiminishing);
    // Dodge from SPELL_AURA_MOD_DODGE_PERCENT aura
    nondiminishing += GetTotalAuraModifier(SPELL_AURA_MOD_DODGE_PERCENT);
    // Dodge from rating
    diminishing += GetRatingBonusValue(CR_DODGE);

    // apply diminishing formula to diminishing dodge chance
    float value = nondiminishing + AvoidanceDiminishingReturns(diminishing, AvoidanceVerticalStretch(GetClass()), AvoidanceHorizontalShift(GetClass()));

    if (sWorld->getBoolConfig(CONFIG_STATS_LIMITS_ENABLE))
         value = value > sWorld->getFloatConfig(CONFIG_STATS_LIMITS_DODGE) ? sWorld->getFloatConfig(CONFIG_STATS_LIMITS_DODGE) : value;

    SetUpdateFieldStatValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::DodgePercentage), value);
    LogAvoidance("dodge", nondiminishing, diminishing, value);
}

void Player::UpdateSpellCritChance()
{
    float crit = 0.0f;
    // Crit from Intellect
    crit += GetSpellCritFromIntellect();
    // Increase crit from SPELL_AURA_MOD_SPELL_CRIT_CHANCE
    crit += GetTotalAuraModifier(SPELL_AURA_MOD_SPELL_CRIT_CHANCE);
    // Increase crit from SPELL_AURA_MOD_CRIT_PCT
    crit += GetTotalAuraModifier(SPELL_AURA_MOD_CRIT_PCT);
    // Increase crit from spell crit ratings
    crit += GetRatingBonusValue(CR_CRIT_SPELL);

    // Store crit value
    SetUpdateFieldValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::SpellCritPercentage), crit);
}

void Player::UpdateCorruption()
{
    float effectiveCorruption = GetRatingBonusValue(CR_CORRUPTION) - GetRatingBonusValue(CR_CORRUPTION_RESISTANCE);
    for (CorruptionEffectsEntry const* corruptionEffect : sCorruptionEffectsStore)
    {
        if ((CorruptionEffectsFlag(corruptionEffect->Flags) & CorruptionEffectsFlag::Disabled) != CorruptionEffectsFlag::None)
            continue;

        if (effectiveCorruption < corruptionEffect->MinCorruption)
        {
            RemoveAura(corruptionEffect->Aura);
            continue;
        }

        if (!ConditionMgr::IsPlayerMeetingCondition(this, corruptionEffect->PlayerConditionID))
        {
            RemoveAura(corruptionEffect->Aura);
            continue;
        }

        CastSpell(this, corruptionEffect->Aura, true);
    }
}

void Player::UpdateArmorPenetration(int32 amount)
{
    // Store Rating Value
    SetUpdateFieldValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::CombatRatings, CR_ARMOR_PENETRATION), amount);
}

void Player::UpdateMeleeHitChances()
{
    m_modMeleeHitChance = 7.5f + GetRatingBonusValue(CR_HIT_MELEE);
}

void Player::UpdateRangedHitChances()
{
    m_modRangedHitChance = 7.5f + GetRatingBonusValue(CR_HIT_RANGED);
}

void Player::UpdateSpellHitChances()
{
    m_modSpellHitChance = 15.0f + GetTotalAuraModifier(SPELL_AURA_MOD_SPELL_HIT_CHANCE);
    m_modSpellHitChance += GetRatingBonusValue(CR_HIT_SPELL);
}

void Player::UpdateExpertise(WeaponAttackType attack)
{
    if (attack == RANGED_ATTACK)
        return;

    int32 expertise = int32(GetRatingBonusValue(CR_EXPERTISE));

    Item const* weapon = GetWeaponForAttack(attack, true);
    expertise += GetTotalAuraModifier(SPELL_AURA_MOD_EXPERTISE, [weapon](AuraEffect const* aurEff) -> bool
    {
        return aurEff->GetSpellInfo()->IsItemFitToSpellRequirements(weapon);
    });

    if (expertise < 0)
        expertise = 0;

    switch (attack)
    {
        case BASE_ATTACK:
            SetUpdateFieldValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::MainhandExpertise), expertise);
            break;
        case OFF_ATTACK:
            SetUpdateFieldValue(m_values.ModifyValue(&Player::m_activePlayerData).ModifyValue(&UF::ActivePlayerData::OffhandExpertise), expertise);
            break;
        default:
            break;
    }
}

void Player::ApplyManaRegenBonus(int32 amount, bool apply)
{
    _ModifyUInt32(apply, m_baseManaRegen, amount);
    UpdatePowerRegen(POWER_MANA);
}

void Player::ApplyHealthRegenBonus(int32 amount, bool apply)
{
    _ModifyUInt32(apply, m_baseHealthRegen, amount);
}

static constexpr std::array<Optional<Rates>, MAX_POWERS> PowerRegenInfo =
{
    RATE_POWER_MANA,                         // POWER_MANA
    RATE_POWER_RAGE_LOSS,                    // POWER_RAGE
    RATE_POWER_FOCUS,                        // POWER_FOCUS
    RATE_POWER_ENERGY,                       // POWER_ENERGY
    RATE_POWER_COMBO_POINTS_LOSS,            // POWER_COMBO_POINTS
    std::nullopt,                            // POWER_RUNES
    RATE_POWER_RUNIC_POWER_LOSS,             // POWER_RUNIC_POWER
    RATE_POWER_SOUL_SHARDS,                  // POWER_SOUL_SHARDS
    RATE_POWER_LUNAR_POWER,                  // POWER_LUNAR_POWER
    RATE_POWER_HOLY_POWER,                   // POWER_HOLY_POWER
    std::nullopt,                            // POWER_ALTERNATE_POWER
    RATE_POWER_MAELSTROM,                    // POWER_MAELSTROM
    RATE_POWER_CHI,                          // POWER_CHI
    RATE_POWER_INSANITY,                     // POWER_INSANITY
    std::nullopt,                            // POWER_BURNING_EMBERS, Obsolete
    std::nullopt,                            // POWER_DEMONIC_FURY, Obsolete
    RATE_POWER_ARCANE_CHARGES,               // POWER_ARCANE_CHARGES
    RATE_POWER_FURY,                         // POWER_FURY
    RATE_POWER_PAIN,                         // POWER_PAIN
    RATE_POWER_ESSENCE,                      // POWER_ESSENCE
    std::nullopt,                            // POWER_RUNE_BLOOD
    std::nullopt,                            // POWER_RUNE_FROST
    std::nullopt,                            // POWER_RUNE_UNHOLY
    std::nullopt,                            // POWER_ALTERNATE_QUEST
    std::nullopt,                            // POWER_ALTERNATE_ENCOUNTER
    std::nullopt,                            // POWER_ALTERNATE_MOUNT
};

void Player::UpdatePowerRegen(Powers power)
{
    uint32 powerIndex = GetPowerIndex(power);
    if (powerIndex >= MAX_POWERS_PER_CLASS)
        return;

    PowerTypeEntry const* powerType = sDB2Manager.GetPowerTypeEntry(power);
    if (!powerType)
        return;

    float result_regen              = powerType->RegenPeace;  // Out-of-combat / without last mana use effect
    float result_regen_interrupted  = powerType->RegenCombat; // In combat / with last mana use effect
    float pct_modifier              = 1.f;                    // Config rate or any other modifiers
    float flat_modifier             = 0.f;                    // other modifiers

    if (std::ranges::any_of(GetAuraEffectsByType(SPELL_AURA_PREVENT_REGENERATE_POWER),
        [powerMask = 1 << power](AuraEffect const* preventRegen) { return (preventRegen->GetMiscValue() & powerMask) != 0; }))
    {
        SetUpdateFieldValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::PowerRegenFlatModifier, powerIndex), -powerType->RegenPeace);
        SetUpdateFieldValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::PowerRegenInterruptedFlatModifier, powerIndex), -powerType->RegenCombat);
        return;
    }

    switch (power)
    {
        case POWER_MANA:
        {
            // Get base of Mana Pool in sBaseMPGameTable
            uint32 basemana = 0;
            sObjectMgr->GetPlayerClassLevelInfo(GetClass(), GetLevel(), basemana);
            float base_regen            = float(basemana) / 100.f;

            base_regen                  *= GetTotalAuraMultiplier(SPELL_AURA_MOD_MANA_REGEN_PCT);

            result_regen                += base_regen;
            result_regen_interrupted    += base_regen;
            break;
        }
        default:
            break;
    }

    if (PowerRegenInfo[AsUnderlyingType(power)])
        pct_modifier *= sWorld->getRate(*PowerRegenInfo[AsUnderlyingType(power)]); // Config rate

    if (powerType->GetFlags().HasFlag(PowerTypeFlags::RegenAffectedByHaste))
        pct_modifier /= m_unitData->ModHasteRegen;

    pct_modifier                *= GetTotalAuraMultiplierByMiscValue(SPELL_AURA_MOD_POWER_REGEN_PERCENT, AsUnderlyingType(power));
    flat_modifier               += GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_POWER_REGEN, AsUnderlyingType(power)) / 5.f;

    result_regen                *= pct_modifier;
    result_regen_interrupted    *= pct_modifier;

    result_regen                += flat_modifier;
    result_regen_interrupted    += flat_modifier;

    // Unit fields contain an offset relative to the base power regeneration.
    result_regen                -= powerType->RegenPeace;
    result_regen_interrupted    -= powerType->RegenCombat;

    SetUpdateFieldValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::PowerRegenFlatModifier, powerIndex), result_regen);
    SetUpdateFieldValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::PowerRegenInterruptedFlatModifier, powerIndex), result_regen_interrupted);
}

float Player::GetPowerRegen(Powers power) const
{
    uint32 powerIndex = GetPowerIndex(power);
    if (powerIndex >= MAX_POWERS_PER_CLASS)
        return 0.f;

    PowerTypeEntry const* powerType = sDB2Manager.GetPowerTypeEntry(power);
    if (!powerType)
        return 0.f;

    if (powerType->GetFlags().HasFlag(PowerTypeFlags::UseRegenInterrupt) && m_regenInterruptTimestamp + Milliseconds(powerType->RegenInterruptTimeMS) >= GameTime::Now())
        return 0.f;

    bool interrupted =  HasAuraType(SPELL_AURA_INTERRUPT_REGEN) ||
                        (powerType->GetFlags().HasFlag(PowerTypeFlags::UseRegenInterrupt) && m_regenInterruptTimestamp + Milliseconds(powerType->RegenInterruptTimeMS) >= GameTime::Now()) ||
                        IsInCombat();

    float regen = interrupted ? powerType->RegenCombat + m_unitData->PowerRegenInterruptedFlatModifier[powerIndex] : powerType->RegenPeace + m_unitData->PowerRegenFlatModifier[powerIndex];

    return regen;
}

void Player::_ApplyAllStatBonuses()
{
    SetCanModifyStats(false);

    _ApplyAllAuraStatMods();
    _ApplyAllItemMods();
    ApplyAllAzeriteItemMods(true);

    SetCanModifyStats(true);

    UpdateAllStats();
}

void Player::_RemoveAllStatBonuses()
{
    SetCanModifyStats(false);

    ApplyAllAzeriteItemMods(false);
    _RemoveAllItemMods();
    _RemoveAllAuraStatMods();

    SetCanModifyStats(true);

    UpdateAllStats();
}

/*#######################################
########                         ########
########    MOBS STAT SYSTEM     ########
########                         ########
#######################################*/

int32 Creature::GetCreatePowerValue(Powers power) const
{
    if (PowerTypeEntry const* powerType = sDB2Manager.GetPowerTypeEntry(power))
        if (!powerType->GetFlags().HasFlag(PowerTypeFlags::IsUsedByNPCs))
            return 0;

    return Unit::GetCreatePowerValue(power);
}

bool Creature::UpdateStats(Stats /*stat*/)
{
    return true;
}

bool Creature::UpdateAllStats()
{
    UpdateMaxHealth();
    UpdateAttackPowerAndDamage();
    UpdateAttackPowerAndDamage(true);

    for (Powers power : GetPowerTypes())
        UpdateMaxPower(power);

    UpdateAllResistances();

    return true;
}

void Creature::UpdateArmor()
{
    float baseValue = GetFlatModifierValue(UNIT_MOD_ARMOR, BASE_VALUE);
    float value = GetTotalAuraModValue(UNIT_MOD_ARMOR);
    SetArmor(int32(baseValue), int32(value - baseValue));
}

void Creature::UpdateMaxHealth()
{
    float value = GetTotalAuraModValue(UNIT_MOD_HEALTH);
    SetMaxHealth(uint32(value));
}

uint32 Creature::GetPowerIndex(Powers power) const
{
    if (power == GetPowerType())
        return 0;
    switch (power)
    {
        case POWER_COMBO_POINTS:
            return 2;
        case POWER_ALTERNATE_POWER:
            return 1;
        case POWER_ALTERNATE_QUEST:
            return 3;
        case POWER_ALTERNATE_ENCOUNTER:
            return 4;
        case POWER_ALTERNATE_MOUNT:
            return 5;
        default:
            break;
    }
    return MAX_POWERS_PER_CLASS;
}

ClassPowerTypes Creature::GetPowerTypes() const
{
    return
    {
        .PowerType =
        {
            GetPowerType(),
            POWER_ALTERNATE_POWER,
            POWER_COMBO_POINTS,
            POWER_ALTERNATE_QUEST,
            POWER_ALTERNATE_ENCOUNTER,
            POWER_ALTERNATE_MOUNT
        },
        .PowerTypeCount = 6
    };
}

void Creature::UpdateMaxPower(Powers power)
{
    if (GetPowerIndex(power) >= MAX_POWERS_PER_CLASS)
        return;

    UnitMods unitMod = UnitMods(UNIT_MOD_POWER_START + AsUnderlyingType(power));

    float value = GetFlatModifierValue(unitMod, BASE_VALUE) + GetCreatePowerValue(power);
    value *= GetPctModifierValue(unitMod, BASE_PCT);
    value += GetFlatModifierValue(unitMod, TOTAL_VALUE);
    value *= GetPctModifierValue(unitMod, TOTAL_PCT);

    SetMaxPower(power, (int32)std::lroundf(value));
}

void Creature::UpdateAttackPowerAndDamage(bool ranged)
{
    AttackPowerModIndex unitMod = ranged ? AttackPowerModIndex::Ranged : AttackPowerModIndex::Melee;

    float baseAttackPower       = ranged ? m_baseRangedAttackPower : m_baseAttackPower;
    float attackPowerModPos     = GetAttackPowerModifierValue(unitMod, AttackPowerModType::FlatPositive);
    float attackPowerModNeg     = GetAttackPowerModifierValue(unitMod, AttackPowerModType::FlatNegative);
    float attackPowerMultiplier = GetAttackPowerModifierValue(unitMod, AttackPowerModType::Pct) - 1.0f;

    if (ranged)
    {
        SetRangedAttackPower(int32(baseAttackPower));
        SetRangedAttackPowerModPos(int32(attackPowerModPos));
        SetRangedAttackPowerModNeg(int32(attackPowerModNeg));
        SetRangedAttackPowerMultiplier(attackPowerMultiplier);
    }
    else
    {
        SetAttackPower(int32(baseAttackPower));
        SetAttackPowerModPos(int32(attackPowerModPos));
        SetAttackPowerModNeg(int32(attackPowerModNeg));
        SetAttackPowerMultiplier(attackPowerMultiplier);
    }

    // automatically update weapon damage after attack power modification
    if (ranged)
        UpdateDamagePhysical(RANGED_ATTACK);
    else
    {
        UpdateDamagePhysical(BASE_ATTACK);
        UpdateDamagePhysical(OFF_ATTACK);
    }
}

void Creature::CalculateMinMaxDamage(WeaponAttackType attType, bool normalized, bool addTotalPct, float& minDamage, float& maxDamage) const
{
    float variance = 1.0f;
    UnitMods unitMod;
    switch (attType)
    {
        case BASE_ATTACK:
        default:
            variance = GetCreatureTemplate()->BaseVariance;
            unitMod = UNIT_MOD_DAMAGE_MAINHAND;
            break;
        case OFF_ATTACK:
            variance = GetCreatureTemplate()->BaseVariance;
            unitMod = UNIT_MOD_DAMAGE_OFFHAND;
            break;
        case RANGED_ATTACK:
            variance = GetCreatureTemplate()->RangeVariance;
            unitMod = UNIT_MOD_DAMAGE_RANGED;
            break;
    }

    if (attType == OFF_ATTACK && !haveOffhandWeapon())
    {
        minDamage = 0.0f;
        maxDamage = 0.0f;
        return;
    }

    float weaponMinDamage = GetWeaponDamageRange(attType, MINDAMAGE);
    float weaponMaxDamage = GetWeaponDamageRange(attType, MAXDAMAGE);

    if (!CanUseAttackType(attType)) // disarm case
    {
        weaponMinDamage = 0.0f;
        weaponMaxDamage = 0.0f;
    }

    float attackPower      = GetTotalAttackPowerValue(attType, false);
    float attackSpeedMulti = GetAPMultiplier(attType, normalized);
    float baseValue        = GetFlatModifierValue(unitMod, BASE_VALUE) + (attackPower / 3.5f) * variance;
    float basePct          = GetPctModifierValue(unitMod, BASE_PCT) * attackSpeedMulti;
    float totalValue       = GetFlatModifierValue(unitMod, TOTAL_VALUE);
    float totalPct         = addTotalPct ? GetPctModifierValue(unitMod, TOTAL_PCT) : 1.0f;
    float dmgMultiplier    = GetCreatureDifficulty()->DamageModifier; // = DamageModifier * GetDamageMod(rank);

    minDamage = ((weaponMinDamage + baseValue) * dmgMultiplier * basePct + totalValue) * totalPct;
    maxDamage = ((weaponMaxDamage + baseValue) * dmgMultiplier * basePct + totalValue) * totalPct;
}

/*#######################################
########                         ########
########    PETS STAT SYSTEM     ########
########                         ########
#######################################*/

#define ENTRY_IMP               416
#define ENTRY_VOIDWALKER        1860
#define ENTRY_SUCCUBUS          1863
#define ENTRY_FELHUNTER         417
#define ENTRY_FELGUARD          17252
#define ENTRY_WATER_ELEMENTAL   510
#define ENTRY_TREANT            1964
#define ENTRY_FIRE_ELEMENTAL    15438
#define ENTRY_GHOUL             26125
#define ENTRY_BLOODWORM         28017

bool Guardian::UpdateStats(Stats stat)
{
    // value = ((base_value * base_pct) + total_value) * total_pct
    float value  = GetTotalStatValue(stat);
    UpdateStatBuffMod(stat);
    float ownersBonus = 0.0f;

    Unit* owner = GetOwner();
    // Handle Death Knight Glyphs and Talents
    float mod = 0.75f;
    if (IsPetGhoul() && (stat == STAT_STAMINA || stat == STAT_STRENGTH))
    {
        if (stat == STAT_STAMINA)
            mod = 0.3f; // Default Owner's Stamina scale
        else
            mod = 0.7f; // Default Owner's Strength scale

        ownersBonus = float(owner->GetStat(stat)) * mod;
        value += ownersBonus;
    }
    else if (stat == STAT_STAMINA)
    {
        ownersBonus = CalculatePct(owner->GetStat(STAT_STAMINA), 30);
        value += ownersBonus;
    }
                                                            //warlock's and mage's pets gain 30% of owner's intellect
    else if (stat == STAT_INTELLECT)
    {
        if (owner->GetClass() == CLASS_WARLOCK || owner->GetClass() == CLASS_MAGE)
        {
            ownersBonus = CalculatePct(owner->GetStat(stat), 30);
            value += ownersBonus;
        }
    }
/*
    else if (stat == STAT_STRENGTH)
    {
        if (IsPetGhoul())
            value += float(owner->GetStat(stat)) * 0.3f;
    }
*/

    SetStat(stat, int32(value));
    m_statFromOwner[stat] = ownersBonus;
    UpdateStatBuffMod(stat);

    switch (stat)
    {
        case STAT_STRENGTH:         UpdateAttackPowerAndDamage();        break;
        case STAT_AGILITY:          UpdateArmor();                       break;
        case STAT_STAMINA:          UpdateMaxHealth();                   break;
        case STAT_INTELLECT:        UpdateMaxPower(POWER_MANA);          break;
        default:
            break;
    }

    return true;
}

bool Guardian::UpdateAllStats()
{
    // UpdateStats(STAT_STAMINA) sets max health once the stamina stat is computed
    for (uint8 i = STAT_STRENGTH; i < MAX_STATS; ++i)
        UpdateStats(Stats(i));

    for (Powers power : GetPowerTypes())
        UpdateMaxPower(power);

    UpdateAllResistances();

    return true;
}

void Guardian::UpdateResistances(uint32 school)
{
    if (school > SPELL_SCHOOL_NORMAL)
    {
        float baseValue = GetFlatModifierValue(UnitMods(UNIT_MOD_RESISTANCE_START + school), BASE_VALUE);
        float bonusValue = GetTotalAuraModValue(UnitMods(UNIT_MOD_RESISTANCE_START + school)) - baseValue;

        // hunter and warlock pets gain 40% of owner's resistance
        if (IsPet())
        {
            baseValue += float(CalculatePct(m_owner->GetResistance(SpellSchools(school)), 40));
            bonusValue += float(CalculatePct(m_owner->GetBonusResistanceMod(SpellSchools(school)), 40));
        }

        SetResistance(SpellSchools(school), int32(baseValue));
        SetBonusResistanceMod(SpellSchools(school), int32(bonusValue));
    }
    else
        UpdateArmor();
}

void Guardian::UpdateArmor()
{
    float baseValue = 0.0f;
    float value = 0.0f;
    float bonus_armor = 0.0f;
    UnitMods unitMod = UNIT_MOD_ARMOR;

    if (IsHunterPet() && m_owner)
    {
        float hunterArmor = 2.0f * m_owner->GetArmor();
        hunterArmor *= GetPctModifierValue(unitMod, BASE_PCT);
        hunterArmor += GetFlatModifierValue(unitMod, TOTAL_VALUE);
        hunterArmor *= GetPctModifierValue(unitMod, TOTAL_PCT);
        SetArmor(int32(hunterArmor), 0);
        return;
    }

    if (IsPet())
        bonus_armor = m_owner->GetArmor();

    value  = GetFlatModifierValue(unitMod, BASE_VALUE);
    baseValue = value;
    value *= GetPctModifierValue(unitMod, BASE_PCT);
    value += GetFlatModifierValue(unitMod, TOTAL_VALUE) + bonus_armor;
    value *= GetPctModifierValue(unitMod, TOTAL_PCT);

    SetArmor(int32(baseValue), int32(value - baseValue));
}

void Guardian::UpdateMaxHealth()
{
    UnitMods unitMod = UNIT_MOD_HEALTH;

    if (IsHunterPet() && m_owner && m_owner->GetTypeId() == TYPEID_PLAYER)
    {
        float hunterValue = m_owner->GetMaxHealth() * (2.0f / 3.0f);
        hunterValue *= GetPctModifierValue(unitMod, BASE_PCT);
        hunterValue += GetFlatModifierValue(unitMod, TOTAL_VALUE);
        hunterValue *= GetPctModifierValue(unitMod, TOTAL_PCT);
        SetMaxHealth(uint32(hunterValue));
        return;
    }

    float stamina = GetStat(STAT_STAMINA) - GetCreateStat(STAT_STAMINA);

    float multiplicator;
    switch (GetEntry())
    {
        case ENTRY_IMP:         multiplicator = 8.4f;   break;
        case ENTRY_VOIDWALKER:  multiplicator = 11.0f;  break;
        case ENTRY_SUCCUBUS:    multiplicator = 9.1f;   break;
        case ENTRY_FELHUNTER:   multiplicator = 9.5f;   break;
        case ENTRY_FELGUARD:    multiplicator = 11.0f;  break;
        case ENTRY_BLOODWORM:   multiplicator = 1.0f;   break;
        default:                multiplicator = 10.0f;  break;
    }

    float value = GetFlatModifierValue(unitMod, BASE_VALUE) + GetCreateHealth();
    value *= GetPctModifierValue(unitMod, BASE_PCT);
    value += GetFlatModifierValue(unitMod, TOTAL_VALUE) + stamina * multiplicator;
    value *= GetPctModifierValue(unitMod, TOTAL_PCT);

    SetMaxHealth((uint32)value);
}

void Guardian::UpdateMaxPower(Powers power)
{
    if (GetPowerIndex(power) >= MAX_POWERS_PER_CLASS)
        return;

    UnitMods unitMod = UnitMods(UNIT_MOD_POWER_START + AsUnderlyingType(power));

    float value = GetFlatModifierValue(unitMod, BASE_VALUE) + GetCreatePowerValue(power);
    value *= GetPctModifierValue(unitMod, BASE_PCT);
    value += GetFlatModifierValue(unitMod, TOTAL_VALUE);
    value *= GetPctModifierValue(unitMod, TOTAL_PCT);

    SetMaxPower(power, int32(value));
}

void Guardian::UpdateAttackPowerAndDamage(bool ranged)
{
    if (ranged)
        return;

    float val = 0.0f;
    float bonusAP = 0.0f;
    AttackPowerModIndex unitMod = AttackPowerModIndex::Melee;

    if (GetEntry() == ENTRY_IMP)                                   // imp's attack power
        val = GetStat(STAT_STRENGTH) - 10.0f;
    else
        val = 2 * GetStat(STAT_STRENGTH) - 20.0f;

    Player* owner = GetOwner() ? GetOwner()->ToPlayer() : nullptr;
    if (owner)
    {
        if (IsHunterPet())                      //hunter pets benefit from owner's attack power
        {
            // The pet fights with its owner's full ranged attack power: Kill Command (83381, 2.472 x the pet's
            // attack power) out-damages Cobra Shot per cast, as the retail combat logs show.
            float mod = 1.0f;                                                 //Hunter contribution modifier
            bonusAP = owner->GetTotalAttackPowerValue(RANGED_ATTACK) * mod;
            SetBonusDamage(int32(owner->GetTotalAttackPowerValue(RANGED_ATTACK) * 0.1287f * mod));
        }
        else if (IsLesserGhoul())
        {
            // A Lesser Ghoul fights with 0.180431625 of its death knight's attack power, an Army of the Dead 1294026 one
            // with 1.4 times that (SimulationCraft midnight lesser_ghoul_pet_t); its weapon carries no base damage.
            val = 0.0f;
            float share = 0.180431625f;
            if (*m_unitData->CreatedBySpell == 1294026)
                share *= 1.4f;
            bonusAP = owner->GetTotalAttackPowerValue(BASE_ATTACK) * share;
        }
        else if (IsPetGhoul()) //ghouls benefit from deathknight's attack power (may be summon pet or not)
        {
            // The Risen Ghoul fights with 0.474 of its death knight's attack power and nothing of its own strength
            // (SimulationCraft midnight ghoul_pet_t); its weapon carries no base damage.
            val = 0.0f;
            bonusAP = owner->GetTotalAttackPowerValue(BASE_ATTACK) * 0.474f;
            SetBonusDamage(int32(owner->GetTotalAttackPowerValue(BASE_ATTACK) * 0.1287f));
        }
        else if (GetEntry() == PET_BLOOD_BEAST || GetEntry() == PET_RUNE_WEAPON)
        {
            val = 0.0f;
            bonusAP = owner->GetTotalAttackPowerValue(BASE_ATTACK)
                * (GetEntry() == PET_BLOOD_BEAST ? GuardianStatRules::BLOOD_BEAST_ATTACK_POWER : GuardianStatRules::RUNE_WEAPON_ATTACK_POWER);
        }
        else if (GetEntry() == PET_PRIMAL_EARTH_ELEMENTAL || GetEntry() == PET_GREATER_EARTH_ELEMENTAL)
        {
            // Primal Elementalist 117013 summons the primal one and says how much more powerful it is
            static constexpr uint32 SPELL_PRIMAL_ELEMENTALIST = 117013;
            AuraEffect const* primal = GetEntry() == PET_PRIMAL_EARTH_ELEMENTAL ? owner->GetAuraEffect(SPELL_PRIMAL_ELEMENTALIST, EFFECT_0) : nullptr;
            val = 0.0f;
            bonusAP = GuardianStatRules::EarthElementalAttackPower(float(owner->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_MAGIC)),
                primal ? float(primal->GetAmount()) : 0.0f);
        }
        else if (GetEntry() == PET_MIRROR_IMAGE)
        {
            val = 0.0f;
            SetBonusDamage(int32(owner->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FROST) * GuardianStatRules::MIRROR_IMAGE_SPELL_POWER));
        }
        else if (IsSpiritWolf()) //wolf benefit from shaman's attack power
        {
            float dmg_multiplier = 0.31f;
            bonusAP = owner->GetTotalAttackPowerValue(BASE_ATTACK) * dmg_multiplier;
            SetBonusDamage(int32(owner->GetTotalAttackPowerValue(BASE_ATTACK) * dmg_multiplier));
        }
        //demons benefit from warlocks shadow or fire damage
        else if (IsPet())
        {
            int32 fire = owner->m_activePlayerData->ModDamageDonePos[SPELL_SCHOOL_FIRE] - owner->m_activePlayerData->ModDamageDoneNeg[SPELL_SCHOOL_FIRE];
            int32 shadow = owner->m_activePlayerData->ModDamageDonePos[SPELL_SCHOOL_SHADOW] - owner->m_activePlayerData->ModDamageDoneNeg[SPELL_SCHOOL_SHADOW];
            int32 maximum  = (fire > shadow) ? fire : shadow;
            if (maximum < 0)
                maximum = 0;
            // the Felguard fights with 1.82 x its warlock's spell power as attack power and 1.74 x as spell power
            // (SimulationCraft's Felguard owner coefficients)
            if (GetEntry() == ENTRY_FELGUARD)
            {
                SetBonusDamage(int32(maximum * 1.74228f));
                bonusAP = maximum * 1.82412f;
            }
            // the other demons' shares of their warlock's spell power (SimulationCraft midnight warlock pet owner coefficients)
            else if (GetEntry() == ENTRY_IMP)
            {
                SetBonusDamage(int32(maximum * 5.625f));
                bonusAP = maximum * 2.8125f;
            }
            else if (GetEntry() == ENTRY_FELHUNTER || GetEntry() == ENTRY_VOIDWALKER || GetEntry() == ENTRY_SUCCUBUS)
            {
                SetBonusDamage(int32(maximum * 5.175f));
                bonusAP = maximum * 2.565f;
            }
            else
            {
                SetBonusDamage(int32(maximum * 0.15f));
                bonusAP = maximum * 0.57f;
            }
        }
        //water elementals benefit from mage's frost damage
        else if (GetEntry() == ENTRY_WATER_ELEMENTAL)
        {
            int32 frost = owner->m_activePlayerData->ModDamageDonePos[SPELL_SCHOOL_FROST] - owner->m_activePlayerData->ModDamageDoneNeg[SPELL_SCHOOL_FROST];
            if (frost < 0)
                frost = 0;
            SetBonusDamage(int32(frost * 0.4f));
        }
    }

    float base_attPower      = val + bonusAP;
    float attPowerModPos     = GetAttackPowerModifierValue(unitMod, AttackPowerModType::FlatPositive);
    float attPowerModNeg     = GetAttackPowerModifierValue(unitMod, AttackPowerModType::FlatNegative);
    float attPowerMultiplier = GetAttackPowerModifierValue(unitMod, AttackPowerModType::Pct) - 1.0f;

    SetAttackPower(int32(base_attPower));
    SetAttackPowerModPos(int32(attPowerModPos));
    SetAttackPowerModNeg(int32(attPowerModNeg));
    SetAttackPowerMultiplier(attPowerMultiplier);

    //automatically update weapon damage after attack power modification
    UpdateDamagePhysical(BASE_ATTACK);
}

void Guardian::UpdateDamagePhysical(WeaponAttackType attType)
{
    if (attType > BASE_ATTACK)
        return;

    float bonusDamage = 0.0f;
    if (Player* playerOwner = m_owner->ToPlayer())
    {
        //force of nature
        if (GetEntry() == ENTRY_TREANT)
        {
            int32 spellDmg = playerOwner->m_activePlayerData->ModDamageDonePos[SPELL_SCHOOL_NATURE] - playerOwner->m_activePlayerData->ModDamageDoneNeg[SPELL_SCHOOL_NATURE];
            if (spellDmg > 0)
                bonusDamage = spellDmg * 0.09f;
        }
        //greater fire elemental
        else if (GetEntry() == ENTRY_FIRE_ELEMENTAL)
        {
            int32 spellDmg = playerOwner->m_activePlayerData->ModDamageDonePos[SPELL_SCHOOL_FIRE] - playerOwner->m_activePlayerData->ModDamageDoneNeg[SPELL_SCHOOL_FIRE];
            if (spellDmg > 0)
                bonusDamage = spellDmg * 0.4f;
        }
    }

    UnitMods unitMod = UNIT_MOD_DAMAGE_MAINHAND;

    float att_speed = float(GetBaseAttackTime(BASE_ATTACK))/1000.0f;

    float base_value  = GetFlatModifierValue(unitMod, BASE_VALUE) + GetTotalAttackPowerValue(attType, false) / 6.0f * att_speed + bonusDamage;
    float base_pct    = GetPctModifierValue(unitMod, BASE_PCT);
    float total_value = GetFlatModifierValue(unitMod, TOTAL_VALUE);
    float total_pct   = GetPctModifierValue(unitMod, TOTAL_PCT);

    float weapon_mindamage = GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE);
    float weapon_maxdamage = GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE);

    float mindamage = ((base_value + weapon_mindamage) * base_pct + total_value) * total_pct;
    float maxdamage = ((base_value + weapon_maxdamage) * base_pct + total_value) * total_pct;

    SetUpdateFieldStatValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::MinDamage), mindamage);
    SetUpdateFieldStatValue(m_values.ModifyValue(&Unit::m_unitData).ModifyValue(&UF::UnitData::MaxDamage), maxdamage);
}

void Guardian::SetBonusDamage(int32 damage)
{
    m_bonusSpellDamage = damage;
    if (Player* playerOwner = GetOwner()->ToPlayer())
        playerOwner->SetPetSpellPower(damage);
}
