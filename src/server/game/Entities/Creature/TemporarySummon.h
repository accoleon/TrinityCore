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

#ifndef TRINITYCORE_TEMPSUMMON_H
#define TRINITYCORE_TEMPSUMMON_H

#include "Creature.h"

enum PetEntry
{
    // Warlock pets
    PET_IMP             = 416,
    PET_FEL_HUNTER      = 691,
    PET_VOID_WALKER     = 1860,
    PET_SUCCUBUS        = 1863,
    PET_DOOMGUARD       = 18540,
    PET_FELGUARD        = 30146,
    PET_INCUBUS         = 184600,

    // Death Knight pets
    PET_GHOUL           = 26125,
    PET_LESSER_GHOUL    = 237409,
    PET_BLOOD_BEAST     = 217228,
    PET_RUNE_WEAPON     = 27893,
    PET_PRIMAL_EARTH_ELEMENTAL  = 61056,
    PET_GREATER_EARTH_ELEMENTAL = 95072,

    // Shaman pet
    PET_SPIRIT_WOLF     = 29264,

    // Mage pet
    PET_MIRROR_IMAGE    = 31216
};

struct SummonPropertiesEntry;

class TC_GAME_API TempSummon : public Creature
{
    public:
        explicit TempSummon(SummonPropertiesEntry const* properties, WorldObject* owner, bool isWorldObject);
        virtual ~TempSummon();
        void Update(uint32 diff) override;
        virtual void InitStats(WorldObject* summoner, Milliseconds duration);
        // a summon of a creature (not of a player or its pets) in an instance that holds a keystone run takes its own
        // Mythic Keystone difficulty tuning, level and stats like a spawned creature of the run, not its summoner's
        bool TakesKeystoneRunStats(WorldObject const* summoner) const;
        virtual void InitSummon(WorldObject* summoner);
        void UpdateObjectVisibilityOnCreate() override;
        void UpdateObjectVisibilityOnDestroy() override;
        virtual void UnSummon(uint32 msTime = 0);
        void RemoveFromWorld() override;
        void SetTempSummonType(TempSummonType type);
        void SaveToDB(uint32 /*mapid*/, std::vector<Difficulty> const& /*spawnDifficulties*/) override { }
        WorldObject* GetSummoner() const;
        Unit* GetSummonerUnit() const;
        Creature* GetSummonerCreatureBase() const;
        GameObject* GetSummonerGameObject() const;
        ObjectGuid GetSummonerGUID() const { return m_summonerGUID; }
        TempSummonType GetSummonType() const { return m_type; }
        Milliseconds GetTimer() const { return m_timer; }
        void RefreshTimer() { m_timer = m_lifetime; }
        void ModifyTimer(Milliseconds mod) { m_timer += mod; m_lifetime += mod; }
        Optional<uint32> GetCreatureIdVisibleToSummoner() const { return m_creatureIdVisibleToSummoner; }
        Optional<uint32> GetDisplayIdVisibleToSummoner() const { return m_displayIdVisibleToSummoner; }
        bool CanFollowOwner() const { return m_canFollowOwner; }
        void SetCanFollowOwner(bool can) { m_canFollowOwner = can; }

        bool IsDismissedOnFlyingMount() const { return !HasFlag(CREATURE_STATIC_FLAG_5_DONT_DISMISS_ON_FLYING_MOUNT); }
        void SetDontDismissOnFlyingMount(bool dontDismissOnFlyingMount) { _staticFlags.ApplyFlag(CREATURE_STATIC_FLAG_5_DONT_DISMISS_ON_FLYING_MOUNT, dontDismissOnFlyingMount); }

        bool IsAutoResummoned() const { return !HasFlag(CREATURE_STATIC_FLAG_6_DO_NOT_AUTO_RESUMMON_THIS_COMPANION_CREATURE); }
        void SetDontAutoResummon(bool dontAutoResummon) { _staticFlags.ApplyFlag(CREATURE_STATIC_FLAG_6_DO_NOT_AUTO_RESUMMON_THIS_COMPANION_CREATURE, dontAutoResummon); }

        // A summon created by a player's SPELL_AURA_LINKED_SUMMON aura (e.g. a quest follower from spell_area): it keeps up with its
        // summoner (speed, flight) and is relocated beside her after a teleport or when left behind
        bool IsLinkedSummon() const;
        void RequestLeash() { _linkedLeashPending = true; } // handled by this summon's own Update

        SummonPropertiesEntry const* const m_Properties;

        std::string GetDebugInfo() const override;

    protected:
        std::ptrdiff_t FindUsableTotemSlot(Unit const* summoner) const;

    private:
        bool IsSharingTotemSlotWith(ObjectGuid objectGuid) const;
        TempSummonType m_type;
        Milliseconds m_timer;
        Milliseconds m_lifetime;
        ObjectGuid m_summonerGUID;
        Optional<uint32> m_creatureIdVisibleToSummoner;
        Optional<uint32> m_displayIdVisibleToSummoner;
        bool m_canFollowOwner;

        void UpdateLinkedSummon(uint32 diff, Player* summoner);
        void LeashToSummoner();
        Optional<bool> _isLinkedSummon;
        bool _linkedLeashPending = false;
        uint32 _linkedUpdateTimer = 0;
        uint32 _linkedFarTimer = 0;
        bool _linkedFlying = false;
        bool _linkedLanding = false;
        bool _linkedSpeedSynced = false;
};

class TC_GAME_API Minion : public TempSummon
{
    public:
        Minion(SummonPropertiesEntry const* properties, Unit* owner, bool isWorldObject);
        void InitStats(WorldObject* summoner, Milliseconds duration) override;
        void RemoveFromWorld() override;
        void setDeathState(DeathState s) override;
        Unit* GetOwner() const { return m_owner; }
        float GetFollowAngle() const override { return m_followAngle; }
        void SetFollowAngle(float angle) { m_followAngle = angle; }

        // Warlock pets
        bool IsPetImp() const { return GetEntry() == PET_IMP; }
        bool IsPetFelhunter() const { return GetEntry() == PET_FEL_HUNTER; }
        bool IsPetVoidwalker() const { return GetEntry() == PET_VOID_WALKER; }
        bool IsPetSayaad() const { return GetEntry() == PET_SUCCUBUS || GetEntry() == PET_INCUBUS; }
        bool IsPetDoomguard() const { return GetEntry() == PET_DOOMGUARD; }
        bool IsPetFelguard() const { return GetEntry() == PET_FELGUARD; }
        bool IsWarlockPet() const { return IsPetImp() || IsPetFelhunter() || IsPetVoidwalker() || IsPetSayaad() || IsPetDoomguard() || IsPetFelguard(); }

        // Death Knight pets
        bool IsPetGhoul() const { return GetEntry() == PET_GHOUL; } // Ghoul may be guardian or pet
        bool IsLesserGhoul() const { return GetEntry() == PET_LESSER_GHOUL; } // Unholy Lesser Ghoul and Army of the Dead ghoul

        // Shaman pet
        bool IsSpiritWolf() const { return GetEntry() == PET_SPIRIT_WOLF; } // Spirit wolf from feral spirits

        bool IsGuardianPet() const;

        std::string GetDebugInfo() const override;
    protected:
        Unit* const m_owner;
        float m_followAngle;
};

class TC_GAME_API Guardian : public Minion
{
    public:
        Guardian(SummonPropertiesEntry const* properties, Unit* owner, bool isWorldObject);
        void InitStats(WorldObject* summoner, Milliseconds duration) override;
        bool InitStatsForLevel(uint8 level);
        void Update(uint32 diff) override;
        /// Takes over the owner's attack power, melee haste and casting speed as they are now.
        void SyncOwnerCombatStats();
        void InitSummon(WorldObject* summoner) override;

        bool UpdateStats(Stats stat) override;
        bool UpdateAllStats() override;
        void UpdateResistances(uint32 school) override;
        void UpdateArmor() override;
        void UpdateMaxHealth() override;
        void UpdateMaxPower(Powers power) override;
        void UpdateAttackPowerAndDamage(bool ranged = false) override;
        void UpdateDamagePhysical(WeaponAttackType attType) override;

        int32 GetBonusDamage() const { return m_bonusSpellDamage; }
        float GetBonusStatFromOwner(Stats stat) const { return m_statFromOwner[stat]; }
        float m_ownerHastePct = 0.0f;
        uint32 m_ownerSyncTimer = 0;
        void SetBonusDamage(int32 damage);
        // A stabled pet fighting beside the hunter's pet: it takes the hunter pet's attack power from the owner.
        void MakeHunterCompanion();
        std::string GetDebugInfo() const override;
    protected:
        int32   m_bonusSpellDamage;
        float   m_statFromOwner[MAX_STATS];
};

class TC_GAME_API Puppet : public Minion
{
    public:
        Puppet(SummonPropertiesEntry const* properties, Unit* owner);
        void InitStats(WorldObject* summoner, Milliseconds duration) override;
        void InitSummon(WorldObject* summoner) override;
        void Update(uint32 time) override;
};

#endif
