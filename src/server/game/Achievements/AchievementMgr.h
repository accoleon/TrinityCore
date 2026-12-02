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

#ifndef __TRINITY_ACHIEVEMENTMGR_H
#define __TRINITY_ACHIEVEMENTMGR_H

#include "CriteriaHandler.h"
#include "DatabaseEnvFwd.h"
#include "Optional.h"
#include <memory>
#include <mutex>

class Guild;

struct AchievementReward
{
    uint32 TitleId[2];
    uint32 ItemId;
    uint32 SenderCreatureId;
    std::string Subject;
    std::string Body;
    uint32 MailTemplateId;
};

struct AchievementRewardLocale
{
    std::vector<std::string> Subject;
    std::vector<std::string> Body;
};

struct CompletedAchievementData
{
    std::time_t Date = std::time_t(0);
    GuidSet CompletingPlayers;
    bool Changed;
};

class TC_GAME_API AchievementMgr : public CriteriaHandler
{
public:
    AchievementMgr();
    ~AchievementMgr();

    void CheckAllAchievementCriteria(Player* referencePlayer);

    virtual void CompletedAchievement(AchievementEntry const* entry, Player* referencePlayer) = 0;
    virtual bool HasAchieved(uint32 achievementId) const;
    bool HasAchievedOnCharacter(uint32 achievementId) const;
    virtual uint32 GetAchievementPoints() const;
    virtual std::vector<uint32> GetCompletedAchievementIds() const;

protected:
    bool CanUpdateCriteriaTree(Criteria const* criteria, CriteriaTree const* tree, Player* referencePlayer) const override;
    bool CanCompleteCriteriaTree(CriteriaTree const* tree) override;
    void CompletedCriteriaTree(CriteriaTree const* tree, Player* referencePlayer) override;
    void AfterCriteriaTreeUpdate(CriteriaTree const* tree, Player* referencePlayer) override;

    bool IsCompletedAchievement(AchievementEntry const* entry);

    bool RequiredAchievementSatisfied(uint32 achievementId) const override;

protected:
    std::unordered_map<uint32, CompletedAchievementData> _completedAchievements;
    uint32 _achievementPoints;
};

struct WarbandCriteriaProgress
{
    uint64 Counter = 0;
    std::time_t Date = std::time_t(0);
    bool Changed = false;
};

/// The account-flagged achievements (ACHIEVEMENT_FLAG_ACCOUNT) and account criteria progress (CRITERIA_FLAG_CU_ACCOUNT)
/// of one Battle.net account: one object per account, shared by every online character of it (each in its own map
/// thread), so every method locks. Rows live in the auth tables `battlenet_account_achievement` and
/// `battlenet_account_achievement_progress`; a write only ever grows a row.
class TC_GAME_API WarbandAchievementData
{
public:
    explicit WarbandAchievementData(uint32 battlenetAccountId) : _battlenetAccountId(battlenetAccountId) { }

    WarbandAchievementData(WarbandAchievementData const&) = delete;
    WarbandAchievementData& operator=(WarbandAchievementData const&) = delete;

    uint32 GetBattlenetAccountId() const { return _battlenetAccountId; }

    void LoadFromDB(PreparedQueryResult achievementResult, PreparedQueryResult criteriaResult);

    bool HasAchieved(uint32 achievementId) const;
    std::vector<std::pair<uint32, std::time_t>> GetCompletedAchievements() const;
    /// Adds the achievement and queues its auth row. False when the warband already held it, so of two characters
    /// completing it at once in different map threads exactly one earns it.
    bool AddCompletedAchievement(uint32 achievementId, std::time_t date);

    Optional<WarbandCriteriaProgress> GetCriteriaProgress(uint32 criteriaId) const;
    std::vector<std::pair<uint32, WarbandCriteriaProgress>> GetAllCriteriaProgress() const;
    /// Applies one character's progress change: SET and HIGHEST keep the larger value, ACCUMULATE adds the delta.
    /// Returns the new counter when it changed.
    Optional<uint64> UpdateCriteriaProgress(uint32 criteriaId, uint64 changeValue, ProgressType progressType, std::time_t date);
    /// Login backfill of a character's stored counter: keeps the larger value. True when it raised the counter.
    bool MergeCriteriaProgress(uint32 criteriaId, uint64 counter, std::time_t date);
    /// Queues the changed progress rows in one async auth transaction.
    void SaveChangedProgress();

    /// A criteria whose progress is kept per Battle.net account: it feeds an account achievement and is not a
    /// timed or started/failed run (those stay per character, see GetCriteriaCounter).
    static bool IsWarbandCriteria(Criteria const* criteria);

private:
    uint32 const _battlenetAccountId;
    mutable std::mutex _lock;
    std::unordered_map<uint32, std::time_t> _completedAchievements;
    std::unordered_map<uint32, WarbandCriteriaProgress> _criteriaProgress;
};

/// One WarbandAchievementData per Battle.net account, read from the auth tables when the first character of the
/// account logs in and kept for the rest of the worldserver run: a later login (another game account of the same
/// Battle.net account, or a relog) reuses the in-memory copy and never reads a row an async save has not committed.
class TC_GAME_API WarbandAchievementRegistry
{
    WarbandAchievementRegistry() = default;

public:
    static WarbandAchievementRegistry* Instance();

    std::shared_ptr<WarbandAchievementData> Acquire(uint32 battlenetAccountId);

private:
    std::mutex _lock;
    std::unordered_map<uint32, std::shared_ptr<WarbandAchievementData>> _accounts;
};

#define sWarbandAchievementRegistry WarbandAchievementRegistry::Instance()

class TC_GAME_API PlayerAchievementMgr : public AchievementMgr
{
public:
    explicit PlayerAchievementMgr(Player* owner);

    void Reset() override;

    static void DeleteFromDB(ObjectGuid const& guid);
    void LoadFromDB(PreparedQueryResult achievementResult, PreparedQueryResult criteriaResult);
    void SaveToDB(CharacterDatabaseTransaction trans);

    void SendAllData(Player const* receiver) const override;
    void SendAchievementInfo(Player* receiver, uint32 achievementId = 0) const;

    void CompletedAchievement(AchievementEntry const* entry, Player* referencePlayer) override;

    bool HasAchieved(uint32 achievementId) const override;
    uint32 GetAchievementPoints() const override;
    std::vector<uint32> GetCompletedAchievementIds() const override;

    using CriteriaHandler::ModifierTreeSatisfied;
    bool ModifierTreeSatisfied(uint32 modifierTreeId) const;

protected:
    Optional<uint64> GetCriteriaCounter(Criteria const* criteria, CriteriaTree const* tree) override;
    void OnCriteriaProgressChanged(Criteria const* criteria, uint64 changeValue, ProgressType progressType, CriteriaProgress const& progress) override;

    void SendCriteriaUpdate(Criteria const* entry, CriteriaProgress const* progress, Seconds timeElapsed, bool timedCompleted) const override;
    void SendCriteriaProgressRemoved(uint32 criteriaId) override;

    void SendAchievementEarned(AchievementEntry const* achievement) const;

    void SendPacket(WorldPacket const* data) const override;

    std::string GetOwnerInfo() const override;
    CriteriaList const& GetCriteriaByType(CriteriaType type, uint32 asset) const override;

private:
    bool IsWarbandAchievement(AchievementEntry const* achievement) const;
    void ApplyTitleReward(AchievementEntry const* achievement);
    Optional<uint64> GetWarbandCounter(Criteria const* criteria) const;

    Player* _owner;
    std::shared_ptr<WarbandAchievementData> _warband;
};

class TC_GAME_API GuildAchievementMgr : public AchievementMgr
{
public:
    explicit GuildAchievementMgr(Guild* owner);

    void Reset() override;

    static void DeleteFromDB(ObjectGuid const& guid);
    void LoadFromDB(PreparedQueryResult achievementResult, PreparedQueryResult criteriaResult);
    void SaveToDB(CharacterDatabaseTransaction trans);

    void SendAllData(Player const* receiver) const override;
    void SendAchievementInfo(Player* receiver, uint32 achievementId = 0) const;
    void SendAllTrackedCriterias(Player* receiver, std::set<uint32> const& trackedCriterias) const;
    void SendAchievementMembers(Player* receiver, uint32 achievementId) const;

    void CompletedAchievement(AchievementEntry const* entry, Player* referencePlayer) override;

protected:
    void SendCriteriaUpdate(Criteria const* entry, CriteriaProgress const* progress, Seconds timeElapsed, bool timedCompleted) const override;
    void SendCriteriaProgressRemoved(uint32 criteriaId) override;

    void SendAchievementEarned(AchievementEntry const* achievement) const;

    void SendPacket(WorldPacket const* data) const override;

    std::string GetOwnerInfo() const override;
    CriteriaList const& GetCriteriaByType(CriteriaType type, uint32 asset) const override;

private:
    Guild* _owner;
};

class TC_GAME_API AchievementGlobalMgr
{
    AchievementGlobalMgr();
    ~AchievementGlobalMgr();

public:
    AchievementGlobalMgr(AchievementGlobalMgr const&) = delete;
    AchievementGlobalMgr(AchievementGlobalMgr&&) = delete;

    AchievementGlobalMgr& operator=(AchievementGlobalMgr const&) = delete;
    AchievementGlobalMgr& operator=(AchievementGlobalMgr&&) = delete;

    static AchievementGlobalMgr* Instance();

    std::vector<AchievementEntry const*> const* GetAchievementByReferencedId(uint32 id) const;
    AchievementReward const* GetAchievementReward(AchievementEntry const* achievement) const;
    AchievementRewardLocale const* GetAchievementRewardLocale(AchievementEntry const* achievement) const;

    bool IsRealmCompleted(AchievementEntry const* achievement) const;
    void SetRealmCompleted(AchievementEntry const* achievement);

    void LoadAchievementReferenceList();
    void LoadAchievementScripts();
    void LoadCompletedAchievements();
    void LoadRewards();
    void LoadRewardLocales();

    uint32 GetAchievementScriptId(uint32 achievementId) const;

private:
    // store achievements by referenced achievement id to speed up lookup
    std::unordered_map<uint32, std::vector<AchievementEntry const*>> _achievementListByReferencedId;

    // store realm first achievements
    // SystemTimePoint::min() is a placeholder value for realm firsts not yet completed
    // SystemTimePoint::max() is a value assigned to realm firsts complete before worldserver started
    std::unordered_map<uint32 /*achievementId*/, SystemTimePoint /*completionTime*/> _allCompletedAchievements;

    std::unordered_map<uint32, AchievementReward> _achievementRewards;
    std::unordered_map<uint32, AchievementRewardLocale> _achievementRewardLocales;
    std::unordered_map<uint32, uint32> _achievementScripts;
};

#define sAchievementMgr AchievementGlobalMgr::Instance()

#endif
