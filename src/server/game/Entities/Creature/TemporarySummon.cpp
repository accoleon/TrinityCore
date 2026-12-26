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

#include "TemporarySummon.h"
#include "GuardianStatRules.h"
#include "CellImpl.h"
#include "CharmInfo.h"
#include "CreatureAI.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GridNotifiers.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Pet.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SmoothPhasing.h"
#include "SpellMgr.h"
#include <boost/container/small_vector.hpp>
#include <sstream>

TempSummon::TempSummon(SummonPropertiesEntry const* properties, WorldObject* owner, bool isWorldObject) :
Creature(isWorldObject), m_Properties(properties), m_type(TEMPSUMMON_MANUAL_DESPAWN),
m_timer(0ms), m_lifetime(0ms), m_canFollowOwner(true)
{
    if (owner)
        m_summonerGUID = owner->GetGUID();

    m_unitTypeMask |= UNIT_MASK_SUMMON;
}

TempSummon::~TempSummon() = default;

WorldObject* TempSummon::GetSummoner() const
{
    return !m_summonerGUID.IsEmpty() ? ObjectAccessor::GetWorldObject(*this, m_summonerGUID) : nullptr;
}

Unit* TempSummon::GetSummonerUnit() const
{
    if (WorldObject* summoner = GetSummoner())
        return summoner->ToUnit();
    return nullptr;
}

Creature* TempSummon::GetSummonerCreatureBase() const
{
    return !m_summonerGUID.IsEmpty() ? ObjectAccessor::GetCreature(*this, m_summonerGUID) : nullptr;
}

GameObject* TempSummon::GetSummonerGameObject() const
{
    if (WorldObject* summoner = GetSummoner())
        return summoner->ToGameObject();
    return nullptr;
}

void TempSummon::Update(uint32 diff)
{
    Creature::Update(diff);

    if (m_deathState == DEAD)
    {
        UnSummon();
        return;
    }

    // a linked summon keeps updating wherever it is: a follower left far behind must still notice that it is too far away
    if (IsInWorld() && IsLinkedSummon())
    {
        if (!isActiveObject())
            setActive(true);
        if (Player* linkedSummoner = ObjectAccessor::GetPlayer(*this, m_summonerGUID))
            UpdateLinkedSummon(diff, linkedSummoner);
    }

    Milliseconds msDiff = Milliseconds(diff);
    switch (m_type)
    {
        case TEMPSUMMON_MANUAL_DESPAWN:
        case TEMPSUMMON_DEAD_DESPAWN:
            break;
        case TEMPSUMMON_TIMED_DESPAWN:
        {
            if (m_timer <= msDiff)
            {
                UnSummon();
                return;
            }

            m_timer -= msDiff;
            break;
        }
        case TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT:
        {
            if (!IsInCombat())
            {
                if (m_timer <= msDiff)
                {
                    UnSummon();
                    return;
                }

                m_timer -= msDiff;
            }
            else if (m_timer != m_lifetime)
                m_timer = m_lifetime;

            break;
        }

        case TEMPSUMMON_CORPSE_TIMED_DESPAWN:
        {
            if (m_deathState == CORPSE)
            {
                if (m_timer <= msDiff)
                {
                    UnSummon();
                    return;
                }

                m_timer -= msDiff;
            }
            break;
        }
        case TEMPSUMMON_CORPSE_DESPAWN:
        {
            // if m_deathState is DEAD, CORPSE was skipped
            if (m_deathState == CORPSE)
            {
                UnSummon();
                return;
            }

            break;
        }
        case TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN:
        {
            if (m_deathState == CORPSE)
            {
                UnSummon();
                return;
            }

            if (!IsInCombat())
            {
                if (m_timer <= msDiff)
                {
                    UnSummon();
                    return;
                }
                else
                    m_timer -= msDiff;
            }
            else if (m_timer != m_lifetime)
                m_timer = m_lifetime;
            break;
        }
        case TEMPSUMMON_TIMED_OR_DEAD_DESPAWN:
        {
            if (!IsInCombat() && IsAlive())
            {
                if (m_timer <= msDiff)
                {
                    UnSummon();
                    return;
                }
                else
                    m_timer -= msDiff;
            }
            else if (m_timer != m_lifetime)
                m_timer = m_lifetime;
            break;
        }
        default:
            UnSummon();
            TC_LOG_ERROR("entities.unit", "Temporary summoned creature (entry: {}) have unknown type {} of ", GetEntry(), m_type);
            break;
    }
}

void TempSummon::InitStats(WorldObject* summoner, Milliseconds duration)
{
    ASSERT(!IsPet());

    m_timer = duration;
    m_lifetime = duration;

    if (m_type == TEMPSUMMON_MANUAL_DESPAWN)
    {
        if (duration <= 0s)
            m_type = TEMPSUMMON_DEAD_DESPAWN;
        else if (m_Properties && m_Properties->GetFlags().HasFlag(SummonPropertiesFlags::UseDemonTimeout))
            m_type = TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT;
        else
            m_type = TEMPSUMMON_TIMED_DESPAWN;
    }

    if (summoner && summoner->IsPlayer())
    {
        if (IsTrigger() && m_spells[0])
            m_ControlledByPlayer = true;

        if (CreatureSummonedData const* summonedData = sObjectMgr->GetCreatureSummonedData(GetEntry()))
        {
            m_creatureIdVisibleToSummoner = summonedData->CreatureIDVisibleToSummoner;
            if (summonedData->CreatureIDVisibleToSummoner)
            {
                CreatureTemplate const* creatureTemplateVisibleToSummoner = ASSERT_NOTNULL(sObjectMgr->GetCreatureTemplate(*summonedData->CreatureIDVisibleToSummoner));
                m_displayIdVisibleToSummoner = ObjectMgr::ChooseDisplayId(creatureTemplateVisibleToSummoner, nullptr)->CreatureDisplayID;
            }
        }
    }

    if (!m_Properties)
        return;

    if (Unit* unitSummoner = ToUnit(summoner))
    {
        std::ptrdiff_t slot = m_Properties->Slot;
        if (slot == SUMMON_SLOT_ANY_TOTEM)
            slot = FindUsableTotemSlot(unitSummoner);

        if (slot != 0)
        {
            if (!unitSummoner->m_SummonSlot[slot].IsEmpty() && unitSummoner->m_SummonSlot[slot] != GetGUID())
            {
                Creature* oldSummon = GetMap()->GetCreature(unitSummoner->m_SummonSlot[slot]);
                if (oldSummon && oldSummon->IsSummon())
                    oldSummon->ToTempSummon()->UnSummon();
            }
            unitSummoner->m_SummonSlot[slot] = GetGUID();
        }

        if (TakesKeystoneRunStats(summoner))
        {
            SelectLevel();
            UpdateAttackPowerAndDamage(false);
            UpdateAttackPowerAndDamage(true);
        }
        else if (!m_Properties->GetFlags().HasFlag(SummonPropertiesFlags::UseCreatureLevel))
        {
            int32 minLevel = m_unitData->ScalingLevelMin + m_unitData->ScalingLevelDelta;
            int32 maxLevel = m_unitData->ScalingLevelMax + m_unitData->ScalingLevelDelta;
            uint8 level = std::clamp<int32>(unitSummoner->GetLevel(), minLevel, maxLevel);
            ApplyLevelScaling(unitSummoner->m_unitData->ContentTuningID, unitSummoner->m_unitData->ScalingLevelDelta);
            SetLevel(level);
            if (!IsGuardian())
            {
                UpdateLevelDependantStats();
                UpdateAttackPowerAndDamage(false);
                UpdateAttackPowerAndDamage(true);
            }
        }
    }

    uint32 faction = m_Properties->Faction;
    if (summoner && m_Properties->GetFlags().HasFlag(SummonPropertiesFlags::UseSummonerFaction)) // TODO: Determine priority between faction and flag
        faction = summoner->GetFaction();

    if (faction)
        SetFaction(faction);

    if (m_Properties->GetFlags().HasFlag(SummonPropertiesFlags::SummonFromBattlePetJournal))
        RemoveNpcFlag(UNIT_NPC_FLAG_WILD_BATTLE_PET);
}

bool TempSummon::TakesKeystoneRunStats(WorldObject const* summoner) const
{
    Unit const* unitSummoner = summoner ? summoner->ToUnit() : nullptr;
    if (!unitSummoner || unitSummoner->IsPlayer() || unitSummoner->IsPet() || unitSummoner->IsControlledByPlayer() || unitSummoner->GetCharmerOrOwnerGUID().IsPlayer())
        return false;

    InstanceMap const* instance = GetMap()->ToInstanceMap();
    return instance && instance->GetChallengeModeRun();
}

namespace
{
constexpr uint32 LINKED_SUMMON_UPDATE_INTERVAL = 500; // ms
constexpr uint32 LINKED_SUMMON_LEASH_TIME = 3000; // ms spent too far away before relocating
constexpr float LINKED_SUMMON_LEASH_DISTANCE = 50.0f;
}

bool TempSummon::IsLinkedSummon() const
{
    if (!_isLinkedSummon)
    {
        bool result = false;
        if (m_summonerGUID.IsPlayer())
            if (Unit const* summoner = ObjectAccessor::GetUnit(*this, m_summonerGUID))
            {
                int32 createdBySpell = *m_unitData->CreatedBySpell;
                for (AuraEffect const* aurEff : summoner->GetAuraEffectsByType(SPELL_AURA_LINKED_SUMMON))
                    if (int32(aurEff->GetSpellEffectInfo().TriggerSpell) == createdBySpell)
                    {
                        result = true;
                        break;
                    }
            }
        const_cast<TempSummon*>(this)->_isLinkedSummon = result;
    }
    return *_isLinkedSummon;
}

void TempSummon::LeashToSummoner()
{
    Unit* summoner = GetSummonerUnit();
    if (!summoner || summoner->GetMap() != GetMap() || !IsInWorld())
        return;

    float x, y, z;
    summoner->GetClosePoint(x, y, z, GetCombatReach(), 2.0f, float(M_PI) / 2.0f);
    _linkedFarTimer = 0;
    StopMoving(); // drop the running follow spline before relocating
    NearTeleportTo(x, y, z, GetAbsoluteAngle(summoner->GetPosition()));
}

void TempSummon::UpdateLinkedSummon(uint32 diff, Player* summoner)
{
    if (!IsInWorld() || summoner->GetMap() != GetMap())
        return;

    if (_linkedLeashPending)
    {
        _linkedLeashPending = false;
        LeashToSummoner();
    }

    if (_linkedUpdateTimer > diff)
    {
        _linkedUpdateTimer -= diff;
        return;
    }
    _linkedUpdateTimer = LINKED_SUMMON_UPDATE_INTERVAL;

    // evading (leaving combat) strips the template addon auras (e.g. the mount check), put them back
    if (!IsInCombat())
        if (CreatureAddon const* addon = GetCreatureAddon())
            for (uint32 auraId : addon->auras)
                if (!HasAura(auraId))
                    AddAura(auraId, this);

    // leash: too far from the summoner for a while (even in combat)
    if (!IsWithinDist(summoner, LINKED_SUMMON_LEASH_DISTANCE, true))
    {
        _linkedFarTimer += LINKED_SUMMON_UPDATE_INTERVAL;
        if (_linkedFarTimer >= LINKED_SUMMON_LEASH_TIME)
        {
            TC_LOG_DEBUG("entities.unit", "TempSummon::UpdateLinkedSummon: {} is too far from {}, relocating", GetGUID().ToString(), summoner->GetGUID().ToString());
            LeashToSummoner();
        }
    }
    else
        _linkedFarTimer = 0;

    // flight: follow in the air while the summoner flies, land with her
    bool summonerFlying = summoner->IsFlying();
    if (summonerFlying != _linkedFlying)
    {
        _linkedFlying = summonerFlying;
        SetCanFly(summonerFlying);
        SetDisableGravity(summonerFlying);
        if (!summonerFlying)
            _linkedLanding = true;
    }

    // landing: the summoner has come down, put the follower on the ground beside her
    if (_linkedLanding && !summonerFlying && summoner->GetPositionZ() - summoner->GetFloorZ() < 1.5f)
    {
        _linkedLanding = false;
        LeashToSummoner();
    }

    // speed: match the summoner while she is mounted or flying, restore the template speed afterwards
    if (summoner->IsMounted() || summonerFlying)
    {
        _linkedSpeedSynced = true;
        for (UnitMoveType type : { MOVE_WALK, MOVE_RUN, MOVE_FLIGHT })
        {
            UnitMoveType source = type == MOVE_WALK ? MOVE_RUN : type;
            float rate = summoner->GetSpeedRate(source);
            if (GetSpeedRate(type) != rate)
                SetSpeedRate(type, rate);
        }
    }
    else if (_linkedSpeedSynced)
    {
        _linkedSpeedSynced = false;
        for (UnitMoveType type : { MOVE_WALK, MOVE_RUN, MOVE_FLIGHT })
            UpdateSpeed(type);
        if (CreatureTemplate const* cInfo = GetCreatureTemplate())
        {
            SetSpeedRate(MOVE_WALK, cInfo->speed_walk);
            SetSpeedRate(MOVE_RUN, cInfo->speed_run);
        }
    }
}

void TempSummon::InitSummon(WorldObject* summoner)
{
    if (summoner)
    {
        if (summoner->GetTypeId() == TYPEID_UNIT)
        {
            if (summoner->ToCreature()->IsAIEnabled())
                summoner->ToCreature()->AI()->JustSummoned(this);
        }
        else if (summoner->GetTypeId() == TYPEID_GAMEOBJECT)
        {
            if (summoner->ToGameObject()->AI())
                summoner->ToGameObject()->AI()->JustSummoned(this);
        }
        if (IsAIEnabled())
            AI()->IsSummonedBy(summoner);
    }
}

void TempSummon::UpdateObjectVisibilityOnCreate()
{
    boost::container::small_vector<WorldObject*, 2> objectsToUpdate;
    objectsToUpdate.push_back(this);

    if (SmoothPhasing const* smoothPhasing = GetSmoothPhasing())
    {
        SmoothPhasingInfo const* infoForSeer = smoothPhasing->GetInfoForSeer(GetDemonCreatorGUID());
        if (infoForSeer && infoForSeer->ReplaceObject && smoothPhasing->IsReplacing(*infoForSeer->ReplaceObject))
            if (WorldObject* original = ObjectAccessor::GetWorldObject(*this, *infoForSeer->ReplaceObject))
                objectsToUpdate.push_back(original);
    }

    Trinity::VisibleChangesNotifier notifier({ objectsToUpdate.data(), objectsToUpdate.data() + objectsToUpdate.size() });
    Cell::VisitWorldObjects(this, notifier, GetVisibilityRange());
}

void TempSummon::UpdateObjectVisibilityOnDestroy()
{
    boost::container::small_vector<WorldObject*, 2> objectsToUpdate;
    objectsToUpdate.push_back(this);

    WorldObject* original = nullptr;
    if (SmoothPhasing const* smoothPhasing = GetSmoothPhasing())
    {
        SmoothPhasingInfo const* infoForSeer = smoothPhasing->GetInfoForSeer(GetDemonCreatorGUID());
        if (infoForSeer && infoForSeer->ReplaceObject && smoothPhasing->IsReplacing(*infoForSeer->ReplaceObject))
            original = ObjectAccessor::GetWorldObject(*this, *infoForSeer->ReplaceObject);

        if (original)
        {
            objectsToUpdate.push_back(original);

            // disable replacement without removing - it is still needed for next step (visibility update)
            if (SmoothPhasing* originalSmoothPhasing = original->GetSmoothPhasing())
                originalSmoothPhasing->DisableReplacementForSeer(GetDemonCreatorGUID());
        }
    }

    Trinity::VisibleChangesNotifier notifier({ objectsToUpdate.data(), objectsToUpdate.data() + objectsToUpdate.size() });
    Cell::VisitWorldObjects(this, notifier, GetVisibilityRange());

    if (original) // original is only != nullptr when it was replaced
        if (SmoothPhasing* originalSmoothPhasing = original->GetSmoothPhasing())
            originalSmoothPhasing->ClearViewerDependentInfo(GetDemonCreatorGUID());
}

void TempSummon::SetTempSummonType(TempSummonType type)
{
    m_type = type;
}

void TempSummon::UnSummon(uint32 msTime)
{
    if (msTime)
    {
        m_Events.AddEventAtOffset(new ForcedDespawnDelayEvent(*this, 0s), Milliseconds(msTime));
        return;
    }

    //ASSERT(!IsPet());
    if (IsPet())
    {
        ToPet()->Remove(PET_SAVE_NOT_IN_SLOT);
        ASSERT(!IsInWorld());
        return;
    }

    if (WorldObject * owner = GetSummoner())
    {
        if (owner->GetTypeId() == TYPEID_UNIT && owner->ToCreature()->IsAIEnabled())
            owner->ToCreature()->AI()->SummonedCreatureDespawn(this);
        else if (owner->GetTypeId() == TYPEID_GAMEOBJECT && owner->ToGameObject()->AI())
            owner->ToGameObject()->AI()->SummonedCreatureDespawn(this);
    }

    AddObjectToRemoveList();
}

void TempSummon::RemoveFromWorld()
{
    if (!IsInWorld())
        return;

    if (GetPrivateObjectOwner().IsPlayer())
    {
        if (Player* privateOwner = ObjectAccessor::GetPlayer(*this, GetPrivateObjectOwner()))
            privateOwner->UnregisterPrivateSummon(GetGUID());
    }
    else if (m_Properties && m_Properties->GetFlags().HasFlag(SummonPropertiesFlags::DespawnOnSummonerLogout) && m_summonerGUID.IsPlayer())
    {
        if (Player* summonerPlayer = ObjectAccessor::GetPlayer(*this, m_summonerGUID))
            summonerPlayer->UnregisterPrivateSummon(GetGUID());
    }

    if (m_Properties && m_Properties->Slot != 0)
        if (Unit* owner = GetSummonerUnit())
            for (ObjectGuid& summonSlot : owner->m_SummonSlot)
                if (summonSlot == GetGUID())
                    summonSlot.Clear();

    //if (GetOwnerGUID())
    //    TC_LOG_ERROR("entities.unit", "Unit {} has owner guid when removed from world", GetEntry());

    Creature::RemoveFromWorld();
}

std::ptrdiff_t TempSummon::FindUsableTotemSlot(Unit const* summoner) const
{
    auto totemBegin = summoner->m_SummonSlot.begin() + SUMMON_SLOT_TOTEM;
    auto totemEnd = summoner->m_SummonSlot.begin() + MAX_TOTEM_SLOT;

    // first try exact guid match
    auto totemSlot = std::find_if(totemBegin, totemEnd, [&](ObjectGuid const& otherTotemGuid)
    {
        return otherTotemGuid == GetGUID();
    });

    // then a slot that shares totem category with this new summon
    if (totemSlot == totemEnd)
        totemSlot = std::find_if(totemBegin, totemEnd, [&](ObjectGuid const& otherTotemGuid) { return IsSharingTotemSlotWith(otherTotemGuid); });

    // any empty slot...?
    if (totemSlot == totemEnd)
        totemSlot = std::find_if(totemBegin, totemEnd, [](ObjectGuid const& otherTotemGuid) { return otherTotemGuid.IsEmpty(); });

    // if no usable slot was found, try used slot by a summon with the same creature id
    // we must not despawn unrelated summons
    if (totemSlot == totemEnd)
        totemSlot = std::find_if(totemBegin, totemEnd, [&](ObjectGuid const& otherTotemGuid) { return GetEntry() == otherTotemGuid.GetEntry(); });

    // if no slot was found, this summon gets no slot and will not be stored in m_SummonSlot
    if (totemSlot == totemEnd)
        return 0;

    return totemSlot - summoner->m_SummonSlot.begin();
}

bool TempSummon::IsSharingTotemSlotWith(ObjectGuid objectGuid) const
{
    Creature const* otherSummon = GetMap()->GetCreature(objectGuid);
    if (!otherSummon)
        return false;

    SpellInfo const* mySummonSpell = sSpellMgr->GetSpellInfo(m_unitData->CreatedBySpell, DIFFICULTY_NONE);
    if (!mySummonSpell)
        return false;

    SpellInfo const* otherSummonSpell = sSpellMgr->GetSpellInfo(otherSummon->m_unitData->CreatedBySpell, DIFFICULTY_NONE);
    if (!otherSummonSpell)
        return false;

    for (uint16 myTotemCategory : mySummonSpell->TotemCategory)
        if (myTotemCategory)
            for (uint16 otherTotemCategory : otherSummonSpell->TotemCategory)
                if (otherTotemCategory && DB2Manager::IsTotemCategoryCompatibleWith(myTotemCategory, otherTotemCategory, false))
                    return true;

    for (int32 myTotemId : mySummonSpell->Totem)
        if (myTotemId)
            for (int32 otherTotemId : otherSummonSpell->Totem)
                if (otherTotemId && myTotemId == otherTotemId)
                    return true;

    return false;
}

std::string TempSummon::GetDebugInfo() const
{
    std::stringstream sstr;
    sstr << Creature::GetDebugInfo() << "\n"
        << std::boolalpha
        << "TempSummonType: " << std::to_string(GetSummonType()) << " Summoner: " << GetSummonerGUID().ToString()
        << "Timer: " << GetTimer().count() << "ms";
    return sstr.str();
}

Minion::Minion(SummonPropertiesEntry const* properties, Unit* owner, bool isWorldObject)
    : TempSummon(properties, owner, isWorldObject), m_owner(owner)
{
    ASSERT(m_owner);
    m_unitTypeMask |= UNIT_MASK_MINION;
    m_followAngle = PET_FOLLOW_ANGLE;
    /// @todo: Find correct way
    InitCharmInfo();
}

void Minion::InitStats(WorldObject* summoner, Milliseconds duration)
{
    TempSummon::InitStats(summoner, duration);

    SetReactState(REACT_PASSIVE);

    SetCreatorGUID(GetOwner()->GetGUID());
    SetFaction(GetOwner()->GetFaction()); // TODO: Is this correct? Overwrite the use of SummonPropertiesFlags::UseSummonerFaction

    GetOwner()->SetMinion(this, true);
}

void Minion::RemoveFromWorld()
{
    if (!IsInWorld())
        return;

    // An empty owner guid means SetMinion never linked this minion, so its owner pointer may be stale
    if (!GetOwnerGUID().IsEmpty())
        GetOwner()->SetMinion(this, false);
    TempSummon::RemoveFromWorld();
}

void Minion::setDeathState(DeathState s)
{
    Creature::setDeathState(s);
    if (s != JUST_DIED || !IsGuardianPet())
        return;

    Unit* owner = GetOwner();
    if (!owner || owner->GetTypeId() != TYPEID_PLAYER || owner->GetMinionGUID() != GetGUID())
        return;

    for (Unit* controlled : owner->m_Controlled)
    {
        if (controlled->GetEntry() == GetEntry() && controlled->IsAlive())
        {
            owner->SetMinionGUID(controlled->GetGUID());
            owner->SetPetGUID(controlled->GetGUID());
            owner->ToPlayer()->CharmSpellInitialize();
            break;
        }
    }
}

bool Minion::IsGuardianPet() const
{
    return IsPet() || (m_Properties && m_Properties->Control == SUMMON_CATEGORY_PET);
}

std::string Minion::GetDebugInfo() const
{
    std::stringstream sstr;
    sstr << TempSummon::GetDebugInfo() << "\n"
        << std::boolalpha
        << "Owner: " << (GetOwner() ? GetOwner()->GetGUID().ToString() : "");
    return sstr.str();
}

Guardian::Guardian(SummonPropertiesEntry const* properties, Unit* owner, bool isWorldObject) : Minion(properties, owner, isWorldObject)
, m_bonusSpellDamage(0)
{
    memset(m_statFromOwner, 0, sizeof(float)*MAX_STATS);
    m_unitTypeMask |= UNIT_MASK_GUARDIAN;
    if (properties && (SummonTitle(properties->Title) == SummonTitle::Pet || properties->Control == SUMMON_CATEGORY_PET))
    {
        m_unitTypeMask |= UNIT_MASK_CONTROLABLE_GUARDIAN;
        InitCharmInfo();
    }
}

void Guardian::InitStats(WorldObject* summoner, Milliseconds duration)
{
    Minion::InitStats(summoner, duration);

    // a creature's guardian in a keystone run already has the run's creature stats from TempSummon::InitStats
    if (!TakesKeystoneRunStats(summoner))
        InitStatsForLevel(GetLevel()); // level is already initialized in TempSummon::InitStats, so use that

    if (GetOwner()->GetTypeId() == TYPEID_PLAYER && HasUnitTypeMask(UNIT_MASK_CONTROLABLE_GUARDIAN))
        m_charmInfo->InitCharmCreateSpells();

    SetReactState(REACT_AGGRESSIVE);
}

void Guardian::Update(uint32 diff)
{
    switch (GetEntry())
    {
        case PET_GHOUL:
        case PET_BLOOD_BEAST:
        case PET_RUNE_WEAPON:
        case PET_PRIMAL_EARTH_ELEMENTAL:
        case PET_GREATER_EARTH_ELEMENTAL:
        case PET_MIRROR_IMAGE:
            if (!GetOwner()->IsPlayer())
                break;
            if (m_ownerSyncTimer <= diff)
            {
                m_ownerSyncTimer = 1000;
                SyncOwnerCombatStats();
            }
            else
                m_ownerSyncTimer -= diff;
            break;
        default:
            break;
    }

    Minion::Update(diff);
}

void Guardian::SyncOwnerCombatStats()
{
    Unit const* owner = GetOwner();
    float const hastePct = GuardianStatRules::HastePct(*owner->m_unitData->ModHaste);
    if (std::abs(hastePct - m_ownerHastePct) > 0.1f)
    {
        if (m_ownerHastePct > 0.0f)
            ApplyAttackTimePercentMod(BASE_ATTACK, m_ownerHastePct, false);
        if (hastePct > 0.0f)
            ApplyAttackTimePercentMod(BASE_ATTACK, hastePct, true);
        m_ownerHastePct = hastePct;
    }
    SetModCastingSpeed(*owner->m_unitData->ModCastingSpeed);
    UpdateAttackPowerAndDamage();
}

void Guardian::MakeHunterCompanion()
{
    m_unitTypeMask |= UNIT_MASK_HUNTER_PET;
    // A hunter's companion swings the hunter pet's weapon (Pet::InitStatsForLevel, HUNTER_PET), not the creature
    // template's level damage: the owner's attack power carries its damage.
    uint8 const petLevel = GetLevel();
    SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, float(petLevel - (petLevel / 4)));
    SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, float(petLevel + (petLevel / 4)));
    UpdateAllStats();
}

void Guardian::InitSummon(WorldObject* summoner)
{
    TempSummon::InitSummon(summoner);

    if (GetOwner()->GetTypeId() == TYPEID_PLAYER
            && GetOwner()->GetMinionGUID() == GetGUID()
            && !GetOwner()->GetCharmedGUID())
    {
        GetOwner()->ToPlayer()->CharmSpellInitialize();
    }
}

std::string Guardian::GetDebugInfo() const
{
    std::stringstream sstr;
    sstr << Minion::GetDebugInfo();
    return sstr.str();
}

Puppet::Puppet(SummonPropertiesEntry const* properties, Unit* owner)
    : Minion(properties, owner, false) //maybe true?
{
    ASSERT(m_owner->GetTypeId() == TYPEID_PLAYER);
    m_unitTypeMask |= UNIT_MASK_PUPPET;
}

void Puppet::InitStats(WorldObject* summoner, Milliseconds duration)
{
    Minion::InitStats(summoner, duration);
    SetReactState(REACT_PASSIVE);
}

void Puppet::InitSummon(WorldObject* summoner)
{
    Minion::InitSummon(summoner);
    if (!SetCharmedBy(GetOwner(), CHARM_TYPE_POSSESS))
        ABORT();
}

void Puppet::Update(uint32 time)
{
    Minion::Update(time);
    //check if caster is channelling?
    if (IsInWorld())
    {
        if (!IsAlive())
        {
            UnSummon();
            /// @todo why long distance .die does not remove it
        }
    }
}
