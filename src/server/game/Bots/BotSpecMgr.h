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
#include <set>
#include <mutex>
#include <string>
#include <vector>

class Player;
enum class ChrSpecializationRole : int8;

/// One bot's spec-policy bookkeeping, formerly `BotSpecMgr::_nextCheckMs`. Owned by the bot's
/// `BotAI` (`BotAI::SpecState`, reached through `BotSpecMgr::StateFor`) and touched only by the map-update thread that
/// ticks the bot, so it needs no lock. It dies with the `BotAI` (logout), and `BotSpecMgr::StopBot` resets it for a bot
/// stopped while still in the world.
struct BotSpecState
{
    /// Earliest next decision time (the 5 s cadence).
    uint32 NextCheckMs = 0;

    /// Forget everything (what `BotSpecMgr::StopBot` did to the per-bot map).
    void Reset() { *this = BotSpecState{}; }
};

/// The specialization policy: a damage or tank spec for bots that never chose
/// one, and a damage spec for a bot that would otherwise quest alone in a heal spec.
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
    /// `SPEC_CHECK_INTERVAL_MS`. Gated by `Bot.Spec.AutoAssign`: a logged-in bot
    /// sitting on its class's `Initial` pseudo-spec takes a role spec, and a bot
    /// in a heal spec outside any group or finder seat takes a damage spec
    /// (`LeaveSoloHealerSpec`).
    void UpdateBot(Player* bot, uint32 diff);

    /// Drop the per-bot cadence state (called from `BotMgr::LogoutBot`). The
    /// spec bookkeeping is *not* dropped: the bot stays a roster bot whose
    /// persisted specialization is what the counts describe.
    void StopBot(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid (`_choicePicks`; the decision cadence is on the
    /// `BotAI` ); \a kept receives the kept-tagged ones (`_bots`). Under `_lock`.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// \a bot's spec state on its `BotAI`, or null when it has none.
    static BotSpecState* FindState(Player const* bot);
    /// `FindState`, or a per-thread scratch state reset on every call when there is none, so a caller without a
    /// `BotAI` gets the answers of a bot that has just logged in.
    static BotSpecState& StateFor(Player const* bot);

    /// Whether \a bot still sits on its class's `Initial` pseudo-spec (the only
    /// state this policy acts on).
    static bool IsInitialSpec(Player const* bot);

    /// \a charClass's class's `Initial` pseudo-spec id (0 for a class the client
    /// data does not carry).
    static uint32 GetInitialSpec(uint8 charClass);

    /// The \a role specializations of \a charClass a bot can be given, in
    /// `OrderIndex` order (`ChrSpecialization.Role == role`,
    /// `OrderIndex < INITIAL_SPECIALIZATION_INDEX`). Every spec needs a compiled
    /// rotation; a tank or heal spec also needs a `bot_talent_build`. A
    /// tank/heal spec that fails a check is warned about once per load.
    std::vector<uint32> GetRoleSpecs(uint8 charClass, ChrSpecializationRole role) const;

    /// Roster bots on a real specialization, per role (the `Initial` placeholder
    /// and spec 0 are not counted).
    struct RoleCounts
    {
        uint32 Tank = 0;
        uint32 Heal = 0;
        uint32 Dps = 0;
        uint32 Total() const { return Tank + Heal + Dps; }
        uint32& operator[](ChrSpecializationRole role);
        uint32 operator[](ChrSpecializationRole role) const;
    };
    RoleCounts GetRoleCounts() const;

    /// The role a newly specced bot of \a charClass fills: of the tank and damage
    /// roles the class can fill (a non-empty `GetRoleSpecs`), the one with the
    /// largest deficit `share * (n + 1) - count` (shares 0.2 tank / 0.8 dps); a tie
    /// goes tank > dps. Never the healer role: a heal spec is only taken for a
    /// finder healer seat. Empty when the class can fill no role.
    Optional<ChrSpecializationRole> ChooseRole(uint8 charClass, RoleCounts const& counts) const;

    /// `.bots spec rebalance [apply]`: move idle, unpinned online damage bots
    /// into the tank role until online tanks reach round(0.2 N). A dry run
    /// (\a apply false) only plans. One output line per entry of \a out.
    void Rebalance(bool apply, std::vector<std::string>& out);

    /// The main stat (0 strength, 1 agility, 2 intellect) a specialization's
    /// `PrimaryStatPriority` stands for.
    static uint32 MainStatOf(uint32 specId);

    /// How many bots of \a charClass the persisted roster puts on \a specId.
    uint32 GetSpecCount(uint8 charClass, uint32 specId) const;

    /// The diversity pick for \a charClass within \a role right now: the
    /// eligible spec carried by the fewest bots of that class. A tie resolves to
    /// the class default from `bot_rotation_spec` when it is one of the tied
    /// candidates, else to the lowest `OrderIndex`. 0 when the class has no
    /// eligible spec of that role.
    uint32 ChooseSpec(uint8 charClass, ChrSpecializationRole role) const;

    /// The damage spec a solo bot in \a healerSpec takes: the eligible damage spec
    /// of the class with the heal spec's main stat (the least carried when there
    /// are several), else `ChooseSpec(charClass, Dps)`. 0 when the class has none.
    uint32 ChooseSoloDamageSpec(uint8 charClass, uint32 healerSpec) const;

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

    /// A specialization the game asks a bot to pick through a PlayerChoice (Fel Secrets, choice 231): the
    /// policy's own pick over every specialization of the class (`ChooseRole`, then `ChooseSpec` in that role)
    /// and the choice's response that stands for it. The pick is remembered: `UpdateBot` makes it the bot's
    /// specialization once the bot is allowed one (a response may stand for several specs, e.g. Havoc answers
    /// for Devourer too). 0 when \a choiceId is not a specialization choice or the class has no pick.
    uint32 ChooseSpecChoiceResponse(Player* bot, uint32 choiceId, uint32& specId);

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
    uint32 AssignSpec(Player* bot);

    /// A bot in a heal spec at level 10 or higher that is out of combat, unpinned,
    /// in no group and not held by the finder (`BotLfgMgr::IsFinderOwned`) takes
    /// `ChooseSoloDamageSpec` and asks `BotGearMgr` for that spec's whole set.
    void LeaveSoloHealerSpec(Player* bot);

    /// Cached spec of every roster bot, and the (class, spec) -> bot count the
    /// diversity rule reads.
    /// Guards _bots, _counts and _choicePicks: UpdateBot runs on map workers,
    /// StopBot/Load/commands on the world thread. Never held across a call into
    /// the Player, the world or another manager.
    mutable std::mutex _lock;
    std::map<ObjectGuid, BotSpec> _bots;   // bot-state: kept _lock the roster-wide spec cache the diversity counts are built from
    std::map<uint8, std::map<uint32, uint32>> _counts;

    /// The specialization a bot picked in a PlayerChoice, until it holds it (guarded by _lock).
    std::map<ObjectGuid, uint32> _choicePicks;   // bot-state: teardown BotSpecMgr::StopBot

    /// Tank/heal specs already warned about (no rotation / no talent build) since
    /// the last `Load`.
    mutable std::mutex _warnLock;
    mutable std::set<uint32> _warnedSpecs;
};

#define sBotSpecMgr BotSpecMgr::instance()

#endif // TRINITYCORE_BOT_SPEC_MGR_H
