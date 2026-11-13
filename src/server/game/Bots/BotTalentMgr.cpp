/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#include "BotTalentMgr.h"
#include "BotEventLog.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "Log.h"
#include "Player.h"
#include "TraitMgr.h"
#include "TraitPackets.h"
#include "WorldSession.h"
#include <algorithm>
#include <limits>
#include <unordered_set>

namespace
{
// The active config's local identifier is persisted by the core. Its ordinary
// identifiers start at 1; this reserved negative value distinguishes a config
// we own from a player's previously selected build across bot relogs. Do not
// use a StarterBuild bit (that makes the core replace its entries), or its
// name (the core disallows renaming active-for-spec configs).
constexpr int32 BOT_CONFIG_IDENTIFIER = -0x424F54;

bool IsBotOwned(UF::TraitConfig const& config)
{
    return config.LocalIdentifier == BOT_CONFIG_IDENTIFIER;
}

bool IsUntouched(UF::TraitConfig const& config)
{
    if ((static_cast<TraitCombatConfigFlags>(*config.CombatConfigFlags) & TraitCombatConfigFlags::StarterBuild) != TraitCombatConfigFlags::None)
        return false;

    // Granted ranks belong to the core, not to a player-selected build.
    return std::ranges::none_of(config.Entries, [](UF::TraitEntry const& entry) { return entry.Rank > 0; });
}

WorldPackets::Traits::TraitEntry* FindEntry(WorldPackets::Traits::TraitConfig& config, int32 node, int32 entry)
{
    auto itr = std::ranges::find_if(config.Entries, [=](WorldPackets::Traits::TraitEntry const& value)
    {
        return value.TraitNodeID == node && value.TraitNodeEntryID == entry;
    });
    return itr == config.Entries.end() ? nullptr : &*itr;
}
}

BotTalentMgr* BotTalentMgr::instance()
{
    static BotTalentMgr instance;
    return &instance;
}

void BotTalentMgr::Load()
{
    _builds.clear();
    {
        std::lock_guard<std::mutex> guard(_checkedLock);
        _checked.clear();
    }

    // Core TraitMgr gets its class trees from class-category skill lines. Check
    // membership explicitly: ValidateConfig checks costs, gates and prerequisites
    // but does not reject an otherwise-valid entry from a different class tree.
    std::unordered_map<uint8, std::unordered_set<uint32>> classTrees;
    for (SkillLineXTraitTreeEntry const* relation : sSkillLineXTraitTreeStore)
    {
        SkillLineEntry const* line = sSkillLineStore.LookupEntry(relation->SkillLineID);
        if (!line || line->CategoryID != SKILL_CATEGORY_CLASS)
            continue;

        for (SkillRaceClassInfoEntry const* info : sDB2Manager.GetSkillRaceClassInfo(line->ID))
            for (uint8 charClass = 1; charClass < MAX_CLASSES; ++charClass)
                if (info->ClassMask & (1 << (charClass - 1)))
                    classTrees[charClass].insert(uint32(relation->TraitTreeID));
    }

    // Empty table is normal before the local build compiler has been run.
    PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_TALENT_BUILD));
    if (!result)
    {
        BotEvent("Debug", "startup", "talent_builds").By("framework").UInt("builds", 0).Emit();
        return;
    }

    std::unordered_set<uint32> rejected;
    uint32 rows = 0;
    do
    {
        Field* fields = result->Fetch();
        uint32 specId = fields[0].GetUInt32();
        uint32 nodeId = fields[2].GetUInt32();
        uint32 entryId = fields[3].GetUInt32();
        ++rows;

        if (rejected.contains(specId))
            continue;

        ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId);
        TraitNodeEntry const* node = sTraitNodeStore.LookupEntry(nodeId);
        WorldPackets::Traits::TraitEntry candidate;
        candidate.TraitNodeID = int32(nodeId);
        candidate.TraitNodeEntryID = int32(entryId);
        candidate.Rank = 1;
        if (nodeId > uint32(std::numeric_limits<int32>::max()) || entryId > uint32(std::numeric_limits<int32>::max())
            || !spec || !node || !classTrees[spec->ClassID].contains(node->TraitTreeID)
            || !TraitMgr::IsValidEntry(candidate))
        {
            _builds.erase(specId);
            rejected.insert(specId);
            BotEvent("Debug", "startup", "talent_builds").By("framework").Str("problem", "invalid_node").UInt("spec", specId).UInt("node", nodeId).UInt("entry", entryId).Emit();
            continue;
        }

        _builds[specId].push_back({ int32(nodeId), int32(entryId) });
    } while (result->NextRow());

    BotEvent("Debug", "startup", "talent_builds").By("framework").UInt("builds", _builds.size()).UInt("purchase_steps", rows).UInt("rejected", rejected.size()).Emit();
}

bool BotTalentMgr::HasBuild(uint32 specId) const
{
    // Read-only, like the lookup in UpdateBot: `_builds` is written by Load only.
    return _builds.find(specId) != _builds.end();
}

void BotTalentMgr::StopBot(ObjectGuid guid)
{
    std::lock_guard<std::mutex> guard(_checkedLock);
    _checked.erase(guid);
}

void BotTalentMgr::UpdateBot(Player* bot)
{
    if (!bot || !bot->GetSession() || !bot->GetSession()->IsBotSession() || bot->GetLevel() < 10)
        return;

    uint32 const specId = uint32(bot->GetPrimarySpecialization());
    auto build = _builds.find(specId);
    if (build == _builds.end())
        return;

    ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId);
    if (!spec || spec->ClassID != bot->GetClass())
        return;

    int32 const configId = bot->m_activePlayerData->ActiveCombatTraitConfigID;
    UF::TraitConfig const* existing = bot->GetTraitConfig(configId);
    if (existing && (existing->Type != AsUnderlyingType(TraitConfigType::Combat)
        || existing->ChrSpecializationID != int32(specId)
        || !(existing->CombatConfigFlags & AsUnderlyingType(TraitCombatConfigFlags::ActiveForSpec))))
        return;

    // Work on a private copy and write it back on every exit; the map is only
    // touched under the lock, never while calling into the Player.
    ObjectGuid const checkedGuid = bot->GetGUID();
    CheckedState checked;
    {
        std::lock_guard<std::mutex> guard(_checkedLock);
        checked = _checked[checkedGuid];
    }
    struct CheckedWriteBack
    {
        std::mutex& Lock;
        std::unordered_map<ObjectGuid, CheckedState>& Map;
        ObjectGuid Guid;
        CheckedState const& State;
        ~CheckedWriteBack()
        {
            std::lock_guard<std::mutex> guard(Lock);
            Map[Guid] = State;
        }
    } checkedWriteBack{ _checkedLock, _checked, checkedGuid, checked };
    if (checked.Pending)
    {
        // Changing an existing config's local identifier invokes the core's
        // asynchronous action-bar reload. Never queue the same commit twice,
        // but a role switch must not block the new spec behind the old one.
        if (checked.Spec == specId && checked.Config == configId)
        {
            if (!existing || !IsBotOwned(*existing))
                return;

            BotEvent("Combat", "spec", "talent").Bot(bot).UInt("spec", specId).UInt("ranks", 0).UInt("level", bot->GetLevel()).Str("mode", "selection").Emit();
        }
        checked.Pending = false;
    }

    if (checked.Level == bot->GetLevel() && checked.Spec == specId && checked.Config == configId)
        return;

    // The core creates empty active-for-spec configs at login. A nonempty
    // unmarked one is an existing human-selected build, not ours to edit.
    if (existing && !IsBotOwned(*existing) && !IsUntouched(*existing))
    {
        checked = { bot->GetLevel(), specId, configId, false };
        return;
    }

    if (bot->IsInCombat())
        return;

    WorldPackets::Traits::TraitConfig selection;
    if (existing)
        selection = WorldPackets::Traits::TraitConfig(*existing);
    else
    {
        selection.Type = TraitConfigType::Combat;
        selection.ChrSpecializationID = int32(specId);
        selection.CombatConfigFlags = TraitCombatConfigFlags::ActiveForSpec;
        selection.LocalIdentifier = BOT_CONFIG_IDENTIFIER;
        selection.Name = spec->Name[bot->GetSession()->GetSessionDbcLocale()];
    }

    // Core-owned grants may become available as the bot levels. Supply them
    // before validating paid ranks, just as the player's login/new-config path
    // does; the grants themselves do not count as bot-selected purchases.
    for (UF::TraitEntry const& grant : TraitMgr::GetGrantedTraitEntriesForConfig(selection, bot))
    {
        WorldPackets::Traits::TraitEntry* entry = FindEntry(selection, grant.TraitNodeID, grant.TraitNodeEntryID);
        if (!entry)
        {
            selection.Entries.emplace_back(grant);
            continue;
        }
        entry->GrantedRanks = grant.GrantedRanks;
    }

    uint32 applied = 0;
    std::unordered_map<uint64, uint32> rankInBuild;
    for (Step const& step : build->second)
    {
        uint64 const key = (uint64(uint32(step.Node)) << 32) | uint32(step.Entry);
        uint32 const targetRank = ++rankInBuild[key];
        if (WorldPackets::Traits::TraitEntry* current = FindEntry(selection, step.Node, step.Entry))
            if (current->Rank + current->GrantedRanks >= int32(targetRank))
                continue;

        WorldPackets::Traits::TraitConfig next = selection;
        WorldPackets::Traits::TraitEntry* entry = FindEntry(next, step.Node, step.Entry);
        if (!entry)
        {
            entry = &next.Entries.emplace_back();
            entry->TraitNodeID = step.Node;
            entry->TraitNodeEntryID = step.Entry;
        }
        ++entry->Rank;

        // A build interleaves class, specialization and hero trees, whose
        // currencies unlock at different levels. One unaffordable step must
        // not hide valid purchases in another tree; retry it next level.
        // Validation also checks tier gates, parents, choices and rank limits.
        if (TraitMgr::ValidateConfig(next, bot) != TraitMgr::LearnResult::Ok)
            continue;

        selection = std::move(next);
        ++applied;
    }

    checked = { bot->GetLevel(), specId, configId, false };
    if (!applied)
        return;

    if (existing)
    {
        if (!IsBotOwned(*existing))
        {
            selection.LocalIdentifier = BOT_CONFIG_IDENTIFIER;
            checked.Pending = true;
        }
        bot->UpdateTraitConfig(std::move(selection), 0, false);
        if (checked.Pending)
            return;
    }
    else
    {
        // A spec changed before its active config existed. Create it using the
        // player's normal persistence path, then explicitly activate its traits:
        // CreateTraitConfig only registers the data; it does not apply spells.
        bot->CreateTraitConfig(selection);
        bot->SetActiveCombatTraitConfigID(selection.ID);
        bot->ApplyTraitConfig(selection.ID, true);
        if (UF::TraitConfig const* created = bot->GetTraitConfig(selection.ID))
        {
            auto subtree = std::ranges::find_if(created->SubTrees, [](UF::TraitSubTreeCache const& value) { return value.Active != 0; });
            bot->SetCurrentCombatTraitConfigSubTreeID(subtree != created->SubTrees.end() ? subtree->TraitSubTreeID : 0);
        }
        checked.Config = selection.ID;
    }

    BotEvent("Combat", "spec", "talent").Bot(bot).UInt("spec", specId).UInt("ranks", applied).UInt("level", bot->GetLevel()).Str("mode", "ranks").Emit();
}
