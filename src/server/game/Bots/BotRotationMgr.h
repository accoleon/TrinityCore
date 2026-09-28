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

    /// The specialization that performs one Dungeon Finder role for a class
    /// (roadmap item 94): tank -> the class's tank spec (warrior Protection),
    /// healer -> its heal spec, damage -> its dps spec.
    ///
    /// The map is **derived**, never tabulated a second time. The same
    /// `ChrSpecialization.db2` rows `BotLfgMgr::AllowedLfgRoles` reads for the
    /// capability half carry each spec's role, so the spec that fills a role is
    /// the class's spec whose role bit is the role asked for - literally the same
    /// expression that built the capability mask. A class with no spec of that
    /// role therefore has no answer here by construction, which is exactly the
    /// class the finder already refuses (`LFGMgr::FilterClassRoles` masks the
    /// declaration against that same capability table), and a value that could
    /// drift from the capability table cannot exist.
    ///
    /// Ties (priest Discipline/Holy, warrior Arms/Fury, mage Arcane/Fire/Frost)
    /// resolve to the class's `bot_rotation_spec` default when it is one of the
    /// candidates - the existing "which dps spec does this class use" decision,
    /// which is also what keeps the class default's rotation in place for a
    /// damage bot - and to the first candidate in `OrderIndex` order otherwise.
    /// bot that only auto-attacks.
    ///
    /// @param lfgRole one `lfg::PLAYER_ROLE_*` bit (tank/healer/damage).
    /// @return the `ChrSpecialization` id, or 0 when the class cannot fill the
    ///         role or nothing is compiled for the spec that would.
    uint32 GetRoleSpec(uint8 charClass, uint8 lfgRole) const;

    /// Take the specialization an LFG role needs, the way a real character takes
    /// it (roadmap item 94).
    ///
    /// `Player::ActivateTalentGroup` is this branch's spec-change entry point -
    /// the same call the `SPELL_EFFECT_TALENT_ACTIVATE_SPEC` effect reaches
    /// (`SpellEffects.cpp`); there is no `Player::SetSpecialization`. It sets the
    /// primary specialization *and* learns the spec kit
    /// (`LearnSpecializationSpells()` -> the spec's abilities, passives, stances
    /// and mastery), which is what makes the role load-bearing rather than
    /// cosmetic. The new spec's compiled rotation spells are then taught before
    /// the rotation is selected, so the list that gets picked is one the bot can
    /// actually cast.
    ///
    /// Idempotent, and deliberately conservative:
    ///   * a bot below `BASELINE_MAX_LEVEL` keeps the pre-spec class baseline;
    ///   * a bot whose rotation is pinned by `character_bot_rotation`
    ///     (`.bots rotation <bot> <spec>`) is left in its own spec - the override
    ///     stays authoritative and the specialization is not moved out from under
    ///     it;
    ///   * an in-combat bot is not respecced (the next tick retries), the same
    ///     gate `Player::LearnTalent` applies to a talent change.
    ///
    /// @return the spec the bot is in for that role, 0 when the role has no spec
    ///         for its class, or when the bot is pinned/too low level.
    uint32 ApplyRoleSpec(Player* bot, uint8 lfgRole);

    /// Human-readable rotation description for `state rotation` / `.bots list`
    /// (e.g. "fury"), or "none".
    std::string GetRotationName(Player* bot) const;

    /// Change/reset a bot's persisted rotation spec by character name.
    /// @param specId 0 = auto (clear the override).
    /// @return true on success; on failure \a error receives a user-facing reason.
    bool SetBotRotationByName(std::string const& name, uint32 specId, std::string& error);

    /// The persisted override spec for a bot (0 when none).
    uint32 GetStoredBotRotation(ObjectGuid guid) const;

    /// Whether the bot plays the party's healer (roadmap item 96): the finder
    /// assigned it `lfg::PLAYER_ROLE_HEALER`, or it is specced into a healer
    /// specialization (`ChrSpecializationRole::Healer`). Either way its class
    /// must be able to fill the role at all (`BotLfgMgr::ClassCanFillHealer`, the
    /// mirror of the finder's own `FilterClassRoles`), so a class with no heal
    /// specialization is never the party's healer whatever a stale role record
    /// says.
    bool IsPartyHealer(Player const* bot) const;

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

    /// Why `TakeSpecialization` did or did not change the bot's specialization.
    enum class BotSpecTake : uint8
    {
        Unavailable, ///< no bot / no such spec / below `BASELINE_MAX_LEVEL`
        Pinned,      ///< the rotation override (`character_bot_rotation`) is authoritative
        Already,     ///< the bot already has that specialization (the rotation spells are refreshed)
        InCombat,    ///< deferred: a respec is not done mid-fight
        Took         ///< `Player::ActivateTalentGroup` ran: the primary specialization changed
    };

    /// Take \a specId as the bot's primary specialization the way a real
    /// character takes one: `Player::ActivateTalentGroup` sets the primary
    /// specialization, the active talent group and the spec kit
    /// (`LearnSpecializationSpells`), and the spec's compiled rotation spells are
    /// taught with it. This is the one place a specialist is *chosen*, so
    /// `ApplyRoleSpec` (the LFG role path) and the damage-spec policy
    /// (`BotSpecMgr`) cannot drift; it is **not** a policy, only the mechanics.
    ///
    /// Refuses - and leaves the bot alone - when:
    ///   * it is below `BASELINE_MAX_LEVEL` (specializations unlock at level 10) or
    ///     \a specId is not a specialization of the bot's class;
    ///   * its rotation is pinned by the operator
    ///     (`.bots rotation <bot> <spec>`): the override is authoritative and the
    ///     specialization is not moved out from under it;
    ///   * it is in combat (`Player::ActivateTalentGroup` interrupts casts, drops
    ///     pets and re-sends the action bars): the caller retries on a later tick.
    ///
    /// Idempotent: the current specialization returns `Already` after only
    /// re-teaching its rotation spells, and `ActivateTalentGroup`'s own early
    /// return (`ActiveTalentGroup == OrderIndex`) is reported as `Unavailable`
    /// rather than a spec change that did not happen.
    BotSpecTake TakeSpecialization(Player* bot, uint32 specId);


    /// The class's default rotation spec from `bot_rotation_spec` (0 when the
    /// class has no row). The diversity policy's tie-break, and the same value
    /// `GetRotationSpec` falls back to.
    uint32 GetClassDefaultSpec(uint8 charClass) const;

    bool IsLoaded() const { return _loaded; }

private:
    BotRotationMgr() = default;
    ~BotRotationMgr() = default;


    /// Teach the bot the spells of its rotation (bots have no talent UI, so
    /// they never learn a real spec kit). Gated by `Bot.Rotation.LearnSpells`.
    void EnsureSpellsKnown(Player* bot, std::vector<BotRotationStep> const& steps);

    void LearnRotationSpells(Player* bot, uint32 specId);
    /// One `PartyMember` step's answer: the member to heal and the words for the
    /// log - why it was that one, or, when there is none, why there was none.
    /// Plain data: the per-tick path must not allocate.
    struct HealPick
    {
        Unit* Target = nullptr;
        std::string_view Why;      // "it is the party's tank" / "it is the lowest-health member"
        std::string_view Reason;   // set when Target is null: what ruled everyone out
        uint32 Candidates = 0;     // how many members passed every gate
    };


    /// Whether someone else in the bot's party is already casting a heal at
    /// gate, for the heals that leave no aura to test (a direct heal). The same
    /// test `mod-playerbots`' `IsTargetOfSpellCast` makes; a real player's cast
    /// counts, so a bot healer does not double-heal what the human is healing.
    bool IsHealInFlightOn(Player* bot, Unit* target) const;

    /// What the last heal decision each bot logged was, so the decision is logged
    /// when it *changes* (a new target, a new reason) rather than once per
    /// rotation tick - and so both halves of the anti-overheal gate ("nobody is
    /// below the band", "they already carry it / a heal is in flight") are
    /// visible in the log without turning a debug switch on.
    struct HealLogState
    {
        uint32 SpellId = 0;
        ObjectGuid Target;
        std::string_view Reason;    // empty while a cast was the last thing logged
    };
    std::map<ObjectGuid, HealLogState> _healLog;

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
