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

#ifndef TRINITYCORE_BOT_LFG_MGR_INTERNAL_H
#define TRINITYCORE_BOT_LFG_MGR_INTERNAL_H

#include "BotEventLog.h"
#include "BotLfgMgr.h"
#include "LFGMgr.h"
#include <span>
#include <string>
#include <vector>

struct LFGDungeonsEntry;
struct PlayerConditionEntry;

/// The helpers more than one source of `BotLfgMgr` uses; defined in BotLfgMgr.cpp.
namespace BotLfgDetail
{
    /// How long a bot the finder refused is kept out of the candidate pool. The
    /// gates that refuse a join (level, gear score, timeline, a missing areatrigger
    /// or lock row) are per character and do not change in seconds, so retrying
    /// sooner only floods the log; the backoff also lets the party seat a
    /// replacement instead of stalling on a member that can never queue.
    constexpr uint32 BOT_LFG_REFUSED_BACKOFF_MS = 60 * 1000;

    /// The composition a 5-man dungeon needs (`LFG_TANKS_NEEDED` /
    /// `LFG_HEALERS_NEEDED`); the remaining party slots are damage.
    constexpr uint32 BOT_LFG_TANKS = lfg::LFG_TANKS_NEEDED;

    constexpr uint32 BOT_LFG_HEALERS = lfg::LFG_HEALERS_NEEDED;

    constexpr uint32 BOT_LFG_DAMAGE = lfg::LFG_DPS_NEEDED;

    /// The composition one group of a dungeon needs, from the finder's own record of it
    /// (`LFGDungeonData::tanksNeeded/healersNeeded/dpsNeeded`, the `LFGDungeons.db2` counts): 1/1/3 for
    /// a 5-player dungeon, 2/5/18 for a raid finder wing such as Arcing Aqueducts.
    struct PartyComposition
    {
        uint32 Tanks = BOT_LFG_TANKS;
        uint32 Healers = BOT_LFG_HEALERS;
        uint32 Damage = BOT_LFG_DAMAGE;

        uint32 Size() const { return Tanks + Healers + Damage; }
    };

    PartyComposition CompositionOf(uint32 dungeonId);

    /// The `Bot.Raid.DungeonId` wings the raiding queue keeps (`Bot.Raid.Enabled`), empty while it is off.
    std::vector<uint32> RaidQueueDungeonIds();

    /// The roles a class's specializations can declare, from the same
    /// `ChrSpecialization.db2` rows the finder's own `FilterClassRoles` builds its
    /// table from: a spec's `Role` is the finder's role bit `1 << (Role + 1)`.
    /// Addressed by class id rather than by a live bot because the generator needs
    /// the answer for a class *before* any character of it exists.
    uint8 ClassLfgRoles(uint8 charClass);

    /// The roles this bot's *class* can declare before the finder's own filter.
    ///
    /// This mirrors `LFGMgr::FilterClassRoles` exactly, and that mirror is the
    /// point: the filter derives the allowed roles from the class's
    /// specializations (`ChrSpecialization.db2`), **not** from the bot's active
    /// specialization, and masks a join's declared roles with them. So a hybrid
    /// class may declare tank or healer while specced damage, and a pure damage
    /// class (rogue, mage) genuinely cannot - its declared role would be masked
    /// away and `LFGMgr::JoinLfg` would return without queueing anything.
    uint8 AllowedLfgRoles(Player const* bot);

    /// The finder role bit a character's *current* primary specialization fills
    ///: its `ChrSpecialization.db2` `Role`, as the same
    /// `1 << (Role + 1)` bit `ClassLfgRoles` builds the class's capability from.
    /// `PLAYER_ROLE_NONE` below `MIN_SPECIALIZATION_LEVEL`, on the class's `Initial`
    /// pseudo-spec (`OrderIndex` `INITIAL_SPECIALIZATION_INDEX`) or on no spec: such a
    /// bot fills no role by its spec, so the pickers neither prefer nor penalise it.
    /// Addressed by class/level/spec id because the offline pool reuse reads the
    /// saved spec of a character that has no `Player`.
    uint8 SpecLfgRole(uint8 charClass, uint8 level, uint32 specId);

    uint8 SpecLfgRole(Player const* bot);

    /// One candidate of a seating the spec-match rule reorders: what its class can
    /// declare, the role its current spec fills, and the role it is seated in
    /// (`PLAYER_ROLE_NONE` = not seated).
    struct SpecSeat
    {
        uint8 Allowed = 0;
        uint8 SpecRole = 0;
        uint8 Seat = 0;
    };

    /// The rule every bot picker of this manager shares: a bot
    /// whose current spec already fills a slot wins that slot, so
    /// `ApplyQueuedRoleSpec` respecs as few bots as possible - and never at the price
    /// of a seat.
    ///
    /// `seats` arrives seated by the picker's own rule (tank > healer > damage in
    /// `TakePartySlot`'s order, most-constrained-first in `PlanFill`), listed in that
    /// picker's preference order. This only applies moves that keep the number of
    /// tanks, healers and damage seated *exactly* as that rule seated them and that
    /// strictly raise the number of spec-matched seats:
    ///   * a swap of the roles of two seated bots each class can declare the other's role;
    ///   * a replacement of a seated bot by an unseated one whose spec fills the seat.
    /// The best move of the first mismatched seat (in list order) is taken - a swap
    /// before a replacement on equal gain, the earlier candidate on a tie - until no
    /// move gains. Each move raises the matched count, so this ends within
    /// `seats.size()` moves; the picker's rule stays the fallback (no move, no change)
    /// and the tie-breaker (list order) among equally matched bots.
    /// Returns the number of moves made.
    uint32 PreferSpecSeats(std::vector<SpecSeat>& seats);

    char const* LfgStateNameText(uint8 state);

    /// Why `LFGMgr::GetLockedDungeons` refuses a dungeon for a player, in words a
    /// log or a command line can carry.
    ///
    /// `LFG_LOCKSTATUS_HAS_RESTRICTION` is the finder's one status for three
    /// different causes, so it is named as what it is *and* what it can be: a
    /// Chromie Time timeline that does not cover the dungeon's expansion
    /// (`LFGMgr.cpp`, the mask test), a dungeon whose teleport target the loader
    /// could not resolve, and a MapDifficulty condition the player does not meet
    /// (commit 097bb42301 added the last two). Claiming only the timeline - as this
    /// line did - named a cause the status does not carry. `LfgLockDetailReason` is
    /// the variant that can say more, because it also knows the dungeon and the player.
    char const* LfgLockStatusName(uint32 status);

    /// `LfgLockStatusName` narrowed by the two values the finder's own status does
    /// not carry: which dungeon the lock is about and the timeline of the player it
    /// is about.
    ///
    /// Of `LFG_LOCKSTATUS_HAS_RESTRICTION`'s three causes, the *era* one is a pure
    /// function of the player's `ChromieTimeExpansionMask` and the dungeon's
    /// expansion (the very test `LFGMgr` makes), so this can rule it in or out:
    ///
    ///   * a mask that does **not** cover the dungeon's expansion is at least the era
    ///     one - and the other two may sit on top of it, which only a re-read of the
    ///     lock map *after* the timeline is moved can settle (`BotLfgMgr::ApplyFill`
    ///     does exactly that);
    ///   * a mask that does cover it - or no mask at all - cannot be the era one, so
    ///     the status is the teleport-target or the MapDifficulty cause. The finder
    ///     does not say which of the two, and this manager cannot either.
    char const* LfgLockDetailReason(Player const* bot, uint32 expansion, uint32 status);

    /// The era of a Chromie Time record, for a log line: 0 is "none", and an id
    /// this client does not ship (a stale character row can hold one) reads as
    /// "unknown" instead of asserting.
    char const* EraNameOfRecord(uint32 recordId);

    /// A `Group.finder.<type>` (or any instance-block Group) row about `bot` for finder dungeon
    /// `dungeonId`, with the instance block filled from the bot's own group and the instance it stands in (0 when
    /// it is not on the dungeon's map). The caller adds its fields and emits.
    BotEvent GroupRow(char const* feature, char const* type, Player const* bot, uint32 dungeonId, char const* by = "framework");

    /// The same for a row with no player in hand (a guid, or a group): `guid` empty = not about one bot.
    BotEvent GroupRowOf(char const* feature, char const* type, ObjectGuid const& guid, uint32 dungeonId, ObjectGuid const& group,
        uint32 instanceId, char const* by = "framework");

    /// The run's instance id for a group's run row: the dungeon manager's record of the run, else the instance any of
    /// `members` stands in on the dungeon's map.
    uint32 RunInstanceOf(ObjectGuid const& group, uint32 dungeonId, std::vector<ObjectGuid> const& members);

    /// One declared role covers one slot, the way `LFGMgr::CheckGroupRoles`
    /// prefers it: a member that declared several covers the most specific one
    /// (tank, then healer, then damage), never two slots at once.
    void CountDeclaredRole(uint8 role, uint32& tanks, uint32& healers, uint32& damage);

    void CountDeclaredRoles(lfg::LfgRolesMap const& roles, uint32& tanks, uint32& healers, uint32& damage);

    /// The level part of one PlayerCondition over a plain level: `IsAtMaxExpansionLevel` and the `ContentTuningID`
    /// band, as `ConditionMgr::IsPlayerMeetingCondition` tests them.
    bool LevelFailsCondition(uint8 level, std::span<uint32 const> conditionalFlags, PlayerConditionEntry const* condition);

    /// The level part of the dungeon's MapDifficulty conditions, over plain numbers. Mirrors
    /// `ConditionMgr::IsPlayerMeetingCondition` (ConditionMgr.cpp, the `IsAtMaxExpansionLevel` test and the
    /// `ContentTuningID` band with `IncludeLevelDelta` / `WithinOrAboveRecord` / `InvertContentTuning`), applied to
    /// each condition `LFGMgr::GetLockedDungeons` checks (`GetDownscaledMapDifficultyData` of the dungeon's
    /// map and difficulty). `UseEffectiveLevel` uses the plain level: an offline member has no effective level and a
    /// bot's equals its level.
    bool LevelFitsMapDifficulty(uint8 level, std::span<uint32 const> conditionalFlags, LFGDungeonsEntry const* entry, std::string& why);

    /// The two level gates a party member for \a dungeonId has to pass, as
    /// `CandidateLevelFits` applies them, over plain numbers so an
    /// *offline* candidate - which has no `Player` yet - can be judged from the
    /// character cache:
    ///
    ///  * the dungeon's own band, resolved the way the finder's join gate resolves it
    ///    (`DB2Manager::GetContentTuningData` of the dungeon's `ContentTuningID`, with
    ///    \a conditionalFlags) - the same `[MinLevel..MaxLevel]`
    ///    `LFGMgr::GetLockedDungeons` refuses a join with;
    ///  * `Bot.Dungeon.MaxLevelDelta` levels *above the waiting human*, because the
    ///    instance is scaled to the party and only a member above it trivializes (or
    ///    endangers) the run.
    bool LevelFitsDungeonAndHuman(uint8 level, std::span<uint32 const> conditionalFlags, uint8 humanLevel, uint32 dungeonId, std::string& why);
} // namespace BotLfgDetail

#endif // TRINITYCORE_BOT_LFG_MGR_INTERNAL_H
