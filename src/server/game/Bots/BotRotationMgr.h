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

#ifndef TRINITYCORE_BOT_ROTATION_MGR_H
#define TRINITYCORE_BOT_ROTATION_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

class Player;

struct BotRotationStep
{
    uint32 SpellId = 0;
    uint32 MinLevel = 1;
};

/// Server-side ability rotation for bots (M4).
///
/// Blizzard's Single Button Assistant is a client feature: the client reads the
/// `AssistedCombat*` DB2 files (an ordered, condition-gated spell priority list
/// per specialization) and casts whatever the client-side rule engine selects.
///
/// The engine is ticked from `BotAI::UpdateAI` (the normal
/// `Player::Update()` -> `Unit::AIUpdateTick()` path) for every bot, whatever
/// its goal, so any bot that ends up in combat fights with its abilities.
{
public:
    /// baseline rotation (one per class: `BASELINE_SPEC_BASE + class`). Real
    /// ChrSpecialization ids are in the low thousands, so the range cannot
    /// collide with a real spec.
    static constexpr uint32 BASELINE_SPEC_BASE = 100000;

    /// Character levels below this use the class baseline rotation instead of a
    /// specialization rotation: specializations unlock at level 10.
    static constexpr uint8 BASELINE_MAX_LEVEL = 10;

    static BotRotationMgr* instance();

    BotRotationMgr(BotRotationMgr const&) = delete;
    BotRotationMgr(BotRotationMgr&&) = delete;
    BotRotationMgr& operator=(BotRotationMgr const&) = delete;
    BotRotationMgr& operator=(BotRotationMgr&&) = delete;

    /// Called once from BotMgr::Initialize (idempotent).
    void Load();

    /// Advance the bot's rotation by one tick. No-op when the bot is dead,
    /// off-world, or has no rotation for its class/spec.
    void UpdateBot(Player* bot, uint32 diff);

    /// Drop per-bot state (called from BotMgr::LogoutBot).
    void StopBot(ObjectGuid guid);

    /// Load (or derive) the persisted rotation override for a bot. Called from
    /// BotMgr::LoginBot before the bot enters the world.
    void LoadBotRotation(ObjectGuid guid);

    /// Delete the persisted per-bot rotation override (used by tests/cleanup).
    void ClearBotRotation(ObjectGuid guid);

    /// Resolve the rotation spec the bot should use. Below the specialization
    /// unlock level (`BASELINE_MAX_LEVEL`) this is the class baseline rotation
    /// (`BASELINE_SPEC_BASE + class`); at/above it, the persisted override, else
    /// the real specialization when the compiled data covers it, else the class
    /// default from `bot_rotation_spec`. Returns 0 when no rotation is
    /// configured for the bot.
    uint32 GetRotationSpec(Player* bot) const;

    /// The baseline rotation spec id for a class (`BASELINE_SPEC_BASE + class`).
    static uint32 GetBaselineSpec(uint8 charClass) { return BASELINE_SPEC_BASE + charClass; }

    /// Human-readable rotation description for `state rotation` / `.bots list`
    /// (e.g. "fury"), or "none".
    std::string GetRotationName(Player* bot) const;

    /// Change/reset a bot's persisted rotation spec by character name.
    /// @param specId 0 = auto (clear the override).
    /// @return true on success; on failure \a error receives a user-facing reason.
    bool SetBotRotationByName(std::string const& name, uint32 specId, std::string& error);

    /// The persisted override spec for a bot (0 when none).
    uint32 GetStoredBotRotation(ObjectGuid guid) const;

    /// Resolve the rotation spec without a live Player (persisted override, else
    /// class default). When \a level is non-zero and below the specialization
    /// unlock level, the class baseline is reported instead. Used by the
    /// `.bots rotation` read path for offline bots.
    uint32 GetRotationSpecForClass(ObjectGuid guid, uint8 charClass, uint8 level = 0) const;

    /// Parse a rotation spec argument: a class spec name ("fury", "arms",
    /// "protection", ...), a numeric ChrSpecialization id, or "auto"/"default"/
    /// "none" for 0. Validates that the spec is usable by \a bot's class when
    /// \a bot is given.
    Optional<uint32> ParseRotationSpec(std::string_view text, Player const* bot, std::string& error) const;

    /// Display name of a ChrSpecialization id ("fury", "arms", ...), the class
    /// baseline ("baseline") or "none".
    static std::string GetSpecName(uint32 specId);

    bool IsLoaded() const { return _loaded; }

private:
    BotRotationMgr() = default;
    ~BotRotationMgr() = default;


    /// Teach the bot the spells of its rotation (bots have no talent UI, so
    /// they never learn a real spec kit). Gated by `Bot.Rotation.LearnSpells`.
    void EnsureSpellsKnown(Player* bot, std::vector<BotRotationStep> const& steps);

    std::map<uint8, uint32> _classDefaultSpec;
    std::map<ObjectGuid, uint32> _storedRotation;
    /// Throttle state: earliest next action time per bot.
    std::map<ObjectGuid, uint32> _nextActionMs;

    // Skip-reason log throttle: patch 0042 logged one line per rotation tick for
    // every gated step (thousands of lines a minute for a handful of bots), which
    // buried every other diagnostic. One line per (bot, spell); the set is cleared
    // when the bot's level changes (a level-up ungates steps) or it logs out.
    std::map<ObjectGuid, uint8> _skipLogLevel;
    std::map<ObjectGuid, std::set<uint32>> _skipLogged;
    bool _loaded = false;
};

#define sBotRotationMgr BotRotationMgr::instance()

#endif // TRINITYCORE_BOT_ROTATION_MGR_H
