/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#include "BotDb.h"
#include "BotTalentMgr.h"
#include "BotEventLog.h"
#include "CryptoHash.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "Log.h"
#include "Player.h"
#include "TraitMgr.h"
#include "TraitPackets.h"
#include "World.h"
#include "WorldSession.h"
#include "MapUtils.h"
#include "StringFormat.h"
#include "Util.h"
#include <algorithm>
#include <cctype>
#include <limits>
#include <map>
#include <mutex>
#include <set>
#include <unordered_map>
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

// The client's talent loadout export string (Blizzard_ClassTalentImportExport,
// version 2): base64 characters of 6 bits each, read least-significant bit
// first; a multi-bit field is little-endian across them.
class ExportBitReader
{
public:
    explicit ExportBitReader(std::string_view text)
    {
        static constexpr std::string_view Alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        for (char c : text)
        {
            std::size_t const value = Alphabet.find(c);
            if (value == std::string_view::npos)
            {
                Invalid = true;
                return;
            }
            _values.push_back(uint8(value));
        }
    }

    uint32 Read(uint32 bits)
    {
        uint32 value = 0;
        for (uint32 i = 0; i < bits; ++i, ++_pos)
        {
            std::size_t const index = _pos / 6;
            if (index >= _values.size())
            {
                Overrun = true;
                return 0;
            }
            value |= uint32((_values[index] >> (_pos % 6)) & 1) << i;
        }
        return value;
    }

    std::size_t BitsLeft() const { return _values.size() * 6 > _pos ? _values.size() * 6 - _pos : 0; }

    bool Invalid = false;
    bool Overrun = false;

private:
    std::vector<uint8> _values;
    std::size_t _pos = 0;
};

struct DecodedExport
{
    std::vector<std::pair<int32, int32>> Ranks;   // one (node, entry) per paid rank, node id order
    uint32 Selected = 0;
    uint32 Purchased = 0;
    uint32 Granted = 0;
    uint32 HeroSubTree = 0;
    std::map<uint32, uint32> SelectedBySubTree;   // TraitSubTreeID -> selected nodes (0 = class/spec)
    std::size_t BitsLeft = 0;
    std::string Error;
};

// Every TraitNode of the class tree in ascending node id: isSelected 1 bit; if
// selected, isPurchased 1 bit (selected and not purchased = granted, no
// purchase); if purchased, isPartiallyRanked 1 bit (then the rank in 6 bits,
// else the node's maximum) and isChoiceNode 1 bit (then the entry index in 2
// bits, in TraitNodeXTraitNodeEntry.Index order).
DecodedExport DecodeExportString(std::string_view text, uint32 specId, uint32 treeId)
{
    DecodedExport out;
    ExportBitReader reader(text);
    if (reader.Invalid)
    {
        out.Error = "bad_character";
        return out;
    }

    uint32 const version = reader.Read(8);
    uint32 const exportSpec = reader.Read(16);
    for (uint32 i = 0; i < 16; ++i)
        reader.Read(8);   // tree hash; zeros in a hand-made string, not checked
    if (version != 2)
    {
        out.Error = Trinity::StringFormat("version_{}", version);
        return out;
    }
    if (exportSpec != specId)
    {
        out.Error = Trinity::StringFormat("spec_{}", exportSpec);
        return out;
    }

    std::vector<TraitNodeEntry const*> nodes;
    for (TraitNodeEntry const* node : sTraitNodeStore)
        if (node->TraitTreeID == treeId)
            nodes.push_back(node);
    std::ranges::sort(nodes, {}, &TraitNodeEntry::ID);

    std::unordered_map<uint32, std::vector<std::pair<int32, int32>>> nodeEntries;   // node -> (Index, entry)
    for (TraitNodeXTraitNodeEntryEntry const* link : sTraitNodeXTraitNodeEntryStore)
        nodeEntries[link->TraitNodeID].emplace_back(link->Index, link->TraitNodeEntryID);
    for (auto& [nodeId, entries] : nodeEntries)
        std::ranges::sort(entries);

    std::vector<uint32> heroNodes;   // purchased nodes' subtrees, checked against the selection below
    for (TraitNodeEntry const* node : nodes)
    {
        if (!reader.Read(1))
            continue;
        ++out.Selected;
        ++out.SelectedBySubTree[uint32(node->TraitSubTreeID)];
        if (!reader.Read(1))
        {
            ++out.Granted;
            continue;
        }

        ++out.Purchased;
        bool const partial = reader.Read(1) != 0;
        uint32 const partialRank = partial ? reader.Read(6) : 0;
        bool const choice = reader.Read(1) != 0;
        uint32 const choiceIndex = choice ? reader.Read(2) : 0;
        if (reader.Overrun)
            break;

        auto entriesItr = nodeEntries.find(node->ID);
        if (entriesItr == nodeEntries.end() || entriesItr->second.empty())
        {
            out.Error = Trinity::StringFormat("node_{}_no_entry", node->ID);
            return out;
        }
        std::vector<std::pair<int32, int32>> const& entries = entriesItr->second;

        if (node->GetType() == TraitNodeType::Tiered)
        {
            // One rank count over the entries in Index order.
            int32 total = 0;
            for (auto const& [index, entryId] : entries)
                if (TraitNodeEntryEntry const* entry = sTraitNodeEntryStore.LookupEntry(entryId))
                    total += entry->MaxRanks;
            int32 want = partial ? int32(partialRank) : total;
            if (want <= 0 || want > total)
            {
                out.Error = Trinity::StringFormat("node_{}_rank_{}", node->ID, want);
                return out;
            }
            for (auto const& [index, entryId] : entries)
            {
                TraitNodeEntryEntry const* entry = sTraitNodeEntryStore.LookupEntry(entryId);
                for (int32 r = 0; entry && r < entry->MaxRanks && want > 0; ++r, --want)
                    out.Ranks.emplace_back(int32(node->ID), entryId);
            }
        }
        else
        {
            if (choiceIndex >= entries.size())
            {
                out.Error = Trinity::StringFormat("node_{}_choice_{}", node->ID, choiceIndex);
                return out;
            }
            int32 const entryId = entries[choiceIndex].second;
            TraitNodeEntryEntry const* entry = sTraitNodeEntryStore.LookupEntry(entryId);
            int32 const want = !entry ? 0 : partial ? int32(partialRank) : entry->MaxRanks;
            if (!entry || want <= 0 || want > entry->MaxRanks)
            {
                out.Error = Trinity::StringFormat("node_{}_rank_{}", node->ID, want);
                return out;
            }
            if (node->GetType() == TraitNodeType::SubTreeSelection)
                out.HeroSubTree = uint32(entry->TraitSubTreeID);
            for (int32 r = 0; r < want; ++r)
                out.Ranks.emplace_back(int32(node->ID), entryId);
        }

        if (node->TraitSubTreeID)
            heroNodes.push_back(uint32(node->TraitSubTreeID));
    }

    if (reader.Overrun)
    {
        out.Error = "truncated";
        return out;
    }
    for (uint32 subTree : heroNodes)
    {
        if (subTree != out.HeroSubTree)
        {
            out.Error = Trinity::StringFormat("hero_node_in_subtree_{}_selected_{}", subTree, out.HeroSubTree);
            return out;
        }
    }
    out.BitsLeft = reader.BitsLeft();
    return out;
}

// The writer of ExportBitReader's format: 6-bit base64 characters filled least-significant bit first.
class ExportBitWriter
{
public:
    void Write(uint32 value, uint32 bits)
    {
        for (uint32 i = 0; i < bits; ++i)
            _bits.push_back(uint8((value >> i) & 1));
    }

    std::string Text() const
    {
        static constexpr std::string_view Alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string out;
        for (std::size_t i = 0; i < _bits.size(); i += 6)
        {
            uint32 value = 0;
            for (std::size_t j = 0; j < 6 && i + j < _bits.size(); ++j)
                value |= uint32(_bits[i + j]) << j;
            out += Alphabet[value];
        }
        return out;
    }

private:
    std::vector<uint8> _bits;
};

// The (node, entry) ranks the core grants a character of the spec for free: the Granted conditions on a node, its
// groups or an entry whose specialization set holds the spec, on a node whose Visible and Available conditions the
// spec meets (an IsSufficient condition that passes settles its kind; quest, level, currency and rank conditions are
// taken as met). The same rule as tools/stage-library's Talents.granted_ranks.
std::map<std::pair<int32, int32>, int32> GrantedRanks(uint32 specId, uint32 treeId)
{
    std::unordered_map<uint32, std::vector<TraitCondEntry const*>> nodeConds, entryConds, groupConds, nodeGroupConds;
    for (TraitNodeXTraitCondEntry const* link : sTraitNodeXTraitCondStore)
        if (TraitCondEntry const* cond = sTraitCondStore.LookupEntry(link->TraitCondID))
            nodeConds[link->TraitNodeID].push_back(cond);
    for (TraitNodeEntryXTraitCondEntry const* link : sTraitNodeEntryXTraitCondStore)
        if (TraitCondEntry const* cond = sTraitCondStore.LookupEntry(link->TraitCondID))
            entryConds[link->TraitNodeEntryID].push_back(cond);
    for (TraitNodeGroupXTraitCondEntry const* link : sTraitNodeGroupXTraitCondStore)
        if (TraitCondEntry const* cond = sTraitCondStore.LookupEntry(link->TraitCondID))
            groupConds[link->TraitNodeGroupID].push_back(cond);
    for (TraitNodeGroupXTraitNodeEntry const* link : sTraitNodeGroupXTraitNodeStore)
        if (auto itr = groupConds.find(link->TraitNodeGroupID); itr != groupConds.end())
            nodeGroupConds[uint32(link->TraitNodeID)].insert(nodeGroupConds[uint32(link->TraitNodeID)].end(), itr->second.begin(), itr->second.end());

    auto passes = [&](TraitCondEntry const* cond) { return !cond->SpecSetID || sDB2Manager.IsSpecSetMember(cond->SpecSetID, specId); };
    static std::vector<TraitCondEntry const*> const None;
    auto conds = [](auto const& map, uint32 key) -> std::vector<TraitCondEntry const*> const&
    {
        auto itr = map.find(key);
        return itr == map.end() ? None : itr->second;
    };
    auto meets = [&](uint32 node, uint32 entry, TraitConditionType kind)
    {
        bool failed = false;
        for (std::vector<TraitCondEntry const*> const* source : { &conds(nodeConds, node), &conds(nodeGroupConds, node), &conds(entryConds, entry) })
            for (TraitCondEntry const* cond : *source)
            {
                if (cond->GetCondType() != kind)
                    continue;
                if (!passes(cond))
                    failed = true;
                else if (cond->GetFlags().HasFlag(TraitCondFlags::IsSufficient))
                    return true;
            }
        return !failed;
    };

    std::map<std::pair<int32, int32>, int32> out;
    for (TraitNodeXTraitNodeEntryEntry const* link : sTraitNodeXTraitNodeEntryStore)
    {
        TraitNodeEntry const* node = sTraitNodeStore.LookupEntry(link->TraitNodeID);
        if (!node || node->TraitTreeID != treeId)
            continue;
        uint32 const entry = uint32(link->TraitNodeEntryID);
        if (!meets(node->ID, entry, TraitConditionType::Visible) || !meets(node->ID, entry, TraitConditionType::Available))
            continue;
        int32 granted = 0;
        for (std::vector<TraitCondEntry const*> const* source : { &conds(entryConds, entry), &conds(nodeConds, node->ID), &conds(nodeGroupConds, node->ID) })
            for (TraitCondEntry const* cond : *source)
                if (cond->GetCondType() == TraitConditionType::Granted && passes(cond))
                    granted += cond->GrantedRanks;
        if (granted > 0)
        {
            TraitNodeEntryEntry const* nodeEntry = sTraitNodeEntryStore.LookupEntry(entry);
            out[{ int32(node->ID), int32(entry) }] = nodeEntry ? std::min(granted, nodeEntry->MaxRanks) : granted;
        }
    }
    return out;
}

std::string SubTreeCounts(std::map<uint32, uint32> const& counts)
{
    std::string text;
    for (auto const& [subTree, count] : counts)
        text += Trinity::StringFormat("{}{}:{}", text.empty() ? "" : ",", subTree, count);
    return text;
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

    _classTree.clear();
    for (auto const& [charClass, trees] : classTrees)
        if (trees.size() == 1)
            _classTree[charClass] = *trees.begin();

    // Empty table is normal before the local build compiler has been run.
    auto loadSpecBuilds = [&]()
    {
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
    };
    loadSpecBuilds();

    // Named builds: a client export string per row, decoded against the spec's
    // class tree. A string that does not decode is refused whole.
    _named.clear();
    if (PreparedQueryResult named = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_TALENT_NAMED_BUILD)))
    {
        do
        {
            Field* fields = named->Fetch();
            NamedBuild build;
            build.Info.Name = fields[0].GetString();
            build.Info.Spec = fields[1].GetUInt32();
            std::string const exportString = fields[2].GetString();
            build.Info.Source = fields[3].GetString();

            ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(build.Info.Spec);
            std::unordered_set<uint32> const* trees = spec ? Trinity::Containers::MapGetValuePtr(classTrees, spec->ClassID) : nullptr;
            if (!trees || trees->size() != 1)
            {
                BotEvent("Debug", "startup", "talent_named_build").By("framework").Str("build", build.Info.Name).UInt("spec", build.Info.Spec)
                    .Str("problem", !trees ? "no_class_tree" : "several_class_trees").Emit();
                continue;
            }
            uint32 const treeId = *trees->begin();

            DecodedExport decoded = DecodeExportString(exportString, build.Info.Spec, treeId);
            if (decoded.Error.empty())
            {
                for (auto const& [node, entry] : decoded.Ranks)
                {
                    WorldPackets::Traits::TraitEntry candidate;
                    candidate.TraitNodeID = node;
                    candidate.TraitNodeEntryID = entry;
                    candidate.Rank = 1;
                    if (!TraitMgr::IsValidEntry(candidate))
                    {
                        decoded.Error = Trinity::StringFormat("invalid_entry_{}_{}", node, entry);
                        break;
                    }
                    build.Steps.push_back({ node, entry });
                }
            }

            BotEvent event("Debug", "startup", "talent_named_build");
            event.By("framework").Str("build", build.Info.Name).UInt("spec", build.Info.Spec).UInt("tree", treeId)
                .UInt("selected", decoded.Selected).UInt("purchased", decoded.Purchased).UInt("granted", decoded.Granted)
                .UInt("ranks", decoded.Ranks.size()).UInt("hero_subtree", decoded.HeroSubTree)
                .UInt("hero_nodes", decoded.SelectedBySubTree[decoded.HeroSubTree])
                .Str("selected_by_subtree", SubTreeCounts(decoded.SelectedBySubTree)).UInt("bits_left", decoded.BitsLeft);
            if (!decoded.Error.empty())
            {
                event.Str("problem", decoded.Error).Emit();
                continue;
            }
            event.Emit();

            build.Info.HeroSubTree = decoded.HeroSubTree;
            build.Info.Ranks = uint32(build.Steps.size());
            _named.push_back(std::move(build));
        } while (named->NextRow());
    }

    {
        std::lock_guard<std::mutex> guard(_checkedLock);
        _overrides.clear();
        if (PreparedQueryResult overrides = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_TALENT_OVERRIDE)))
        {
            do
            {
                Field* fields = overrides->Fetch();
                std::string const value = fields[1].GetString();
                _overrides[ObjectGuid::Create<HighGuid::Player>(fields[0].GetUInt64())] = value;
                // An override that names no build is an export string: decoded for the spec its header names.
                if (!FindNamed(value) && !_exports.contains(value))
                    for (ChrSpecializationEntry const* spec : sChrSpecializationStore)
                    {
                        std::vector<Step> steps;
                        std::string error;
                        if (spec->ClassID && DecodeExport(value, spec->ID, steps, error))
                        {
                            _exports[value] = { spec->ID, std::move(steps) };
                            break;
                        }
                    }
            } while (overrides->NextRow());
        }
    }
    std::size_t overrideCount = 0;
    {
        std::lock_guard<std::mutex> guard(_checkedLock);
        overrideCount = _overrides.size();
    }
    BotEvent("Debug", "startup", "talent_named_builds").By("framework").UInt("builds", _named.size()).UInt("overrides", overrideCount).Emit();
}

bool BotTalentMgr::HasBuild(uint32 specId) const
{
    // Read-only, like the lookup in UpdateBot: `_builds` is written by Load only.
    return _builds.find(specId) != _builds.end();
}

BotTalentMgr::NamedBuild const* BotTalentMgr::FindNamed(std::string_view name) const
{
    auto itr = std::ranges::find_if(_named, [&](NamedBuild const& build) { return StringEqualI(build.Info.Name, name); });
    return itr == _named.end() ? nullptr : &*itr;
}

BotTalentMgr::NamedBuild const* BotTalentMgr::FindDefaultNamed(uint32 specId) const
{
    constexpr std::string_view suffix = "-default";
    auto itr = std::ranges::find_if(_named, [&](NamedBuild const& build)
    {
        return build.Info.Spec == specId && build.Info.Name.size() > suffix.size()
            && StringEqualI(std::string_view(build.Info.Name).substr(build.Info.Name.size() - suffix.size()), suffix);
    });
    return itr == _named.end() ? nullptr : &*itr;
}

std::vector<BotTalentMgr::NamedBuildInfo> BotTalentMgr::GetNamedBuilds(uint32 specId) const
{
    std::vector<NamedBuildInfo> builds;
    for (NamedBuild const& build : _named)
        if (!specId || build.Info.Spec == specId)
            builds.push_back(build.Info);
    return builds;
}

bool BotTalentMgr::FindNamedBuild(std::string_view name, NamedBuildInfo* info) const
{
    NamedBuild const* build = FindNamed(name);
    if (build && info)
        *info = build->Info;
    return build != nullptr;
}

std::string BotTalentMgr::BuildKey(Player const* bot) const
{
    std::string build;
    {
        std::lock_guard<std::mutex> guard(_checkedLock);
        auto const itr = _checked.find(bot->GetGUID());
        if (itr == _checked.end() || itr->second.Spec != uint32(bot->GetPrimarySpecialization()))
            return std::string();
        build = itr->second.Build;
    }
    if (build.empty() || build == "spec")
        return std::string();
    if (FindNamed(build))
        return build;
    // The projections of a party's damage ask for the key of each member several times a second; the text of a build names its key.
    constexpr std::size_t KEYS_MAX = 1024;
    thread_local std::unordered_map<std::string, std::string> keys;
    if (auto const itr = keys.find(build); itr != keys.end())
        return itr->second;
    std::string hex = ByteArrayToHexStr(Trinity::Crypto::SHA1::GetDigestOf(build));
    std::transform(hex.begin(), hex.end(), hex.begin(), [](char c) { return char(std::tolower(uint8(c))); });
    if (keys.size() >= KEYS_MAX)
        keys.clear();
    return keys[build] = "export:" + hex.substr(0, 8);
}

std::string BotTalentMgr::GetOverride(ObjectGuid guid)
{
    std::lock_guard<std::mutex> guard(_checkedLock);
    auto itr = _overrides.find(guid);
    return itr == _overrides.end() ? std::string() : itr->second;
}

void BotTalentMgr::SetOverride(ObjectGuid guid, std::string const& name)
{
    {
        std::lock_guard<std::mutex> guard(_checkedLock);
        if (name.empty())
            _overrides.erase(guid);
        else
            _overrides[guid] = name;
        // The new build is due until the bot's next pass has read it.
        _due.erase(guid);
    }

    if (name.empty())
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_BOT_TALENT_OVERRIDE);
        stmt->setUInt64(0, guid.GetCounter());
        BotDb::Execute(stmt);
    }
    else
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_BOT_TALENT_OVERRIDE);
        stmt->setUInt64(0, guid.GetCounter());
        stmt->setString(1, name);
        BotDb::Execute(stmt);
    }
}

void BotTalentMgr::StopBot(ObjectGuid guid)
{
    std::lock_guard<std::mutex> guard(_checkedLock);
    _checked.erase(guid);
    _due.erase(guid);
}

std::size_t BotTalentMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    std::lock_guard<std::mutex> guard(_checkedLock);
    kept = _overrides.count(guid);
    return _checked.count(guid) + _due.count(guid);
}

bool BotTalentMgr::HasPendingChange(Player const* bot) const
{
    if (!bot || !bot->GetSession() || !bot->GetSession()->IsBotSession() || bot->GetLevel() < 10)
        return false;

    int32 const configId = bot->m_activePlayerData->ActiveCombatTraitConfigID;
    DueState due;
    {
        std::lock_guard<std::mutex> guard(_checkedLock);
        auto itr = _due.find(bot->GetGUID());
        if (itr == _due.end())
            return true;
        due = itr->second;
    }

    // A level, spec or config the pass has not read yet may carry new ranks.
    if (due.Level != bot->GetLevel() || due.Spec != uint32(bot->GetPrimarySpecialization()) || due.Config != configId)
        return true;
    if (!due.Due)
        return false;

    // A commit is applied once the core has loaded its action bars and stamped the config ours, which can happen
    // between the pass and this read.
    if (due.Commit)
        if (UF::TraitConfig const* existing = bot->GetTraitConfig(configId); existing && IsBotOwned(*existing))
            return false;
    return true;
}

void BotTalentMgr::UpdateBot(Player* bot)
{
    if (!bot || !bot->GetSession() || !bot->GetSession()->IsBotSession() || bot->GetLevel() < 10)
        return;

    uint32 const specId = uint32(bot->GetPrimarySpecialization());
    ObjectGuid const checkedGuid = bot->GetGUID();

    // What this pass leaves due, recorded against the level, spec and active config it ends on, on every return.
    DueState due{ bot->GetLevel(), specId, 0, false, false };
    struct DueWriteBack
    {
        std::mutex& Lock;
        std::unordered_map<ObjectGuid, DueState>& Map;
        ObjectGuid Guid;
        Player const* Bot;
        DueState& State;
        ~DueWriteBack()
        {
            State.Config = Bot->m_activePlayerData->ActiveCombatTraitConfigID;
            std::lock_guard<std::mutex> guard(Lock);
            Map[Guid] = State;
        }
    } dueWriteBack{ _checkedLock, _due, checkedGuid, bot, due };

    // Work on private copies; the maps are only touched under the lock, never
    // while calling into the Player.
    CheckedState checked;
    std::string overrideName;
    {
        std::lock_guard<std::mutex> guard(_checkedLock);
        auto checkedItr = _checked.find(checkedGuid);
        if (checkedItr != _checked.end())
            checked = checkedItr->second;
        auto overrideItr = _overrides.find(checkedGuid);
        if (overrideItr != _overrides.end())
            overrideName = overrideItr->second;
    }

    // A named build applies only while the bot's primary spec is the build's;
    // otherwise the spec's own build does.
    NamedBuild const* named = overrideName.empty() ? nullptr : FindNamed(overrideName);
    if (named && named->Info.Spec != specId)
        named = nullptr;

    // An override that names no build is an export string (`SetExportOverride`), applied while the spec is its own.
    std::vector<Step> exportSteps;
    bool exported = false;
    if (!named && !overrideName.empty())
    {
        std::lock_guard<std::mutex> guard(_checkedLock);
        if (auto itr = _exports.find(overrideName); itr != _exports.end() && itr->second.first == specId)
        {
            exportSteps = itr->second.second;
            exported = true;
        }
    }

    // Without an override, the spec's default named build replaces the compiled leveling build at the
    // maximum level, and stands in for it at every level when the spec has none.
    auto const compiled = _builds.find(specId);
    if (!named && overrideName.empty())
        if (NamedBuild const* fallback = FindDefaultNamed(specId))
            if (compiled == _builds.end() || bot->GetLevel() >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
                named = fallback;

    std::vector<Step> const* steps = nullptr;
    if (named)
        steps = &named->Steps;
    else if (exported)
        steps = &exportSteps;
    else if (compiled != _builds.end())
        steps = &compiled->second;
    if (!steps)
        return;
    std::string const buildName = named ? named->Info.Name : exported ? overrideName : std::string("spec");
    char const* const mode = named ? "named" : exported ? "export" : "spec";

    ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId);
    if (!spec || spec->ClassID != bot->GetClass())
        return;

    int32 const configId = bot->m_activePlayerData->ActiveCombatTraitConfigID;
    UF::TraitConfig const* existing = bot->GetTraitConfig(configId);
    if (existing && (existing->Type != AsUnderlyingType(TraitConfigType::Combat)
        || existing->ChrSpecializationID != int32(specId)
        || !(existing->CombatConfigFlags & AsUnderlyingType(TraitCombatConfigFlags::ActiveForSpec))))
        return;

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
            {
                due.Due = due.Commit = true;
                return;
            }

            BotEvent("Combat", "spec", "talent").Bot(bot).UInt("spec", specId).UInt("ranks", 0).UInt("level", bot->GetLevel())
                .Str("mode", mode).Str("build", checked.Build).Str("phase", "selection").Emit();
        }
        checked.Pending = false;
    }

    if (checked.Level == bot->GetLevel() && checked.Spec == specId && checked.Config == configId && checked.Build == buildName)
        return;

    // The core creates empty active-for-spec configs at login. A nonempty
    // unmarked one is an existing human-selected build, not ours to edit.
    if (existing && !IsBotOwned(*existing) && !IsUntouched(*existing))
    {
        checked = { bot->GetLevel(), specId, configId, false, buildName, UINT32_MAX, 0 };
        return;
    }

    if (bot->IsInCombat())
    {
        due.Due = true;
        return;
    }

    // The build's rank per (node, entry). A paid rank the build does not have
    // (the previous build's, after `.bots talents` or a clear) means the paid
    // ranks are rebuilt from the grants plus this build only.
    std::unordered_map<uint64, int32> wanted;
    for (Step const& step : *steps)
        ++wanted[(uint64(uint32(step.Node)) << 32) | uint32(step.Entry)];
    bool replace = false;
    if (existing)
        for (UF::TraitEntry const& entry : existing->Entries)
            if (entry.Rank > 0)
                if (int32 const* want = Trinity::Containers::MapGetValuePtr(wanted, (uint64(uint32(entry.TraitNodeID)) << 32) | uint32(entry.TraitNodeEntryID));
                    !want || *want < entry.Rank)
                    replace = true;

    WorldPackets::Traits::TraitConfig selection;
    if (existing)
    {
        selection = WorldPackets::Traits::TraitConfig(*existing);
        if (replace)
        {
            // Keep the subtree records (ValidateConfig marks them inactive and
            // refills the ones that still have entries), so the old hero tree
            // is deactivated rather than left active in the player's fields.
            selection.Entries.clear();
            for (WorldPackets::Traits::TraitSubTreeCache& subTree : selection.SubTrees)
                subTree.Entries.clear();
        }
    }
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
    auto mergeGrants = [&](WorldPackets::Traits::TraitConfig& config)
    {
        bool added = false;
        for (UF::TraitEntry const& grant : TraitMgr::GetGrantedTraitEntriesForConfig(config, bot))
        {
            WorldPackets::Traits::TraitEntry* entry = FindEntry(config, grant.TraitNodeID, grant.TraitNodeEntryID);
            if (!entry)
            {
                config.Entries.emplace_back(grant);
                added = true;
                continue;
            }
            if (entry->GrantedRanks != grant.GrantedRanks)
                added = true;
            entry->GrantedRanks = grant.GrantedRanks;
        }
        return added;
    };
    mergeGrants(selection);

    // An export string carries no purchase order, and a compiled build's order
    // can name a rank before its parent at one level: buy by repeated passes
    // of the prefix rule until a pass adds nothing. A step names the rank it
    // is in the build (its n-th row of that node entry); an already held rank
    // is skipped.
    uint32 applied = 0;
    for (;;)
    {
        uint32 passApplied = 0;
        std::unordered_map<uint64, uint32> rankInBuild;
        for (Step const& step : *steps)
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
            ++passApplied;
        }
        applied += passApplied;
        if (!passApplied)
            break;
    }

    // A grant can depend on the purchases (a hero tree's keystone on its
    // selection node): merge them once more and keep the result if it validates.
    if (applied)
    {
        WorldPackets::Traits::TraitConfig regranted = selection;
        if (mergeGrants(regranted) && TraitMgr::ValidateConfig(regranted, bot) == TraitMgr::LearnResult::Ok)
            selection = std::move(regranted);
    }

    // Every rank of a named build lands at the level its currencies allow;
    // name the node of any rank left over.
    std::string leftNodes;
    uint32 leftRanks = 0;
    for (auto const& [key, want] : wanted)
    {
        WorldPackets::Traits::TraitEntry const* held = FindEntry(selection, int32(key >> 32), int32(key & 0xFFFFFFFF));
        int32 const have = held ? held->Rank + held->GrantedRanks : 0;
        if (have >= want)
            continue;
        leftRanks += uint32(want - have);
        leftNodes += Trinity::StringFormat("{}{}", leftNodes.empty() ? "" : ",", uint32(key >> 32));
    }

    checked = { bot->GetLevel(), specId, configId, false, buildName, leftRanks, uint32(steps->size()), leftNodes };
    if (!applied && !replace)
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
        {
            // The ranks are committed once the action bars of the new identifier load; this row carries the
            // count, the `phase=selection` row that follows carries none.
            BotEvent("Combat", "spec", "talent").Bot(bot).UInt("spec", specId).UInt("ranks", applied).UInt("level", bot->GetLevel())
                .Str("mode", mode).Str("build", buildName).Bool("replaced", replace).UInt("left_ranks", leftRanks)
                .Str("left_nodes", leftNodes).Str("phase", "commit").Emit();
            due.Due = due.Commit = true;
            return;
        }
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

    BotEvent("Combat", "spec", "talent").Bot(bot).UInt("spec", specId).UInt("ranks", applied).UInt("level", bot->GetLevel())
        .Str("mode", mode).Str("build", buildName).Bool("replaced", replace).UInt("left_ranks", leftRanks).Str("left_nodes", leftNodes)
        .UInt("hero_subtree", uint32(bot->m_playerData->CurrentCombatTraitConfigSubTreeID)).Emit();
}

bool BotTalentMgr::DecodeExport(std::string const& text, uint32 specId, std::vector<Step>& steps, std::string& error) const
{
    ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId);
    uint32 const* treeId = spec ? Trinity::Containers::MapGetValuePtr(_classTree, uint8(spec->ClassID)) : nullptr;
    if (!treeId)
    {
        error = Trinity::StringFormat("no class talent tree for spec {}", specId);
        return false;
    }

    DecodedExport decoded = DecodeExportString(text, specId, *treeId);
    if (!decoded.Error.empty())
    {
        error = decoded.Error;
        return false;
    }
    steps.clear();
    for (auto const& [node, entry] : decoded.Ranks)
    {
        WorldPackets::Traits::TraitEntry candidate;
        candidate.TraitNodeID = node;
        candidate.TraitNodeEntryID = entry;
        candidate.Rank = 1;
        if (!TraitMgr::IsValidEntry(candidate))
        {
            error = Trinity::StringFormat("invalid_entry_{}_{}", node, entry);
            return false;
        }
        steps.push_back({ node, entry });
    }
    return true;
}

std::string BotTalentMgr::CheckExportString(std::string const& text, uint32 specId, uint32* ranks) const
{
    std::vector<Step> steps;
    std::string error;
    if (!DecodeExport(text, specId, steps, error))
        return error.empty() ? std::string("does not decode") : error;
    if (ranks)
        *ranks = uint32(steps.size());
    return {};
}

bool BotTalentMgr::SetExportOverride(ObjectGuid guid, std::string const& text, uint32 specId, std::string& error)
{
    std::vector<Step> steps;
    if (!DecodeExport(text, specId, steps, error))
        return false;
    {
        std::lock_guard<std::mutex> guard(_checkedLock);
        _exports[text] = { specId, std::move(steps) };
    }
    SetOverride(guid, text);
    return true;
}

bool BotTalentMgr::IsOverrideApplied(Player const* bot, std::string const& text, uint32& have, uint32& want, std::string* leftNodes) const
{
    std::lock_guard<std::mutex> guard(_checkedLock);
    have = 0;
    want = 0;
    if (auto exp = _exports.find(text); exp != _exports.end())
        want = uint32(exp->second.second.size());
    auto itr = _checked.find(bot->GetGUID());
    if (itr == _checked.end())
        return false;
    CheckedState const& checked = itr->second;
    if (checked.Build != text || checked.Spec != uint32(bot->GetPrimarySpecialization()) || checked.Level != bot->GetLevel()
        || checked.Pending || checked.Left == UINT32_MAX)
        return false;
    have = checked.Want >= checked.Left ? checked.Want - checked.Left : 0;
    if (leftNodes)
        *leftNodes = checked.LeftNodes;
    return true;
}

std::string BotTalentMgr::EncodeExportString(uint32 specId, std::vector<PaidRank> const& ranks, std::string& error) const
{
    ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId);
    uint32 const* treeId = spec ? Trinity::Containers::MapGetValuePtr(_classTree, uint8(spec->ClassID)) : nullptr;
    if (!treeId)
    {
        error = Trinity::StringFormat("no class talent tree for spec {}", specId);
        return {};
    }

    std::vector<TraitNodeEntry const*> nodes;
    for (TraitNodeEntry const* node : sTraitNodeStore)
        if (node->TraitTreeID == *treeId)
            nodes.push_back(node);
    std::ranges::sort(nodes, {}, &TraitNodeEntry::ID);
    std::unordered_map<uint32, std::vector<std::pair<int32, int32>>> nodeEntries;   // node -> (Index, entry)
    for (TraitNodeXTraitNodeEntryEntry const* link : sTraitNodeXTraitNodeEntryStore)
        nodeEntries[link->TraitNodeID].emplace_back(link->Index, link->TraitNodeEntryID);
    for (auto& [nodeId, entries] : nodeEntries)
        std::ranges::sort(entries);

    std::map<int32, std::vector<std::pair<int32, int32>>> bought;     // node -> (entry, paid ranks)
    for (PaidRank const& rank : ranks)
    {
        if (rank.Rank <= 0)
            continue;
        TraitNodeEntry const* node = sTraitNodeStore.LookupEntry(rank.Node);
        if (!node || node->TraitTreeID != *treeId)
        {
            error = Trinity::StringFormat("node {} is not in the class tree {} of spec {}", rank.Node, *treeId, specId);
            return {};
        }
        auto& list = bought[rank.Node];
        auto itr = std::ranges::find_if(list, [&](auto const& have) { return have.first == rank.Entry; });
        if (itr == list.end())
            list.emplace_back(rank.Entry, rank.Rank);
        else
            itr->second += rank.Rank;
    }
    // The grant conditions are fixed DB2 data: one pass per spec.
    static std::mutex grantedLock;
    static std::map<uint32, std::set<int32>> grantedBySpec;
    std::set<int32> grantedNodes;
    {
        std::lock_guard<std::mutex> guard(grantedLock);
        auto itr = grantedBySpec.find(specId);
        if (itr == grantedBySpec.end())
        {
            itr = grantedBySpec.emplace(specId, std::set<int32>()).first;
            for (auto const& [key, granted] : GrantedRanks(specId, *treeId))
                itr->second.insert(key.first);
        }
        grantedNodes = itr->second;
    }

    ExportBitWriter writer;
    writer.Write(2, 8);
    writer.Write(specId, 16);
    for (uint32 i = 0; i < 16; ++i)
        writer.Write(0, 8);
    for (TraitNodeEntry const* node : nodes)
    {
        auto paid = bought.find(int32(node->ID));
        if (paid == bought.end())
        {
            bool const granted = grantedNodes.contains(int32(node->ID));
            writer.Write(granted ? 1 : 0, 1);
            if (granted)
                writer.Write(0, 1);
            continue;
        }
        std::vector<std::pair<int32, int32>> const& entries = nodeEntries[node->ID];
        int32 total = 0;
        for (auto const& [entry, count] : paid->second)
            total += count;
        int32 maximum = 0;
        int32 chosen = 0;
        if (node->GetType() == TraitNodeType::Tiered)
        {
            for (auto const& [index, entryId] : entries)
                if (TraitNodeEntryEntry const* entry = sTraitNodeEntryStore.LookupEntry(entryId))
                    maximum += entry->MaxRanks;
        }
        else
        {
            if (paid->second.size() != 1)
            {
                error = Trinity::StringFormat("choice node {} holds {} entries", node->ID, paid->second.size());
                return {};
            }
            int32 const entryId = paid->second.front().first;
            auto itr = std::ranges::find_if(entries, [&](auto const& e) { return e.second == entryId; });
            TraitNodeEntryEntry const* entry = sTraitNodeEntryStore.LookupEntry(entryId);
            if (itr == entries.end() || !entry)
            {
                error = Trinity::StringFormat("entry {} is not an entry of node {}", entryId, node->ID);
                return {};
            }
            maximum = entry->MaxRanks;
            chosen = int32(itr - entries.begin());
        }
        writer.Write(1, 1);
        writer.Write(1, 1);
        bool const partial = total != maximum;
        writer.Write(partial ? 1 : 0, 1);
        if (partial)
            writer.Write(uint32(total), 6);
        // A node with several entries is a choice whatever its type: the index is the only way to say which.
        bool const choice = node->GetType() != TraitNodeType::Tiered && (node->GetType() != TraitNodeType::Single || entries.size() > 1);
        writer.Write(choice ? 1 : 0, 1);
        if (choice)
            writer.Write(uint32(chosen), 2);
    }
    return writer.Text();
}

std::string BotTalentMgr::CompareExportString(std::string const& text, uint32 specId, std::vector<PaidRank> const& ranks) const
{
    std::vector<Step> steps;
    std::string error;
    if (!DecodeExport(text, specId, steps, error))
        return "does not decode: " + error;
    std::map<std::pair<int32, int32>, int32> decoded, wanted;
    for (Step const& step : steps)
        ++decoded[{ step.Node, step.Entry }];
    for (PaidRank const& rank : ranks)
        if (rank.Rank > 0)
            wanted[{ rank.Node, rank.Entry }] += rank.Rank;
    if (decoded == wanted)
        return {};
    std::string diff;
    for (auto const& [key, count] : wanted)
        if (auto itr = decoded.find(key); itr == decoded.end() || itr->second != count)
            diff += Trinity::StringFormat(" {}/{}: {} paid, {} decoded;", key.first, key.second, count, itr == decoded.end() ? 0 : itr->second);
    for (auto const& [key, count] : decoded)
        if (!wanted.contains(key))
            diff += Trinity::StringFormat(" {}/{}: 0 paid, {} decoded;", key.first, key.second, count);
    return "the decoded ranks differ:" + diff;
}

std::string BotTalentMgr::OverrideBlocker(Player const* bot, std::string const& text, bool& transient) const
{
    transient = false;
    uint32 const specId = uint32(bot->GetPrimarySpecialization());
    {
        std::lock_guard<std::mutex> guard(_checkedLock);
        auto exp = _exports.find(text);
        if (exp == _exports.end())
            return "the export string is not decoded";
        if (exp->second.first != specId)
            return Trinity::StringFormat("the bot's spec is {}, the export string is for spec {}", specId, exp->second.first);
    }

    int32 const configId = bot->m_activePlayerData->ActiveCombatTraitConfigID;
    UF::TraitConfig const* existing = bot->GetTraitConfig(configId);
    if (!existing)
        return {};
    if (existing->Type != AsUnderlyingType(TraitConfigType::Combat) || existing->ChrSpecializationID != int32(specId)
        || !(existing->CombatConfigFlags & AsUnderlyingType(TraitCombatConfigFlags::ActiveForSpec)))
    {
        transient = true;
        return Trinity::StringFormat("the active talent config {} is not spec {}'s active combat config (its spec {})", configId, specId,
            int32(existing->ChrSpecializationID));
    }
    if (!IsBotOwned(*existing) && !IsUntouched(*existing))
        return Trinity::StringFormat("the active talent config {} is a player-owned build (not the bot's), which the talent pass never edits", configId);
    return {};
}
