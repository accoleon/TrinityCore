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

#ifndef TRINITYCORE_BOT_SPEC_MGR_H
#define TRINITYCORE_BOT_SPEC_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include <map>
#include <mutex>
#include <string>
#include <vector>

class Player;

/// The damage-specialization policy for bots that never chose one.
///
/// Bots never open the specialization UI, so a bot that was created and levelled
/// by the framework keeps the class's `Initial` pseudo-spec
/// (`ChrSpecialization.OrderIndex == INITIAL_SPECIALIZATION_INDEX`, id 1446 for a
/// warrior and so on). That spec ships no Single Button Assistant list, so the
/// rotation engine falls back to the class baseline forever and the compilers'
/// per-spec data - the compiled rotation and the compiled talent build - is never
/// reached. This manager gives such a bot a real **damage** specialization once,
/// picking by class diversity so a class's bots spread over its damage specs
/// instead of all converging on the class default.
///
/// The specialization itself is taken through `BotRotationMgr::TakeSpecialization`
/// (the same `Player::ActivateTalentGroup` path the LFG role uses), so the spec
/// kit, the compiled rotation and the operators' pins behave exactly as they do
/// for a role assignment; the managers that follow (`BotTalentMgr` applies the
/// compiled talent build for the new spec, `BotGearMgr` re-scores on its next
/// pass) need no knowledge of this policy.
///
/// The counts the diversity rule reads come from the **persisted roster**
/// (`characters` joined with `character_bot_roster`), loaded once and then kept
/// current in memory as bots change spec - never a per-tick query. A bot is
/// eligible only while its primary specialization still is the `Initial`
/// pseudo-spec, so the decision is one-shot per character and a relog, a restart
/// or a level-up never re-specs a bot that already has a real one.
class TC_GAME_API BotSpecMgr
{
public:
    static BotSpecMgr* instance();

    BotSpecMgr(BotSpecMgr const&) = delete;
    BotSpecMgr(BotSpecMgr&&) = delete;
    BotSpecMgr& operator=(BotSpecMgr const&) = delete;
    BotSpecMgr& operator=(BotSpecMgr&&) = delete;

    /// Load the persisted roster's specializations into the in-memory counts.
    /// Called once from `BotMgr::Initialize` (after the roster itself is loaded);
    /// idempotent.
    void Load();

    /// Per-bot tick from `BotAI::UpdateAI`. Cheap every tick (a spec sync and a
    /// cadence check); the actual decision runs at most once per
    /// `SPEC_CHECK_INTERVAL_MS`. Gated by `Bot.Spec.AutoAssign` and run only for
    /// a logged-in bot sitting on its class's `Initial` pseudo-spec.
    void UpdateBot(Player* bot, uint32 diff);

    /// Drop the per-bot cadence state (called from `BotMgr::LogoutBot`). The
    /// spec bookkeeping is *not* dropped: the bot stays a roster bot whose
    /// persisted specialization is what the counts describe.
    void StopBot(ObjectGuid guid);

    /// Whether \a bot still sits on its class's `Initial` pseudo-spec (the only
    /// state this policy acts on).
    static bool IsInitialSpec(Player const* bot);

    /// \a charClass's class's `Initial` pseudo-spec id (0 for a class the client
    /// data does not carry).
    static uint32 GetInitialSpec(uint8 charClass);

    /// The damage specializations of \a charClass that have a compiled rotation,
    /// in `OrderIndex` order (`ChrSpecialization.Role == Dps`,
    /// `OrderIndex < INITIAL_SPECIALIZATION_INDEX`). This is the candidate set
    /// both the policy and `.bots spec` describe.
    std::vector<uint32> GetDamageSpecs(uint8 charClass) const;

    /// How many bots of \a charClass the persisted roster puts on \a specId.
    uint32 GetSpecCount(uint8 charClass, uint32 specId) const;

    /// The diversity pick for \a charClass right now: the eligible damage spec
    /// carried by the fewest bots of that class. A tie resolves to the class
    /// default from `bot_rotation_spec` when it is one of the tied candidates
    /// (the existing "which dps spec does this class use" decision), else to the
    /// lowest `OrderIndex`. 0 when the class has no eligible damage spec.
    uint32 ChooseDamageSpec(uint8 charClass) const;

    /// The last-known specialization of a roster bot (0 when the guid is not one
    /// the roster snapshot covers). Used by `.bots spec` for an offline bot,
    /// where no `Player` exists.
    uint32 GetKnownSpec(ObjectGuid guid) const;

    /// Whether \a guid is a bot of the persisted roster (as opposed to a human
    /// character, which shares the `characters` table).
    bool IsRosterBot(ObjectGuid guid) const;

    /// `.bots spec <bot>`: one line naming the bot's specialization and rotation
    /// plus the class's damage specs with the counts the policy would use.
    std::string DescribeSpec(std::string const& name, uint32 charClass, uint32 primarySpec, uint32 rotationSpec) const;

    /// `.bots spec <bot> <spec>`: set \a bot's primary specialization through the
    /// same path the policy uses. \a specId must be a specialization of the bot's
    /// class with a compiled rotation; 0 lets the diversity policy decide (which
    /// only acts on a bot still on the `Initial` placeholder).
    /// @return the specialization the bot ended up in; an empty optional on
    ///         failure, with \a error set to a user-facing reason.
    Optional<uint32> SetSpec(Player* bot, uint32 specId, std::string& error);

private:
    BotSpecMgr() = default;
    ~BotSpecMgr() = default;

    /// One bot's class + last-known primary specialization.
    struct BotSpec
    {
        uint8 Class = 0;
        uint32 Spec = 0;
    };

    /// Reconcile the in-memory counts with \a bot's live specialization (the
    /// policy's own change, or one the LFG role path made - both must move the
    /// counts). Cheap: two map lookups, no query.
    void SyncBot(Player* bot);

    /// Record \a guid's specialization, moving the class/spec counts when it
    /// changed.
    void NoteSpec(ObjectGuid guid, uint8 charClass, uint32 specId);

    /// The single decision + application step, shared by the tick and
    /// `.bots spec <bot> auto`.
    /// @return the specialization \a bot ended up in (0 when nothing was taken).
    uint32 AssignDamageSpec(Player* bot);

    /// Cached spec of every roster bot, and the (class, spec) -> bot count the
    /// diversity rule reads.
    /// Guards _bots, _counts and _nextCheckMs: UpdateBot runs on map workers,
    /// StopBot/Load/commands on the world thread. Never held across a call into
    /// the Player, the world or another manager.
    mutable std::mutex _lock;
    std::map<ObjectGuid, BotSpec> _bots;
    std::map<uint8, std::map<uint32, uint32>> _counts;

    /// Earliest next decision time per bot (the 5 s cadence).
    std::map<ObjectGuid, uint32> _nextCheckMs;
};

#define sBotSpecMgr BotSpecMgr::instance()

#endif // TRINITYCORE_BOT_SPEC_MGR_H
