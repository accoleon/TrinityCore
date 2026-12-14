/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#ifndef TRINITY_BOT_TALENT_MGR_H
#define TRINITY_BOT_TALENT_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

class Player;

// The order in bot_talent_build is purchase order, not an unordered list of
// nodes. One row is one paid rank, including repeated rows for multi-rank nodes.
//
// A named build (`bot_talent_named_build`) is a client loadout export string
// (version 2), decoded at Load into the same one-step-per-rank list in node
// order. A character's choice of one (`bot_talent_override`, `.bots talents`)
// replaces the spec's build while the bot's primary spec equals the named
// build's; the paid ranks are rebuilt from the core grants plus that build
// only, so ranks of the previous build are removed.
class BotTalentMgr
{
public:
    struct NamedBuildInfo
    {
        std::string Name;
        uint32 Spec = 0;
        std::string Source;
        uint32 HeroSubTree = 0;
        uint32 Ranks = 0;
    };

    static BotTalentMgr* instance();

    void Load();
    void UpdateBot(Player* bot);
    /// Whether the bot has a talent change it has not applied yet: one `UpdateBot` holds back while the bot is in
    /// combat, a commit whose action bars are still loading, or a level, spec or active config `UpdateBot` has not
    /// evaluated since it changed. A cached flag `UpdateBot` writes and a few field reads: no DB query.
    bool HasPendingChange(Player const* bot) const;
    void StopBot(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid (`_checked`); \a kept receives the
    /// kept-tagged ones (`_overrides`). Under `_checkedLock`.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;
    /// True when `bot_talent_build` holds a (validated) build for \a specId.
    /// `_builds` is filled once by `Load` at startup and only read afterwards.
    bool HasBuild(uint32 specId) const;

    /// The decoded named builds of \a specId (every spec when 0). `_named` is
    /// filled by Load only.
    std::vector<NamedBuildInfo> GetNamedBuilds(uint32 specId) const;
    /// The named build \a name, or false when no valid build has that name.
    bool FindNamedBuild(std::string_view name, NamedBuildInfo* info) const;
    /// The character's named build override ("" when none).
    std::string GetOverride(ObjectGuid guid);
    /// The build the bot's last pass applied for its current spec, as tools/dps-model keys it: a named build's name,
    /// `export:<first 8 hex digits of the export string's SHA-1>`, or "" for the spec's own build (or none known).
    std::string BuildKey(Player const* bot) const;
    /// Sets (or with "" clears) the character's override, in memory and in
    /// `bot_talent_override`. The bot's next out-of-combat UpdateBot applies it.
    void SetOverride(ObjectGuid guid, std::string const& name);

    /// A client talent export string decoded against the spec's class tree: empty when it decodes, else
    /// why not. `ranks` is the paid ranks it names.
    std::string CheckExportString(std::string const& text, uint32 specId, uint32* ranks = nullptr) const;
    /// The per-bot export-string override: the bot's talents become exactly that loadout (kept per character,
    /// like a named build's override). False with `error` when the string does not decode for the spec.
    bool SetExportOverride(ObjectGuid guid, std::string const& text, uint32 specId, std::string& error);
    /// Whether `UpdateBot` has applied the override `text` at the bot's current level and spec, as far as the
    /// level's currencies and the tree's gates allow: `have` and `want` are its ranks held and named, `leftNodes`
    /// the nodes of any rank the pass could not buy.
    bool IsOverrideApplied(Player const* bot, std::string const& text, uint32& have, uint32& want, std::string* leftNodes = nullptr) const;
    /// Why `UpdateBot` can never apply the export override `text` to the bot as it is now (empty when nothing stands in
    /// its way): the bot's spec is not the string's, or its active talent config is a player's own build. `transient` is
    /// set for a state a spec change may still settle (the active config is another spec's).
    std::string OverrideBlocker(Player const* bot, std::string const& text, bool& transient) const;

    /// One paid (purchased) rank count of a talent config entry: a `UF::TraitEntry`'s `Rank` or a
    /// `character_trait_entry` row's `rank`.
    struct PaidRank
    {
        int32 Node = 0;
        int32 Entry = 0;
        int32 Rank = 0;
    };
    /// The client's loadout export string (version 2, tree hash zero) of the paid ranks for \a specId: the inverse of
    /// the decoder. A node with paid ranks is selected and purchased; a node the spec is granted for free and holds no
    /// paid rank is selected and not purchased (the DB2 grant conditions, as tools/stage-library's encoder reads them).
    /// Empty with \a error when a rank is not in the spec's class tree.
    std::string EncodeExportString(uint32 specId, std::vector<PaidRank> const& ranks, std::string& error) const;
    /// Decodes \a text for \a specId and compares its ranks with \a ranks: empty when they are the same, else what differs.
    std::string CompareExportString(std::string const& text, uint32 specId, std::vector<PaidRank> const& ranks) const;

private:
    struct Step
    {
        int32 Node;
        int32 Entry;
    };

    struct CheckedState
    {
        uint8 Level = 0;
        uint32 Spec = 0;
        int32 Config = 0;
        bool Pending = false;
        std::string Build;
        /// The build's ranks the last pass left unpaid (`UINT32_MAX` = the pass did not apply it).
        uint32 Left = 0;
        uint32 Want = 0;
        std::string LeftNodes;
    };

    struct NamedBuild
    {
        NamedBuildInfo Info;
        std::vector<Step> Steps;
    };

    NamedBuild const* FindNamed(std::string_view name) const;
    /// The spec's default named build: the row named `<anything>-default` for \a specId. It applies to a
    /// bot with no override when the spec has no compiled build, or at the maximum player level.
    NamedBuild const* FindDefaultNamed(uint32 specId) const;

    std::unordered_map<uint32, std::vector<Step>> _builds;
    /// Guards _checked: UpdateBot runs on map workers, StopBot/Load on the world thread.
    /// Never held across a call into the Player, the world or another manager.
    mutable std::mutex _checkedLock;
    std::unordered_map<ObjectGuid, CheckedState> _checked;   // bot-state: teardown BotTalentMgr::StopBot
    /// The last `UpdateBot` pass: the level, spec and active config it read, whether it left a change due and whether
    /// that change is a commit waiting on its action bars.
    struct DueState
    {
        uint8 Level = 0;
        uint32 Spec = 0;
        int32 Config = 0;
        bool Due = false;
        bool Commit = false;
    };
    std::unordered_map<ObjectGuid, DueState> _due;   // bot-state: teardown BotTalentMgr::StopBot
    std::vector<NamedBuild> _named;
    std::unordered_map<uint8, uint32> _classTree;   // class -> its one class trait tree, written by Load only
    std::unordered_map<std::string, std::pair<uint32, std::vector<Step>>> _exports;   // bot-state: kept _checkedLock export-string overrides decoded: string -> (spec, steps)
    bool DecodeExport(std::string const& text, uint32 specId, std::vector<Step>& steps, std::string& error) const;
    /// Guarded by _checkedLock: the GM command writes it on the world thread.
    std::unordered_map<ObjectGuid, std::string> _overrides;   // bot-state: kept _checkedLock the operator's talent build override, loaded from the database for every bot at Load
};

#define sBotTalentMgr BotTalentMgr::instance()

#endif // TRINITY_BOT_TALENT_MGR_H
