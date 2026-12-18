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

#include "BotLfgMgr.h"
#include "BotPerf.h"
#include "TemporarySummon.h"
#include "BotEventLog.h"
#include "BotDungeonMgr.h"
#include "BotGearMgr.h"
#include "ItemBonusMgr.h"
#include "BotGroupEvent.h"
#include "BotMgr.h"
#include "BotPoolMgr.h"
#include "BotRotationMgr.h"
#include "BotTalentMgr.h"
#include "BotGroupStuckMgr.h"
#include "CharacterCache.h"
#include "ConditionMgr.h"
#include "Config.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "BotStageMgr.h"
#include "GroupMgr.h"
#include "LFGMgr.h"
#include "Log.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MapManager.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "StringFormat.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <map>
#include <set>
#include <cmath>

namespace
{
    /// How long `QueueParty` waits between two attempts. Long enough that a
    /// refused join is not retried every tick (the LFG gates it hit - level,
    /// gear, timeline, a missing areatrigger - do not change in a second), short
    /// enough that a scripted test sees the party fill within a few seconds.
    constexpr uint32 BOT_LFG_QUEUE_ATTEMPT_INTERVAL_MS = 5000;
    /// How long a premade raid's membership must stay unchanged before its leader queues it.
    constexpr uint32 BOT_LFG_PREMADE_SETTLE_MS = 3000;
    /// The wait before a premade raid the finder did not take is tried again.
    constexpr uint32 BOT_LFG_PREMADE_RETRY_MS = 60000;

    /// How long a self-queue role slot stays open with no candidate whose current spec fills it before a
    /// candidate of another spec is seated in it (and respecced by `ApplyQueuedRoleSpec`). Bots log in and
    /// leave their runs one at a time, so a slot left open at one attempt is usually filled in spec a few
    /// attempts later; seating the first hybrid to arrive would respec it away from its build.
    constexpr uint32 BOT_LFG_OFF_SPEC_WAIT_MS = 60 * IN_MILLISECONDS;

    /// How long the human-side sweep waits between two passes. It walks every
    /// online session and (for a waiting player) the finder's lock map, so it is
    /// emphatically not a per-bot-tick job; a couple of seconds still fills a
    /// queue before a human notices the wait.
    constexpr uint32 BOT_LFG_HUMAN_SWEEP_INTERVAL_MS = 2000;

    /// The re-sends of a finder teleport refused for a state of the bot's own that ends by itself -
    /// its own teleport pending, falling, jumping (`BotLfgMgr::RetryRefusedLfgTeleport`): each waits
    /// for the bot to settle, the attempts are this far apart, and all of them fit well inside
    /// `Bot.Dungeon.StuckSeconds`.
    constexpr uint32 LFG_TELEPORT_RETRIES = 5;
    constexpr uint32 LFG_TELEPORT_RETRY_MS = 2 * IN_MILLISECONDS;

    /// How long one waiting human is left alone between two fill attempts. The
    /// sweep runs on its own clock; this keeps a wait that cannot be filled (an
    /// era-locked pool, an empty roster) from re-planning - and re-logging - every
    /// two seconds.
    constexpr uint32 BOT_LFG_HUMAN_RETRY_MS = 5000;

    /// How long a bot the finder refused is kept out of the candidate pool. The
    /// gates that refuse a join (level, gear score, timeline, a missing areatrigger
    /// or lock row) are per character and do not change in seconds, so retrying
    /// sooner only floods the log; the backoff also lets the party seat a
    /// replacement instead of stalling on a member that can never queue.
    constexpr uint32 BOT_LFG_REFUSED_BACKOFF_MS = 60 * 1000;

    /// `Bot.Dungeon.MaxLevelDelta`'s default: how many levels above the waiting
    /// human a candidate may be before the fill passes it over.
    /// The same number the questing side refuses a target above the bot with
    /// (`Bot.Questing.MaxTargetLevelDelta`): one framework answer to "how far
    /// above is too far". `-1` (or any negative) turns the gate off; the
    /// dungeon's own content-tuning band is checked regardless.
    constexpr int32 BOT_LFG_MAX_LEVEL_DELTA = 3;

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

    PartyComposition CompositionOf(uint32 dungeonId)
    {
        uint8 tanks = 0, healers = 0, damage = 0;
        sLFGMgr->GetDungeonRoleCounts(dungeonId, tanks, healers, damage);
        return { tanks, healers, damage };
    }

    /// `Bot.Dungeon.DungeonId` (or another id-list key): one LFGDungeons id, or a comma/space separated list (the
    /// multi-dungeon stress harness). 0 = unset.
    std::vector<uint32> ConfiguredDungeonIds(char const* key = "Bot.Dungeon.DungeonId", char const* fallback = "0")
    {
        std::vector<uint32> ids;
        std::string const raw = sConfigMgr->GetStringDefault(key, fallback);
        for (std::string_view token : Trinity::Tokenize(raw, ',', false))
            for (std::string_view part : Trinity::Tokenize(token, ' ', false))
                if (Optional<uint32> id = Trinity::StringTo<uint32>(part))
                    if (*id && std::find(ids.begin(), ids.end(), *id) == ids.end())
                        ids.push_back(*id);
        return ids;
    }

    /// The `Bot.Raid.DungeonId` wings the raiding queue keeps (`Bot.Raid.Enabled`), empty while it is off.
    std::vector<uint32> RaidQueueDungeonIds()
    {
        if (!sConfigMgr->GetBoolDefault("Bot.Raid.Enabled", false))
            return {};
        return ConfiguredDungeonIds("Bot.Raid.DungeonId", "3316");
    }

    /// True when `bot` is out of the finder (LFG state NONE) and in a group the finder did not form.
    bool InForeignGroup(Player const* bot)
    {
        Group const* group = bot->GetGroup();
        return group && !group->isLFGGroup() && sLFGMgr->GetState(bot->GetGUID()) == lfg::LFG_STATE_NONE;
    }

    /// The roles a class's specializations can declare, from the same
    /// `ChrSpecialization.db2` rows the finder's own `FilterClassRoles` builds its
    /// table from: a spec's `Role` is the finder's role bit `1 << (Role + 1)`.
    /// Addressed by class id rather than by a live bot because the generator needs
    /// the answer for a class *before* any character of it exists.
    uint8 ClassLfgRoles(uint8 charClass)
    {
        uint8 allowed = lfg::PLAYER_ROLE_LEADER;
        for (uint32 i = 0; i < MAX_SPECIALIZATIONS; ++i)
            if (ChrSpecializationEntry const* specialization = sDB2Manager.GetChrSpecializationByIndex(charClass, i))
                allowed |= 1 << (uint8(specialization->Role) + 1);

        return allowed;
    }

    /// The roles this bot's *class* can declare before the finder's own filter.
    ///
    /// This mirrors `LFGMgr::FilterClassRoles` exactly, and that mirror is the
    /// point: the filter derives the allowed roles from the class's
    /// specializations (`ChrSpecialization.db2`), **not** from the bot's active
    /// specialization, and masks a join's declared roles with them. So a hybrid
    /// class may declare tank or healer while specced damage, and a pure damage
    /// class (rogue, mage) genuinely cannot - its declared role would be masked
    /// away and `LFGMgr::JoinLfg` would return without queueing anything.
    uint8 AllowedLfgRoles(Player const* bot)
    {
        return ClassLfgRoles(bot->GetClass());
    }

    /// The finder role bit a character's *current* primary specialization fills
    ///: its `ChrSpecialization.db2` `Role`, as the same
    /// `1 << (Role + 1)` bit `ClassLfgRoles` builds the class's capability from.
    /// `PLAYER_ROLE_NONE` below `MIN_SPECIALIZATION_LEVEL`, on the class's `Initial`
    /// pseudo-spec (`OrderIndex` `INITIAL_SPECIALIZATION_INDEX`) or on no spec: such a
    /// bot fills no role by its spec, so the pickers neither prefer nor penalise it.
    /// Addressed by class/level/spec id because the offline pool reuse reads the
    /// saved spec of a character that has no `Player`.
    uint8 SpecLfgRole(uint8 charClass, uint8 level, uint32 specId)
    {
        if (level < MIN_SPECIALIZATION_LEVEL || !specId)
            return lfg::PLAYER_ROLE_NONE;

        ChrSpecializationEntry const* specialization = sChrSpecializationStore.LookupEntry(specId);
        if (!specialization || specialization->ClassID != charClass || specialization->OrderIndex < 0
            || specialization->OrderIndex >= INITIAL_SPECIALIZATION_INDEX)
            return lfg::PLAYER_ROLE_NONE;

        return uint8(1 << (uint8(specialization->Role) + 1));
    }

    uint8 SpecLfgRole(Player const* bot)
    {
        return SpecLfgRole(bot->GetClass(), bot->GetLevel(), uint32(bot->GetPrimarySpecialization()));
    }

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
    uint32 PreferSpecSeats(std::vector<SpecSeat>& seats)
    {
        auto match = [](SpecSeat const& seat, uint8 role) -> int32 { return role && seat.SpecRole == role ? 1 : 0; };

        uint32 moves = 0;
        for (bool improved = true; improved;)
        {
            improved = false;
            for (std::size_t i = 0; i < seats.size() && !improved; ++i)
            {
                SpecSeat& held = seats[i];
                if (!held.Seat || match(held, held.Seat))
                    continue;

                std::size_t best = seats.size();
                int32 bestGain = 0;
                bool bestSwap = false;
                for (std::size_t j = 0; j < seats.size(); ++j)
                {
                    if (j == i)
                        continue;

                    SpecSeat const& other = seats[j];
                    int32 gain = 0;
                    bool swap = false;
                    if (other.Seat)
                    {
                        if (other.Seat == held.Seat || !(held.Allowed & other.Seat) || !(other.Allowed & held.Seat))
                            continue;

                        gain = match(held, other.Seat) + match(other, held.Seat) - match(other, other.Seat);
                        swap = true;
                    }
                    else
                    {
                        if (!(other.Allowed & held.Seat))
                            continue;

                        gain = match(other, held.Seat);
                    }

                    if (gain > bestGain || (gain == bestGain && gain > 0 && swap && !bestSwap))
                    {
                        best = j;
                        bestGain = gain;
                        bestSwap = swap;
                    }
                }

                if (best == seats.size())
                    continue;

                std::swap(held.Seat, seats[best].Seat);
                improved = true;
                ++moves;
            }
        }

        return moves;
    }

    char const* LfgStateNameText(uint8 state)
    {
        switch (lfg::LfgState(state))
        {
            case lfg::LFG_STATE_NONE:              return "none";
            case lfg::LFG_STATE_ROLECHECK:         return "rolecheck";
            case lfg::LFG_STATE_QUEUED:            return "queued";
            case lfg::LFG_STATE_PROPOSAL:          return "proposal";
            case lfg::LFG_STATE_DUNGEON:           return "dungeon";
            case lfg::LFG_STATE_FINISHED_DUNGEON:  return "finished-dungeon";
            case lfg::LFG_STATE_RAIDBROWSER:       return "raidbrowser";
            default:                               return "unknown";
        }
    }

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
    char const* LfgLockStatusName(uint32 status)
    {
        switch (status)
        {
            case lfg::LFG_LOCKSTATUS_INSUFFICIENT_EXPANSION:   return "the account's expansion is too low for it";
            case lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL:            return "the level is below its band";
            case lfg::LFG_LOCKSTATUS_TOO_HIGH_LEVEL:           return "the level is above its band";
            case lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE:       return "the item level is below its requirement";
            case lfg::LFG_LOCKSTATUS_TOO_HIGH_GEAR_SCORE:      return "the item level is above its requirement";
            case lfg::LFG_LOCKSTATUS_RAID_LOCKED:              return "it is locked (instance lock, disabled map or no permission)";
            case lfg::LFG_LOCKSTATUS_NO_SPEC:                  return "no specialization";
            case lfg::LFG_LOCKSTATUS_HAS_RESTRICTION:          return "the finder's generic restriction: a Chromie Time timeline outside its era, "
                                                                      "a dungeon with no usable teleport target, or a map-difficulty condition";
            case lfg::LFG_LOCKSTATUS_ATTUNEMENT_TOO_LOW_LEVEL: return "attunement level is too low";
            case lfg::LFG_LOCKSTATUS_ATTUNEMENT_TOO_HIGH_LEVEL:return "attunement level is too high";
            case lfg::LFG_LOCKSTATUS_QUEST_NOT_COMPLETED:      return "a required quest is not completed";
            case lfg::LFG_LOCKSTATUS_MISSING_ITEM:             return "a required item is missing";
            case lfg::LFG_LOCKSTATUS_NOT_IN_SEASON:            return "it is out of season, disabled, or its RequiredPlayerConditionId does not hold";
            case lfg::LFG_LOCKSTATUS_MISSING_ACHIEVEMENT:      return "a required achievement is missing";
            default:                                           return "locked";
        }
    }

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
    char const* LfgLockDetailReason(Player const* bot, uint32 expansion, uint32 status)
    {
        if (status != lfg::LFG_LOCKSTATUS_HAS_RESTRICTION)
            return LfgLockStatusName(status);

        uint32 const mask = uint32(bot->m_playerData->CtrOptions->ChromieTimeExpansionMask);
        if (mask && !(mask & (1u << expansion)))
            return "a Chromie Time timeline outside its era";

        if (mask)
            return "the finder's generic restriction, and not the era: the bot's timeline already covers that "
                "expansion, so it is the dungeon's missing teleport target or a MapDifficulty condition";

        return "the finder's generic restriction, and not the era: the bot carries no timeline at all, so it is the "
            "dungeon's missing teleport target or a MapDifficulty condition";
    }

    /// The era of a Chromie Time record, for a log line: 0 is "none", and an id
    /// this client does not ship (a stale character row can hold one) reads as
    /// "unknown" instead of asserting.
    char const* EraNameOfRecord(uint32 recordId)
    {
        if (!recordId)
            return "none";

        if (UIChromieTimeExpansionInfoEntry const* entry = sUIChromieTimeExpansionInfoStore.LookupEntry(recordId))
            return Player::GetChromieTimeEraName(uint32(entry->ExpansionMask));

        return "unknown";
    }

    /// A `Group.finder.<type>` (or any instance-block Group) row about `bot` for finder dungeon
    /// `dungeonId`, with the instance block filled from the bot's own group and the instance it stands in (0 when
    /// it is not on the dungeon's map). The caller adds its fields and emits.
    BotEvent GroupRow(char const* feature, char const* type, Player const* bot, uint32 dungeonId, char const* by = "framework")
    {
        BotEvent ev("Group", feature, type);
        ev.Bot(bot).By(by);
        // A bot on an instance map with no finder record left (parked, sent out after its run): the dungeon of the map.
        if (!dungeonId && bot && bot->IsInWorld() && bot->GetMap()->IsDungeon())
            dungeonId = GroupLfgDungeonOfMap(bot->GetMapId(), uint32(bot->GetMap()->GetDifficultyID()));
        Group const* group = bot ? bot->GetGroup() : nullptr;
        GroupInstanceBlock(ev, dungeonId, group ? group->GetGUID() : ObjectGuid::Empty,
            GroupInstanceIdOf(bot, GroupDungeonMapOf(dungeonId)));
        return ev;
    }

    /// The same for a row with no player in hand (a guid, or a group): `guid` empty = not about one bot.
    BotEvent GroupRowOf(char const* feature, char const* type, ObjectGuid const& guid, uint32 dungeonId, ObjectGuid const& group,
        uint32 instanceId, char const* by = "framework")
    {
        BotEvent ev("Group", feature, type);
        if (!guid.IsEmpty())
            ev.Guid(guid);
        ev.By(by);
        GroupInstanceBlock(ev, dungeonId, group, instanceId);
        return ev;
    }

    /// The run's instance id for a group's run row: the dungeon manager's record of the run, else the instance any of
    /// `members` stands in on the dungeon's map.
    uint32 RunInstanceOf(ObjectGuid const& group, uint32 dungeonId, std::vector<ObjectGuid> const& members)
    {
        if (uint32 const id = sBotDungeonMgr->GetRunInstanceId(group))
            return id;
        uint32 const mapId = GroupDungeonMapOf(dungeonId);
        for (ObjectGuid const& member : members)
            if (uint32 const id = GroupInstanceIdOf(ObjectAccessor::FindConnectedPlayer(member), mapId))
                return id;
        return 0;
    }

    /// One declared role covers one slot, the way `LFGMgr::CheckGroupRoles`
    /// prefers it: a member that declared several covers the most specific one
    /// (tank, then healer, then damage), never two slots at once.
    void CountDeclaredRole(uint8 role, uint32& tanks, uint32& healers, uint32& damage)
    {
        if (role & lfg::PLAYER_ROLE_TANK)
            ++tanks;
        else if (role & lfg::PLAYER_ROLE_HEALER)
            ++healers;
        else if (role & lfg::PLAYER_ROLE_DAMAGE)
            ++damage;
    }

    void CountDeclaredRoles(lfg::LfgRolesMap const& roles, uint32& tanks, uint32& healers, uint32& damage)
    {
        for (std::pair<ObjectGuid const, uint8> const& member : roles)
            CountDeclaredRole(member.second, tanks, healers, damage);
    }

    /// The slot one more member of a `partySize`-member party takes: the first of
    /// tank / healer / damage its class can still fill, given the slots already
    /// covered in `tanks` / `healers` / `damage`. One member covers one slot, and
    /// the order is tank before healer before damage, the way
    /// `LFGMgr::CheckGroupRoles` prefers it and `CountDeclaredRole` reads it.
    /// Returns `PLAYER_ROLE_NONE` when the composition has no slot left for it.
    ///
    /// This is the fit `QueueParty` seats its candidate pool with. It is a shared
    /// helper because the role check a party's *own* join starts (`FitRoleCheckRole`)
    /// must seat the party by the same rule: the all-bot queue and a human's party
    /// cannot be allowed to disagree about who covers what.
    uint8 TakePartySlot(uint32& tanks, uint32& healers, uint32& damage, uint32 partySize, uint8 allowedRoles, uint32 parties = 1,
        PartyComposition const& composition = {})
    {
        if (tanks < composition.Tanks * parties && (allowedRoles & lfg::PLAYER_ROLE_TANK))
        {
            ++tanks;
            return lfg::PLAYER_ROLE_TANK;
        }

        if (healers < composition.Healers * parties && (allowedRoles & lfg::PLAYER_ROLE_HEALER))
        {
            ++healers;
            return lfg::PLAYER_ROLE_HEALER;
        }

        uint32 const wantedDamage = partySize > (composition.Tanks + composition.Healers) * parties
            ? partySize - (composition.Tanks + composition.Healers) * parties : 0;
        if (damage < wantedDamage && (allowedRoles & lfg::PLAYER_ROLE_DAMAGE))
        {
            ++damage;
            return lfg::PLAYER_ROLE_DAMAGE;
        }

        return lfg::PLAYER_ROLE_NONE;
    }

    /// The role a role check the *party's own* join started leaves for `bot`, or
    /// `PLAYER_ROLE_NONE` when its class can fill nothing at all.
    ///
    /// Such a check has no `_assignment` to answer from - a human formed a party
    /// of bots and clicked the finder - and the finder accepts the round only if
    /// its members cover exactly one slot each against `LFG_TANKS_NEEDED` /
    /// `LFG_HEALERS_NEEDED` / `LFG_DPS_NEEDED` (`LFGMgr::CheckGroupRoles`, which
    /// backtracks over a member that declared several roles). So the whole party
    /// is seated here the way `QueueParty` seats its all-bot pool: every member
    /// that already declared holds its declaration and counts against its slot,
    /// and everyone else - this bot included, at its turn - takes the first slot
    /// its class can still fill, in a stable (guid) order. A member that has not
    /// answered yet is seated by what its *class* can fill, which is the
    /// optimistic reading: a declaration is never wider than the capability it
    /// replaces, so an answer that lands later cannot take this bot's slot away,
    /// and the fit reads the same however the party's ticks interleave.
    ///
    /// The fit is then *shown to the finder* before anything is declared
    /// (`CheckGroupRoles` on the whole prospective declaration map). Tank before
    /// healer is not always the assignment a party needs - seating a paladin on
    /// the tank slot can strand the healer slot the party was counting on - so a
    /// fit that does not compose falls back to what this bot's class can fill,
    /// i.e. the multi-role declaration the finder's own backtracking handles. A
    /// party this fit cannot seat is therefore never one the finder would have
    /// accepted.
    uint8 FitRoleCheckRole(Player const* bot, Group* group, lfg::LfgRolesMap const& declared)
    {
        // A raid's role check is the raid finder's: each member answers with its spec's role and
        // LFGMgr::CheckRaidRoles seats the round. The 5-player fit below never runs on it: its
        // CheckGroupRoles backtracks over every hybrid of the whole raid.
        // A stage file's `finder_role` is the bot's answer whatever the party's composition: the stage put it
        // in that seat on purpose.
        if (uint8 const staged = sBotLfgMgr->GetStagedFinderRole(bot->GetGUID()))
            return staged;

        if (group->GetMembersCount() > MAX_GROUP_SIZE)
        {
            if (uint8 const queued = sBotLfgMgr->QueuedRole(bot))
                return queued;
            return uint8(AllowedLfgRoles(bot) & ~lfg::PLAYER_ROLE_LEADER);
        }

        std::map<ObjectGuid, uint8> members;    // guid -> what its class can fill
        uint32 tanks = 0, healers = 0, damage = 0;
        for (GroupReference const& ref : group->GetMembers())
        {
            Player* member = ref.GetSource();
            if (!member)
                continue;

            lfg::LfgRolesMap::const_iterator it = declared.find(member->GetGUID());
            uint8 const declaredRole = it == declared.end() ? lfg::PLAYER_ROLE_NONE : uint8(it->second & ~lfg::PLAYER_ROLE_LEADER);
            if (declaredRole)
                CountDeclaredRole(declaredRole, tanks, healers, damage);
            else
                members[member->GetGUID()] = uint8(AllowedLfgRoles(member) & ~lfg::PLAYER_ROLE_LEADER);
        }

        uint32 const partySize = group->GetMembersCount();

        // Seat the undeclared members by the shared rule, then let a member whose
        // current spec fills a slot take it (`PreferSpecSeats`).
        std::vector<SpecSeat> seats;
        seats.reserve(members.size());
        for (std::pair<ObjectGuid const, uint8> const& member : members)
        {
            Player const* memberPlayer = ObjectAccessor::FindConnectedPlayer(member.first);
            seats.push_back({ member.second, memberPlayer ? sBotLfgMgr->QueuedRole(memberPlayer) : uint8(lfg::PLAYER_ROLE_NONE),
                TakePartySlot(tanks, healers, damage, partySize, member.second) });
        }

        PreferSpecSeats(seats);

        std::map<ObjectGuid, uint8> prospective;
        uint8 fitted = lfg::PLAYER_ROLE_NONE;
        std::size_t index = 0;
        for (std::pair<ObjectGuid const, uint8> const& member : members)
        {
            uint8 const role = seats[index++].Seat;
            prospective[member.first] = role ? role : member.second;
            if (member.first == bot->GetGUID())
                fitted = role;
        }

        // The whole round this fit implies: the declarations already in place,
        // plus the slot each remaining member is seated in (or what its class can
        // fill, when the composition has no slot for it).
        for (GroupReference const& ref : group->GetMembers())
        {
            if (Player* member = ref.GetSource())
            {
                lfg::LfgRolesMap::const_iterator it = declared.find(member->GetGUID());
                uint8 const declaredRole = it == declared.end() ? lfg::PLAYER_ROLE_NONE : uint8(it->second & ~lfg::PLAYER_ROLE_LEADER);
                if (declaredRole)
                    prospective[member->GetGUID()] = declaredRole;
            }
        }

        lfg::LfgRolesMap check = prospective;
        if (fitted && lfg::LFGMgr::CheckGroupRoles(check))
            return fitted;

        // The fit does not compose, so answer the way this layer always did: with
        // what the class can fill, leaving the choice to the finder.
        return uint8(AllowedLfgRoles(bot) & ~lfg::PLAYER_ROLE_LEADER);
    }

    /// One role bit out of an LFG role mask, most specific first - the same order
    /// `CountDeclaredRole` counts in and the same preference the finder's own
    /// composition rule narrows a hybrid to (`LFGMgr::CheckGroupRoles` removes
    /// damage, then healer, then tank until the party fits 1/1/3). Used to read a
    /// role out of a mask the finder holds, so a declaration of several roles
    /// resolves the way the queue will resolve it.
    uint8 PrimaryLfgRole(uint8 roles)
    {
        roles = uint8(roles & ~lfg::PLAYER_ROLE_LEADER);
        if (roles & lfg::PLAYER_ROLE_TANK)
            return lfg::PLAYER_ROLE_TANK;
        if (roles & lfg::PLAYER_ROLE_HEALER)
            return lfg::PLAYER_ROLE_HEALER;
        if (roles & lfg::PLAYER_ROLE_DAMAGE)
            return lfg::PLAYER_ROLE_DAMAGE;
        return lfg::PLAYER_ROLE_NONE;
    }

    /// The one-line reason a group of roles still cannot be formed.
    std::string MissingRolesText(uint32 tanks, uint32 healers, uint32 damage)
    {
        std::string missing;
        auto add = [&missing](char const* what, uint32 count)
        {
            if (!count)
                return;
            if (!missing.empty())
                missing.append(", ");
            missing.append(Trinity::StringFormat("{} {}", count, what));
        };
        add("tank", tanks);
        add("healer", healers);
        add("damage", damage);
        return missing;
    }

    /// How long a generated bot may wait to be *seated* by the fill it was created
    /// for before its request gives up on the seat. The bot itself
    /// is already a pool member and stays one; what this bounds is the request, which
    /// is what stops a second bot from being created for the same slot - so it only
    /// fires when the fill keeps planning the wait without ever picking the bot (a
    /// dungeon that changed, a candidate the finder refuses). The fill seats it on its
    /// next pass, i.e. within one human sweep.
    constexpr uint32 BOT_LFG_GENERATION_SEAT_TIMEOUT_MS = 60 * 1000;

    /// How long a *reused* pool member may wait to be seated. Much
    /// shorter than a creation's: there is nothing to build, so a member that is not
    /// seated within a couple of sweeps never will be - the fill passed it over (it
    /// was dead, in a group, or the finder refused it) and the wait is better served by
    /// the next offline match.
    constexpr uint32 BOT_LFG_REUSE_SEAT_TIMEOUT_MS = 10 * 1000;

    /// The level part of the dungeon's MapDifficulty conditions, over plain numbers. Mirrors
    /// `ConditionMgr::IsPlayerMeetingCondition` (ConditionMgr.cpp, the `IsAtMaxExpansionLevel` test and the
    /// `ContentTuningID` band with `IncludeLevelDelta` / `WithinOrAboveRecord` / `InvertContentTuning`), applied to
    /// each condition `LFGMgr::GetLockedDungeons` checks (`GetDownscaledMapDifficultyData` of the dungeon's
    /// map and difficulty). `UseEffectiveLevel` uses the plain level: an offline member has no effective level and a
    /// bot's equals its level.
    bool LevelFitsMapDifficulty(uint8 level, std::span<uint32 const> conditionalFlags, LFGDungeonsEntry const* entry, std::string& why);

    /// The level part of one PlayerCondition over a plain level: `IsAtMaxExpansionLevel` and the `ContentTuningID`
    /// band, as `ConditionMgr::IsPlayerMeetingCondition` tests them.
    bool LevelFailsCondition(uint8 level, std::span<uint32 const> conditionalFlags, PlayerConditionEntry const* condition)
    {
        if (condition->GetFlags().HasFlag(PlayerConditionFlags::IsAtMaxExpansionLevel)
            && level < GetMaxLevelForExpansion(sWorld->getIntConfig(CONFIG_EXPANSION)))
            return true;

        if (Optional<ContentTuningLevels> levels = sDB2Manager.GetContentTuningData(condition->ContentTuningID, conditionalFlags))
        {
            bool const delta = condition->GetFlags().HasFlag(PlayerConditionFlags::IncludeLevelDelta);
            uint8 const minLevel = delta ? levels->MinLevelWithDelta : levels->MinLevel;
            uint8 maxLevel = 0;
            if (!condition->GetFlags().HasFlag(PlayerConditionFlags::WithinOrAboveRecord))
                maxLevel = delta ? levels->MaxLevelWithDelta : levels->MaxLevel;

            if (condition->GetFlags().HasFlag(PlayerConditionFlags::InvertContentTuning))
                return (minLevel && level >= minLevel && (!maxLevel || level <= maxLevel))
                    || (maxLevel && level <= maxLevel && (!minLevel || level >= minLevel));
            return (minLevel && level < minLevel) || (maxLevel && level > maxLevel);
        }
        return false;
    }

    /// The dungeon row's own gates an offline member is held to before it is woken, over what the fill knows
    /// without a `Player`: the row's PlayerCondition as the finder applies it (`LFGMgr::GetRequiredPlayerCondition`):
    /// its WorldStateExpression (the season split of
    /// the Heroic queues reads only time events) and its level part, and the dungeon's required average item
    /// level (`LFGMgr::GetRequiredItemLevel`) against the item level saved at the member's last logout. A
    /// member whose item level is not known yet (0) is not refused here: the finder's own lock map refuses it
    /// at its join after the login. The expression is evaluated on the queuing player's map: some
    /// WorldStateExpression functions read the map's difficulty and take no null map.
    bool SeasonAndGearFit(Map const* map, uint8 level, std::span<uint32 const> conditionalFlags, float averageItemLevel, uint32 dungeonId, std::string& why)
    {
        LFGDungeonsEntry const* entry = sLFGDungeonsStore.LookupEntry(dungeonId);
        if (!entry)
            return true;

        if (PlayerConditionEntry const* condition = sPlayerConditionStore.LookupEntry(sLFGMgr->GetRequiredPlayerCondition(dungeonId)))
        {
            if (!condition->GetFlags().HasFlag(PlayerConditionFlags::Disabled))
            {
                bool meets = true;
                if (WorldStateExpressionEntry const* expression = sWorldStateExpressionStore.LookupEntry(condition->WorldStateExpressionID))
                    meets = ConditionMgr::IsMeetingWorldStateExpression(map, expression);
                if (meets && LevelFailsCondition(level, conditionalFlags, condition))
                    meets = false;
                if (meets == condition->GetFlags().HasFlag(PlayerConditionFlags::Invert))
                {
                    why = Trinity::StringFormat("dungeon {} is not offered to it: its RequiredPlayerConditionId {} does not hold "
                        "(the season's world-state expression or its level band)", dungeonId, uint32(condition->ID));
                    return false;
                }
            }
        }

        uint16 const required = sLFGMgr->GetRequiredItemLevel(dungeonId);
        if (required && averageItemLevel > 0.0f && averageItemLevel < float(required))
        {
            why = Trinity::StringFormat("its average item level {:.1f} (saved at its last logout) is below dungeon {}'s required item level {}",
                averageItemLevel, dungeonId, uint32(required));
            return false;
        }

        return true;
    }

    bool LevelFitsMapDifficulty(uint8 level, std::span<uint32 const> conditionalFlags, LFGDungeonsEntry const* entry, std::string& why)
    {
        MapDifficultyEntry const* mapDiff = sDB2Manager.GetDownscaledMapDifficultyData(entry->MapID, Difficulty(entry->DifficultyID));
        if (!mapDiff)
            return true;
        DB2Manager::MapDifficultyConditionsContainer const* conditions = sDB2Manager.GetMapDifficultyConditions(mapDiff->ID);
        if (!conditions)
            return true;

        for (auto const& pair : *conditions)
        {
            PlayerConditionEntry const* condition = pair.second;
            if (!condition || condition->GetFlags().HasFlag(PlayerConditionFlags::Disabled))
                continue;

            if (LevelFailsCondition(level, conditionalFlags, condition))
            {
                why = Trinity::StringFormat("it is level {} and dungeon {}'s map difficulty {} requires a level it does not meet (PlayerCondition {})",
                    uint32(level), uint32(entry->ID), uint32(mapDiff->ID), uint32(condition->ID));
                return false;
            }
        }
        return true;
    }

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
    bool LevelFitsDungeonAndHuman(uint8 level, std::span<uint32 const> conditionalFlags, uint8 humanLevel, uint32 dungeonId, std::string& why)
    {
        LFGDungeonsEntry const* entry = sLFGDungeonsStore.LookupEntry(dungeonId);
        if (!entry)
        {
            why = "the client's LFGDungeons table holds no such dungeon";
            return false;
        }

        uint32 const contentTuningId = uint32(entry->ContentTuningID);
        Optional<ContentTuningLevels> levels = sDB2Manager.GetContentTuningData(contentTuningId, conditionalFlags);
        if (!levels)
        {
            why = Trinity::StringFormat("the dungeon's content tuning {} could not be resolved for it", contentTuningId);
            return false;
        }

        if (level < lfg::LFG_MIN_PLAYER_LEVEL)
        {
            why = Trinity::StringFormat("it is level {} and the Group Finder unlocks at level {}", uint32(level), uint32(lfg::LFG_MIN_PLAYER_LEVEL));
            return false;
        }

        if (int32(level) < int32(levels->MinLevel) || int32(level) > int32(levels->MaxLevel))
        {
            why = Trinity::StringFormat("it is level {} and dungeon {}'s own band (content tuning {}) is {}-{}",
                uint32(level), dungeonId, contentTuningId,
                uint32(std::max<int32>(levels->MinLevel, 0)), uint32(std::max<int32>(levels->MaxLevel, 0)));
            return false;
        }

        if (!LevelFitsMapDifficulty(level, conditionalFlags, entry, why))
            return false;

        int32 const delta = sConfigMgr->GetIntDefault("Bot.Dungeon.MaxLevelDelta", BOT_LFG_MAX_LEVEL_DELTA);
        if (delta >= 0 && int32(level) > int32(humanLevel) + delta)
        {
            why = Trinity::StringFormat("it is level {} and the waiting player is level {}, more than the {} levels above "
                "them the fill allows (Bot.Dungeon.MaxLevelDelta)", uint32(level), uint32(humanLevel), delta);
            return false;
        }

        return true;
    }

    /// How many bots of \a charClass a class census holds. A class the census does
    /// not mention is a class the pool holds *none* of, which is the answer the class
    /// pick wants from it.
    uint32 CensusCount(std::map<uint8, uint32> const& census, uint8 charClass)
    {
        std::map<uint8, uint32>::const_iterator entry = census.find(charClass);
        return entry == census.end() ? 0 : entry->second;
    }

    /// The race a generated bot of \a charClass is created as:
    /// `Bot.Test.Race` when this client creates that race/class combination *on
    /// \a team*, else the lowest race id it does - a class the configured race cannot
    /// be (a shaman, a druid, given the config's human default) is still creatable. 0
    /// when this client creates that class for no race of that team, and then there is
    /// nothing to create.
    ///
    /// The candidates come from the client's own race list (`sChrRacesStore`), and the
    /// create-info lookup is the same gate `BotMgr::EnsureCharacter` refuses a create
    /// with, so this can only answer with a race the character can really be created
    /// as - both of a class's own restrictions (a demon hunter's two races) and a
    /// race/class pair this server has no create info for.
    ///
    /// \a team is the *waiting player's*, and it is not cosmetic: the finder's queues
    /// are per team (`LFGMgr::GetQueueId` is `LFGMgr::GetTeam`), so a bot created on
    /// the other faction can never be matched with the wait it was created for - the
    /// group it would have completed is formed inside one team's queue and the
    /// cross-faction entry never joins it. A neutral race is skipped for the same
    /// reason: a neutral entry is in a queue no player is in.
    uint8 GenerationRaceFor(uint8 charClass, TeamId team)
    {
        uint8 const preferred = uint8(sConfigMgr->GetIntDefault("Bot.Test.Race", RACE_HUMAN));
        if (sObjectMgr->GetPlayerInfo(preferred, charClass) && Player::TeamIdForRace(preferred) == team)
            return preferred;

        uint8 best = 0;
        for (ChrRacesEntry const* raceEntry : sChrRacesStore)
        {
            uint8 const race = uint8(raceEntry->ID);
            if (!race || !sObjectMgr->GetPlayerInfo(race, charClass) || Player::TeamIdForRace(race) != team)
                continue;

            if (!best || race < best)
                best = race;
        }

        return best;
    }
}

char const* BotLfgMgr::LfgStateName(uint8 state)
{
    return LfgStateNameText(state);
}

BotLfgMgr* BotLfgMgr::instance()
{
    static BotLfgMgr instance;
    return &instance;
}

uint8 BotLfgMgr::GetSettledRole(ObjectGuid guid) const
{
    // What this manager queued the bot with: one exact bit, whatever state the
    // finder is in (a bot it seated keeps its seat until the fill is released).
    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
    if (assigned != _assignment.end() && assigned->second.Role)
        return assigned->second.Role;

    // Not ours: a bot of a human's premade party that answered a role check. The
    // finder's own record is the only answer then, and only once the bot is in
    // the finder at all.
    if (sLFGMgr->GetState(guid) == lfg::LFG_STATE_NONE)
        return 0;

    // One bit or nothing: a mask with several roles cannot be resolved to one
    // spec, and guessing (tank first) would gear a damage bot as a tank.
    uint8 const roles = uint8(sLFGMgr->GetRoles(guid) & uint8(~lfg::PLAYER_ROLE_LEADER));
    for (uint8 role : { uint8(lfg::PLAYER_ROLE_TANK), uint8(lfg::PLAYER_ROLE_HEALER), uint8(lfg::PLAYER_ROLE_DAMAGE) })
        if (roles == role)
            return role;

    return 0;
}

uint32 BotLfgMgr::GetSeatDungeon(ObjectGuid guid) const
{
    // The finder group's dungeon is the concrete one the run is in; the queued entry can be a random category.
    if (ObjectGuid const group = sLFGMgr->GetGroup(guid); !group.IsEmpty())
        if (uint32 const dungeon = sLFGMgr->GetDungeon(group))
            return dungeon;

    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
    if (assigned != _assignment.end() && assigned->second.DungeonId)
        return assigned->second.DungeonId;

    lfg::LfgDungeonSet const& selected = sLFGMgr->GetSelectedDungeons(guid);
    return selected.size() == 1 ? *selected.begin() : 0;
}

uint32 BotLfgMgr::ProposalAnswerDelayMs(ObjectGuid guid)
{
    return uint32(guid.GetCounter()) % 800;
}

uint32 BotLfgMgr::RecordCoveringExpansion(uint32 expansion)
{
    if (expansion >= MAX_EXPANSIONS)
        return 0;

    // The expansion's own campaign is the record whose mask's *highest* bit is that
    // expansion - `Portal to Outland` (0x2) for the Burning Crusade, `The Cataclysm`
    // (0x9) for Cataclysm - and it is what an operator naming an era gets. A record
    // that merely carries the bit (Classic has no campaign of its own: `The
    // Cataclysm`'s 0x9 carries it because that is the only mask covering Classic)
    // only wins when no campaign has it, lowest id first so the choice cannot drift
    // with the store's order.
    uint32 best = 0;
    bool bestIsOwnCampaign = false;
    for (UIChromieTimeExpansionInfoEntry const* entry : sUIChromieTimeExpansionInfoStore)
    {
        uint32 const mask = uint32(entry->ExpansionMask);
        if (!(mask & (1u << expansion)))
            continue;

        bool const isOwnCampaign = !(mask >> (expansion + 1));
        if (!best
            || (isOwnCampaign && !bestIsOwnCampaign)
            || (isOwnCampaign == bestIsOwnCampaign && uint32(entry->ID) < best))
        {
            best = uint32(entry->ID);
            bestIsOwnCampaign = isOwnCampaign;
        }
    }

    return best;
}

uint32 BotLfgMgr::EraRecordToQueue(Player* bot, uint32 dungeonId, std::string& why) const
{
    Optional<uint8> const expansion = sLFGMgr->GetLFGDungeonExpansion(dungeonId);
    if (!expansion)
    {
        why = Trinity::StringFormat("dungeon {} is not in the finder's own dungeon store", dungeonId);
        return 0;
    }

    uint32 const mask = uint32(bot->m_playerData->CtrOptions->ChromieTimeExpansionMask);
    if (!mask)
    {
        // The gate only fires on a non-zero mask (`LFGMgr.cpp`: `if (uint32
        // chromieTimeExpansionMask = ...)`), so a bot without a timeline is never
        // era-locked. Handing it one could only take options away.
        why = "it carries no timeline, so no era gate can refuse it";
        return 0;
    }

    if (mask & (1u << *expansion))
    {
        why = Trinity::StringFormat("its timeline already covers {} (expansion {})",
            Player::GetChromieTimeEraName(1u << *expansion), uint32(*expansion));
        return 0;
    }

    // Is this bot's timeline the policy's, i.e. the pool's own doing, or an
    // explicit choice? `.bots chromietime` (and the character row it saves) writes
    // a record `Bot.ChromieTime.Expansion` does not resolve to, and that decision is
    // left alone; a bot this manager already moved for another wait is recognised by
    // its own assignment, so a move it made is not mistaken for an operator's.
    uint32 const current = uint32(bot->m_activePlayerData->UiChromieTimeExpansionID);
    uint32 const policy = uint32(sBotMgr->GetChromieTimePolicyExpansion());
    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(bot->GetGUID());
    if (assigned == _assignment.end() || !assigned->second.RestoreEraRecordId)
    {
        if (current != policy)
        {
            why = Trinity::StringFormat("its timeline (record {}, {}) is not the policy's (record {}: Bot.ChromieTime.Expansion): "
                "an explicit selection is never moved", current,
                EraNameOfRecord(current), policy);
            return 0;
        }
    }

    uint32 const record = RecordCoveringExpansion(*expansion);
    if (!record)
    {
        why = Trinity::StringFormat("this client ships no timeline covering {} (expansion {})",
            Player::GetChromieTimeEraName(1u << *expansion), uint32(*expansion));
        return 0;
    }

    why = Trinity::StringFormat("record {} ({}) covers {} (expansion {})", record, EraNameOfRecord(record),
        Player::GetChromieTimeEraName(1u << *expansion), uint32(*expansion));
    return record;
}

uint32 BotLfgMgr::GetPendingRestoreSpec(ObjectGuid guid) const
{
    if (std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
        assigned != _assignment.end() && assigned->second.RestoreSpecId)
        return assigned->second.RestoreSpecId;

    std::map<ObjectGuid, uint32>::const_iterator deferred = _deferredSpecRestore.find(guid);
    return deferred == _deferredSpecRestore.end() ? 0 : deferred->second;
}

bool BotLfgMgr::IsFinderOwned(ObjectGuid guid) const
{
    if (_assignment.count(guid) || _deferredSpecRestore.count(guid) || _savedSeats.count(guid))
        return true;

    return sLFGMgr->GetState(guid) != lfg::LFG_STATE_NONE;
}

bool BotLfgMgr::TryRestoreSpec(Player* bot, uint32 specId, std::string const& why)
{
    uint32 const current = uint32(bot->GetPrimarySpecialization());
    switch (sBotRotationMgr->TakeSpecialization(bot, specId))
    {
        case BotRotationMgr::BotSpecTake::Took:
            BotEvent("Combat", "spec", "spec_set").Bot(bot).By("framework").UInt("from", current).UInt("to", specId)
                .Str("from_name", BotRotationMgr::GetSpecName(current)).Str("to_name", BotRotationMgr::GetSpecName(specId))
                .Str("why", "lfg_restore").Str("detail", why).Emit();
            return true;
        case BotRotationMgr::BotSpecTake::InCombat:
            return false;
        case BotRotationMgr::BotSpecTake::Already:
        case BotRotationMgr::BotSpecTake::Pinned:
        case BotRotationMgr::BotSpecTake::Unavailable:
        default:
            return true;
    }
}

void BotLfgMgr::RestoreAfterLfg(Player* bot, ObjectGuid guid, std::string const& why)
{
    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
    if (assigned == _assignment.end() || !bot)
        return;

    // A seat a shutdown kept is consumed here - the restore below is the
    // one its row was waiting for (a combat-parked spec half lives on in memory).
    if (_seatRows.count(guid))
        DropSavedSeat(guid);

    // The spec half. Parked when the bot is in combat (the callers erase
    // the assignment right after this returns).
    if (uint32 const specId = assigned->second.RestoreSpecId)
    {
        if (!TryRestoreSpec(bot, specId, why))
            _deferredSpecRestore[guid] = specId;
    }

    if (!assigned->second.RestoreEraRecordId)
        return;

    uint32 const movedFrom = assigned->second.RestoreEraRecordId;
    uint32 const current = uint32(bot->m_activePlayerData->UiChromieTimeExpansionID);
    if (current == movedFrom)
        return;     // already back (an operator's own `.bots chromietime`, a relog)

    bot->SetChromieTime(int32(movedFrom));
    // The timeline restore is a `finder.queue` row (result left, with the era it went back to).
    GroupRow("finder", "queue", bot, assigned->second.DungeonId).Str("result", "left").Str("why", why)
        .UInt("era_from", current).UInt("era_to", movedFrom).Str("era_to_name", EraNameOfRecord(movedFrom)).Emit();
}

void BotLfgMgr::LoadSavedSeats()
{
    _savedSeatsLoaded = true;
    QueryResult result = CharacterDatabase.Query("SELECT guid, role, dungeon_id, self_queue, restore_spec_id, restore_era_record_id FROM bot_lfg_seat_restore");
    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(fields[0].GetUInt64());
        Assignment seat;
        seat.Role = fields[1].GetUInt8();
        seat.DungeonId = fields[2].GetUInt32();
        seat.SelfQueue = fields[3].GetUInt8() != 0;
        seat.RestoreSpecId = fields[4].GetUInt32();
        seat.RestoreEraRecordId = fields[5].GetUInt32();
        _savedSeats[guid] = seat;
        _seatRows.insert(guid);
    } while (result->NextRow());
}

void BotLfgMgr::AdoptSavedSeat(Player* bot)
{
    std::map<ObjectGuid, Assignment>::iterator saved = _savedSeats.find(bot->GetGUID());
    if (saved == _savedSeats.end())
        return;

    ObjectGuid const guid = bot->GetGUID();
    Assignment const seat = saved->second;
    _savedSeats.erase(saved);

    // The seat the shutdown kept becomes the bot's assignment again: the role answers
    // `GetRole` / `IsPartyTank` for the run the core restored (`lfg_data` holds no
    // roles), and the pending restore is put back by `RestoreAfterLfg` when the bot
    // leaves the finder - at once, on the `UpdateBot` step below, when the run did
    // not come back.
    if (!_assignment.count(guid))
        _assignment[guid] = seat;

    Group const* group = bot->GetGroup();
    GroupRow("finder", "queue", bot, seat.DungeonId).Str("result", "seat_adopted").Str("why", "login after a shutdown that kept the seat")
        .Str("lfg_state", LfgStateNameText(uint8(sLFGMgr->GetState(guid)))).Bool("in_group", group != nullptr)
        .Str("role", lfg::GetRolesString(seat.Role)).UInt("spec", uint32(bot->GetPrimarySpecialization()))
        .UInt("restore_spec", seat.RestoreSpecId).UInt("restore_era", seat.RestoreEraRecordId).Emit();
}

void BotLfgMgr::DropSavedSeat(ObjectGuid guid)
{
    _seatRows.erase(guid);
    _savedSeats.erase(guid);
    CharacterDatabase.Execute(Trinity::StringFormat("DELETE FROM bot_lfg_seat_restore WHERE guid = {}", guid.GetCounter()).c_str());
}

void BotLfgMgr::OnBotStaged(ObjectGuid guid)
{
    _stagedRunDone.erase(guid);
    // The stage's own `finder_role` line, which runs after this, sets the role again; a stage without it leaves none.
    _stagedFinderRole.erase(guid);

    // Read the rows first, or a bot staged before the first world tick with online bots would keep a row the
    // load then adopts.
    if (!_savedSeatsLoaded)
        LoadSavedSeats();
    std::map<ObjectGuid, Assignment>::const_iterator saved = _savedSeats.find(guid);
    if (saved == _savedSeats.end() && !_seatRows.count(guid))
        return;

    if (saved != _savedSeats.end())
        BotEvent("Group", "finder", "queue").By("framework").Str("result", "seat_dropped").Str("why", "staged")
            .UInt("bot_guid", uint32(guid.GetCounter())).UInt("lfg_dungeon", saved->second.DungeonId)
            .Bool("self_queue", saved->second.SelfQueue).Emit();
    DropSavedSeat(guid);
}

void BotLfgMgr::UpdateBot(Player* bot)
{
    if (!bot || !bot->IsInWorld())
        return;

    // A seat the last shutdown kept, first, so the restore below reads it.
    AdoptSavedSeat(bot);

    // Put back a timeline a wait fill moved - as soon as, and only when, the bot is
    // out of the finder's hands. The era gate is read at the join and the finder
    // never re-validates a queued entry, so a bot that is still waiting, in a
    // handshake, in the group a wait resolved into or in the run itself keeps the
    // era it was seated in; a restore while it waits would be invisible to the
    // finder and would change the update field under a live queue entry, which is
    // forbidden. This is the net for the one path the release cannot cover: the
    // group formed and the run then ended on its own, which forgets the fill's bot
    // list (`ReleaseResolvedFills` drops a bot as soon as it is in the group) and
    // would otherwise leave the bot in the dungeon's era for good.
    //
    // It runs before the `Bot.Dungeon.Enabled` gate on purpose: the restore is not
    // a queueing decision, and turning the finder half off must not leave a timeline
    // pending.
    if (std::map<ObjectGuid, uint32>::iterator deferred = _deferredSpecRestore.find(bot->GetGUID());
        deferred != _deferredSpecRestore.end() && !_assignment.count(bot->GetGUID()))
    {
        // A spec restore that met a fight: retry until the bot is out of combat.
        if (TryRestoreSpec(bot, deferred->second, "its deferred restore, out of combat now"))
            _deferredSpecRestore.erase(deferred);
    }

    if (std::map<ObjectGuid, Assignment>::iterator assigned = _assignment.find(bot->GetGUID());
        assigned != _assignment.end() && (assigned->second.RestoreEraRecordId || assigned->second.RestoreSpecId))
    {
        ObjectGuid const guid = bot->GetGUID();
        // `LFG_STATE_NONE` alone is not enough: the finder takes a player out of
        // `LFG_STATE_QUEUED` for every step it takes on a wait (a role check, a
        // proposal) and holds the queue entry throughout, so the *entry* is part of
        // the test - the same two questions `ReleaseResolvedFills` asks about a
        // waiting human.
        if (sLFGMgr->GetState(guid) == lfg::LFG_STATE_NONE && !bot->GetGroup() && sLFGMgr->GetQueuedRoles(guid).empty())
        {
            RestoreAfterLfg(bot, guid, "it is in no LFG state, no group and no queue entry any more");
            _assignment.erase(assigned);
        }
    }
}

void BotLfgMgr::UpdateBotHandshakes(Player* bot)
{
    if (!bot || !bot->IsInWorld())
        return;

    // Before any handshake: a bot whose LFG state claims a dungeon run it is not in
    // must not answer that run's proposals or role checks, and the stale claim is
    // what keeps it out of every fill's candidate pool. See CheckStuckDungeonState.
    // A bot the finder's teleport missed for a state that ends by itself (its own teleport
    // pending, falling, jumping) is sent again first, so the claim is backed by the map before
    // the stuck check reads it.
    RetryRefusedLfgTeleport(bot);
    CheckStuckDungeonState(bot);

    // The handshakes come first and are not gated on the queueing flags: a bot
    // whose proposal is waiting must answer it whichever half queued it.
    AnswerRoleCheck(bot);
    AnswerProposal(bot);

    // The specialization a queued role needs, applied server-side.
    // A bot has no talent UI, so without this a warrior queued as tank keeps
    // the pre-spec `Initial` specialization it logged in with, learns the class
    // default's kit (Fury) and fights a tank's fight with a dps rotation - the
    // specialization is what *creates* the role's kit. It sits after the
    // handshakes (the role is settled by then) and before anything reads the
    // rotation, and it is a no-op for a bot the finder holds no role for, so the
    // open-world questing path is untouched. Not gated on
    // `Bot.Dungeon.QueueWithoutPlayer` either: a human's premade party member
    // answers a role check the same way.
    ApplyQueuedRoleSpec(bot);
}

void BotLfgMgr::WorldTick(std::vector<Player*> const& bots)
{
    BotPerf::Scope const perfScope(BotPerf::Id::LfgWorldTick);
    // This runs on the world thread, from BotMgr::Update, which World::Update
    // calls before sMapMgr->Update joins the map workers - never overlapping a map update.
    // Running on a map worker would race the core finder and
    // the bot managers' tables. The global sweeps each throttle themselves, so running
    // them once per tick instead of once per bot changes nothing but the thread.
    // The dungeon-run leaves the map threads queued (QueueLeaveDungeonRun).
    std::vector<PendingLeave> leaves;
    {
        std::lock_guard<std::mutex> lock(_pendingLeaveMutex);
        leaves.swap(_pendingLeaves);
    }

    for (PendingLeave const& leave : leaves)
    {
        {
            uint32 const dungeonId = sLFGMgr->GetDungeon(leave.Group, true);
            GroupRowOf("run", "leave", ObjectGuid::Empty, dungeonId, leave.Group, RunInstanceOf(leave.Group, dungeonId, leave.Bots))
                .Str("result", "drained").Str("why", leave.Why).UInt("bots", leave.Bots.size()).Emit();
        }
        LeaveDungeonRun(leave.Group, leave.Bots, leave.Why);
    }

    // No bot online is not "nothing to do": a real player waiting in the finder is still
    // filled from the offline pool and by generation, so the human sweep runs with an
    // empty online list too (the per-bot passes below are empty loops then).
    if (!bots.empty() && !_savedSeatsLoaded)
        LoadSavedSeats();

    {
        BotPerf::Scope const perfPasses(BotPerf::Id::LfgBotPasses);
        for (Player* bot : bots)
            UpdateBot(bot);
    }

    // The finder's own stale records are cleaned whichever way the queueing half
    // is configured (see `UpdateFinderJanitor`).
    {
        BotPerf::Scope const perfJanitor(BotPerf::Id::LfgJanitor);
        UpdateFinderJanitor();
    }

    bool const dungeonEnabled = sConfigMgr->GetBoolDefault("Bot.Dungeon.Enabled", false);
    bool const raidEnabled = sConfigMgr->GetBoolDefault("Bot.Raid.Enabled", false);
    if (!dungeonEnabled && !raidEnabled)
        return;

    // A raiding bot's role check and proposal are answered here too, so the raid queue works with the dungeon half off.
    {
        BotPerf::Scope const perfHandshakes(BotPerf::Id::LfgHandshakes);
        for (Player* bot : bots)
            UpdateBotHandshakes(bot);
    }

    // The human half runs whichever way QueueWithoutPlayer is set.
    if (dungeonEnabled)
    {
        BotPerf::Scope const perfHuman(BotPerf::Id::LfgHumanQueues);
        UpdateHumanQueues();
    }

    if (bots.empty())
        return;

    if (dungeonEnabled && sConfigMgr->GetBoolDefault("Bot.Dungeon.QueueWithoutPlayer", false))
        QueueParty();

    if (raidEnabled)
    {
        QueuePremadeRaids(bots);
        QueueRaids();
    }
}

void BotLfgMgr::CheckStuckDungeonState(Player* bot)
{
    ObjectGuid const guid = bot->GetGUID();
    uint8 const state = uint8(sLFGMgr->GetState(guid));

    // Only the two states that claim the bot is inside a run of the finder's making.
    // Every other state is transient by construction (the finder hands a queued bot
    // back after each handshake), so nothing about it can go stale here.
    if (state != lfg::LFG_STATE_DUNGEON && state != lfg::LFG_STATE_FINISHED_DUNGEON)
    {
        _staleDungeonSinceMs.erase(guid);
        return;
    }

    // The core's own test for "the map this bot stands on *is* the run's dungeon" -
    // the question `LFGPlayerScript::OnMapChanged` asks, answered from the LFG
    // group's own dungeon record (map and difficulty). A bot with no group cannot
    // pass it: a run is a group, and a member the core rolled out of one has no
    // business holding its state.
    Map const* map = bot->GetMap();
    Group* group = bot->GetGroup();
    // and the instance on that map is the group's own - a bot standing in a leftover
    // instance of the run's map (an earlier run's, a solo entry) is not in the run: the core refuses it
    // that instance (`Player::CheckInstanceValidity`), and its return below moves it into the group's.
    if (group && map && sLFGMgr->inLfgDungeonMap(guid, map->GetId(), map->GetDifficultyID())
        && sLFGMgr->IsInGroupRunInstance(bot, group))
    {
        _staleDungeonSinceMs.erase(guid);
        return;
    }

    uint32 const stuckSeconds = uint32(std::clamp<int32>(sConfigMgr->GetIntDefault("Bot.Dungeon.StuckSeconds", 60), 0, 86400));
    uint32 const graceMs = stuckSeconds * 1000;
    uint32 const now = getMSTime();

    // `LFGMgr::MakeNewGroup` writes the DUNGEON state a moment *before* the teleport
    // lands (`LFGMgr::TeleportPlayer`), so the contradiction is legitimate for a
    // short window. A state `GroupMgr::LoadGroups` resurrected from a persisted
    // `lfg_data` row never resolves at all; only a contradiction that outlives the
    // grace window is called stale.
    std::map<ObjectGuid, uint32>::iterator since = _staleDungeonSinceMs.find(guid);
    if (since == _staleDungeonSinceMs.end())
    {
        _staleDungeonSinceMs[guid] = now;
        GroupRow("finder", "stale", bot, sLFGMgr->GetDungeon(sLFGMgr->GetGroup(guid), true)).Str("result", "watching")
            .Str("lfg_state", LfgStateNameText(state)).UInt("on_map", map ? map->GetId() : 0)
            .UInt("members", group ? uint32(group->GetMembersCount()) : 0).UInt("stuck_seconds", stuckSeconds).Emit();
        return;
    }

    if (getMSTimeDiff(since->second, now) < graceMs)
        return;

    uint32 const mapId = map ? map->GetId() : 0;
    uint32 const dungeonId = sLFGMgr->GetDungeon(group ? group->GetGUID() : ObjectGuid::Empty, true);

    // The groups this manager may dissolve are the ones the finder itself formed out
    // of bots (an LFG group) whose every member is a bot this process drives. A group
    // with a real player in it - or one that is not an LFG group at all - is not the
    // manager's to break: only this bot's own claim is cleared there.
    bool const botOnlyLfgGroup = group && group->isLFGGroup()
        && std::all_of(group->GetMemberSlots().begin(), group->GetMemberSlots().end(),
            [](Group::MemberSlot const& member) { return sBotMgr->IsDrivenBot(member.guid); });

    _staleDungeonSinceMs.erase(guid);

    // The claim is stale for *this* bot only while another member still stands on
    // the run's dungeon map - the run is live and the group is not this manager's to break.
    // The off-map member goes back in the way a player does, through the finder's own
    // teleport into the dungeon (what the client's "teleport into dungeon" sends), once per
    // run (per LFG group): a return that lands in an instance the core does not accept for
    // the bot (a member's leftover instance, `LFGMgr::TeleportPlayer` copies its id) ends in
    // the homebind ejection, and a second return would only repeat it. A member that cannot
    // go back (dead, refused, already sent back once in this run) leaves the run on its own
    // below, and the others keep their run.
    std::string const liveMember = group && group->isLFGGroup() ? MemberOnRunMap(group, guid) : std::string();
    if (!liveMember.empty())
    {
        char const* why = nullptr;
        if (!bot->IsAlive())
            why = "dead";
        else if (std::map<ObjectGuid, ObjectGuid>::const_iterator tried = _staleReturnTried.find(guid);
            tried != _staleReturnTried.end() && tried->second == group->GetGUID())
            why = "return_failed";
        else if (bot->GetTeleportState() != TeleportState::NotTeleporting)
            why = "teleport_pending";
        else if (RunEncounterInProgress(group, guid))
        {
            // The core refuses a zone-in while the instance's encounter is in progress
            // (TRANSFER_ABORT_ZONE_IN_COMBAT) and rolls a refused bot out of its group; a
            // player waits the fight out and presses the eye again, and so does this.
            _staleDungeonSinceMs[guid] = now;
            GroupRow("finder", "stale", bot, dungeonId).Str("result", "deferred").Str("why", "encounter_in_progress")
                .Str("lfg_state", LfgStateNameText(state)).UInt("on_map", mapId).Str("member_inside", liveMember)
                .UInt("members", uint32(group->GetMembersCount())).UInt("stuck_seconds", stuckSeconds).Emit();
            return;
        }
        else
        {
            _staleReturnTried[guid] = group->GetGUID();
            sLFGMgr->TeleportPlayer(bot, false);
            if (bot->IsBeingTeleportedFar() || bot->GetTeleportState() != TeleportState::NotTeleporting)
            {
                GroupRow("finder", "stale", bot, dungeonId).Str("result", "returned").Str("lfg_state", LfgStateNameText(state))
                    .UInt("on_map", mapId).UInt("members", uint32(group->GetMembersCount())).Str("member_inside", liveMember)
                    .UInt("stuck_seconds", stuckSeconds).Emit();
                return;
            }
            why = "refused";

            // The finder's refusal rolls a bot out of its group (`LFGMgr::TeleportPlayer`): what is left
            // of its claim is the core's, already cleared.
            group = bot->GetGroup();
            if (!group || uint8(sLFGMgr->GetState(guid)) != state)
            {
                _staleReturnTried.erase(guid);
                RestoreAfterLfg(bot, guid, "its return into a live run was refused");
                _assignment.erase(guid);
                GroupRow("finder", "stale", bot, dungeonId).Str("result", "left").Str("why", why)
                    .Str("lfg_state", LfgStateNameText(state)).UInt("on_map", mapId).Str("member_inside", liveMember)
                    .UInt("members", group ? uint32(group->GetMembersCount()) : 0).UInt("stuck_seconds", stuckSeconds).Emit();
                return;
            }
        }

        _staleReturnTried.erase(guid);
        sLFGMgr->LeaveLfg(guid);
        RestoreAfterLfg(bot, guid, "it could not return into its live run");
        _assignment.erase(guid);
        GroupRow("finder", "stale", bot, dungeonId).Str("result", "left").Str("why", why).Str("lfg_state", LfgStateNameText(state))
            .UInt("on_map", mapId).Str("member_inside", liveMember)
            .UInt("members", group ? uint32(group->GetMembersCount()) : 0).UInt("stuck_seconds", stuckSeconds).Emit();
        return;
    }
    _staleReturnTried.erase(guid);

    if (botOnlyLfgGroup)
    {
        std::vector<ObjectGuid> members;
        members.reserve(group->GetMemberSlots().size());
        for (Group::MemberSlot const& member : group->GetMemberSlots())
            members.push_back(member.guid);

        uint32 const memberCount = uint32(members.size());
        uint32 const dbStoreId = group->GetDbStoreId();

        GroupRow("finder", "stale", bot, dungeonId).Str("result", "disbanded").Str("lfg_state", LfgStateNameText(state))
            .UInt("on_map", mapId).UInt("members", memberCount).UInt("store_id", dbStoreId).UInt("stuck_seconds", stuckSeconds).Emit();

        // The core's own teardown: `OnDisband` -> `LFGMgr::RemoveGroupData` clears every
        // member's LFG state and the `groups` / `group_member` / `lfg_data` rows with it.
        group->Disband();

        for (ObjectGuid member : members)
        {
            // A timeline a wait fill moved goes back before the assignment that
            // carries the record is dropped: a bot left in the dungeon's era would
            // look like an operator's explicit choice and could never be matched
            // again (the same reason `StopBot` restores). On this path a party that ends up on the mainland
            // with a stale claim would otherwise lose its moved timelines.
            RestoreAfterLfg(ObjectAccessor::FindConnectedPlayer(member), member,
                "its stale LFG group was disbanded");
            _assignment.erase(member);
            _staleDungeonSinceMs.erase(member);

            // A member of the dissolved run may still be booked as one of a wait's
            // fill bots; the group it was placed in is gone, so the fill must not
            // claim it any more (and the release must not log a leave for it).
            for (std::map<ObjectGuid, HumanFill>::iterator fill = _fills.begin(); fill != _fills.end(); ++fill)
                fill->second.Bots.erase(member);
        }
        return;
    }

    sLFGMgr->LeaveLfg(guid);
    RestoreAfterLfg(bot, guid, "its stale dungeon claim was cleared");
    _assignment.erase(guid);
    GroupRow("finder", "stale", bot, dungeonId).Str("result", "left").Str("lfg_state", LfgStateNameText(state))
        .UInt("on_map", mapId).UInt("members", group ? uint32(group->GetMembersCount()) : 0).UInt("stuck_seconds", stuckSeconds).Emit();
}

std::string BotLfgMgr::MemberOnRunMap(Group const* group, ObjectGuid except) const
{
    // World thread (`WorldTick`): the members' maps are not being updated under this read.
    for (Group::MemberSlot const& slot : group->GetMemberSlots())
    {
        if (slot.guid == except)
            continue;

        // An offline or unloaded member counts as off the map.
        Player* const member = ObjectAccessor::FindConnectedPlayer(slot.guid);
        if (!member || !member->IsInWorld())
            continue;

        // Inside the run is the group's own instance on the run's map, not a leftover one.
        Map const* const memberMap = member->GetMap();
        if (memberMap && sLFGMgr->inLfgDungeonMap(slot.guid, memberMap->GetId(), memberMap->GetDifficultyID())
            && sLFGMgr->IsInGroupRunInstance(member, group))
            return member->GetName();
    }

    return std::string();
}

bool BotLfgMgr::RunEncounterInProgress(Group const* group, ObjectGuid except) const
{
    for (Group::MemberSlot const& slot : group->GetMemberSlots())
    {
        if (slot.guid == except)
            continue;

        Player* const member = ObjectAccessor::FindConnectedPlayer(slot.guid);
        if (!member || !member->IsInWorld())
            continue;

        Map* const memberMap = member->GetMap();
        if (!memberMap || !sLFGMgr->inLfgDungeonMap(slot.guid, memberMap->GetId(), memberMap->GetDifficultyID())
            || !sLFGMgr->IsInGroupRunInstance(member, group))
            continue;

        InstanceMap* const instance = memberMap->ToInstanceMap();
        InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;
        if (script && script->IsEncounterInProgress())
            return true;
    }

    return false;
}

bool BotLfgMgr::CandidateLevelFits(Player const* bot, Player const* human, uint32 dungeonId, std::string& why) const
{
    return LevelFitsDungeonAndHuman(bot->GetLevel(), bot->m_playerData->CtrOptions->ConditionalFlags,
        human->GetLevel(), dungeonId, why);
}

void BotLfgMgr::CheckStuckHumanState(Player* human)
{
    ObjectGuid const guid = human->GetGUID();
    uint8 const state = uint8(sLFGMgr->GetState(guid));

    // Only the two states that claim the player is inside a run of the finder's
    // making. Every other state is transient by construction.
    if (state != lfg::LFG_STATE_DUNGEON && state != lfg::LFG_STATE_FINISHED_DUNGEON)
    {
        _staleHumanDungeonSinceMs.erase(guid);
        return;
    }

    // A player still *in* their LFG group keeps a claim the map may not back (they
    // stepped out of the instance to repair, a wing's exit, a summon): that is a
    // live run and none of this manager's business. The claim this clears is the
    // one whose run is gone - no LFG group at all - which the core's own
    // `LFGMgr::inLfgDungeonMap` then answers "not this dungeon" for.
    if (!sLFGMgr->GetGroup(guid).IsEmpty()
        || sLFGMgr->inLfgDungeonMap(guid, human->GetMap()->GetId(), human->GetMap()->GetDifficultyID()))
    {
        _staleHumanDungeonSinceMs.erase(guid);
        return;
    }

    uint32 const stuckSeconds = uint32(std::clamp<int32>(sConfigMgr->GetIntDefault("Bot.Dungeon.StuckSeconds", 60), 0, 86400));
    uint32 const graceMs = stuckSeconds * 1000;
    uint32 const now = getMSTime();

    std::map<ObjectGuid, uint32>::iterator since = _staleHumanDungeonSinceMs.find(guid);
    if (since == _staleHumanDungeonSinceMs.end())
    {
        _staleHumanDungeonSinceMs[guid] = now;
        lfg::LfgDungeonSet const& selected = sLFGMgr->GetSelectedDungeons(guid);
        GroupRow("finder", "stale", human, selected.empty() ? 0 : *selected.begin()).Str("result", "watching")
            .Str("lfg_state", LfgStateNameText(state)).UInt("on_map", human->GetMapId()).Bool("player", true)
            .UInt("stuck_seconds", stuckSeconds).Emit();
        return;
    }

    if (getMSTimeDiff(since->second, now) < graceMs)
        return;

    _staleHumanDungeonSinceMs.erase(guid);

    bool const hadDeserter = human->HasAura(lfg::LFG_SPELL_DUNGEON_DESERTER);
    bool const hadCooldown = human->HasAura(lfg::LFG_SPELL_DUNGEON_COOLDOWN);
    lfg::LfgDungeonSet const& selected = sLFGMgr->GetSelectedDungeons(guid);

    sLFGMgr->LeaveLfg(guid);
    // The auras of that vanished run go with it. They are the *reason* a cleared
    // claim alone would not make the player queueable: `LFGMgr::JoinLfg` refuses a
    // join while the deserter is up (`LFG_JOIN_DESERTER_PLAYER`) or, for a random
    // dungeon, while the cooldown is (`LFG_JOIN_RANDOM_COOLDOWN_PLAYER`) - the
    // hand `.unaura` the live report needed.
    human->RemoveAurasDueToSpell(lfg::LFG_SPELL_DUNGEON_DESERTER);
    human->RemoveAurasDueToSpell(lfg::LFG_SPELL_DUNGEON_COOLDOWN);

    GroupRow("finder", "stale", human, selected.empty() ? 0 : *selected.begin()).Str("result", "deserter_removed")
        .Str("lfg_state", LfgStateNameText(state)).UInt("on_map", human->GetMapId()).Bool("player", true)
        .Bool("had_deserter", hadDeserter).Bool("had_cooldown", hadCooldown).UInt("stuck_seconds", stuckSeconds).Emit();
}

void BotLfgMgr::PruneStaleAssignments()
{
    for (std::map<ObjectGuid, Assignment>::iterator it = _assignment.begin(); it != _assignment.end();)
    {
        ObjectGuid const guid = it->first;
        Player* bot = ObjectAccessor::FindConnectedPlayer(guid);

        // The same three questions `RestoreAfterLfg` asks before it puts a
        // timeline back: the finder holds no state for the bot, it is in no group,
        // and its queue entry is gone. A bot in that shape is not queued *for*
        // anything any more, so the slot it was seated in has to read as open
        // again - a departed bot whose assignment survived made a party one member
        // short look already covered ("no bot keeps a wait fill marker for a group
        // it is not in").
        if (bot && sLFGMgr->GetState(guid) == lfg::LFG_STATE_NONE && !bot->GetGroup()
            && sLFGMgr->GetQueuedRoles(guid).empty())
        {
            GroupRow("finder", "queue", bot, it->second.DungeonId).Str("result", "left").Str("why", "not_in_finder")
                .Str("assignment", it->second.SelfQueue ? "self_queue" : "wait_fill").Emit();
            // The bot may have been moved into the dungeon's era for a wait whose
            // assignment is being dropped here: the timeline goes back first, or the
            // record that says where to put it is gone with the assignment.
            RestoreAfterLfg(bot, guid, "it is no longer in the finder");
            _assignment.erase(it++);
        }
        else
            ++it;
    }
}

void BotLfgMgr::RegisterStagedGroup(ObjectGuid group, uint32 instanceMap, std::string const& how)
{
    if (group.IsEmpty())
        return;
    {
        std::lock_guard<std::mutex> lock(_stagedGroupsMutex);
        _stagedGroups[group] = StagedGroup{ instanceMap, how };
    }
    TC_LOG_INFO("bots", "Staged group {} registered ({}, instance map {}): the all-bot teardown passes over it{}", group.ToString(), how,
        instanceMap, instanceMap ? " and its run is driven on that map" : "");
}

void BotLfgMgr::DropStagedGroup(ObjectGuid group, std::string const& why)
{
    StagedGroup dropped;
    {
        std::lock_guard<std::mutex> lock(_stagedGroupsMutex);
        std::map<ObjectGuid, StagedGroup>::iterator it = _stagedGroups.find(group);
        if (it == _stagedGroups.end())
            return;
        dropped = it->second;
        _stagedGroups.erase(it);
    }
    TC_LOG_INFO("bots", "Staged group {} dropped ({}, instance map {}): {}", group.ToString(), dropped.How, dropped.InstanceMap, why);
}

bool BotLfgMgr::IsStagedGroup(ObjectGuid group) const
{
    std::lock_guard<std::mutex> lock(_stagedGroupsMutex);
    return _stagedGroups.count(group) != 0;
}

uint32 BotLfgMgr::GetStagedInstanceMap(ObjectGuid group) const
{
    std::lock_guard<std::mutex> lock(_stagedGroupsMutex);
    std::map<ObjectGuid, StagedGroup>::const_iterator it = _stagedGroups.find(group);
    return it == _stagedGroups.end() ? 0 : it->second.InstanceMap;
}

void BotLfgMgr::CheckHumanDungeonRuns()
{
    // The stage-formed groups that have disbanded since the last sweep.
    {
        std::vector<ObjectGuid> registered;
        {
            std::lock_guard<std::mutex> lock(_stagedGroupsMutex);
            for (std::pair<ObjectGuid const, StagedGroup> const& entry : _stagedGroups)
                registered.push_back(entry.first);
        }
        for (ObjectGuid const& gguid : registered)
            if (!sGroupMgr->GetGroupByGUID(gguid))
                DropStagedGroup(gguid, "the group disbanded");
    }

    // What is running right now: every real player whose finder state says they
    // are in a dungeon, and the LFG group that holds them. Only the finder's own
    // state counts - a group without it is not a run of the finder's making.
    for (SessionMap::const_iterator it = sWorld->GetAllSessions().begin(); it != sWorld->GetAllSessions().end(); ++it)
    {
        WorldSession* session = it->second;
        if (!session || sBotMgr->IsSocketlessBotSession(session))
            continue;

        Player* human = session->GetPlayer();
        if (!human || !human->IsInWorld())
            continue;

        ObjectGuid const guid = human->GetGUID();
        ObjectGuid const gguid = sLFGMgr->GetGroup(guid);
        uint8 const state = uint8(sLFGMgr->GetState(guid));
        if (gguid.IsEmpty() || (state != lfg::LFG_STATE_DUNGEON && state != lfg::LFG_STATE_FINISHED_DUNGEON))
            continue;

        HumanDungeonGroup& tracked = _humanDungeonGroups[gguid];
        tracked.HumanGuid = guid;
        tracked.HumanName = human->GetName();
        tracked.DungeonId = sLFGMgr->GetDungeon(gguid, true);
    }

    // The runs that lost the human they were tracked for.
    for (std::map<ObjectGuid, HumanDungeonGroup>::iterator it = _humanDungeonGroups.begin(); it != _humanDungeonGroups.end();)
    {
        ObjectGuid const gguid = it->first;
        HumanDungeonGroup const run = it->second;

        Group* group = sGroupMgr->GetGroupByGUID(gguid);
        if (!group || !group->isLFGGroup())
        {
            it = _humanDungeonGroups.erase(it);
            continue;
        }

        // Membership is what owns a run: `Player::m_group` and the `group_member`
        // row survive a disconnect, so an offline human still owns theirs and
        // nothing here may touch it.
        if (group->IsMember(run.HumanGuid))
        {
            ++it;
            continue;
        }

        std::vector<ObjectGuid> bots;
        bool allBots = true;
        for (Group::MemberSlot const& slot : group->GetMemberSlots())
        {
            if (sBotMgr->IsDrivenBot(slot.guid))
                bots.push_back(slot.guid);
            else
                allBots = false;
        }

        it = _humanDungeonGroups.erase(it);
        if (!allBots || bots.empty())
            continue;

        ResolveHeadlessDungeonRun(group, run.HumanName, run.DungeonId, bots,
            Trinity::StringFormat("the human player '{}' left it", run.HumanName));
    }

    // The stateless half. With `Bot.Dungeon.QueueWithoutPlayer = 0` bots only enter
    // a dungeon to fill a human, so a dungeon run whose members are *all* bots has
    // no human by definition - including a run resurrected from a persisted
    // `lfg_data` row before this process ever saw its human, which is what pins a
    // bot that `CheckStuckDungeonState` cannot free: its claim is backed by the map
    // it is standing on. With `QueueWithoutPlayer = 1` an all-bot run is the
    // self-queue half's normal shape and is left alone.
    if (sConfigMgr->GetBoolDefault("Bot.Dungeon.QueueWithoutPlayer", false))
        return;

    std::vector<uint32> const raidIds = RaidQueueDungeonIds();
    std::set<ObjectGuid> handled;
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid);
        if (!bot)
            continue;

        uint8 const state = uint8(sLFGMgr->GetState(info.Guid));
        if (state != lfg::LFG_STATE_DUNGEON && state != lfg::LFG_STATE_FINISHED_DUNGEON)
            continue;

        Group* group = bot->GetGroup();
        if (!group || !group->isLFGGroup() || !handled.insert(group->GetGUID()).second)
            continue;

        // A group a stage file formed is all bots by design.
        if (IsStagedGroup(group->GetGUID()))
            continue;

        // A wing the raiding queue keeps is an all-bot run by design.
        uint32 const runDungeon = sLFGMgr->GetDungeon(group->GetGUID(), true);
        if (std::ranges::find(raidIds, runDungeon) != raidIds.end())
            continue;

        std::vector<ObjectGuid> bots;
        bool allBots = true;
        for (Group::MemberSlot const& slot : group->GetMemberSlots())
        {
            if (sBotMgr->IsDrivenBot(slot.guid))
                bots.push_back(slot.guid);
            else
                allBots = false;
        }

        if (!allBots || bots.empty())
            continue;

        ResolveHeadlessDungeonRun(group, std::string(), sLFGMgr->GetDungeon(group->GetGUID(), true), bots,
            "it holds no human player and Bot.Dungeon.QueueWithoutPlayer = 0 (bots only dungeon to fill a human)");
    }
}

void BotLfgMgr::CheckResurrectedLfgRuns()
{
    uint32 const now = getMSTime();
    uint32 const stuckSeconds = uint32(std::clamp<int32>(sConfigMgr->GetIntDefault("Bot.Dungeon.StuckSeconds", 60), 0, 86400));
    uint32 const graceMs = stuckSeconds * 1000;

    // Every LFG group a logged-in bot is in, once per sweep. The group a restart
    // resurrected always has bot members this process drives (they are the bots of
    // the abandoned run), and the bots are the only handle on a group that has no
    // player session of its own.
    std::set<ObjectGuid> handled;
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid);
        if (!bot)
            continue;

        Group* group = bot->GetGroup();
        if (!group || !group->isLFGGroup() || !handled.insert(group->GetGUID()).second)
            continue;

        ObjectGuid const gguid = group->GetGUID();
        uint32 const dungeonId = sLFGMgr->GetDungeon(gguid, true);
        uint8 const state = uint8(sLFGMgr->GetState(gguid));

        // A run this process is driving is not an abandoned one, whatever its
        // claim's author. The all-bot self-queue forms its own run (and a reused
        // LFG-group guid can still carry a persisted claim from an earlier
        // process), and a party that pauses to gather for longer than
        // `Bot.Dungeon.StuckSeconds` looks motionless without being abandoned.
        if (sBotDungeonMgr->IsDrivingGroup(gguid))
        {
            _resurrectedRuns.erase(gguid);
            continue;
        }

        // Only the finder's own record of a run is this sweep's business, and only
        // one in the two states that claim the run exists (a queued group, a role
        // check or a proposal is a live wait). Whether that record came from a
        // persisted `lfg_data` row is deliberately *not* asked: `IsRestoredFromDB`
        // is erased by any later claim write for the group, so a net keyed on it
        // silently passes over the very rows it exists to clean.
        // What the sweep has to know - can this run be live? - is recomputed below
        // from the members themselves (a session in the party, their place on the
        // run's map, and whether they move).
        if (!dungeonId || (state != lfg::LFG_STATE_DUNGEON && state != lfg::LFG_STATE_FINISHED_DUNGEON))
        {
            _resurrectedRuns.erase(gguid);
            continue;
        }

        uint32 const dungeonMapId = sLFGMgr->GetDungeonMapId(gguid);
        std::vector<ObjectGuid> bots;
        std::map<ObjectGuid, std::array<float, 3>> positions;
        std::string humanName;
        bool humanSession = false;
        bool anyOnDungeonMap = false;
        for (Group::MemberSlot const& slot : group->GetMemberSlots())
        {
            Player* member = ObjectAccessor::FindConnectedPlayer(slot.guid);
            if (sBotMgr->IsDrivenBot(slot.guid))
                bots.push_back(slot.guid);
            else
            {
                if (humanName.empty())
                    humanName = slot.name;

                // A real player *connected* to the party owns the run, wherever
                // they stand: their run - live, or resurrected and about to be
                // rejoined - is `CheckHumanDungeonRuns`' business, not this
                // sweep's. Only a claim whose human never came back (no session
                // for the member at all) is the abandoned one torn down here.
                if (member)
                    humanSession = true;
            }

            if (member)
            {
                positions[slot.guid] = { member->GetPositionX(), member->GetPositionY(), member->GetPositionZ() };
                anyOnDungeonMap = anyOnDungeonMap || (dungeonMapId != 0 && member->GetMapId() == dungeonMapId);
            }
        }

        // A real player's session in the party, or a group with no bot member of
        // this manager's to free (nothing to send out, and nothing this process
        // drives).
        if (humanSession || bots.empty())
        {
            _resurrectedRuns.erase(gguid);
            continue;
        }

        // The two halves of "this run cannot be live": no member of it stands on
        // the dungeon's map (nobody is *in* the run), or its members are on that map
        // but have stopped moving - the frozen route, where
        // there is no real player to follow and nothing drives them. A run whose
        // bots are still moving is being played and is left alone.
        ResurrectedRun& watch = _resurrectedRuns[gguid];
        bool const moved = std::any_of(watch.Positions.begin(), watch.Positions.end(),
            [&positions](std::pair<ObjectGuid const, std::array<float, 3>> const& before)
            {
                std::map<ObjectGuid, std::array<float, 3>>::const_iterator after = positions.find(before.first);
                return after == positions.end()
                    || std::fabs(after->second[0] - before.second[0]) > 0.5f
                    || std::fabs(after->second[1] - before.second[1]) > 0.5f
                    || std::fabs(after->second[2] - before.second[2]) > 0.5f;
            });

        if (anyOnDungeonMap && moved)
        {
            _resurrectedRuns.erase(gguid);
            continue;
        }

        if (!watch.SinceMs)
        {
            watch.SinceMs = now;
            GroupRowOf("finder", "stale", ObjectGuid::Empty, dungeonId, gguid, RunInstanceOf(gguid, dungeonId, bots))
                .Str("result", "watching").Str("lfg_state", LfgStateNameText(uint8(state))).Str("human", humanName)
                .UInt("bots", bots.size()).Bool("on_map", anyOnDungeonMap).UInt("stuck_seconds", stuckSeconds).Emit();
        }
        watch.Positions = positions;

        if (getMSTimeDiff(watch.SinceMs, now) < graceMs)
            continue;

        _resurrectedRuns.erase(gguid);

        GroupRowOf("run", "end", ObjectGuid::Empty, dungeonId, gguid, RunInstanceOf(gguid, dungeonId, bots))
            .Str("ended_by", "stale").Str("lfg_state", LfgStateNameText(uint8(state))).Str("human", humanName)
            .UInt("bots", bots.size()).Bool("on_map", anyOnDungeonMap).UInt("stuck_seconds", stuckSeconds).Emit();

        LeaveDungeonRun(gguid, bots, "no real player session is in its run");
    }

    // ... and make sure the bots the sweeps above took out of a run are out of its
    // *instance* too (see `SendBotOutOfInstance`): a socket-less bot's teleport
    // lands on its own next tick, and one that logged in where it was saved inside
    // the instance had no entry point to be sent to at all.
    CheckBotsSentOut();
}

void BotLfgMgr::CheckBotsLeftInInstances()
{
    uint32 const now = getMSTime();
    uint32 const stuckSeconds = uint32(std::clamp<int32>(sConfigMgr->GetIntDefault("Bot.Dungeon.StuckSeconds", 60), 0, 86400));
    uint32 const graceMs = stuckSeconds * 1000;

    std::set<ObjectGuid> parkedNow;

    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid);
        if (!bot || !bot->IsInWorld())
            continue;

        // Parked: on an instance map this process has no run for it on - in no group
        // and in no LFG state. A grouped bot belongs to a run (a human's party, the
        // self-queue's own), and a bot on a world map is where it should be.
        if (!bot->GetMap()->IsDungeon() || bot->GetGroup()
            || sLFGMgr->GetState(info.Guid) != lfg::LFG_STATE_NONE)
        {
            _parkedBots.erase(info.Guid);
            continue;
        }

        parkedNow.insert(info.Guid);

        ParkedBot& watch = _parkedBots[info.Guid];
        std::array<float, 3> const position = { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() };
        // A bot seated in the scene vehicle it summoned itself (26320's Incense Burner summons the Vision of the
        // Past, which holds over Ironclad Cove for its scene; the bot was sent home mid-scene) is driven by that scene.
        // Any other seat keeps the position rule: a broken vehicle or one that never ejects is not a reason to stay.
        Unit const* const seat = bot->GetVehicleBase();
        bool const ownScene = seat && seat->IsSummon() && seat->ToTempSummon()->GetSummonerGUID() == bot->GetGUID();
        bool const moved = watch.SinceMs
            && (ownScene
                || std::fabs(position[0] - watch.Position[0]) > 0.5f
                || std::fabs(position[1] - watch.Position[1]) > 0.5f
                || std::fabs(position[2] - watch.Position[2]) > 0.5f);

        if (moved)
        {
            watch.SinceMs = now;                    // something is driving it: watched afresh
            watch.Position = position;
            continue;
        }

        if (!watch.SinceMs)
        {
            watch.SinceMs = now;
            watch.Position = position;
            GroupRow("run", "leave", bot, 0).Str("result", "watching").Str("why", "parked").Str("to", "homebind")
                .UInt("on_map", bot->GetMapId()).UInt("stuck_seconds", stuckSeconds).Emit();

            // Decision 2: the 0296 group-less parked state is a
            // stuck-party source of its own, and this is the one sighting that knows it.
            // One row per map (`stranded_member`/`parked`), counted up by every
            // later parking; the sweep's own logic, grace and teleport are
            // untouched.
            sBotGroupStuckMgr->RecordStrandedMember(bot->GetMapId(), Trinity::StringFormat(
                "inside instance map {} with no group and no LFG state (the 0296 state)", bot->GetMapId()), bot);
            continue;
        }

        watch.Position = position;

        if (getMSTimeDiff(watch.SinceMs, now) < graceMs)
            continue;

        _parkedBots.erase(info.Guid);

        GroupRow("run", "leave", bot, 0).Str("result", "sending").Str("why", "parked").Str("to", "homebind")
            .UInt("on_map", bot->GetMapId()).UInt("stuck_seconds", stuckSeconds).Emit();

        SendBotOutOfInstance(bot, "while parked inside it");
    }

    // Prune bots that are no longer parked (logged out, grouped, out of the
    // instance), so a bot parked a second time starts its wait afresh.
    for (std::map<ObjectGuid, ParkedBot>::iterator it = _parkedBots.begin(); it != _parkedBots.end();)
        if (!parkedNow.count(it->first))
            it = _parkedBots.erase(it);
        else
            ++it;
}

void BotLfgMgr::SendBotOutOfInstance(Player* bot, std::string const& when)
{
    // Remembered whether or not the attempt below can run now: a socket-less bot's
    // far teleport lands on its own tick, and a bot that could not be teleported at
    // the moment its run ended (a teleport still in flight, a map it is not on yet)
    // is retried by `CheckBotsSentOut` until it is off the instance map.
    // The instance it has to leave goes with it, so a retry never takes the bot out of a later run.
    _botsToSendOut[bot->GetGUID()] = { getMSTime(), bot->GetMap() && bot->GetMap()->IsDungeon() ? bot->GetInstanceId() : 0 };

    SendBotOutOfInstanceIfStuck(bot, when);
}

bool BotLfgMgr::SendBotOutOfInstanceIfStuck(Player* bot, std::string const& when)
{
    // Between maps: a far teleport is in flight. That is the core's own way out
    // (`LFGMgr::TeleportPlayer(player, true)`) and a socket-less bot finishes it on
    // its next tick (`BotMgr::AcknowledgeTeleport` drives the suspend-token and
    // world-port handshakes), so there is nothing to start - and it must not be
    // reported as done either, or the caller drops the retry that takes the bot the
    // rest of the way (`CheckBotsSentOut`). A transfer with no state left at all
    // (the state was cleared while it was in flight) is completed here instead:
    // `HandleMoveWorldportAck` is the entry point for both and has no state
    // precondition, but it logs the player out on an invalid destination
    // (`MapManager::IsValidMapCoord` -> `LogoutPlayer`), so that is checked first.
    if (!bot->IsInWorld())
    {
        if (bot->GetTeleportState() != TeleportState::NotTeleporting)
            return false;

        WorldLocation const& dest = bot->GetTeleportDest().Location;
        if (!MapManager::IsValidMapCoord(dest.GetMapId(), dest))
        {
            GroupRow("run", "leave", bot, 0).Str("result", "stranded").Str("why", when).Str("to", "map")
                .UInt("to_map", dest.GetMapId()).Bool("in_world", false).Emit();
            return true;
        }

        GroupRow("run", "leave", bot, 0).Str("result", "completed_transfer").Str("why", when).Str("to", "map")
            .UInt("to_map", dest.GetMapId()).Bool("in_world", false).Emit();
        bot->GetSession()->HandleMoveWorldportAck();
        return false;
    }

    // In the world and not on an instance map: out of the instance, which is the
    // whole question.
    if (!bot->GetMap()->IsDungeon())
        return true;

    // A teleport is already on the way - the roll-out's own way out, its graveyard hop inside the
    // instance, or the run's entry. Starting a second one here aborts the server
    // (`Player::TeleportTo` re-enters `Map::RemovePlayerFromMap` for a player the pending transfer
    // had already dequeued: `Map.cpp:943 ASSERTION FAILED: remove`), and clearing its state would
    // strand the bot wherever that transfer had got to. So it is left to the bot's own tick
    // (`BotMgr::AcknowledgeTeleport`) and this returns false: the retry (`CheckBotsSentOut`) asks
    // again once it has landed - and a transfer that lands the bot back *inside* the instance is
    // answered by this function's own dungeon branch on that pass.
    if (bot->GetTeleportState() != TeleportState::NotTeleporting)
        return false;

    uint32 const mapId = bot->GetMapId();

    // The entry point the member entered the run through is the world location it
    // came from (`LFGMgr::TeleportPlayer(player, true)` -> `TeleportToBGEntryPoint`),
    // but only when that location is on another map: a bot that was saved inside the
    // instance and logged in there has its join position set to that same spot
    // (`Player::SetBGData` at login), so the teleport would land it on the instance
    // map again and the bot would be erased from `_botsToSendOut` while still parked
    // (live: Wailing Caverns, `Player Quiver is being teleported out. Current Map 43 -
    // Expected Map 43`). A same-map join position therefore falls through to the
    // homebind, which is on the mainland by construction.
    // The run.leave row's instance block, read while the bot still stands in the instance (a far teleport
    // takes it off the map).
    uint32 const leaveDungeonId = GroupLfgDungeonOfMap(mapId, uint32(bot->GetMap()->GetDifficultyID()));
    uint32 const leaveInstanceId = GroupInstanceIdOf(bot, mapId);
    ObjectGuid const leaveGroup = bot->GetGroup() ? bot->GetGroup()->GetGUID() : ObjectGuid::Empty;

    bool moved = bot->GetBattlegroundEntryPoint().GetMapId() != MAPID_INVALID
        && bot->GetBattlegroundEntryPoint().GetMapId() != mapId
        && bot->TeleportToBGEntryPoint();
    if (!moved)
    {
        if (!bot->TeleportTo(bot->m_homebind))
        {
            GroupRow("run", "leave", bot, 0).Str("result", "stuck").Str("why", when).Str("to", "homebind")
                .UInt("on_map", mapId).Emit();
            return true;
        }
    }

    BotEvent ev("Group", "run", "leave");
    ev.Bot(bot).By("framework");
    GroupInstanceBlock(ev, leaveDungeonId, leaveGroup, leaveInstanceId).Str("result", "teleported").Str("why", when)
        .Str("to", moved ? "entry" : "homebind").UInt("on_map", mapId).Emit();
    return true;
}

void BotLfgMgr::CheckBotsSentOut()
{
    for (std::map<ObjectGuid, SendOut>::iterator it = _botsToSendOut.begin(); it != _botsToSendOut.end();)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(it->first);
        if (!bot)
        {
            it = _botsToSendOut.erase(it);            // logged out: nothing to move
            continue;
        }

        // A bot standing in another instance than the one its run ended in is in a later run (the finder
        // seated it again): that instance is not this send-out's to leave. A retry after the run ended
        // would otherwise teleport the new run's party out (`party_gone`).
        if (bot->IsInWorld() && bot->GetMap()->IsDungeon() && it->second.InstanceId && bot->GetInstanceId() != it->second.InstanceId)
        {
            it = _botsToSendOut.erase(it);
            continue;
        }

        uint32 const waitedMs = getMSTimeDiff(it->second.SinceMs, getMSTime());
        if (!SendBotOutOfInstanceIfStuck(bot, Trinity::StringFormat("{} s after the run ended", (waitedMs + 500) / 1000)))
        {
            ++it;                                     // a teleport out is in flight
            continue;
        }

        it = _botsToSendOut.erase(it);
    }
}

void BotLfgMgr::ResolveHeadlessDungeonRun(Group* group, std::string const& humanName, uint32 dungeonId,
    std::vector<ObjectGuid> const& bots, std::string const& why)
{
    ObjectGuid const gguid = group->GetGUID();
    if (!dungeonId)
        dungeonId = sLFGMgr->GetDungeon(gguid, true);

    bool const requeue = sConfigMgr->GetBoolDefault("Bot.Dungeon.QueueWithoutPlayer", false);

    // A re-queued run goes on (its `finder.queue result=requeued` row says so); a run that leaves ends with no human.
    if (requeue && RequeueDungeonRun(group, dungeonId, bots))
        return;

    // One `run.end` per run - a run the dungeon manager drives writes it itself (with its counts) when its
    // departure starts, so the end is latched there; a run no driver owns gets the sweep's own row.
    if (!sBotDungeonMgr->LatchRunEnd(gguid, "no_human", why))
        GroupRowOf("run", "end", ObjectGuid::Empty, dungeonId, gguid, RunInstanceOf(gguid, dungeonId, bots))
            .Str("ended_by", "no_human").Str("why", why).Str("human", humanName).UInt("bots", bots.size())
            .Bool("requeue", requeue).Emit();

    LeaveDungeonRun(gguid, bots, requeue ? "the finder refused to re-queue the run" : why);
}

bool BotLfgMgr::RequeueDungeonRun(Group* group, uint32 dungeonId, std::vector<ObjectGuid> const& bots)
{
    // The only path that starts a role check for a whole party is `LFGMgr::JoinLfg`'s
    // *group* branch, and `isContinue` (an LFG group whose state is not
    // FINISHED_DUNGEON) forces the dungeons to the run's own - so the re-queue is
    // for the dungeon the bots are already in and the finder only has to find the
    // roles the party is missing. The manager's own bots answer the role check
    // (`AnswerRoleCheck` reads the assignment, else seats the class), and the
    // filler's own sweeps queue replacements for the deficits that shows.
    Player* leader = ObjectAccessor::FindConnectedPlayer(bots.front());
    if (!leader)
        return false;

    uint8 roles = GetRole(leader->GetGUID()) & uint8(~lfg::PLAYER_ROLE_LEADER);
    if (!roles)
        roles = AllowedLfgRoles(leader) & uint8(~lfg::PLAYER_ROLE_LEADER);
    if (!roles)
        return false;

    // The run's *own* dungeon, passed explicitly. An empty set was here on the reading that
    // `isContinue` replaces it - and it does (`JoinLfg` clears and re-inserts it for a group whose
    // LFG state is not FINISHED_DUNGEON) - but `JoinLfg` returns on the empty set *before* that
    // branch (`if (!player || !player->GetSession() || dungeons.empty()) return;`), so the re-queue
    // this function exists for queued nothing at all and its caller's fallback took the bots out of
    // the run. `dungeonId` is the id the run recorded (`sLFGMgr::GetDungeon(gguid, true)`), which is
    // what the role check and the queue entry are built from.
    if (!dungeonId)
    {
        GroupRowOf("finder", "queue", ObjectGuid::Empty, 0, group->GetGUID(), RunInstanceOf(group->GetGUID(), 0, bots))
            .Str("result", "none").Str("why", "no_lfg_dungeon_id").Emit();
        return false;
    }

    lfg::LfgDungeonSet dungeons;
    dungeons.insert(dungeonId);

    uint8 const declared = uint8(roles | lfg::PLAYER_ROLE_LEADER);
    sLFGMgr->JoinLfg(leader, declared, dungeons);

    // `JoinLfg` refuses silently, so its state is the only answer.
    uint8 const after = uint8(sLFGMgr->GetState(leader->GetGUID()));
    if (after != lfg::LFG_STATE_ROLECHECK && after != lfg::LFG_STATE_QUEUED && after != lfg::LFG_STATE_PROPOSAL)
    {
        GroupRowOf("finder", "queue", leader->GetGUID(), dungeonId, group->GetGUID(), RunInstanceOf(group->GetGUID(), dungeonId, bots))
            .Str("result", "rejected").Str("why", "requeue_refused").UInt("roles", declared)
            .Str("lfg_state", LfgStateNameText(after)).Emit();
        return false;
    }

    GroupRowOf("finder", "queue", leader->GetGUID(), dungeonId, group->GetGUID(), RunInstanceOf(group->GetGUID(), dungeonId, bots))
        .Str("result", "requeued").UInt("roles", roles).Str("role", lfg::GetRolesString(roles))
        .Str("lfg_state", LfgStateNameText(after)).Emit();
    return true;
}

void BotLfgMgr::QueueLeaveDungeonRun(ObjectGuid gguid, std::vector<ObjectGuid> const& bots, std::string const& why)
{
    std::lock_guard<std::mutex> lock(_pendingLeaveMutex);
    for (PendingLeave const& pending : _pendingLeaves)
        if (pending.Group == gguid)
            return; // the same run's leave is already queued (a wipe/leash tick can repeat before the drain)

    _pendingLeaves.push_back(PendingLeave{ gguid, bots, why });
}

void BotLfgMgr::LeaveDungeonRun(ObjectGuid gguid, std::vector<ObjectGuid> const& bots, std::string const& why)
{
    bool const lfgRun = [&]
    {
        Group const* group = sGroupMgr->GetGroupByGUID(gguid);
        return group ? group->isLFGGroup() : !GetStagedInstanceMap(gguid);
    }();
    for (ObjectGuid const& guid : bots)
    {
        // The group may be gone: removing the members before this one disbanded it. Every listed member still
        // gives up its seat, and one stranded on the run's map is still sent out.
        Group* group = sGroupMgr->GetGroupByGUID(gguid);

        RestoreAfterLfg(ObjectAccessor::FindConnectedPlayer(guid), guid, why);
        _assignment.erase(guid);
        _staleDungeonSinceMs.erase(guid);
        if (sBotPoolMgr->IsBotStaged(guid))
            _stagedRunDone.insert(guid);

        // A member of the run may still be booked as one of a wait's fill bots;
        // the run it was placed in is gone, so no fill may claim it any more.
        for (std::map<ObjectGuid, HumanFill>::iterator fill = _fills.begin(); fill != _fills.end(); ++fill)
            fill->second.Bots.erase(guid);

        Player* bot = ObjectAccessor::FindConnectedPlayer(guid);
        if (!bot)
            continue;

        // The run's dungeon and instance, read while the bot is still a member and on the map. A stage's
        // `instance` group has no LFG record to read.
        uint32 const leaveDungeonId = lfgRun ? sLFGMgr->GetDungeon(gguid, true) : 0;
        uint32 leaveInstanceId = GroupInstanceIdOf(bot, GroupDungeonMapOf(leaveDungeonId));
        if (!leaveInstanceId)
            leaveInstanceId = RunInstanceOf(gguid, leaveDungeonId, bots);

        // The core's own roll-out, and `GROUP_REMOVEMETHOD_DEFAULT` and never
        // `LEAVE`: `LFGGroupScript::OnRemoveMember` casts `LFG_SPELL_DUNGEON_DESERTER`
        // only for a member's *own* leave, and this departure is the manager's, not
        // the bot's. The same call teleports the member out of the instance
        // (`LFGMgr::TeleportPlayer(player, true)`) and clears its LFG state.
        if (group)
            group->RemoveMember(guid, GROUP_REMOVEMETHOD_DEFAULT, ObjectGuid::Empty, why.c_str());

        // A teleport the finder started - the roll-out's own way out, which the `RemoveMember`
        // above starts - may still be in flight, and it is left alone: the socket-less session
        // finishes it on the bot's own tick (`BotMgr::AcknowledgeTeleport` drives the
        // suspend-token and world-port handshakes). Clearing its state strands the bots between maps; starting a
        // *second* teleport while one is pending aborts the worldserver -
        // `Player::TeleportTo` re-enters `Map::RemovePlayerFromMap` for a player the pending
        // transfer had already dequeued, and `Map.cpp:943` asserts on exactly that
        // (`ASSERTION FAILED: remove`). Waiting is the only safe answer, and
        // `SendBotOutOfInstance` below re-checks once the transfer has landed.
        bool const wasTeleporting = bot->GetTeleportState() != TeleportState::NotTeleporting;

        // The two auras of the run go with it: `LFGMgr::JoinLfg` refuses a join
        // while either is up, so a bot that left a run still carrying them could
        // not be picked by the next fill - the freedom this exists for. Removed
        // even though the roll-out above never cast them (`DEFAULT`, not `LEAVE`),
        // because a run can have been entered with one already.
        bool const hadDeserter = bot->HasAura(lfg::LFG_SPELL_DUNGEON_DESERTER);
        bool const hadCooldown = bot->HasAura(lfg::LFG_SPELL_DUNGEON_COOLDOWN);
        bot->RemoveAurasDueToSpell(lfg::LFG_SPELL_DUNGEON_DESERTER);
        bot->RemoveAurasDueToSpell(lfg::LFG_SPELL_DUNGEON_COOLDOWN);

        // ... and it has to be *out* of the instance, not only out of the run: the
        // roll-out's own teleport out is a no-op for a bot that logged in inside the
        // run's map (see `SendBotOutOfInstance`).
        SendBotOutOfInstance(bot, "after the run ended");

        {
            BotEvent ev("Group", "run", "leave");
            ev.Bot(bot).By("framework");
            GroupInstanceBlock(ev, leaveDungeonId, gguid, leaveInstanceId).Str("result", "left_group").Str("why", why)
                .Str("to", "entry").Bool("had_deserter", hadDeserter).Bool("had_cooldown", hadCooldown)
                .Bool("teleport_in_flight", wasTeleporting).Emit();
        }
    }
}

void BotLfgMgr::AnswerRoleCheck(Player* bot)
{
    Group* group = bot->GetGroup();
    if (!group)
        return;
    ObjectGuid const gguid = group->GetGUID();
    if (!sLFGMgr->IsRoleCheckPending(gguid, bot->GetGUID()))
        return;

    uint8 roles;
    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(bot->GetGUID());
    if (assigned != _assignment.end())
        roles = uint8(assigned->second.Role | lfg::PLAYER_ROLE_LEADER);
    else
    {
        // A role check the *group's own* queue started - a human formed a party of
        // bots and clicked the finder, so nobody here assigned this bot. It answers
        // with the role the party's composition leaves for it: the same seat
        // `QueueParty` fits its all-bot party into, so the round reads as the
        // composition the finder checks. Never
        // `PLAYER_ROLE_LEADER` - leadership stays with the human who queued.
        //
        // Answering with everything the class could fill makes every bot declare
        // `Tank|Dps` (four warriors, say). The finder's own backtracking still accepts that
        // round and strips three of them back to damage at the proposal, but until then
        // the finder holds a two-role mask for each of them: the whole party reads
        // as four tanks (that is the tank of a `Tank|Dps` mask, and what the client's
        // role check shows), and this manager's
        // own human-side fill reads the same masks through `CountDeclaredRoles` -
        // tank first - so it would keep queueing damage bots onto a party that already
        // has its composition. The fitted declaration is the role each bot will
        // actually enter as.
        roles = FitRoleCheckRole(bot, group, sLFGMgr->GetRoleCheckRoles(gguid));
        if (roles == lfg::PLAYER_ROLE_NONE)
            roles = lfg::PLAYER_ROLE_DAMAGE;
    }

    sLFGMgr->UpdateRoleCheck(gguid, bot->GetGUID(), roles);
    GroupRow("finder", "queue", bot, sLFGMgr->GetDungeon(gguid, true)).Str("result", "role_check").UInt("roles", roles)
        .Str("role", lfg::GetRolesString(roles)).Emit();
}

void BotLfgMgr::ApplyQueuedRoleSpec(Player* bot)
{
    ObjectGuid const guid = bot->GetGUID();

    // A bot a stage file seated in a role apart from its specialization keeps its spec, talents and rotation:
    // it plays its own spec in the seat it queued for, as a player who queues off-role does.
    if (GetStagedFinderRole(guid))
        return;

    // The role this manager queued the bot with is exact: the composition (queue
    // slice) or the fill decided it, one bit per member.
    uint8 role = lfg::PLAYER_ROLE_NONE;
    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
    if (assigned != _assignment.end())
        role = assigned->second.Role;
    else
    {
        // A bot this manager did not queue - the member of a human's premade
        // party that answered the role check, or one placed by a previous
        // session. Only a *settled* state holds the finder's chosen role: while
        // the check runs, the entry still holds what the member declared (a
        // hybrid's mask), and `LFGMgr::UpdateRoleCheck` stores the narrowed
        // role - the same tank > healer > damage preference - when it finishes.
        switch (lfg::LfgState(sLFGMgr->GetState(guid)))
        {
            case lfg::LFG_STATE_QUEUED:
            case lfg::LFG_STATE_PROPOSAL:
            case lfg::LFG_STATE_DUNGEON:
            case lfg::LFG_STATE_FINISHED_DUNGEON:
                role = PrimaryLfgRole(sLFGMgr->GetRoles(guid));
                break;
            default:
                break;
        }
    }

    if (!role)
        return;

    uint32 previous = 0;
    sBotRotationMgr->ApplyRoleSpec(bot, role, &previous);

    // Remember the spec the respec moved the bot off, once per stay, so
    // the finder's exit points put it back. A premade human party's bot and a
    // generated bot have no assignment: they keep the role spec.
    if (previous)
    {
        // A restore parked by an earlier stay (combat) still names the true original.
        if (std::map<ObjectGuid, uint32>::iterator parked = _deferredSpecRestore.find(guid); parked != _deferredSpecRestore.end())
        {
            previous = parked->second;
            _deferredSpecRestore.erase(parked);
        }

        if (std::map<ObjectGuid, Assignment>::iterator seated = _assignment.find(guid);
            seated != _assignment.end() && !seated->second.RestoreSpecId)
            seated->second.RestoreSpecId = previous;
    }
}

void BotLfgMgr::AnswerProposal(Player* bot)
{
    ObjectGuid const guid = bot->GetGUID();
    uint32 const proposalId = sLFGMgr->GetActiveProposalIdForPlayer(guid);
    if (!proposalId)
    {
        _seenProposals.erase(guid);
        return;
    }

    // Deferred by design: this runs from the bot's own AI tick, never from inside
    // LFGMgr's proposal/queue iteration, so UpdateProposal sees a settled table.
    // The first sighting only starts the per-bot stagger.
    uint32 const now = getMSTime();
    SeenProposal& seen = _seenProposals[guid];
    if (seen.Id != proposalId)
    {
        seen.Id = proposalId;
        seen.SeenMs = now;
        seen.TalentWaitMs = 0;
        return;
    }

    if (getMSTimeDiff(seen.SeenMs, now) < ProposalAnswerDelayMs(guid))
        return;

    // The proposal is accepted once the bot's talent change has applied: out of combat that is this update's or the
    // next one's talent pass (`BotAI::UpdateAI`), well inside the proposal's time. A change still due after
    // `TalentWaitMaxMs` (a fight that goes on, a commit that never lands) does not let the proposal expire for the group:
    // the bot accepts without it.
    constexpr uint32 TalentWaitMaxMs = 15000;
    if (sBotTalentMgr->HasPendingChange(bot) && (!seen.TalentWaitMs || getMSTimeDiff(seen.TalentWaitMs, now) < TalentWaitMaxMs))
    {
        if (!seen.TalentWaitMs)
        {
            seen.TalentWaitMs = now;
            GroupRow("finder", "proposal", bot, 0, "bot").Str("result", "talents_pending").UInt("proposal", proposalId)
                .Bool("in_combat", bot->IsInCombat()).Emit();
        }
        return;
    }

    // Re-check right before answering: UpdateProposal silently no-ops on a
    // proposal that has gone (another member declined, or it expired), and this
    // bot would then believe it had answered.
    if (sLFGMgr->GetActiveProposalIdForPlayer(guid) != proposalId)
    {
        _seenProposals.erase(guid);
        return;
    }

    sLFGMgr->UpdateProposal(proposalId, guid, true);
    _seenProposals.erase(guid);
    {
        std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
        lfg::LfgDungeonSet const& selected = sLFGMgr->GetSelectedDungeons(guid);
        uint32 const dungeonId = assigned != _assignment.end() ? assigned->second.DungeonId
            : (selected.empty() ? 0 : *selected.begin());
        GroupRow("finder", "proposal", bot, dungeonId, "bot").Str("result", "accepted").UInt("proposal", proposalId)
            .Str("state", LfgStateName(uint8(sLFGMgr->GetState(guid)))).Emit();
    }
}

void BotLfgMgr::OnProposalReceived(ObjectGuid guid, uint32 proposalId)
{
    // The finder sends a proposal to every candidate, a real player included: only a
    // bot's manager has an interest (and a poll to replace).
    if (!proposalId || !sBotMgr->IsBotLoggedIn(guid))
        return;

    {
        std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
        lfg::LfgDungeonSet const& selected = sLFGMgr->GetSelectedDungeons(guid);
        uint32 const dungeonId = assigned != _assignment.end() ? assigned->second.DungeonId
            : (selected.empty() ? 0 : *selected.begin());
        GroupRowOf("finder", "proposal", guid, dungeonId, ObjectGuid::Empty, 0).Str("result", "sent").UInt("proposal", proposalId)
            .Str("state", LfgStateName(uint8(sLFGMgr->GetState(guid)))).Emit();
    }

    // Never answered here: this runs inside `LFGMgr::Update`'s proposal iteration,
    // where the proposals table must not be touched. Recording the sighting is what
    // the per-bot poll does one tick later, so the answer's stagger
    // (`ProposalAnswerDelayMs`) counts from the send; the deferred answer in
    // `AnswerProposal` does the answering.
    SeenProposal& seen = _seenProposals[guid];
    if (seen.Id != proposalId)
    {
        seen.Id = proposalId;
        seen.SeenMs = getMSTime();
    }
}

void BotLfgMgr::OnLfgTeleportRefused(ObjectGuid guid, ObjectGuid groupGuid, char const* reason)
{
    if (!sBotMgr->IsBotLoggedIn(guid))
        return;

    // A refusal of one of this manager's own re-sends lands here too: the attempts already
    // spent are kept, so a bot whose teleports keep colliding still stops at the limit.
    RefusedLfgTeleport& refused = _refusedLfgTeleports[guid];
    if (refused.Group != groupGuid)
        refused = RefusedLfgTeleport{ .Group = groupGuid, .Reason = reason, .Tries = 0, .NextTryMs = getMSTime() };

    GroupRowOf("finder", "teleport", guid, sLFGMgr->GetDungeon(groupGuid, true), groupGuid, 0).Str("result", "missed")
        .Str("reason", reason).UInt("tries", refused.Tries).UInt("of", LFG_TELEPORT_RETRIES).Emit();
}

void BotLfgMgr::RetryRefusedLfgTeleport(Player* bot)
{
    ObjectGuid const guid = bot->GetGUID();
    std::map<ObjectGuid, RefusedLfgTeleport>::iterator refused = _refusedLfgTeleports.find(guid);
    if (refused == _refusedLfgTeleports.end())
        return;

    // The run this re-send is for must still be the bot's: still in that LFG group, still
    // claimed by the finder. Anything else (rolled out, the group disbanded, the run left)
    // is some other path's to handle.
    Group* group = bot->GetGroup();
    if (!group || group->GetGUID() != refused->second.Group || !group->isLFGGroup()
        || sLFGMgr->GetState(guid) != lfg::LFG_STATE_DUNGEON)
    {
        GroupRowOf("finder", "teleport", guid, sLFGMgr->GetDungeon(refused->second.Group, true), refused->second.Group, 0)
            .Str("result", "dropped").Str("reason", refused->second.Reason).UInt("tries", refused->second.Tries).UInt("from_map", bot->GetMapId())
            .Str("now_group", group ? group->GetGUID().ToString() : std::string())
            .Str("lfg_state", LfgStateName(uint8(sLFGMgr->GetState(guid)))).Emit();
        _refusedLfgTeleports.erase(refused);
        return;
    }

    Map const* map = bot->GetMap();
    if (map && sLFGMgr->inLfgDungeonMap(guid, map->GetId(), map->GetDifficultyID()))
    {
        GroupRow("finder", "teleport", bot, sLFGMgr->GetDungeon(refused->second.Group, true), "bot").Str("result", "reached")
            .Str("reason", refused->second.Reason).UInt("tries", refused->second.Tries).Emit();
        _refusedLfgTeleports.erase(refused);
        return;
    }

    // The bot's own teleport is finished by `BotMgr::AcknowledgeTeleport` on its session tick;
    // until then `Player::TeleportTo` would refuse this one the same way.
    if (bot->GetTeleportState() != TeleportState::NotTeleporting)
        return;

    // Nor is a falling or jumping bot sent before it lands (LFG_TELEPORT_RESULT_FALLING again): a jump
    // ends with its spline, and a fall the client would have ended by `BotMgr::LandFromFall`. A bot
    // that never lands is `CheckStuckDungeonState`'s at `Bot.Dungeon.StuckSeconds`.
    if (bot->IsFalling() || bot->HasUnitState(UNIT_STATE_JUMPING))
        return;

    uint32 const now = getMSTime();
    if (int32(now - refused->second.NextTryMs) < 0)
        return;

    if (refused->second.Tries >= LFG_TELEPORT_RETRIES)
    {
        GroupRow("finder", "teleport", bot, sLFGMgr->GetDungeon(refused->second.Group, true)).Str("result", "gave_up")
            .Str("reason", refused->second.Reason).UInt("tries", refused->second.Tries).UInt("from_map", bot->GetMapId()).Emit();
        _refusedLfgTeleports.erase(refused);
        return;
    }

    ++refused->second.Tries;
    refused->second.NextTryMs = now + LFG_TELEPORT_RETRY_MS;
    GroupRow("finder", "teleport", bot, sLFGMgr->GetDungeon(refused->second.Group, true)).Str("result", "resent")
        .Str("reason", refused->second.Reason).UInt("tries", refused->second.Tries).UInt("of", LFG_TELEPORT_RETRIES).UInt("from_map", bot->GetMapId()).Emit();

    // `TeleportPlayer` may remove the bot from the group (a refusal for another reason) or call
    // back into `OnLfgTeleportRefused`; `refused` is not used after this.
    sLFGMgr->TeleportPlayer(bot, false);
}

namespace
{
    /// The first configured id (the single-dungeon readers: the wait fill's pin).
    uint32 FirstConfiguredDungeonId()
    {
        std::vector<uint32> const ids = ConfiguredDungeonIds();
        return ids.empty() ? 0 : ids.front();
    }
}

void BotLfgMgr::QueueParty()
{
    BotPerf::Scope const perfScope(BotPerf::Id::LfgQueueParty);
    uint32 const now = getMSTime();
    if (_nextQueueAttemptMs && now < _nextQueueAttemptMs)
        return;
    BotPerf::CountActed(BotPerf::Id::LfgQueueParty);

    _nextQueueAttemptMs = now + BOT_LFG_QUEUE_ATTEMPT_INTERVAL_MS;

    std::vector<uint32> const dungeonIds = ConfiguredDungeonIds();
    if (dungeonIds.empty())
    {
        BotEvent("Group", "finder", "queue").By("framework").Str("result", "config").Str("why", "dungeon_id_not_set").Emit();
        return;
    }

    if (dungeonIds.size() == 1)
    {
        QueuePartyFor(dungeonIds.front(), now, false);
        return;
    }

    // Several dungeons draw from one guid-ordered candidate pool, and the pool is
    // usually over-committed (`PartiesPerDungeon` x the ids x the group size is
    // about the whole bot pool). Asked in list order with a whole quota each, the
    // first ids took every free bot and the last one starved (the last of
    // several starved). So each
    // attempt starts one id further down the list, and each dungeon seats at most
    // one group's composition per attempt: the pool is dealt out a group at a time.
    std::size_t const count = dungeonIds.size();
    std::size_t const first = _queueRotation % count;
    _queueRotation = uint32((first + 1) % count);
    for (std::size_t i = 0; i < count; ++i)
        QueuePartyFor(dungeonIds[(first + i) % count], now, true);
}

void BotLfgMgr::QueuePremadeRaids(std::vector<Player*> const& bots)
{
    uint32 const now = getMSTime();
    if (sBotStageMgr->IsRunning())
        return;

    std::vector<uint32> const raidIds = RaidQueueDungeonIds();
    uint32 const maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    std::set<ObjectGuid> seen;
    for (Player* leader : bots)
    {
        Group* group = leader->GetGroup();
        if (!group || !group->isRaidGroup() || group->isLFGGroup() || group->GetLeaderGUID() != leader->GetGUID())
            continue;

        ObjectGuid const gguid = group->GetGUID();
        seen.insert(gguid);
        PremadeRaid& watch = _premadeRaids[gguid];
        lfg::LfgState const groupState = sLFGMgr->GetState(gguid);

        if (groupState != lfg::LFG_STATE_NONE)
        {
            watch.Queued = true;
            continue;
        }

        // Back out of the finder without becoming its group: the role check failed or the group left the queue.
        if (watch.Queued)
        {
            watch.Queued = false;
            watch.RetryAfterMs = now + BOT_LFG_PREMADE_RETRY_MS;
            TC_LOG_INFO("bots", "Premade raid {} (leader {}, {} members): left the raid finder queue without a raid (role check failed or the queue was left); next try in {} s",
                gguid.ToString(), leader->GetName(), group->GetMembersCount(), BOT_LFG_PREMADE_RETRY_MS / 1000);
        }

        if (sBotMgr->GetBotGoal(leader) != BotGoal::Raiding || leader->GetLevel() != maxLevel || raidIds.empty())
            continue;

        // Fully formed: nobody invited and the membership unchanged for the settle time, every member online.
        uint32 const members = group->GetMembersCount();
        bool allOnline = group->GetInviteeCount() == 0;
        lfg::LfgRolesMap roles;
        for (GroupReference const& ref : group->GetMembers())
        {
            Player* member = ref.GetSource();
            if (!member || !member->IsInWorld() || member->GetTeleportState() != TeleportState::NotTeleporting)
            {
                allOnline = false;
                break;
            }
            uint8 role = QueuedRole(member);
            roles[member->GetGUID()] = role ? role : uint8(AllowedLfgRoles(member) & ~lfg::PLAYER_ROLE_LEADER);
        }
        if (!allOnline || members != watch.Members)
        {
            watch.Members = allOnline ? members : 0;
            watch.SinceMs = now;
            continue;
        }
        if (getMSTimeDiff(watch.SinceMs, now) < BOT_LFG_PREMADE_SETTLE_MS || (watch.RetryAfterMs && now < watch.RetryAfterMs))
            continue;

        uint32 wingId = 0;
        for (uint32 id : raidIds)
            if (lfg::LFGDungeonData const* wing = sLFGMgr->GetLFGDungeon(id); wing && wing->IsRaidFinder() && members <= wing->GroupSize())
            {
                wingId = id;
                break;
            }

        watch.RetryAfterMs = now + BOT_LFG_PREMADE_RETRY_MS;
        if (!wingId)
        {
            TC_LOG_INFO("bots", "Premade raid {} (leader {}, {} members): not queued, no Bot.Raid.DungeonId raid finder wing takes {} members",
                gguid.ToString(), leader->GetName(), members, members);
            continue;
        }

        uint8 tanks = 0, healers = 0, damage = 0;
        sLFGMgr->GetDungeonRoleCounts(wingId, tanks, healers, damage);
        lfg::LfgRolesMap check = roles;
        if (!lfg::LFGMgr::CheckRaidRoles(check, tanks, healers, damage, false))
        {
            uint32 t = 0, h = 0, d = 0;
            for (std::pair<ObjectGuid const, uint8> const& member : roles)
                CountDeclaredRole(member.second, t, h, d);
            TC_LOG_INFO("bots", "Premade raid {} (leader {}, {} members): not queued for raid finder wing {}, its roles ({} tank, {} healer, {} damage queued) do not fit the wing's {}/{}/{}",
                gguid.ToString(), leader->GetName(), members, wingId, t, h, d, tanks, healers, damage);
            continue;
        }

        lfg::LfgDungeonSet dungeons = { wingId };
        uint8 const leaderRole = roles[leader->GetGUID()];
        sLFGMgr->JoinLfg(leader, uint8(leaderRole | lfg::PLAYER_ROLE_LEADER), dungeons);
        lfg::LfgState const after = sLFGMgr->GetState(gguid);
        if (after == lfg::LFG_STATE_ROLECHECK || after == lfg::LFG_STATE_QUEUED || after == lfg::LFG_STATE_PROPOSAL)
        {
            watch.Queued = true;
            TC_LOG_INFO("bots", "Premade raid {} (leader {}, {} members): queued for raid finder wing {} through its leader, role check {}",
                gguid.ToString(), leader->GetName(), members, wingId, LfgStateNameText(uint8(after)));
        }
        else
            TC_LOG_INFO("bots", "Premade raid {} (leader {}, {} members): the raid finder refused the join for wing {} (group lfg state {}); next try in {} s",
                gguid.ToString(), leader->GetName(), members, wingId, LfgStateNameText(uint8(after)), BOT_LFG_PREMADE_RETRY_MS / 1000);
    }

    for (std::map<ObjectGuid, PremadeRaid>::iterator it = _premadeRaids.begin(); it != _premadeRaids.end();)
        it = seen.count(it->first) ? std::next(it) : _premadeRaids.erase(it);
}

bool BotLfgMgr::EnterStagedGroup(Player* leader, uint32 dungeonId, uint32 blockEndMs, std::string& reply)
{
    Group* group = leader->GetGroup();
    uint32 const members = group ? group->GetMembersCount() : 1;
    auto refuse = [&](std::string const& why)
    {
        reply = "finder entry refused: " + why;
        GroupRow("finder", "instant", leader, dungeonId).Str("result", "refused").Str("why", why).UInt("dungeon", dungeonId)
            .UInt("members", members).Emit();
        TC_LOG_INFO("bots", "Staged group (leader {}, {} members): {}", leader->GetName(), members, reply);
        return false;
    };

    if (!group || group->GetLeaderGUID() != leader->GetGUID())
        return refuse("the leader leads no group");

    bool const raid = group->isRaidGroup();
    if (!dungeonId)
    {
        std::vector<uint32> const ids = raid ? ConfiguredDungeonIds("Bot.Raid.DungeonId", "3316") : ConfiguredDungeonIds();
        for (uint32 id : ids)
            if (lfg::LFGDungeonData const* wing = sLFGMgr->GetLFGDungeon(id); wing && (!raid || (wing->IsRaidFinder() && members <= wing->GroupSize())))
            {
                dungeonId = id;
                break;
            }
        if (!dungeonId)
            return refuse(raid ? Trinity::StringFormat("no Bot.Raid.DungeonId raid finder wing takes {} members", members)
                : std::string("Bot.Dungeon.DungeonId names no dungeon"));
    }

    lfg::LFGDungeonData const* dungeon = sLFGMgr->GetLFGDungeon(dungeonId);
    if (!dungeon)
        return refuse(Trinity::StringFormat("{} is not an LFG dungeon", dungeonId));
    if (raid && !dungeon->IsRaidFinder())
        return refuse(Trinity::StringFormat("dungeon {} is not a raid finder wing", dungeonId));
    uint32 const size = dungeon->IsRaidFinder() ? dungeon->GroupSize() : uint32(MAX_GROUP_SIZE);
    if (members > size)
        return refuse(Trinity::StringFormat("dungeon {} takes {} members, the group has {}", dungeonId, size, members));

    lfg::LfgRolesMap roles;
    for (GroupReference const& ref : group->GetMembers())
    {
        Player* member = ref.GetSource();
        if (!member || !member->IsInWorld() || member->GetTeleportState() != TeleportState::NotTeleporting)
            return refuse(Trinity::StringFormat("member {} is not in world", member ? member->GetName() : std::string("?")));
        uint8 const role = QueuedRole(member);
        roles[member->GetGUID()] = role ? role : uint8(AllowedLfgRoles(member) & ~lfg::PLAYER_ROLE_LEADER);
    }

    uint8 tanks = 0, healers = 0, damage = 0;
    sLFGMgr->GetDungeonRoleCounts(dungeonId, tanks, healers, damage);
    lfg::LfgRolesMap check = roles;
    if (!lfg::LFGMgr::CheckRaidRoles(check, tanks, healers, damage, false))
    {
        uint32 t = 0, h = 0, d = 0;
        CountDeclaredRoles(roles, t, h, d);
        return refuse(Trinity::StringFormat("its roles ({} tank, {} healer, {} damage queued) do not fit dungeon {}'s {}/{}/{}",
            t, h, d, dungeonId, tanks, healers, damage));
    }

    ObjectGuid const premade = group->GetGUID();
    std::string error;
    // `group` may be disbanded by the call: its members move into the finder's own group.
    ObjectGuid const made = sLFGMgr->MakeGroupFromPremade(group, dungeonId, roles, error);
    if (made.IsEmpty())
        return refuse(error);

    uint32 const ms = getMSTimeDiff(blockEndMs, getMSTime());
    reply = Trinity::StringFormat("entered finder dungeon {} ({}) as LFG group {}: {} members, {} ms after the block", dungeonId, dungeon->name,
        made.ToString(), members, ms);
    GroupRow("finder", "instant", leader, dungeonId).Str("result", "joined").UInt("dungeon", dungeonId).UInt("members", members)
        .UInt("ms", ms).Str("premade", premade.ToString()).Str("lfg_state", LfgStateName(uint8(sLFGMgr->GetState(made)))).Emit();
    TC_LOG_INFO("bots", "Staged group {} (leader {}): {}", premade.ToString(), leader->GetName(), reply);
    RegisterStagedGroup(made, 0, Trinity::StringFormat("finder {}", dungeonId));
    return true;
}

void BotLfgMgr::QueueRaids()
{
    uint32 const now = getMSTime();
    if (_nextRaidQueueAttemptMs && now < _nextRaidQueueAttemptMs)
        return;

    _nextRaidQueueAttemptMs = now + BOT_LFG_QUEUE_ATTEMPT_INTERVAL_MS;

    // A running stage file is still forming its bots (a `raid` block groups them after every bot's lines):
    // the raid queue seats nobody until it ends, so a staged premade queues whole through its leader.
    if (sBotStageMgr->IsRunning())
        return;

    std::vector<uint32> const raidIds = ConfiguredDungeonIds("Bot.Raid.DungeonId", "3316");
    if (raidIds.empty())
    {
        BotEvent("Group", "finder", "queue").By("framework").Str("result", "config").Str("why", "raid_dungeon_id_not_set").Emit();
        return;
    }

    // The raiding pool's seats are kept clean here too: the sweep that does it for the dungeon half runs only
    // with `Bot.Dungeon.Enabled`.
    PruneStaleAssignments();

    // The raid wings share the raiding pool one group at a time, as `QueueParty` shares a dungeon list.
    for (uint32 raidId : raidIds)
        QueuePartyFor(raidId, now, raidIds.size() > 1, QueuePool::Raiding);
}

void BotLfgMgr::EmitCandidate(Player* bot, uint32 dungeonId, char const* verdict, char const* reason, std::string const& detail)
{
    std::string const key = Trinity::StringFormat("{}|{}|{}", verdict, reason, detail);
    std::string& last = _candidateLogged[{ bot->GetGUID(), dungeonId }];
    if (last == key)
        return;
    last = key;
    BotEvent ev = GroupRow("finder", "candidate", bot, dungeonId);
    ev.UInt("dungeon", dungeonId).Str("verdict", verdict).Str("reason", reason);
    if (!detail.empty())
        ev.Str("detail", detail);
    ev.Emit();
}

void BotLfgMgr::QueuePartyFor(uint32 dungeonId, uint32 now, bool oneGroupPerAttempt, QueuePool pool)
{
    BotPerf::Scope const perfScope(BotPerf::Id::LfgQueuePartyFor);
    bool const raidPool = pool == QueuePool::Raiding;
    // TEMP-PARITY
    {
        static uint32 lastParity = 0;
        if (getMSTime() - lastParity > 60000)
        {
            lastParity = getMSTime();
            uint32 pairs = 0, mismatches = 0, locked = 0, bots = 0;
            for (BotInfo const& info : sBotMgr->GetBotInfos())
            {
                Player* b = ObjectAccessor::FindConnectedPlayer(info.Guid);
                if (!b || !b->IsInWorld())
                    continue;
                ++bots;
                lfg::LfgLockMap const full = sLFGMgr->GetLockedDungeons(info.Guid);
                for (uint32 id = 1; id < 3000; ++id)
                {
                    uint32 const entry = sLFGMgr->GetLFGDungeonEntry(id);
                    if (!entry)
                        continue;
                    ++pairs;
                    auto it = full.find(entry);
                    Optional<lfg::LfgLockInfoData> one = sLFGMgr->GetDungeonLock(info.Guid, id);
                    if (it != full.end())
                        ++locked;
                    bool same = (it == full.end()) == !one;
                    if (same && one)
                        same = it->second.lockStatus == one->lockStatus && it->second.requiredItemLevel == one->requiredItemLevel
                            && it->second.currentItemLevel == one->currentItemLevel;
                    if (!same)
                        ++mismatches;
                }
            }
            TC_LOG_ERROR("bots.lfg", "LOCKPARITY bots={} pairs={} locked={} mismatches={}", bots, pairs, locked, mismatches);
        }
    }
    // Parties kept queued at once for this dungeon: the quota scales the
    // party size and the role slots, the finder forms the groups. With
    // `oneGroupPerAttempt` (a list of dungeons) one attempt adds at most one group's
    // composition to the party; the quota is reached over several attempts.
    // The raiding pool keeps `Bot.Raid.PartiesPerWing` groups queued per wing, each of the wing's composition.
    uint32 const parties = raidPool ? uint32(std::clamp(sConfigMgr->GetIntDefault("Bot.Raid.PartiesPerWing", 1), 1, 20))
        : uint32(std::clamp(sConfigMgr->GetIntDefault("Bot.Dungeon.PartiesPerDungeon", 1), 1, 500));

    // One group's composition is the dungeon's own (1/1/3, or 2/5/18 for a raid finder wing), and
    // `Bot.Dungeon.PartySize` 0 keeps the party at that size; any other value is an override the finder
    // can only form a group from when it equals the dungeon's size.
    PartyComposition const composition = CompositionOf(dungeonId);
    int32 const configuredSize = raidPool ? 0 : sConfigMgr->GetIntDefault("Bot.Dungeon.PartySize", 0);
    uint32 const groupSize = configuredSize > 0
        ? uint32(std::clamp(configuredSize, 1, int32(composition.Size()))) : composition.Size();
    uint32 const partySize = groupSize * parties;
    if (groupSize != composition.Size())
        BotEvent("Group", "finder", "queue").By("framework").Str("result", "config").Str("why", "party_size").Int("configured", configuredSize)
            .UInt("dungeon_size", composition.Size()).UInt("dungeon", dungeonId).UInt("tanks", composition.Tanks)
            .UInt("healers", composition.Healers).UInt("damage", composition.Damage).Emit();

    // The pinned dungeon's own entry, which is what the finder's lock map is keyed
    // by, and its expansion, which is what the era test in that map is about.
    uint32 const targetEntry = sLFGMgr->GetLFGDungeonEntry(dungeonId);
    Optional<uint8> const targetExpansion = sLFGMgr->GetLFGDungeonExpansion(dungeonId);

    RefillShortDungeonRuns(dungeonId, groupSize, now);

    // Candidate pool: every logged-in bot that could queue right now, in a stable
    // (guid) order, so the party does not change between attempts. The gates are
    // the ones LFGMgr::JoinLfg would reject on, applied here so the reject shows as
    // a reason rather than as a silent no-op ("filler queued 4, only 3 in queue -
    // why?").
    //
    // The last gate is the finder's own lock map for the pinned dungeon. Without it this list drafts bots the join then refuses - the
    // ContentTuning level band and the Chromie Time era mask are in that map, not in
    // `AllowedLfgRoles` - so a pinned dungeon the pool's levels or era do not cover
    // makes the attempt loop rotate the same bots in and out forever (`Only 4/5 ...
    // Only 1/5 ... Only 0/5 ... Only 4/5`), and the "only N/M are eligible" line
    // blames the classes for a level band. A candidate the finder will not accept is
    // not a candidate.
    struct Candidate
    {
        Player* Bot;
        uint8 AllowedRoles;
        /// The Chromie Time record to enter before the join (0 = the bot's timeline already covers the dungeon).
        uint32 EraRecordId = 0;
        /// Why it is a candidate (open / era_match) and the era match's words, for its
        /// `finder.candidate` row - written once the fill below has decided whether it is surplus.
        char const* Reason = "open";
        std::string Detail;
    };
    std::vector<Candidate> candidates;
    // What the "only N/M are eligible" line below has to explain: the online bots
    // this loop passed over, split into the finder's lock-map causes and everything
    // else, so the line names the real gate instead of guessing at the classes.
    uint32 onlineBots = 0;
    uint32 lockedBand = 0, lockedEra = 0, lockedOther = 0;
    uint32 const maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    bool const raidQueueOn = !raidPool && sConfigMgr->GetBoolDefault("Bot.Raid.Enabled", false);
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid);
        if (!bot || !bot->IsInWorld())
            continue;

        // The raiding pool is the max-level bots the guide selection handed to raiding; the dungeon pool leaves
        // them to it while the raid queue is on. Neither writes a candidate row for the other pool's bots.
        bool const raiding = sBotMgr->GetBotGoal(bot) == BotGoal::Raiding;
        if (raidPool && (!raiding || bot->GetLevel() != maxLevel))
            continue;
        if (raidQueueOn && raiding)
            continue;

        ++onlineBots;

        if (!bot->IsAlive())
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "dead");
            continue;
        }

        if (bot->InBattleground() || bot->InArena() || bot->InBattlegroundQueue())
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "battleground");
            continue;
        }

        if (bot->HasAura(lfg::LFG_SPELL_DUNGEON_DESERTER) || bot->HasAura(lfg::LFG_SPELL_DUNGEON_COOLDOWN))
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "deserter");
            continue;
        }

        if (bot->GetGroup())
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "in_group");
            continue;
        }

        // A staged bot plays the run its stage file set up; once it has left a run it waits for the next staging.
        if (_stagedRunDone.count(info.Guid))
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "staged_run_done");
            continue;
        }

        // A bot joins a queue with its build applied, as a player changes talents before queueing for a fight.
        if (sBotTalentMgr->HasPendingChange(bot))
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "talents_pending");
            continue;
        }

        // A bot whose way out of its last run is still pending (`_botsToSendOut`) is not seated again until
        // it is out: seated at once, the finder's teleport put it in the next instance and the pending send-out then
        // took it out of that one.
        if (_botsToSendOut.count(info.Guid))
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "leaving_run");
            continue;
        }

        // The mirror of the fill's own exclusion (it passes over a self-queue
        // member): a bot a waiting player's fill has seated must not be re-seated
        // here, because the seating would overwrite the assignment that carries its
        // timeline restore (and its queue entry is already spoken for).
        std::map<ObjectGuid, Assignment>::const_iterator seated = _assignment.find(info.Guid);
        if (seated != _assignment.end() && seated->second.SelfQueue && seated->second.DungeonId != dungeonId)
            continue; // queued for another configured dungeon

        if (seated != _assignment.end() && !seated->second.SelfQueue)
        {
            EmitCandidate(bot, dungeonId, "not_candidate", "seated_by_fill", Trinity::StringFormat("dungeon {}", seated->second.DungeonId));
            continue;
        }

        std::map<ObjectGuid, uint32>::const_iterator refused = _refusedUntilMs.find(info.Guid);
        if (refused != _refusedUntilMs.end())
        {
            if (now < refused->second)
            {
                EmitCandidate(bot, dungeonId, "not_candidate", "join_backoff");
                continue;
            }

            _refusedUntilMs.erase(refused);
        }

        if (targetEntry)
        {
            if (Optional<lfg::LfgLockInfoData> const locked = sLFGMgr->GetDungeonLock(info.Guid, dungeonId))
            {
                uint32 const status = locked->lockStatus;

                // The era match: a bot only locked out by
                // its timeline is not ineligible - the wait fill moves it into the
                // dungeon's era before the join, and so does this queue. The join
                // below re-reads the lock map after the move, so a restriction that
                // was not the era one still ends in a skip.
                if (status == lfg::LFG_LOCKSTATUS_HAS_RESTRICTION)
                {
                    std::string eraWhy;
                    if (uint32 const record = EraRecordToQueue(bot, dungeonId, eraWhy))
                    {
                        candidates.push_back({ bot, AllowedLfgRoles(bot), record, "era_match", eraWhy });
                        continue;
                    }
                }

                if (status == lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL || status == lfg::LFG_LOCKSTATUS_TOO_HIGH_LEVEL)
                    ++lockedBand;
                else
                {
                    // The era cause is a pure function of the mask and the dungeon's
                    // expansion (`LfgLockDetailReason` makes the same test): a mask
                    // that does not cover it is at least the era one, everything else
                    // under `HAS_RESTRICTION` is the finder's other two causes.
                    uint32 const mask = uint32(bot->m_playerData->CtrOptions->ChromieTimeExpansionMask);
                    if (status == lfg::LFG_LOCKSTATUS_HAS_RESTRICTION && mask && targetExpansion
                        && !(mask & (1u << *targetExpansion)))
                        ++lockedEra;
                    else
                        ++lockedOther;
                }

                EmitCandidate(bot, dungeonId, "not_candidate", "locked",
                    LfgLockDetailReason(bot, targetExpansion ? uint32(*targetExpansion) : 0, status));
                continue;
            }
        }

        candidates.push_back({ bot, AllowedLfgRoles(bot) });
    }

    // Keep the roles of the members already in the party (they hold their slot
    // across attempts and while the queue is in flight) and count what they
    // cover, then fill the deficits from the pool.
    std::map<ObjectGuid, uint8> party;
    for (std::pair<ObjectGuid const, Assignment> const& entry : _assignment)
        if (entry.second.SelfQueue && entry.second.DungeonId == dungeonId)
            party[entry.first] = entry.second.Role;

    for (std::map<ObjectGuid, uint8>::iterator it = party.begin(); it != party.end();)
    {
        // A grouped member keeps its slot: the dungeon run holds the party's quota until
        // it leaves the finder, so each configured dungeon runs at most
        // `PartiesPerDungeon` parties at once. The quota alone does not
        // share an over-committed pool out - the rotation and the per-attempt cap in
        // `QueueParty` do.
        Player* const member = ObjectAccessor::FindConnectedPlayer(it->first);
        if (!member)
        {
            GroupRowOf("finder", "queue", it->first, dungeonId, ObjectGuid::Empty, 0).Str("result", "replaced")
                .UInt("roles", it->second).Str("why", "logged_out").Emit();
            _assignment.erase(it->first);
            it = party.erase(it);
            continue;
        }

        // A seat (a saved one, adopted at login, included) whose bot the pool no longer takes - the raiding pool's
        // bot that left the raiding goal or the maximum level - is given up while the bot is in no LFG state;
        // a bot in the finder's hands or in its run keeps it.
        bool const raiding = sBotMgr->GetBotGoal(member) == BotGoal::Raiding;
        bool const poolTakes = raidPool ? raiding && member->GetLevel() == maxLevel : !(raidQueueOn && raiding);
        if (!poolTakes && sLFGMgr->GetState(it->first) == lfg::LFG_STATE_NONE && !member->GetGroup())
        {
            GroupRow("finder", "queue", member, dungeonId).Str("result", "replaced").UInt("roles", it->second)
                .Str("why", raidPool ? "not_raiding" : "raiding").Emit();
            _assignment.erase(it->first);
            it = party.erase(it);
            continue;
        }

        // A seat whose bot is out of the finder and in a group the finder did not form (a premade raid, a party a
        // player invited it to) is given up: the bot's own entry was dropped when it joined, and joining it again
        // would queue that whole group with the bot as its role check's leader. A premade raid led by a raiding bot
        // queues through its leader (`QueuePremadeRaids`).
        if (InForeignGroup(member))
        {
            GroupRow("finder", "queue", member, dungeonId).Str("result", "replaced").UInt("roles", it->second)
                .Str("why", "joined_group").UInt("group_size", member->GetGroup()->GetMembersCount()).Emit();
            _assignment.erase(it->first);
            _queueKeptLogged.erase(it->first);
            it = party.erase(it);
            continue;
        }
        ++it;
    }

    std::map<ObjectGuid, uint32> eraToEnter;
    std::set<ObjectGuid> surplus;   // the candidates the full party passed over this attempt
    uint32 tanks = 0, healers = 0, damage = 0;
    for (std::pair<ObjectGuid const, uint8> const& member : party)
        CountDeclaredRole(member.second, tanks, healers, damage);

    // The new seats, by the shared rule: first `TakePartySlot` in candidate (guid)
    // order, then the spec match - a candidate whose current spec
    // fills a slot takes it from one the respec would have moved, never leaving a
    // slot the first pass filled empty (`PreferSpecSeats`).
    //
    // With `oneGroupPerAttempt` the slots this attempt may fill are the members
    // already counted plus one group's composition, each role capped by the quota
    //: `TakePartySlot` gets those totals as a single party's composition,
    // so its caps are this attempt's caps and the role order is unchanged.
    uint32 const quotaDamage = partySize > (composition.Tanks + composition.Healers) * parties
        ? partySize - (composition.Tanks + composition.Healers) * parties : 0;
    PartyComposition attemptComposition = composition;
    uint32 attemptParties = parties;
    uint32 attemptSize = partySize;
    if (oneGroupPerAttempt)
    {
        uint32 const groupDamage = groupSize > composition.Tanks + composition.Healers
            ? groupSize - composition.Tanks - composition.Healers : 0;
        attemptComposition.Tanks = std::min(composition.Tanks * parties, tanks + composition.Tanks);
        attemptComposition.Healers = std::min(composition.Healers * parties, healers + composition.Healers);
        attemptComposition.Damage = std::min(quotaDamage, damage + groupDamage);
        attemptParties = 1;
        attemptSize = attemptComposition.Size();
    }

    // The role a candidate's own spec fills: its current spec, or the spec a pending restore puts back
    // (a bot respecced for its last run that left it in combat still holds the run's spec).
    auto specRoleOf = [this](Player const* bot) -> uint8
    {
        if (uint8 const staged = GetStagedFinderRole(bot->GetGUID()))
            return staged;
        if (uint32 const pending = GetPendingRestoreSpec(bot->GetGUID()))
            return SpecLfgRole(bot->GetClass(), bot->GetLevel(), pending);
        return SpecLfgRole(bot);
    };

    // The new seats. First pass: each candidate takes a slot of the role its spec fills, in candidate
    // (guid) order; a candidate with no spec role (below the specialization level, the Initial spec)
    // takes any slot its class can fill. Second pass: a slot still open after `BOT_LFG_OFF_SPEC_WAIT_MS`
    // of attempts (and, for the raiding pool, with no candidate arriving or leaving for as long) takes a
    // candidate whose spec role is full, which `ApplyQueuedRoleSpec` respecs.
    std::vector<Candidate const*> fresh;
    std::vector<SpecSeat> seats;
    uint32 seatedNow = uint32(party.size());
    for (Candidate const& candidate : candidates)
    {
        if (party.find(candidate.Bot->GetGUID()) != party.end())
            continue;

        uint8 const allowed = uint8(candidate.AllowedRoles & ~lfg::PLAYER_ROLE_LEADER);
        uint8 const specRole = specRoleOf(candidate.Bot);
        uint8 const inSpec = specRole ? uint8(allowed & specRole) : allowed;
        uint8 role = lfg::PLAYER_ROLE_NONE;
        if (seatedNow < partySize && inSpec)
            role = TakePartySlot(tanks, healers, damage, attemptSize, inSpec, attemptParties, attemptComposition);

        if (role)
            ++seatedNow;

        fresh.push_back(&candidate);
        seats.push_back({ allowed, specRole, role });
    }

    uint32 const wantedTanks = attemptComposition.Tanks * attemptParties;
    uint32 const wantedHealers = attemptComposition.Healers * attemptParties;
    uint32 const wantedDamage = attemptSize > (attemptComposition.Tanks + attemptComposition.Healers) * attemptParties
        ? attemptSize - (attemptComposition.Tanks + attemptComposition.Healers) * attemptParties : 0;
    // The raiding pool also waits for its candidates to settle: a roster that leaves a wing comes back over
    // several attempts, and a slot is not given off spec while bots of the pool are still arriving.
    bool poolSettled = true;
    if (raidPool)
    {
        uint64 signature = candidates.size();
        for (Candidate const& candidate : candidates)
            signature = signature * 1000003u ^ candidate.Bot->GetGUID().GetCounter();
        PoolSettle& settle = _poolSettle[dungeonId];
        if (settle.Signature != signature || !settle.SinceMs)
            settle = { signature, now };
        poolSettled = getMSTimeDiff(settle.SinceMs, now) >= BOT_LFG_OFF_SPEC_WAIT_MS;
    }

    uint8 offSpecRoles = 0;
    for (auto const& [roleBit, open] : { std::pair<uint8, bool>{ uint8(lfg::PLAYER_ROLE_TANK), tanks < wantedTanks },
        { uint8(lfg::PLAYER_ROLE_HEALER), healers < wantedHealers }, { uint8(lfg::PLAYER_ROLE_DAMAGE), damage < wantedDamage } })
    {
        std::pair<uint32, uint8> const key{ dungeonId, roleBit };
        if (!open)
        {
            _roleOpenSinceMs.erase(key);
            continue;
        }

        uint32& since = _roleOpenSinceMs.try_emplace(key, now).first->second;
        if (poolSettled && getMSTimeDiff(since, now) >= BOT_LFG_OFF_SPEC_WAIT_MS)
            offSpecRoles |= roleBit;
    }

    if (offSpecRoles)
    {
        for (std::size_t i = 0; i < fresh.size() && seatedNow < partySize; ++i)
        {
            SpecSeat& seat = seats[i];
            if (seat.Seat)
                continue;

            uint8 const offSpec = uint8(seat.Allowed & offSpecRoles);
            if (!offSpec)
                continue;

            if (uint8 const role = TakePartySlot(tanks, healers, damage, attemptSize, offSpec, attemptParties, attemptComposition))
            {
                seat.Seat = role;
                ++seatedNow;
                GroupRow("finder", "queue", fresh[i]->Bot, dungeonId).Str("result", "off_spec_seat")
                    .Str("role", lfg::GetRolesString(role)).Str("spec_role", lfg::GetRolesString(seat.SpecRole))
                    .UInt("spec", uint32(fresh[i]->Bot->GetPrimarySpecialization()))
                    .UInt("open_s", BOT_LFG_OFF_SPEC_WAIT_MS / IN_MILLISECONDS).Emit();
            }
        }
    }

    for (std::size_t i = 0; i < fresh.size(); ++i)
    {
        Candidate const& candidate = *fresh[i];
        uint8 const role = seats[i].Seat;
        if (role)
        {
            party[candidate.Bot->GetGUID()] = role;
            if (candidate.EraRecordId)
                eraToEnter[candidate.Bot->GetGUID()] = candidate.EraRecordId;
        }
    }

    for (std::size_t i = 0; i < fresh.size(); ++i)
    {
        // A bot passed over only because the party already holds every slot is
        // *surplus*, not ineligible - the two must not read the same, so
        // a surplus bot is told apart from one the finder refused. The eligibility reasons are logged as the candidate list is
        // built ("is not a dungeon-queue candidate: ..."), so this is the line
        // that separates the two.
        if (!seats[i].Seat && party.size() >= partySize)
        {
            EmitCandidate(fresh[i]->Bot, dungeonId, "surplus", "party_full");
            surplus.insert(fresh[i]->Bot->GetGUID());
        }
        // A bot the quota still has a slot for, passed over only because this
        // attempt already seated its one group of that role: it is
        // surplus for this attempt, and the next one (or another dungeon) seats it.
        else if (!seats[i].Seat && oneGroupPerAttempt)
        {
            uint8 const allowed = fresh[i]->AllowedRoles;
            if (((allowed & lfg::PLAYER_ROLE_TANK) && tanks < composition.Tanks * parties)
                || ((allowed & lfg::PLAYER_ROLE_HEALER) && healers < composition.Healers * parties)
                || ((allowed & lfg::PLAYER_ROLE_DAMAGE) && damage < quotaDamage))
            {
                EmitCandidate(fresh[i]->Bot, dungeonId, "surplus", "attempt_cap");
                surplus.insert(fresh[i]->Bot->GetGUID());
            }
        }
    }

    for (Candidate const& candidate : candidates)
        if (!surplus.count(candidate.Bot->GetGUID()))
            EmitCandidate(candidate.Bot, dungeonId, "candidate", candidate.Reason, candidate.Detail);

    if (party.size() < partySize)
    {
        // Name the *real* reason. "A slot needs a class that can
        // declare its role" is only one of them, and it was the one this line always
        // claimed - so a pool drafted and refused for its level band read as a class
        // problem and sent the operator hunting for hybrids. The three numbers below
        // separate them: what the candidates the finder accepts can declare, and how
        // the rest of the online pool was passed over.
        uint32 canTanks = 0, canHealers = 0, canDamage = 0;
        for (Candidate const& candidate : candidates)
        {
            canTanks += (candidate.AllowedRoles & lfg::PLAYER_ROLE_TANK) ? 1 : 0;
            canHealers += (candidate.AllowedRoles & lfg::PLAYER_ROLE_HEALER) ? 1 : 0;
            canDamage += (candidate.AllowedRoles & lfg::PLAYER_ROLE_DAMAGE) ? 1 : 0;
        }

        uint32 const lockedOut = lockedBand + lockedEra + lockedOther;
        uint32 const passedOver = onlineBots > candidates.size() + lockedOut
            ? onlineBots - uint32(candidates.size()) - lockedOut : 0;

        std::string const shortKey = Trinity::StringFormat("{}/{}", party.size(), partySize);
        if (_shortLogged[dungeonId] != shortKey)
        {
            _shortLogged[dungeonId] = shortKey;
            GroupRowOf("finder", "queue", ObjectGuid::Empty, dungeonId, ObjectGuid::Empty, 0).Str("result", "short")
                .UInt("seated", party.size()).UInt("of", partySize).UInt("candidates", candidates.size())
                .UInt("can_tank", canTanks).UInt("can_heal", canHealers).UInt("can_damage", canDamage)
                .UInt("online", onlineBots).UInt("locked_band", lockedBand).UInt("locked_era", lockedEra)
                .UInt("locked_other", lockedOther).UInt("passed_over", passedOver).Emit();
        }
    }
    else
        _shortLogged.erase(dungeonId);

    // Join the members that are not in the finder at all. A member in any LFG
    // state (queued, role check, proposal, in the dungeon) is left alone: that is
    // the queue this manager is keeping filled.
    for (std::map<ObjectGuid, uint8>::iterator it = party.begin(); it != party.end();)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(it->first);
        if (!bot)
        {
            it = party.erase(it);
            continue;
        }

        lfg::LfgState const stateBefore = sLFGMgr->GetState(it->first);
        if (stateBefore != lfg::LFG_STATE_NONE)
        {
            if (std::map<ObjectGuid, uint8>::const_iterator kept = _queueKeptLogged.find(it->first);
                kept == _queueKeptLogged.end() || kept->second != uint8(stateBefore))
            {
                _queueKeptLogged[it->first] = uint8(stateBefore);
                GroupRow("finder", "queue", bot, dungeonId).Str("result", "kept").Str("lfg_state", LfgStateName(uint8(stateBefore)))
                    .UInt("roles", it->second).Emit();
            }
            // Keep the timeline restore an earlier attempt booked.
            uint32 const kept = _assignment.count(it->first) ? _assignment[it->first].RestoreEraRecordId : 0;
            uint32 const keptSpec = _assignment.count(it->first) ? _assignment[it->first].RestoreSpecId : 0;
            _assignment[it->first] = Assignment{ it->second, dungeonId, true, kept, keptSpec };
            ++it;
            continue;
        }

        // `JoinLfg` on a grouped bot queues its whole group: a seat whose bot joined one since the filter above is given up.
        if (InForeignGroup(bot))
        {
            GroupRow("finder", "queue", bot, dungeonId).Str("result", "replaced").UInt("roles", it->second)
                .Str("why", "joined_group").UInt("group_size", bot->GetGroup()->GetMembersCount()).Emit();
            _assignment.erase(it->first);
            it = party.erase(it);
            continue;
        }

        // The era match, the same move the wait fill makes: the
        // finder reads the era gate at the join, so the bot enters the dungeon's era
        // first and goes back when it leaves the finder (`RestoreAfterLfg`).
        uint32 const eraBefore = uint32(bot->m_activePlayerData->UiChromieTimeExpansionID);
        uint32 eraMoved = 0;
        if (std::map<ObjectGuid, uint32>::const_iterator era = eraToEnter.find(it->first); era != eraToEnter.end())
        {
            bot->SetChromieTime(int32(era->second));
            eraMoved = era->second;
            // The era move is carried on the row the join writes (queued / rejected / locked: `era_from`, `era_to`).

            Optional<lfg::LfgLockInfoData> const lockAfter = targetEntry ? sLFGMgr->GetDungeonLock(it->first, dungeonId) : Optional<lfg::LfgLockInfoData>();
            if (lockAfter)
            {
                bot->SetChromieTime(int32(eraBefore));
                GroupRow("finder", "queue", bot, dungeonId).Str("result", "locked")
                    .Str("lock", LfgLockStatusName(uint32(lockAfter->lockStatus)))
                    .UInt("era_from", eraBefore).UInt("era_to", era->second).Str("era_to_name", EraNameOfRecord(era->second))
                    .UInt("backoff_s", BOT_LFG_REFUSED_BACKOFF_MS / 1000).Emit();
                _refusedUntilMs[it->first] = now + BOT_LFG_REFUSED_BACKOFF_MS;
                _assignment.erase(it->first);
                it = party.erase(it);
                continue;
            }
        }

        lfg::LfgDungeonSet dungeons;
        dungeons.insert(dungeonId);
        uint8 const role = it->second;
        uint8 const roles = uint8(role | lfg::PLAYER_ROLE_LEADER);
        sLFGMgr->JoinLfg(bot, roles, dungeons);

        // JoinLfg rejects silently: it returns without a result whenever a gate
        // matches (a deserter/cooldown aura, a battleground queue, the RBAC
        // permission, the level/gear/timeline locks, a random category with no
        // members, no teleport coordinates). Re-reading the state is the only way
        // to tell success from a silent no-op, so it is always done.
        lfg::LfgState const stateAfter = sLFGMgr->GetState(it->first);
        if (stateAfter == lfg::LFG_STATE_QUEUED || stateAfter == lfg::LFG_STATE_ROLECHECK || stateAfter == lfg::LFG_STATE_PROPOSAL)
        {
            // A re-join keeps the spec restore an earlier stay booked.
            uint32 const keptSpec = _assignment.count(it->first) ? _assignment[it->first].RestoreSpecId : 0;
            _assignment[it->first] = Assignment{ role, dungeonId, true, eraMoved ? eraBefore : 0, keptSpec };
            _queueKeptLogged[it->first] = uint8(stateAfter);
            {
                BotEvent ev = GroupRow("finder", "queue", bot, dungeonId);
                ev.Str("result", "queued").Str("role", lfg::GetRolesString(role)).UInt("roles", roles)
                    .Str("lfg_state", LfgStateName(uint8(stateAfter))).Str("by_queue", "self_queue")
                    .UInt("spec", uint32(bot->GetPrimarySpecialization()))
                    .Str("spec_name", BotRotationMgr::GetSpecName(uint32(bot->GetPrimarySpecialization())))
                    .Bool("in_spec", (SpecLfgRole(bot) & role) != 0);
                if (eraMoved)
                    ev.UInt("era_from", eraBefore).UInt("era_to", eraMoved).Str("era_to_name", EraNameOfRecord(eraMoved));
                ev.Emit();
            }
            ++it;
            continue;
        }

        // `JoinLfg` refuses silently, so the gate is read back from the finder's own
        // lock map. The candidate filter above already drops the bots that map
        // refuses, so reaching this line means a gate it does not carry (a deserter
        // aura, a battleground queue, a random category with no members) - but saying
        // which one the map *does* name keeps a race between filter and join from
        // reading as a mystery.
        std::string gate = "no gate of the finder's lock map is set for it (a deserter/cooldown aura, a battleground "
            "queue, or the join's own bookkeeping)";
        if (targetEntry)
        {
            if (Optional<lfg::LfgLockInfoData> const locked = sLFGMgr->GetDungeonLock(it->first, dungeonId))
                gate = Trinity::StringFormat("{} - it was drafted anyway because the lock map did not have it at the "
                    "candidate filter's read (a race, or a gate the map carries only after a state change)",
                    LfgLockDetailReason(bot, targetExpansion ? uint32(*targetExpansion) : 0, locked->lockStatus));
        }

        {
            BotEvent ev = GroupRow("finder", "queue", bot, dungeonId);
            ev.Str("result", "rejected").UInt("roles", roles).Str("lfg_state", LfgStateName(uint8(stateAfter))).Str("gate", gate)
                .UInt("backoff_s", BOT_LFG_REFUSED_BACKOFF_MS / 1000).Str("by_queue", "self_queue");
            if (eraMoved)
                ev.UInt("era_from", eraBefore).UInt("era_to", eraMoved);
            ev.Emit();
        }
        if (eraMoved)
            bot->SetChromieTime(int32(eraBefore));
        _refusedUntilMs[it->first] = now + BOT_LFG_REFUSED_BACKOFF_MS;
        _assignment.erase(it->first);
        it = party.erase(it);
    }
}

void BotLfgMgr::RefillShortDungeonRuns(uint32 dungeonId, uint32 groupSize, uint32 now)
{
    PartyComposition const composition = CompositionOf(dungeonId);
    std::set<ObjectGuid> seen;
    for (std::pair<ObjectGuid const, Assignment> const& entry : _assignment)
    {
        if (!entry.second.SelfQueue || entry.second.DungeonId != dungeonId)
            continue;

        Player* member = ObjectAccessor::FindConnectedPlayer(entry.first);
        Group* group = member ? member->GetGroup() : nullptr;
        if (!group || !group->isLFGGroup())
            continue;

        ObjectGuid const gguid = group->GetGUID();
        if (!seen.insert(gguid).second)
            continue;

        if (group->GetMembersCount() >= groupSize || sLFGMgr->GetState(gguid) != lfg::LFG_STATE_DUNGEON
            || sLFGMgr->GetDungeon(gguid, true) != dungeonId)
            continue;

        if (std::map<ObjectGuid, uint32>::const_iterator back = _refillBackoffMs.find(gguid);
            back != _refillBackoffMs.end() && now < back->second)
            continue;

        // Every member is a bot this process drives, and the group's own state is the dungeon's.
        std::vector<ObjectGuid> bots;
        bool allBots = true;
        uint32 tanks = 0, healers = 0, damage = 0;
        // The member slots, not the online references: a member without a session (an offline real player) is
        // in the slots only, and a party holding one is not an all-bot run.
        if (sBotMgr->IsDrivenBot(group->GetLeaderGUID()))
            bots.push_back(group->GetLeaderGUID());
        for (Group::MemberSlot const& slot : group->GetMemberSlots())
        {
            if (!sBotMgr->IsDrivenBot(slot.guid))
            {
                allBots = false;
                break;
            }
            if (bots.empty() || bots.front() != slot.guid)
                bots.push_back(slot.guid);
            CountDeclaredRole(GetRole(slot.guid), tanks, healers, damage);
        }
        if (!allBots || bots.empty())
            continue;

        uint32 const missTanks = composition.Tanks > tanks ? composition.Tanks - tanks : 0;
        uint32 const missHealers = composition.Healers > healers ? composition.Healers - healers : 0;
        uint32 const missDamage = composition.Damage > damage ? composition.Damage - damage : 0;

        char const* result = "requeued";
        uint32 backoffS = 0;
        if (sBotDungeonMgr->IsRunEnding(gguid))
        {
            result = "skipped_ending";
            _refillBackoffMs[gguid] = now + BOT_LFG_REFUSED_BACKOFF_MS;
            backoffS = BOT_LFG_REFUSED_BACKOFF_MS / 1000;
        }
        else if (!RequeueDungeonRun(group, dungeonId, bots))
        {
            result = "refused";
            _refillBackoffMs[gguid] = now + BOT_LFG_REFUSED_BACKOFF_MS;
            backoffS = BOT_LFG_REFUSED_BACKOFF_MS / 1000;
        }

        GroupRowOf("finder", "refill", ObjectGuid::Empty, dungeonId, gguid, RunInstanceOf(gguid, dungeonId, bots))
            .Str("result", result).UInt("members", group->GetMembersCount()).UInt("of", groupSize)
            .UInt("missing_tanks", missTanks).UInt("missing_healers", missHealers).UInt("missing_damage", missDamage)
            .UInt("backoff_s", backoffS).Emit();
    }
}

void BotLfgMgr::UpdateFinderJanitor()
{
    uint32 const now = getMSTime();
    if (_nextJanitorSweepMs && now < _nextJanitorSweepMs)
        return;

    _nextJanitorSweepMs = now + BOT_LFG_HUMAN_SWEEP_INTERVAL_MS;

    // The runs a restart resurrected, which no session was ever seen in: the
    // finder would match a waiting player into one of them while its
    // bots stand inside the run's map holding a claim nothing clears.
    // This is *not* a queueing decision, so it runs before the
    // `Bot.Dungeon.Enabled` gate: with the queueing half off, nothing else in
    // this layer runs, and a run whose human never came back pinned its bots and
    // the finder for as long as the flag stayed off - the shape the live stack
    // shows (in-dungeon bots, zero instance runs, no sweep line).
    CheckResurrectedLfgRuns();
}

void BotLfgMgr::UpdateHumanQueues()
{
    uint32 const now = getMSTime();
    if (_nextHumanSweepMs && now < _nextHumanSweepMs)
        return;

    _nextHumanSweepMs = now + BOT_LFG_HUMAN_SWEEP_INTERVAL_MS;

    // A wait that is over first - the bot side of it has to leave the queue.
    ReleaseResolvedFills();

    // A bot that is no longer in the finder stops covering a slot:
    // without this a party one member short reads as already filled, and the
    // refill the client offers plans nothing.
    PruneStaleAssignments();

    // A bot the release forgot when it entered its group, whose group has since
    // dissolved while the finder handed its queue entry back: nothing owns that
    // entry any more, and its assignment alone would keep counting it as covering
    // a wait's roles. Runs after the two above so it sees the fills and
    // assignments they have just settled.
    ReleaseUnheldQueueEntries();

    // The runs of real players, and the ones that just lost their human: the
    // config decides whether the bots left in the run re-queue or leave it.
    CheckHumanDungeonRuns();

    // ... and any bot already parked inside an instance with no run at all (the
    // residue the roll-outs above, or a hand-removed group, leave behind).
    CheckBotsLeftInInstances();

    // The bots being created for waits: one step per sweep each,
    // never per bot and never blocking - a character creation's two database commits
    // are polled here, and a bot that becomes ready in this pass has its wait's retry
    // gate opened so the session loop below seats it in the same pass.
    ProcessGenerations();

    // ... and tell the pool which bots a wait holds, so `Bot.AutoLogin.Max` does not
    // log out the seat it just created. Runs after the step above
    // so a request that finished with this pass is already released.
    SyncPoolHolds();

    SessionMap const& sessions = sWorld->GetAllSessions();
    for (SessionMap::const_iterator it = sessions.begin(); it != sessions.end(); ++it)
    {
        WorldSession* session = it->second;
        if (!session || sBotMgr->IsSocketlessBotSession(session))
            continue;

        Player* human = session->GetPlayer();
        if (!human || !human->IsInWorld())
            continue;

        // The same re-validation the bot watchdog does, for a real player: a
        // dungeon claim the core's own `inLfgDungeonMap` test contradicts and
        // that no LFG group backs is cleared.
        CheckStuckHumanState(human);

        // The one state this layer reacts to: a real player waiting in the finder.
        // A role check, a proposal or a dungeon needs no filler (the finder has
        // already grouped them), and NONE means they are not using it at all.
        if (sLFGMgr->GetState(human->GetGUID()) != lfg::LFG_STATE_QUEUED)
            continue;

        HumanFill& fill = _fills[human->GetGUID()];
        if (fill.HumanName.empty())        // kept for the release log once the session is gone
            fill.HumanName = human->GetName();
        if (fill.NextAttemptMs && now < fill.NextAttemptMs)
            continue;

        fill.NextAttemptMs = now + BOT_LFG_HUMAN_RETRY_MS;
        FillPlayer(human);
    }
}

void BotLfgMgr::ReleaseResolvedFills()
{
    for (std::map<ObjectGuid, HumanFill>::iterator it = _fills.begin(); it != _fills.end();)
    {
        ObjectGuid const humanGuid = it->first;
        HumanFill& fill = it->second;

        // "Is the wait still there?" is a question about the *finder's own record
        // of it*, re-asked every sweep - not about the instantaneous per-player
        // state, and never about a snapshot of one past instant.
        //
        // `LFG_STATE_QUEUED` is only the state a wait *rests* in. The finder takes
        // the player out of it for every step it takes on the wait (a rolecheck, a
        // join proposal) and hands the entry back afterwards, and a proposal that
        // fails has that entry re-added to the queue for both the player and the
        // bots this fill seated. Reading only `LFG_STATE_QUEUED`, once per 2 s
        // sweep, therefore answers "the wait is over" for a wait the finder is very
        // much still holding: a sweep that lands inside that window pulls out the
        // bots the fill just seated (`Bot 'Nolen' left the dungeon 1 queue: the
        // wait of 'Amelia' it filled is over` / `The dungeon 1 wait of 'Amelia' is
        // over (now none, was none); its fill is released`).
        // The queue entry is the finder's durable form of the wait - it
        // survives a handshake and it is what the waiting client's window rides on -
        // so it is part of the test.
        //
        // A cancel, a disconnect, a relog and a resolution into a group all drop
        // *both* the state and the entry, so they still read as "over": leave,
        // cancel, dungeon start. The bot filter is *not* repeated here on purpose:
        // `.bots dungeon fill <botname>` is the documented way to exercise this half
        // with no client in the stack, and a fill it made would otherwise be torn
        // down one sweep later, before the finder could match it.
        Player* human = ObjectAccessor::FindConnectedPlayer(humanGuid);
        bool const present = human && human->IsInWorld() && human->GetSession();
        lfg::LfgState const stateNow = sLFGMgr->GetState(humanGuid);
        bool const inHandshake = stateNow == lfg::LFG_STATE_PROPOSAL || stateNow == lfg::LFG_STATE_ROLECHECK;
        bool const heldByFinder = !sLFGMgr->GetQueuedRoles(humanGuid).empty();
        bool const waiting = present && (stateNow == lfg::LFG_STATE_QUEUED || inHandshake || heldByFinder);
        if (waiting)
        {
            fill.WaitOver = false;      // the wait came back (a re-queue); it is live again
            ++it;
            continue;
        }

        std::string const who = fill.HumanName.empty()
            ? (human ? human->GetName() : humanGuid.ToString())
            : fill.HumanName;

        bool const waitJustEnded = !fill.WaitOver;
        if (waitJustEnded)
        {
            // The wait is over, so nothing about it is worth remembering: a slot whose
            // generated bot was never seated is not a block for the *next* wait this
            // player queues (the seat it was short of is re-planned from scratch).
            _generationGaveUp.erase(humanGuid);
            _reuseTried.erase(humanGuid);
            fill.WaitOver = true;
            fill.WaitEndStateNow = uint8(sLFGMgr->GetState(humanGuid));
            fill.WaitEndStateWas = uint8(sLFGMgr->GetOldState(humanGuid));
        }

        // Leaving `LFG_STATE_QUEUED` means one of two very different things, and
        // the release has to tell them apart - two live runs made that visible:
        //
        //   * the wait is still *in the finder's hands*: `LFG_STATE_PROPOSAL` /
        //     `LFG_STATE_ROLECHECK`, or the finder still holds its queue entry
        //     while it re-forms a handshake (it re-adds both the waiting player and
        //     the bots this fill seated whenever a proposal fails or is declined).
        //     Then the bots of this fill are the party that wait is being built out
        //     of. Releasing them there is what read as `Bot 'X' left the dungeon 1
        //     queue` for the whole fill, seconds after they had been seated, while
        //     the player was still in the finder's window - the wait came straight
        //     back and had to be filled from scratch.
        //   * the wait ended *without* the finder (`LFG_STATE_NONE` and no queue
        //     entry, or its player gone from the world): a cancel, a disconnect, a
        //     logout, a relog, or the wait resolving into the group/dungeon. Then
        //     the wait cannot come back, and whatever this fill queued is waiting
        //     on its own - exactly what this sweep exists to release.
        //
        // A bot this fill seated is kept for as long as the finder still holds the
        // wait it was seated for (`inHandshake` / `heldByFinder`, from the test
        // above): the finder then owns it and hands it back to `LFG_STATE_QUEUED`
        // whenever a proposal has to be re-formed, and pulling it out there is what
        // read as the fill releasing its own wait.
        //
        // The decision is not read off a snapshot of the instant the wait first left
        // `LFG_STATE_QUEUED`: the finder only lends that state, so (a) a wait taken into a
        // handshake and handed back *between two sweeps* would be released instead of kept,
        // and (b) a snapshot that said `LFG_STATE_PROPOSAL` would keep a bot seated for a
        // wait whose player had long left the finder, the leak this sweep exists to prevent.
        // The wait's liveness is re-asked of the finder here, every sweep.
        bool const keepPlaced = inHandshake || heldByFinder;

        // The bots may still be mid-handshake: a join proposal (the common case -
        // the human's client is the one that has to answer it, and if it never
        // does the proposal expires back to QUEUED) or a role check. Those are not
        // releasable yet, but they are also not forgotten, or the fill would leave
        // exactly the entries behind: bots handed back to the
        // queue with nothing left that knows whose wait they were filling.
        for (std::map<ObjectGuid, HumanFill::FillBot>::iterator bot = fill.Bots.begin(); bot != fill.Bots.end();)
        {
            Player* botPlayer = ObjectAccessor::FindConnectedPlayer(bot->first);
            if (!botPlayer || !botPlayer->IsInWorld())
            {
                bot = fill.Bots.erase(bot);         // offline: nothing is queued for it
                continue;
            }

            lfg::LfgState const state = sLFGMgr->GetState(bot->first);
            bool const inGroup = botPlayer->GetGroup() != nullptr;

            // Mid-handshake. Seeing it here is also what marks the bot *placed*:
            // this is the handshake the wait went into and the bot is in it. The
            // group pointer cannot answer that on its own - accepting a proposal
            // does not create the group, the group appears when the proposal
            // resolves, so a bot that has just answered is still `QUEUED` with no
            // group and reads exactly like a leftover.
            if (!inGroup && (state == lfg::LFG_STATE_PROPOSAL || state == lfg::LFG_STATE_ROLECHECK))
            {
                bot->second.Placed = true;
                ++bot;                              // mid-handshake: retry on the next sweep
                continue;
            }

            // In the group the wait resolved into, or in the dungeon it resolved
            // to: the fill is over, its job is done, and the group is the point.
            // Never `LeaveLfg` one of these - a release firing again while the wait
            // is already `LFG_STATE_DUNGEON` must not touch the formed group.
            if (inGroup || state == lfg::LFG_STATE_DUNGEON || state == lfg::LFG_STATE_FINISHED_DUNGEON)
            {
                GroupRow("finder", "queue", botPlayer, fill.TargetDungeonId).Str("result", "kept").Str("why", "wait_resolved")
                    .Str("wait_of", who).Str("lfg_state", LfgStateName(uint8(state))).Emit();
                bot = fill.Bots.erase(bot);
                continue;
            }

            // What is left is a bot waiting in the finder with no group, and that
            // one shape has two meanings. The finder's own record of the wait
            // (`keepPlaced`, re-read above) and the fill's record of the bot tell
            // them apart:
            if (state == lfg::LFG_STATE_QUEUED)
            {
                if (keepPlaced && bot->second.Placed)
                {
                    // A bot this fill seated, handed back to the queue by a
                    // handshake the finder is still running for this wait. The
                    // finder owns it now, so the fill neither releases it nor
                    // forgets it: it keeps it queued *and* keeps it in the fill, so
                    // the wait coming back is filled by the same bots instead of new
                    // ones.
                    if (!bot->second.KeptLogged)
                    {
                        bot->second.KeptLogged = true;
                        GroupRow("finder", "queue", botPlayer, fill.TargetDungeonId).Str("result", "kept").Str("why", "wait_held_by_finder")
                            .Str("wait_of", who).Str("lfg_state", LfgStateName(uint8(stateNow))).Bool("entry_held", heldByFinder).Emit();
                    }
                    ++bot;
                    continue;
                }

                // Genuinely waiting on its own: the wait is over without it - the
                // player cancelled, disconnected or relogged, or the group formed
                // without it. That is the case `LeaveLfg` exists for.
                //
                // It is also the moment a timeline the fill moved goes back: a bot
                // in the finder is never re-validated, so the era is put back only
                // as the bot leaves it - never while it waits (which is why the
                // "kept" branch above does not touch it either).
                sLFGMgr->LeaveLfg(bot->first);
                RestoreAfterLfg(botPlayer, bot->first, Trinity::StringFormat("the wait of '{}' it filled is over", who));
                _assignment.erase(bot->first);
                GroupRow("finder", "queue", botPlayer, fill.TargetDungeonId).Str("result", "left").Str("why", "wait_over")
                    .Str("wait_of", who).Emit();
            }

            bot = fill.Bots.erase(bot);
        }

        // The fill is dropped only once every bot it queued is accounted for, so
        // the sweep above can still release one that comes back to the queue after
        // a failed handshake - or leave it queued, for as long as the finder still
        // holds the wait it was seated for (`keepPlaced`). In that second case the
        // fill stays alive with the bot in it, which is also what makes the wait
        // coming back reuse the same bots. Until then the wait's end is said once,
        // with the state it ended in (`WaitEndStateNow`/`Was`, snapshotted when the
        // end was first seen, because by the time the handshake resolves the
        // player's state has moved on) - that snapshot is the *message*'s, never
        // the release decision's.
        if (fill.Bots.empty())
        {
            uint32 const targetDungeonId = fill.TargetDungeonId;
            uint8 const stateNow = fill.WaitEndStateNow;
            uint8 const stateWas = fill.WaitEndStateWas;
            it = _fills.erase(it);

            GroupRowOf("finder", "queue", ObjectGuid::Empty, targetDungeonId, ObjectGuid::Empty, 0).Str("result", "left")
                .Str("why", "wait_over_released").Str("wait_of", who).Str("lfg_state", LfgStateName(stateNow))
                .Str("lfg_state_was", LfgStateName(stateWas)).Emit();
        }
        else
        {
            if (waitJustEnded)
                GroupRowOf("finder", "queue", ObjectGuid::Empty, fill.TargetDungeonId, ObjectGuid::Empty, 0).Str("result", "kept")
                    .Str("why", "wait_over_bots_held").Str("wait_of", who).Str("lfg_state", LfgStateName(fill.WaitEndStateNow))
                    .Str("lfg_state_was", LfgStateName(fill.WaitEndStateWas)).UInt("bots", fill.Bots.size()).Emit();
            ++it;
        }
    }
}

void BotLfgMgr::ReleaseUnheldQueueEntries()
{
    // A bot's queue entry is only meaningful while a wait can still be matched with
    // it. `ReleaseResolvedFills` erases a bot from its fill the moment it is in the
    // group or the dungeon ("the group is the point"), and when that group later
    // dissolves the finder hands the bot its queue entry back (a failed or declined
    // proposal re-adds every member) - nothing owns the entry any more. It then sits
    // queued for a dungeon nobody waits for, and the fill bookkeeping keeps counting
    // it as covering a wait's roles off its assignment alone (`PlanFill` reads
    // `_assignment`), so the wait it appears to complete never forms.
    //
    // "Live wait" is read from the finder's own records, once per sweep:
    //   * every real player session holding a queue entry (`GetQueuedDungeons` is
    //     the finder's durable form of a wait - it survives the handshake the state
    //     does not, the same test `ReleaseResolvedFills` rests on);
    //   * the waits this manager is filling, by their entry *and* their target (a
    //     bot stand-in - `.bots dungeon fill <botname>` - is not a real session, so
    //     its wait is invisible to the loop above; the target also covers the
    //     instant the finder has re-added a failed proposal's members);
    //   * `Bot.Dungeon.DungeonId`, the dungeon the `QueueWithoutPlayer` half queues
    //     for on its own.
    lfg::LfgDungeonSet live;
    for (SessionMap::const_iterator it = sWorld->GetAllSessions().begin(); it != sWorld->GetAllSessions().end(); ++it)
    {
        WorldSession* session = it->second;
        if (!session || sBotMgr->IsSocketlessBotSession(session))
            continue;

        Player* human = session->GetPlayer();
        if (!human || !human->IsInWorld() || sLFGMgr->GetState(human->GetGUID()) == lfg::LFG_STATE_NONE)
            continue;

        lfg::LfgDungeonSet const& queued = sLFGMgr->GetQueuedDungeons(human->GetGUID());
        live.insert(queued.begin(), queued.end());
    }

    for (std::pair<ObjectGuid const, HumanFill> const& fill : _fills)
    {
        if (fill.second.TargetDungeonId)
            live.insert(fill.second.TargetDungeonId);

        lfg::LfgDungeonSet const& queued = sLFGMgr->GetQueuedDungeons(fill.first);
        live.insert(queued.begin(), queued.end());
    }

    // The raiding queue's wings are self-queue entries as well.
    std::vector<uint32> configuredIds = ConfiguredDungeonIds();
    for (uint32 raidId : RaidQueueDungeonIds())
        if (std::ranges::find(configuredIds, raidId) == configuredIds.end())
            configuredIds.push_back(raidId);
    live.insert(configuredIds.begin(), configuredIds.end());

    for (std::map<ObjectGuid, Assignment>::iterator it = _assignment.begin(); it != _assignment.end();)
    {
        ObjectGuid const guid = it->first;
        Assignment& assignment = it->second;
        Player* bot = ObjectAccessor::FindConnectedPlayer(guid);

        // An offline bot belongs to `PruneStaleAssignments`, and a bot past the
        // resting queue state is not a leftover: it is mid-handshake (the finder,
        // and with it the fill, still owns it) or it is in the group/dungeon the
        // wait resolved into. A bot in a group is never touched, whichever half
        // queued it.
        if (!bot || !bot->IsInWorld() || bot->GetGroup()
            || sLFGMgr->GetState(guid) != lfg::LFG_STATE_QUEUED)
        {
            ++it;
            continue;
        }

        lfg::LfgDungeonSet const& queued = sLFGMgr->GetQueuedDungeons(guid);

        // Two entries need no intersection test against `live`: a bot that is
        // itself the wait this manager is filling (a stand-in holds the wait the
        // fill exists for), and the `QueueWithoutPlayer` party, which owns its own
        // entry and is released only once the dungeon it is configured for is gone
        // (`DungeonId` 0 - `QueueParty` then queues nothing - or moved off it).
        bool keep;
        if (_fills.find(guid) != _fills.end())
            keep = true;
        else if (assignment.SelfQueue)
            {
            keep = false;
            for (uint32 id : configuredIds)
                if (queued.find(id) != queued.end())
                    keep = true;
        }
        else
        {
            keep = false;
            for (uint32 dungeonId : queued)
                if (live.find(dungeonId) != live.end())
                {
                    keep = true;
                    break;
                }
        }

        if (keep)
        {
            // Named once per bot per dungeon, not once per sweep: `QueueParty`
            // rewrites the assignment (and so any flag on it) on every attempt.
            std::map<ObjectGuid, uint32>::iterator logged = _waitKeptLogged.find(guid);
            if (logged == _waitKeptLogged.end() || logged->second != assignment.DungeonId)
            {
                _waitKeptLogged[guid] = assignment.DungeonId;
                GroupRow("finder", "queue", bot, assignment.DungeonId).Str("result", "kept").Str("why", "entry_in_live_wait").Emit();
            }
            ++it;
            continue;
        }

        // Its entry matches no wait anybody holds. Say which dungeon once and take
        // it out of the finder: it could only ever be matched into a run nobody
        // queued for, and its assignment would keep counting it as covering a
        // wait's roles. The era restore reads the assignment, so it runs before the
        // erase.
        std::string entries;
        for (uint32 dungeonId : queued)
        {
            if (!entries.empty())
                entries.append(", ");
            entries.append(Trinity::StringFormat("{}", dungeonId));
        }
        if (entries.empty())
            entries = Trinity::StringFormat("{}", assignment.DungeonId);

        RestoreAfterLfg(bot, guid, "its queue entry intersects no live wait");
        sLFGMgr->LeaveLfg(guid);
        GroupRow("finder", "queue", bot, assignment.DungeonId).Str("result", "left").Str("why", "entry_in_no_live_wait")
            .Str("entries", entries).Emit();
        _waitKeptLogged.erase(guid);
        _assignment.erase(it++);
    }

    // A bot that left `_assignment` some other way (a logout, `PruneStaleAssignments`)
    // leaves no keep marker behind, so a later, genuine keep of the same guid and
    // dungeon is named again instead of being silently suppressed.
    for (std::map<ObjectGuid, uint32>::iterator it = _waitKeptLogged.begin(); it != _waitKeptLogged.end();)
    {
        if (_assignment.find(it->first) == _assignment.end())
            it = _waitKeptLogged.erase(it);
        else
            ++it;
    }
}
/// One bot a wait's fill is creating.
///
/// The struct exists because a creation is not one step and the world tick may not
/// wait for its two commits (`BotMgr::BeginBotCreation` queues a character row whose
/// commit `EnsureCharacter` blocks on): the request is advanced one phase per human
/// sweep, and every phase is cheap. Where it is: the name and the account, the queued
/// character and its pending commits, then the login, the level, the role's
/// specialization and its gear set, and finally the seat in the fill.
struct BotLfgGeneration
{
    /// What it is for: the wait, its target dungeon, and the slot/class/level the plan
    /// resolved for it.
    ObjectGuid HumanGuid;
    std::string HumanName;
    uint32 DungeonId = 0;
    uint8 Role = 0;
    uint8 Class = 0;
    uint8 Race = 0;
    uint8 Gender = 0;
    uint8 Level = 0;
    /// The offline pool member this request reuses instead of creating one; empty for a creation. When set, the Start phase wakes it through
    /// the pool and the request never touches character creation: the slot is filled
    /// by a character that already exists, with its own level and gear left alone.
    ObjectGuid ExistingGuid;
    /// The bot's name, for the logs (`Creation.Name` for a creation, the pool
    /// member's name for a reuse).
    std::string Name;

    enum class Phase
    {
        Start,      ///< name the bot, ensure its game account, queue the character row
        Commit,     ///< poll the two commits, then register the roster row and log in
        Online,     ///< level, era, role specialization and role gear set
        Seat        ///< wait for the fill to seat it (the ordinary candidate path)
    };

    Phase Step = Phase::Start;
    BotCharacterCreation Creation;
    /// True once the bot is online, leveled, specced and geared: what the seat phase
    /// waits for the fill to pick up.
    bool Grown = false;
    /// When the seat phase started, so a seat that never comes does not hold the
    /// request (and the slot it covers) forever.
    uint32 SeatSinceMs = 0;
};

namespace
{
    /// A `Group.finder.fill` row about one wait-fill request (a reused pool bot or a created one), with the
    /// instance block of the wait's dungeon. The caller adds `result` (and `error`) and emits.
    BotEvent FillRow(BotLfgGeneration const& r, char const* result)
    {
        ObjectGuid const guid = !r.ExistingGuid.IsEmpty() ? r.ExistingGuid : r.Creation.Guid;
        BotEvent ev("Group", "finder", "fill");
        if (Player* bot = guid.IsEmpty() ? nullptr : ObjectAccessor::FindConnectedPlayer(guid))
            ev.Bot(bot);
        else if (!guid.IsEmpty())
            ev.Guid(guid);
        ev.By("framework");
        GroupInstanceBlock(ev, r.DungeonId, ObjectGuid::Empty, 0);
        ev.Str("wait_of", r.HumanGuid.ToString()).Str("wait_of_name", r.HumanName).Str("role", lfg::GetRolesString(r.Role))
            .UInt("class", r.Class).UInt("level", r.Level).Str("name", r.Name).Bool("reused", !r.ExistingGuid.IsEmpty())
            .Str("result", result);
        return ev;
    }

    /// The character a request is about: the one it is creating, or the offline pool
    /// member it reuses.
    ObjectGuid GenerationBotGuid(BotLfgGeneration const& request)
    {
        return request.ExistingGuid.IsEmpty() ? request.Creation.Guid : request.ExistingGuid;
    }
}

BotLfgFillPlan BotLfgMgr::PlanFill(Player* human) const
{
    BotLfgFillPlan plan;
    ObjectGuid const guid = human->GetGUID();
    plan.HumanGuid = guid;
    plan.HumanName = human->GetName();
    plan.HumanIsBot = sBotMgr->IsDrivenBot(guid);
    plan.HumanState = uint8(sLFGMgr->GetState(guid));
    plan.HumanRoles = sLFGMgr->GetRoles(guid);

    // What the player itself picked (a random category stays a category here),
    // and - from the queue's own bookkeeping - what that entry *resolved* to: the
    // concrete dungeons of the category, each already filtered against the
    // player's own locks. The second is what a filler has to join for; the first
    // is never joinable a second time.
    lfg::LfgDungeonSet const selected = sLFGMgr->GetSelectedDungeons(guid);
    if (!selected.empty())
        plan.SelectedDungeonId = *selected.begin();
    plan.SelectedIsRandom = sLFGMgr->GetSelectedRandomDungeon(guid) != 0;
    plan.ResolvedDungeons = sLFGMgr->GetQueuedDungeons(guid);

    if (plan.HumanState != uint8(lfg::LFG_STATE_QUEUED))
    {
        plan.Reason = "not waiting in the finder";
        return plan;
    }

    if (plan.ResolvedDungeons.empty())
    {
        plan.Reason = "the wait holds no concrete dungeon: its queue entry is gone, or a random category expanded to nothing";
        return plan;
    }

    uint32 const configuredDungeonId = FirstConfiguredDungeonId();
    uint32 const now = getMSTime();

    // The pool every gate *except* the dungeon-lock one decides: a candidate has
    // to be able to join at all (alive, out of a battleground, no deserter aura
    // or random-dungeon cooldown, not in a group - a group join would take the
    // whole group in - and not already using the finder, so nothing is ever
    // re-queued). The lock map is read here too: it is the finder's own answer to
    // "may this bot queue that dungeon", era and level band included, and the only
    // gate that depends on the dungeon the plan has not picked yet.
    struct Candidate
    {
        Player* Bot;
        uint8 AllowedRoles;
        /// The finder's lock for each dungeon asked so far (empty = open), evaluated on first ask: the dungeons a
        /// wait resolves to are few, the finder's whole lock map is every dungeon.
        mutable std::map<uint32, Optional<lfg::LfgLockInfoData>> Locks;
    };
    std::vector<Candidate> pool;
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid);
        if (!bot || !bot->IsInWorld())
            continue;

        auto pass = [&plan, bot](std::string const& why)
        {
            plan.Passed.push_back(Trinity::StringFormat("{}: {}", bot->GetName(), why));
        };

        if (bot->GetGUID() == guid)
        {
            pass("is the waiting player itself");
            continue;
        }

        if (!bot->IsAlive())
        {
            pass("dead");
            continue;
        }

        if (bot->InBattleground() || bot->InArena() || bot->InBattlegroundQueue())
        {
            pass("in a battleground or its queue");
            continue;
        }

        // The finder's queues are **per team** (`LFGMgr::GetQueueId` is
        // `LFGMgr::GetTeam`, and `FindGroups` only ever combines entries inside one
        // of them), so a bot of the other faction can never be matched with this
        // wait's entry: seating it would read as a filled slot while its queue entry
        // sits in a second queue no group can resolve (a Horde orc shaman for an Alliance
        // wait lands in the Horde queue and never matches the dps in the Alliance one). A generated bot is therefore created on the waiting
        // player's team (`PlanGeneration`), and a *seated* one has to be on it too.
        if (bot->GetTeamId() != human->GetTeamId())
        {
            pass(Trinity::StringFormat("its faction ({}) is not the waiting player's; the finder queues the two teams separately",
                bot->GetTeamId() == TEAM_ALLIANCE ? "Alliance" : "Horde"));
            continue;
        }

        if (bot->HasAura(lfg::LFG_SPELL_DUNGEON_DESERTER) || bot->HasAura(lfg::LFG_SPELL_DUNGEON_COOLDOWN))
        {
            pass("deserter aura or the random-dungeon cooldown");
            continue;
        }

        if (bot->GetGroup())
        {
            pass("in a group (its join would queue the whole group)");
            continue;
        }

        std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(info.Guid);
        if (assigned != _assignment.end() && assigned->second.SelfQueue)
        {
            pass("a member of the Bot.Dungeon.QueueWithoutPlayer party");
            continue;
        }

        std::map<ObjectGuid, uint32>::const_iterator refused = _refusedUntilMs.find(info.Guid);
        if (refused != _refusedUntilMs.end() && now < refused->second)
        {
            pass(Trinity::StringFormat("the finder refused its last join ({} ms of the retry backoff left)", refused->second - now));
            continue;
        }

        lfg::LfgState const state = sLFGMgr->GetState(info.Guid);
        if (state != lfg::LFG_STATE_NONE)
        {
            pass(Trinity::StringFormat("already using the finder (state {})", LfgStateNameText(uint8(state))));
            continue;
        }

        pool.push_back({ bot, AllowedLfgRoles(bot) });
    }

    // Whether one candidate can queue one dungeon, and - when it can, but only
    // after a timeline move - the record the fill has to put it into first.
    //
    // The finder's lock map is the authority on "can this bot queue this dungeon";
    // what the era match adds is that of the three causes behind
    // `LFG_LOCKSTATUS_HAS_RESTRICTION`, one is a function of the bot's own timeline
    // and the dungeon's expansion, and that one the manager is allowed to fix. Every
    // other status (a level band, gear, an instance lock, a required quest) is not
    // the era's, so no move is attempted for it - and because the finder returns the
    // *first* gate it hits, a status other than `HAS_RESTRICTION` is not proof that
    // the era is fine either: it is proof that the era is not the only thing in the
    // way, which is the same "do not move it" answer.
    struct EraFit
    {
        bool CanQueue = false;
        uint32 MoveToRecordId = 0;
        /// Why not, in words a plan line can carry (empty when it can queue).
        std::string Why;
    };

    auto eraFit = [this](Candidate const& candidate, uint32 dungeonId) -> EraFit
    {
        EraFit fit;
        std::map<uint32, Optional<lfg::LfgLockInfoData>>::iterator cached = candidate.Locks.find(dungeonId);
        if (cached == candidate.Locks.end())
            cached = candidate.Locks.emplace(dungeonId, sLFGMgr->GetDungeonLock(candidate.Bot->GetGUID(), dungeonId)).first;

        Optional<lfg::LfgLockInfoData> const& locked = cached->second;
        if (!locked)
        {
            fit.CanQueue = true;
            return fit;
        }

        Optional<uint8> const dungeonExpansion = sLFGMgr->GetLFGDungeonExpansion(dungeonId);
        uint32 const expansion = dungeonExpansion ? uint32(*dungeonExpansion) : 0;
        if (locked->lockStatus == lfg::LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE)
        {
            fit.Why = Trinity::StringFormat("locked for dungeon {} (its average item level {:.1f} is below the required item level {})",
                dungeonId, locked->currentItemLevel, uint32(locked->requiredItemLevel));
            return fit;
        }

        if (locked->lockStatus != lfg::LFG_LOCKSTATUS_HAS_RESTRICTION)
        {
            fit.Why = Trinity::StringFormat("locked for dungeon {} ({})", dungeonId,
                LfgLockDetailReason(candidate.Bot, expansion, locked->lockStatus));
            return fit;
        }

        std::string why;
        uint32 const record = EraRecordToQueue(candidate.Bot, dungeonId, why);
        if (!record)
        {
            fit.Why = Trinity::StringFormat("locked for dungeon {} ({}: {})", dungeonId,
                LfgLockDetailReason(candidate.Bot, expansion, locked->lockStatus), why);
            return fit;
        }

        fit.CanQueue = true;
        fit.MoveToRecordId = record;
        return fit;
    };

    // The dungeon to fill for. `Bot.Dungeon.DungeonId` overrides the wait (and has
    // to be one of the dungeons that wait resolved to, or the two queue entries
    // could never be matched). With 0 - "follow the human's queue" - the resolved
    // dungeon the most candidates can queue for wins, ties going to the lowest id,
    // so a pool that is era- or level-locked out of most of a random category
    // still fills the part of it it can. "Can queue for" includes the era match: a
    // candidate the *era gate alone* holds back counts as a fit here, because the
    // match moves it into the dungeon's era before its join - counting it as locked
    // would leave a wait whose dungeons are all out of the pool's home era with no
    // fill at all, which is the defect this half fixes.
    uint32 target = 0;
    if (configuredDungeonId)
    {
        target = configuredDungeonId;
        plan.TargetFromConfig = true;
        if (!sLFGMgr->GetLFGDungeonEntry(target))
        {
            plan.TargetDungeonId = target;
            plan.Reason = Trinity::StringFormat("Bot.Dungeon.DungeonId = {} is not a dungeon of this client's finder", target);
            return plan;
        }

        if (plan.ResolvedDungeons.find(configuredDungeonId) == plan.ResolvedDungeons.end())
        {
            plan.TargetDungeonId = target;
            plan.Reason = Trinity::StringFormat("Bot.Dungeon.DungeonId = {} is not one of the {} dungeons this wait resolved "
                "to, so the bots' queue entries could never be matched with it", configuredDungeonId, uint32(plan.ResolvedDungeons.size()));
            return plan;
        }
    }
    else
    {
        // A fill already running for this wait keeps its dungeon while that dungeon
        // is still one the wait resolved to: a human re-queueing must not make the
        // manager drop the bots it already seated and seat different ones.
        if (std::map<ObjectGuid, HumanFill>::const_iterator running = _fills.find(guid);
            running != _fills.end() && running->second.TargetDungeonId
            && plan.ResolvedDungeons.find(running->second.TargetDungeonId) != plan.ResolvedDungeons.end())
            target = running->second.TargetDungeonId;

        if (!target)
        {
            uint32 bestCount = 0;
            for (uint32 dungeonId : plan.ResolvedDungeons)
            {
                uint32 const entry = sLFGMgr->GetLFGDungeonEntry(dungeonId);
                if (!entry)
                    continue;

                uint32 clear = 0;
                for (Candidate const& candidate : pool)
                    if (eraFit(candidate, dungeonId).CanQueue)
                        ++clear;

                if (clear > bestCount)
                {
                    bestCount = clear;
                    target = dungeonId;
                }
            }
        }

        // No online candidate can queue any of the set (every bot is level- or era-locked,
        // or none is online): the wait still has a dungeon - the lowest resolved one the
        // finder knows - so the eligible loop below records each bot's lock and the
        // generation plan wakes or creates bots for the roles at the human's level.
        if (!target)
            for (uint32 dungeonId : plan.ResolvedDungeons)
                if (sLFGMgr->GetLFGDungeonEntry(dungeonId))
                {
                    target = dungeonId;
                    break;
                }

        if (!target)
        {
            plan.Reason = Trinity::StringFormat("no bot can queue any of the {} dungeons this wait resolved to "
                "({} online candidate(s), every one of them locked out of the whole set - not even by moving it into "
                "the dungeon's own era)", uint32(plan.ResolvedDungeons.size()), uint32(pool.size()));
            // Say why per bot, for the first dungeon of the set: that is the one
            // an operator would try by hand. This is also where the era match's own
            // refusal shows (an explicit timeline it will not move, a client with no
            // record for that expansion).
            uint32 const firstId = *plan.ResolvedDungeons.begin();
            if (sLFGMgr->GetLFGDungeonEntry(firstId))
                for (Candidate const& candidate : pool)
                {
                    EraFit const fit = eraFit(candidate, firstId);
                    if (fit.CanQueue)
                        continue;
                    plan.Passed.push_back(Trinity::StringFormat("{}: {}", candidate.Bot->GetName(), fit.Why));
                }

            return plan;
        }
    }

    plan.TargetDungeonId = target;
    if (Optional<uint8> const targetExpansion = sLFGMgr->GetLFGDungeonExpansion(target))
        plan.TargetExpansion = *targetExpansion;

    // What the wait already covers: every player the finder holds in this queue
    // entry (the waiting player, and for a group join their party) plus the bots a
    // previous sweep queued for this same dungeon. The remainder is what this fill
    // is for - `1 tank + 1 healer + 3 damage` minus the coverage.
    lfg::LfgRolesMap const entryRoles = sLFGMgr->GetQueuedRoles(guid);
    uint32 tanks = 0, healers = 0, damage = 0;
    CountDeclaredRoles(entryRoles, tanks, healers, damage);

    for (std::pair<ObjectGuid const, Assignment> const& entry : _assignment)
    {
        // Only the bots a previous sweep of *this* wait queued count as coverage:
        // the QueueWithoutPlayer party is its own queue entry and is not filling
        // anyone's wait (the bot table of `.bots dungeon status` shows it).
        if (entry.second.SelfQueue || entry.second.DungeonId != target
            || sLFGMgr->GetState(entry.first) == lfg::LFG_STATE_NONE)
            continue;

        CountDeclaredRole(entry.second.Role, tanks, healers, damage);
        if (Player* bot = ObjectAccessor::FindConnectedPlayer(entry.first))
            plan.Queued.push_back({ entry.first, bot->GetName(), entry.second.Role });
        else
            plan.Queued.push_back({ entry.first, entry.first.ToString(), entry.second.Role });
    }

    PartyComposition const composition = CompositionOf(target);
    plan.NeededTanks = tanks < composition.Tanks ? composition.Tanks - tanks : 0;
    plan.NeededHealers = healers < composition.Healers ? composition.Healers - healers : 0;
    plan.NeededDamage = damage < composition.Damage ? composition.Damage - damage : 0;

    // Fill the deficits from the eligible pool, most-constrained-first: a class
    // that can only carry one of the missing roles takes that slot before a hybrid
    // that could carry another, so a paladin is not spent on the tank slot while
    // the healer one stays empty. Ties keep the pool order (guid order).
    std::vector<Player*> eligible;
    // The timeline each eligible bot has to be moved into before its join (absent =
    // it can queue the target as it is). This is plan output *and* the fill's
    // instruction: `ApplyFill` reads it, applies it and re-reads the lock map.
    std::map<ObjectGuid, uint32> eraMoves;
    for (Candidate const& candidate : pool)
    {
        EraFit const fit = eraFit(candidate, target);
        if (!fit.CanQueue)
        {
            plan.Passed.push_back(Trinity::StringFormat("{}: {}", candidate.Bot->GetName(), fit.Why));
            continue;
        }

        // ... and level-appropriate for *this* party: the dungeon's own band (the
        // finder's join gate) plus the bound above the waiting human.
        std::string levelWhy;
        if (!CandidateLevelFits(candidate.Bot, human, target, levelWhy))
        {
            plan.Passed.push_back(Trinity::StringFormat("{}: {}", candidate.Bot->GetName(), levelWhy));
            continue;
        }

        if (fit.MoveToRecordId)
            eraMoves[candidate.Bot->GetGUID()] = fit.MoveToRecordId;

        eligible.push_back(candidate.Bot);
    }

    uint32 wantTanks = plan.NeededTanks, wantHealers = plan.NeededHealers, wantDamage = plan.NeededDamage;
    std::vector<ObjectGuid> taken;

    // The classes the group this fill completes already has: the
    // waiting player's own and every bot a previous sweep seated in it. It is the
    // baseline the tie-breaker below prefers to avoid, and the same set the generator
    // is picked against (`PlanGeneration` adds it to the pool's census), so the two
    // halves aim at the same group.
    std::set<uint8> groupClasses;
    groupClasses.insert(human->GetClass());
    for (BotLfgFillPlan::Member const& member : plan.Queued)
    {
        if (Player const* memberPlayer = ObjectAccessor::FindConnectedPlayer(member.Guid))
            groupClasses.insert(memberPlayer->GetClass());
        else if (CharacterCacheEntry const* cached = sCharacterCache->GetCharacterCacheByGuid(member.Guid))
            groupClasses.insert(cached->Class);
    }

    auto assign = [&eligible, &taken, &plan, &eraMoves, &groupClasses](uint8 role, uint32& want)
    {
        while (want)
        {
            Player* best = nullptr;
            uint8 bestBits = 0xFF;
            bool bestDuplicate = true;
            for (Player* bot : eligible)
            {
                if (std::find(taken.begin(), taken.end(), bot->GetGUID()) != taken.end())
                    continue;

                uint8 const allowed = AllowedLfgRoles(bot);
                if (!(allowed & role))
                    continue;

                uint8 bits = 0;
                for (uint8 bit : { uint8(lfg::PLAYER_ROLE_TANK), uint8(lfg::PLAYER_ROLE_HEALER), uint8(lfg::PLAYER_ROLE_DAMAGE) })
                    if (allowed & bit)
                        ++bits;

                bool const duplicate = groupClasses.find(bot->GetClass()) != groupClasses.end();

                // Most-constrained-first stays the primary rule, and the class
                // distinctness is the *tie-breaker* under it: a candidate
                // of a class the group does not have yet wins between two candidates
                // that are equally constrained. It deliberately does not outrank the
                // constrainedness rule - spending the one hybrid of the pool on a slot
                // a monorole class could fill is what strands the role only the hybrid
                // can declare - and it does not outrank level or era fit either:
                // those are not preferences here but the `eligible` filter both
                // candidates come from, so no distinct class is ever bought with a
                // candidate that does not fit.
                if (bits < bestBits || (bits == bestBits && bestDuplicate && !duplicate))
                {
                    bestBits = bits;
                    bestDuplicate = duplicate;
                    best = bot;
                }
            }

            if (!best)
                return;

            taken.push_back(best->GetGUID());
            groupClasses.insert(best->GetClass());
            std::map<ObjectGuid, uint32>::const_iterator move = eraMoves.find(best->GetGUID());
            plan.Chosen.push_back({ best->GetGUID(), best->GetName(), role,
                move == eraMoves.end() ? 0 : move->second });
            --want;
        }
    };

    assign(lfg::PLAYER_ROLE_TANK, wantTanks);
    assign(lfg::PLAYER_ROLE_HEALER, wantHealers);
    assign(lfg::PLAYER_ROLE_DAMAGE, wantDamage);

    // The spec match, the rule every picker shares: the seats the
    // most-constrained-first pass filled stay filled, and a bot whose current spec
    // fills one of them takes it from a bot the respec would have moved
    // (`PreferSpecSeats`). The list is in this picker's preference order - the
    // chosen bots as chosen, then the rest of the eligible pool by the same
    // constrainedness and class-distinctness keys `assign` ranks with (guid order on a tie) - so a
    // replacement among equally matched bots goes the way `assign` would have gone.
    {
        auto roleBits = [](uint8 allowed)
        {
            uint8 bits = 0;
            for (uint8 bit : { uint8(lfg::PLAYER_ROLE_TANK), uint8(lfg::PLAYER_ROLE_HEALER), uint8(lfg::PLAYER_ROLE_DAMAGE) })
                if (allowed & bit)
                    ++bits;
            return bits;
        };

        std::vector<Player*> order;
        std::vector<SpecSeat> seats;
        for (BotLfgFillPlan::Member const& chosen : plan.Chosen)
            for (Player* bot : eligible)
                if (bot->GetGUID() == chosen.Guid)
                {
                    order.push_back(bot);
                    seats.push_back({ uint8(AllowedLfgRoles(bot) & ~lfg::PLAYER_ROLE_LEADER), SpecLfgRole(bot), chosen.Role });
                }

        std::vector<Player*> rest;
        for (Player* bot : eligible)
            if (std::find(taken.begin(), taken.end(), bot->GetGUID()) == taken.end())
                rest.push_back(bot);
        std::stable_sort(rest.begin(), rest.end(), [&roleBits, &groupClasses](Player const* a, Player const* b)
        {
            uint8 const bitsA = roleBits(AllowedLfgRoles(a));
            uint8 const bitsB = roleBits(AllowedLfgRoles(b));
            if (bitsA != bitsB)
                return bitsA < bitsB;

            // Class distinctness, the `assign` tie-breaker under constrainedness.
            bool const duplicateA = groupClasses.find(a->GetClass()) != groupClasses.end();
            bool const duplicateB = groupClasses.find(b->GetClass()) != groupClasses.end();
            return !duplicateA && duplicateB;
        });
        for (Player* bot : rest)
        {
            order.push_back(bot);
            seats.push_back({ uint8(AllowedLfgRoles(bot) & ~lfg::PLAYER_ROLE_LEADER), SpecLfgRole(bot), lfg::PLAYER_ROLE_NONE });
        }

        if (PreferSpecSeats(seats))
        {
            std::vector<BotLfgFillPlan::Member> rechosen;
            taken.clear();
            for (uint8 role : { uint8(lfg::PLAYER_ROLE_TANK), uint8(lfg::PLAYER_ROLE_HEALER), uint8(lfg::PLAYER_ROLE_DAMAGE) })
                for (std::size_t i = 0; i < seats.size(); ++i)
                    if (seats[i].Seat == role)
                    {
                        Player* bot = order[i];
                        std::map<ObjectGuid, uint32>::const_iterator move = eraMoves.find(bot->GetGUID());
                        rechosen.push_back({ bot->GetGUID(), bot->GetName(), role, move == eraMoves.end() ? 0 : move->second });
                        taken.push_back(bot->GetGUID());
                    }

            plan.Chosen = std::move(rechosen);
        }
    }

    if (wantTanks || wantHealers || wantDamage)
    {
        for (Player* bot : eligible)
            if (std::find(taken.begin(), taken.end(), bot->GetGUID()) == taken.end())
                plan.Passed.push_back(Trinity::StringFormat("{}: its class can declare {} and the wait still needs {}",
                    bot->GetName(), lfg::GetRolesString(AllowedLfgRoles(bot) & uint8(~lfg::PLAYER_ROLE_LEADER)),
                    MissingRolesText(wantTanks, wantHealers, wantDamage)));

        // The slots no candidate could cover are *created* instead of reported
        //. This computes what - the class from the pool's census,
        // the level of the waiting human - and states it in the plan; `FillPlayer`
        // queues the actual work, which happens over ticks.
        PlanGeneration(plan, human, wantTanks, wantHealers, wantDamage);

        std::string const missing = MissingRolesText(wantTanks, wantHealers, wantDamage);
        uint32 const reused = uint32(plan.ToWake.size());
        uint32 const minted = uint32(plan.ToGenerate.size());
        if (reused || minted)
            plan.Reason = Trinity::StringFormat("queued {} of {} missing slot(s): still {} short, and the {} slot(s) no candidate can "
                "cover are being filled by {} offline pool bot(s) and {} new bot(s) (see the to-reuse and to-generate lines)",
                uint32(plan.Chosen.size()), uint32(plan.NeededTanks + plan.NeededHealers + plan.NeededDamage), missing,
                reused + minted, reused, minted);
        else
            plan.Reason = Trinity::StringFormat("queued {} of {} missing slot(s): still {} short (see the per-bot lines){}",
                uint32(plan.Chosen.size()), uint32(plan.NeededTanks + plan.NeededHealers + plan.NeededDamage), missing,
                plan.GenerateBlocked.empty() ? std::string()
                    : std::string("; nothing is created for them (see the generation blocked line)"));
    }

    return plan;
}

uint8 BotLfgMgr::GenerationClassFor(uint8 role, std::map<uint8, uint32> const& census, TeamId team)
{
    if (!role)
        return 0;

    uint8 best = 0;
    uint32 bestCount = 0;

    // The client's own class list, so a class this build does not ship cannot be
    // picked: `sChrClassesStore` is the table the create screen reads.
    for (ChrClassesEntry const* classEntry : sChrClassesStore)
    {
        uint8 const charClass = uint8(classEntry->ID);

        // Can the class declare the role at all? The same `ChrSpecialization` rows
        // `AllowedLfgRoles`/the finder's `FilterClassRoles` read, so a class picked
        // here is one the core's own join would accept for that role.
        if (!(ClassLfgRoles(charClass) & role))
            continue;

        // ...and would the bot end up *able* to do it? A class whose spec for the
        // role has no compiled rotation would be created, specced nowhere, geared
        // nowhere and left with an auto-attack: `GetRoleSpec` is derived from the
        // same spec table, so this only ever excludes a data gap.
        if (!sBotRotationMgr->GetRoleSpec(charClass, role))
            continue;

        // ...on the waiting player's faction, because the finder's queues are per
        // team and a bot of the other one can never be matched with the wait it was
        // created for (see `GenerationRaceFor`). A class with no race of that team
        // is no answer at all.
        if (!GenerationRaceFor(charClass, team))
            continue;

        uint32 const count = CensusCount(census, charClass);
        if (!best || count < bestCount)
        {
            best = charClass;
            bestCount = count;
        }
    }

    return best;
}

/// Can an offline pool member be seated for \a dungeonId given the timeline it logs in with?
/// Predicted record: its saved one, else the policy's at level 10..80. Same rule as `EraRecordToQueue`.
static bool EraReachable(BotPoolIdleMember const& member, uint32 dungeonId, bool policyRecordExists)
{
    Optional<uint8> const expansion = sLFGMgr->GetLFGDungeonExpansion(dungeonId);
    if (!expansion)
        return true;

    uint32 const policy = uint32(sBotMgr->GetChromieTimePolicyExpansion());
    uint32 record = member.ChromieTimeExpansionId;
    if (!record && policy && member.Level >= Player::ChromieTimeMinLevel && member.Level < Player::ChromieTimeDeactivationLevel)
        record = policy;
    if (!record)
        return true;

    UIChromieTimeExpansionInfoEntry const* info = sUIChromieTimeExpansionInfoStore.LookupEntry(record);
    uint32 const mask = info ? uint32(info->ExpansionMask) : 0;
    if (!mask || (mask & (1u << *expansion)))
        return true;

    return record == policy && policyRecordExists;
}

bool BotLfgMgr::ReuseCandidateFor(uint8 role, std::vector<BotPoolIdleMember> const& idle,
    std::map<uint8, uint32> const& census, TeamId team, Player const* human, uint32 dungeonId,
    std::set<ObjectGuid> const& tried, uint32 now, BotLfgFillPlan::Woken& out, std::string& why) const
{
    if (!role || idle.empty())
    {
        why = "the pool holds no offline member at all";
        return false;
    }

    bool matchedClassLevel = false;
    bool eraSkipped = false;
    bool gearSkipped = false;
    std::string lastGearWhy;
    uint32 bestCount = 0;
    bool bestSpecMatch = false;
    for (BotPoolIdleMember const& member : idle)
    {
        // A member this wait already drafted - and the fill did not seat - is not
        // drafted again: the next sweep drafts the next match instead.
        if (tried.find(member.Guid) != tried.end())
            continue;

        // A member the finder refused recently is left alone until the backoff ends.
        std::map<ObjectGuid, uint32>::const_iterator refused = _refusedUntilMs.find(member.Guid);
        if (refused != _refusedUntilMs.end() && now < refused->second)
            continue;

        // The same three gates `GenerationClassFor` applies to a class it would
        // create, read off an existing character instead of off the client's list.
        if (!(ClassLfgRoles(member.Class) & role))
            continue;

        if (!sBotRotationMgr->GetRoleSpec(member.Class, role))
            continue;

        if (Player::TeamIdForRace(member.Race) != team)
            continue;

        std::string levelWhy;
        if (!LevelFitsDungeonAndHuman(member.Level, human->m_playerData->CtrOptions->ConditionalFlags,
            human->GetLevel(), dungeonId, levelWhy))
            continue;

        std::string gearWhy;
        if (!SeasonAndGearFit(human->GetMap(), member.Level, human->m_playerData->CtrOptions->ConditionalFlags, member.AverageItemLevel, dungeonId, gearWhy))
        {
            gearSkipped = true;
            if (lastGearWhy.empty())
                lastGearWhy = Trinity::StringFormat("{}: {}", member.Name, gearWhy);
            continue;
        }

        // The era gate. The member logs in with its saved timeline, or the policy's, and a
        // timeline that does not cover the dungeon's expansion locks it out of the finder; a member the
        // era could not move (`EraRecordToQueue`) is never woken.
        if (!EraReachable(member, dungeonId, RecordCoveringExpansion(sLFGMgr->GetLFGDungeonExpansion(dungeonId).value_or(0)) != 0))
        {
            eraSkipped = true;
            continue;
        }

        matchedClassLevel = true;

        // The spec match first (the rule every picker shares): a
        // member whose saved spec already fills the role is drafted before one the
        // respec would move. One member covers one slot either way, so the match
        // never costs a seat; the census and class order stay the tie-breaker.
        bool const specMatch = SpecLfgRole(member.Class, member.Level, member.PrimarySpecialization) == role;
        uint32 const count = CensusCount(census, member.Class);
        if (out.Guid.IsEmpty() || (specMatch && !bestSpecMatch)
            || (specMatch == bestSpecMatch && (count < bestCount || (count == bestCount && member.Class < out.Class))))
        {
            bestSpecMatch = specMatch;
            out.Guid = member.Guid;
            out.Name = member.Name;
            out.Class = member.Class;
            out.Race = member.Race;
            out.Level = member.Level;
            bestCount = count;
        }
    }

    if (out.Guid.IsEmpty())
    {
        if (gearSkipped && !matchedClassLevel)
            why = Trinity::StringFormat("every offline pool member that fits the class, faction and level is held out by the dungeon's "
                "season condition or item level (first: {})", lastGearWhy);
        else if (eraSkipped && !matchedClassLevel)
            why = "every offline pool member that fits the class, faction and level is held out by the Chromie Time era gate (its timeline does not cover the dungeon's expansion and cannot be moved)";
        else
        {
            why = matchedClassLevel
                ? "every offline pool member the fill could use has already been tried for this wait"
                : "no offline pool member can fill it (class and rotation, faction, level, or Chromie Time era gate)";
        }
        return false;
    }

    out.Role = role;
    return true;
}

void BotLfgMgr::PlanGeneration(BotLfgFillPlan& plan, Player const* human, uint32 wantTanks, uint32 wantHealers, uint32 wantDamage) const
{
    // `Bot.AutoLogin.Max` is the pool's cap, and the pool's own reconcile enforces
    // it: the desired online set is the first `min(Max, enabled)` enabled bots in
    // roster (guid) order, and everything online beyond it is logged out. A bot
    // created now has the highest guid of the roster, so it is always one of those.
    //
    // It no longer *blocks* a wait. `Max` exists to bound idle pool growth, and a bot
    // created for a waiting player is not idle: it is held online for the wait
    // (`BotPoolMgr::SetBotHeld`, maintained by `SyncPoolHolds`) from the moment it is
    // created until the wait releases its seat, and released to the cap afterwards, so
    // the steady state is still `Max`. Blocking on the cap would deadlock a real
    // player queued as the one role the online pool lacks: the wait is understood, the seat
    // is known, and the cap refuses to create it. All that is left of the cap here is the honest note
    // (`GeneratingAboveCap`) the command prints.
    BotPoolStatus const pool = sBotPoolMgr->GetStatus();
    uint32 const creating = PendingGenerationCount();
    plan.GeneratingAboveCap = pool.Max && pool.Enabled + creating >= pool.Max;

    // The pool's class census (`character_bot_roster` × `characters.class`), grown
    // by the classes the wait's *group* already holds: a bot is generated to even the
    // classes out, and the group the wait resolved into is the thing the
    // diversity is visible in. Every bot this call decides to create grows it too, so
    // a wait several slots short gets several different classes.
    // A slot a request already covers - a creation *or* a reuse -
    // is not planned again: the request is what fills it until the bot is seated or
    // the request gives up. `QueueGeneration` applies the same rule when it turns
    // the plan into requests; doing it here as well is what keeps the plan honest.
    std::map<uint8, uint32> inFlight;
    for (std::shared_ptr<BotLfgGeneration> const& request : _generations)
        if (request->HumanGuid == plan.HumanGuid && request->DungeonId == plan.TargetDungeonId)
            ++inFlight[request->Role];

    // The pool's *offline* members, read once per plan: a slot the online candidates
    // cannot cover is first offered to one of them, and only a slot no offline member
    // matches reaches the character creation below. An offline
    // member is a pool member like any other, so it is already in the census.
    std::vector<BotPoolIdleMember> const idle = sBotPoolMgr->IdleMembers();
    std::set<ObjectGuid> const noTried;
    std::map<ObjectGuid, std::set<ObjectGuid>>::const_iterator triedItr = _reuseTried.find(plan.HumanGuid);
    std::set<ObjectGuid> const& tried = triedItr == _reuseTried.end() ? noTried : triedItr->second;
    uint32 const now = getMSTime();

    std::map<uint8, uint32> census = sBotPoolMgr->ClassCensus();
    ++census[human->GetClass()];
    for (BotLfgFillPlan::Member const& member : plan.Queued)
    {
        if (Player const* memberPlayer = ObjectAccessor::FindConnectedPlayer(member.Guid))
            ++census[memberPlayer->GetClass()];
        else if (CharacterCacheEntry const* cached = sCharacterCache->GetCharacterCacheByGuid(member.Guid))
            ++census[cached->Class];
    }

    // The waiting player's faction decides both the class (only classes with a race
    // of that team can be created for this wait) and the race itself: the finder
    // queues the two teams separately, so the other faction's bot would never be
    // matched with the wait it was created for.
    TeamId const team = human->GetTeamId();

    // A slot a bot was already created for and never got seated in: creating another
    // one for it would grow the roster by one bot per seat timeout without ever
    // filling the slot, so the plan reports it instead. `_generationGaveUp` is what
    // `AdvanceGeneration` writes when a request gives up on its seat.
    uint8 const gaveUp = [this, &plan]() -> uint8
    {
        std::map<ObjectGuid, uint8>::const_iterator itr = _generationGaveUp.find(plan.HumanGuid);
        return itr == _generationGaveUp.end() ? 0 : itr->second;
    }();

    // One member covers at most one slot of a plan: a member put in `ToWake` is skipped by the next slot.
    std::set<ObjectGuid> drafted = tried;
    auto create = [this, &plan, human, &census, team, gaveUp, &inFlight, &idle, &drafted, now](uint8 role, uint32 want)
    {
        while (want--)
        {
            // A slot a request already covers is consumed by that request (the
            // `want--` above counts it once), so nothing is planned for it.
            if (uint32& covering = inFlight[role]; covering)
            {
                --covering;
                continue;
            }

            if (gaveUp & role)
            {
                if (plan.GenerateBlocked.empty())
                    plan.GenerateBlocked = Trinity::StringFormat("a bot was created for the {} slot but the fill never seated "
                        "it (the finder refused it, its gear stayed below the dungeon's required item level, or it never fitted the wait's dungeon), so this wait does not create another "
                        "one for that slot", lfg::GetRolesString(role));
                return;
            }

            // Reuse before creating: an offline member of the pool
            // whose class can declare the role with a compiled rotation, whose race is
            // the waiting player's, and whose level passes both gates, is brought back
            // online instead of a character being created for the slot.
            BotLfgFillPlan::Woken woken;
            std::string reuseWhy;
            if (ReuseCandidateFor(role, idle, census, team, human, plan.TargetDungeonId, drafted, now, woken, reuseWhy))
            {
                drafted.insert(woken.Guid);
                ++census[woken.Class];
                plan.ToWake.push_back(std::move(woken));
                continue;
            }

            plan.Passed.push_back(Trinity::StringFormat("no offline pool member for the {} slot: {}",
                lfg::GetRolesString(role), reuseWhy));

            uint8 const charClass = GenerationClassFor(role, census, team);
            if (!charClass)
            {
                if (plan.GenerateBlocked.empty())
                    plan.GenerateBlocked = Trinity::StringFormat("no class of this client can declare {} with a compiled rotation "
                        "on the waiting player's faction", lfg::GetRolesString(role));
                return;
            }

            BotLfgFillPlan::Generated generated;
            generated.Role = role;
            generated.Class = charClass;
            generated.Census = CensusCount(census, charClass);
            generated.Level = uint8(human->GetLevel());
            generated.Race = GenerationRaceFor(charClass, team);
            if (ChrClassesEntry const* classEntry = sChrClassesStore.LookupEntry(charClass))
                generated.ClassName = classEntry->Name[sWorld->GetDefaultDbcLocale()];
            plan.ToGenerate.push_back(std::move(generated));

            ++census[charClass];
        }
    };

    create(lfg::PLAYER_ROLE_TANK, wantTanks);
    create(lfg::PLAYER_ROLE_HEALER, wantHealers);
    create(lfg::PLAYER_ROLE_DAMAGE, wantDamage);
}

uint32 BotLfgMgr::PendingGenerationCount() const
{
    uint32 count = 0;
    for (std::shared_ptr<BotLfgGeneration> const& request : _generations)
        if (GenerationBotGuid(*request).IsEmpty())
            ++count;

    return count;
}

bool BotLfgMgr::ApplyFill(BotLfgFillPlan& plan)
{
    if (plan.Chosen.empty())
        return false;

    uint32 const now = getMSTime();
    HumanFill& fill = _fills[plan.HumanGuid];
    fill.HumanName = plan.HumanName;

    // The wait moved to another dungeon (a re-queue): the bots still only waiting
    // for the old one could never be matched with it any more.
    if (fill.TargetDungeonId && fill.TargetDungeonId != plan.TargetDungeonId)
    {
        for (std::pair<ObjectGuid const, HumanFill::FillBot> const& bot : fill.Bots)
        {
            Player* botPlayer = ObjectAccessor::FindConnectedPlayer(bot.first);
            if (!botPlayer || botPlayer->GetGroup() || sLFGMgr->GetState(bot.first) != lfg::LFG_STATE_QUEUED)
                continue;

            sLFGMgr->LeaveLfg(bot.first);
            // It is leaving the finder, so a timeline a fill moved goes back now
            // (`RestoreAfterLfg` reads the assignment, so it must run before the
            // erase). The bot is then re-seated for the new dungeon, which decides
            // the era again.
            RestoreAfterLfg(botPlayer, bot.first, Trinity::StringFormat("the wait of '{}' moved to dungeon {}",
                plan.HumanName, plan.TargetDungeonId));
            _assignment.erase(bot.first);
            GroupRow("finder", "queue", botPlayer, fill.TargetDungeonId).Str("result", "left").Str("why", "wait_moved")
                .Str("wait_of", plan.HumanName).UInt("moved_to", plan.TargetDungeonId).Emit();
        }

        fill.Bots.clear();
    }

    fill.TargetDungeonId = plan.TargetDungeonId;

    uint32 const targetEntry = sLFGMgr->GetLFGDungeonEntry(plan.TargetDungeonId);
    bool joined = false;
    for (BotLfgFillPlan::Member const& member : plan.Chosen)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(member.Guid);
        if (!bot)
            continue;

        // The era match. The finder reads its era gate at the
        // join and never re-validates a queued entry, so a bot whose timeline does
        // not cover the target dungeon's expansion has to be moved *before* its
        // `JoinLfg`; the alternative - the wait holding a queue entry nobody can be
        // matched into - is what made a mixed-timeline party unfillable. The bot
        // goes back to `eraBefore` when it leaves the finder, never while it waits.
        uint32 const eraBefore = uint32(bot->m_activePlayerData->UiChromieTimeExpansionID);
        if (member.EraRecordId)
        {
            bot->SetChromieTime(int32(member.EraRecordId));
            // The era move is carried on the row the join writes (queued / rejected / locked: `era_from`, `era_to`).

            // The lock map is the finder's own answer and is re-read with the new
            // timeline, because `HAS_RESTRICTION` has three causes and only one of
            // them is the era (see `LfgLockStatusName`): if the dungeon is *still*
            // locked, the move was not the answer - the dungeon has no usable
            // teleport target, or a MapDifficulty condition refuses this bot - and
            // leaving the bot in another era would be a lie about what it can do.
            Optional<lfg::LfgLockInfoData> const stillLocked = targetEntry ? sLFGMgr->GetDungeonLock(member.Guid, plan.TargetDungeonId) : Optional<lfg::LfgLockInfoData>();
            if (stillLocked)
            {
                bot->SetChromieTime(int32(eraBefore));
                GroupRow("finder", "queue", bot, plan.TargetDungeonId).Str("result", "locked")
                    .Str("lock", LfgLockStatusName(stillLocked->lockStatus)).Str("wait_of", plan.HumanName)
                    .UInt("era_from", eraBefore).UInt("era_to", member.EraRecordId)
                    .Str("era_to_name", EraNameOfRecord(member.EraRecordId)).UInt("backoff_s", BOT_LFG_REFUSED_BACKOFF_MS / 1000).Emit();
                _refusedUntilMs[member.Guid] = now + BOT_LFG_REFUSED_BACKOFF_MS;
                continue;
            }
        }

        // An individual queue entry per bot, exactly the way the self-queue half
        // does it: the finder merges them with the human's entry itself, so the
        // manager never forms the party and the bot can be slotted anywhere.
        //
        // Deliberately *without* `PLAYER_ROLE_LEADER`. `LFGQueue::CheckCompatibility`
        // picks the proposal's leader at random among the members that declare the
        // bit, and a party formed to fill a human's queue must be led by that human
        // - the human queued as leader, and a bot-led instance is scaled to the
        // bot, not to the player who is actually playing. The solo-join path needs no bit but a role
        // one (`LFGMgr::JoinLfg` only refuses a join with none of tank/healer/damage),
        // and the human's own entry keeps its leader bit.
        lfg::LfgDungeonSet dungeons;
        dungeons.insert(plan.TargetDungeonId);
        uint8 const roles = member.Role;
        sLFGMgr->JoinLfg(bot, roles, dungeons);

        // JoinLfg rejects silently (see QueueParty); the state is its only answer.
        lfg::LfgState const stateAfter = sLFGMgr->GetState(member.Guid);
        if (stateAfter != lfg::LFG_STATE_QUEUED && stateAfter != lfg::LFG_STATE_ROLECHECK && stateAfter != lfg::LFG_STATE_PROPOSAL)
        {
            // It never entered the finder, so it is not waiting with the dungeon's
            // era either: nothing would put it back, and the era gate cannot be the
            // answer for it next time - the join was refused for some other gate.
            if (member.EraRecordId)
                bot->SetChromieTime(int32(eraBefore));

            {
                BotEvent ev = GroupRow("finder", "queue", bot, plan.TargetDungeonId);
                ev.Str("result", "rejected").UInt("roles", roles).Str("lfg_state", LfgStateName(uint8(stateAfter)))
                    .Str("wait_of", plan.HumanName).UInt("backoff_s", BOT_LFG_REFUSED_BACKOFF_MS / 1000).Str("by_queue", "wait_fill");
                if (member.EraRecordId)
                    ev.UInt("era_from", eraBefore).UInt("era_to", member.EraRecordId);
                ev.Emit();
            }
            _refusedUntilMs[member.Guid] = now + BOT_LFG_REFUSED_BACKOFF_MS;
            continue;
        }

        uint32 const keptSpec = _assignment.count(member.Guid) ? _assignment[member.Guid].RestoreSpecId : 0;
        _assignment[member.Guid] = Assignment{ member.Role, plan.TargetDungeonId, false,
            member.EraRecordId ? eraBefore : 0, keptSpec };
        // A fresh seating for the wait that is live now: what the fill saw of an
        // earlier wait's handshake does not carry over.
        fill.Bots[member.Guid] = HumanFill::FillBot{ .Role = member.Role };
        joined = true;
        {
            BotEvent ev = GroupRow("finder", "queue", bot, plan.TargetDungeonId);
            ev.Str("result", "queued").Str("role", lfg::GetRolesString(member.Role)).UInt("roles", roles)
                .Str("lfg_state", LfgStateName(uint8(stateAfter))).Str("by_queue", "wait_fill").Str("wait_of", plan.HumanName);
            if (member.EraRecordId)
                ev.UInt("era_from", eraBefore).UInt("era_to", member.EraRecordId).Str("era_to_name", EraNameOfRecord(member.EraRecordId));
            ev.Emit();
        }
    }

    plan.Applied = joined;
    return joined;
}

void BotLfgMgr::QueueGeneration(BotLfgFillPlan const& plan)
{
    if ((plan.ToGenerate.empty() && plan.ToWake.empty()) || !plan.TargetDungeonId)
        return;

    // One request in flight already covers one planned slot of the same role: the
    // sweep re-plans every `BOT_LFG_HUMAN_RETRY_MS` while a character is being
    // created (and the command can be run twice in a row), and a second request for
    // the same slot would create a second bot for it. The requests are also what
    // holds the created bot online beyond `Bot.AutoLogin.Max` while the fill seats it
    // (`SyncPoolHolds`).
    std::map<uint8, uint32> inFlight;
    for (std::shared_ptr<BotLfgGeneration> const& request : _generations)
        if (request->HumanGuid == plan.HumanGuid && request->DungeonId == plan.TargetDungeonId)
            ++inFlight[request->Role];

    // The offline pool members first: a reuse is a character that
    // already exists, so its request never creates anything - it wakes the member and
    // waits for the ordinary fill pass to seat it. The member is recorded as tried
    // *now*, so a sweep that re-plans this wait while the wake is in flight does not
    // draft it again.
    for (BotLfgFillPlan::Woken const& wokenMember : plan.ToWake)
    {
        if (uint32& covering = inFlight[wokenMember.Role]; covering)
        {
            --covering;
            continue;
        }

        std::shared_ptr<BotLfgGeneration> request = std::make_shared<BotLfgGeneration>();
        request->HumanGuid = plan.HumanGuid;
        request->HumanName = plan.HumanName;
        request->DungeonId = plan.TargetDungeonId;
        request->Role = wokenMember.Role;
        request->Class = wokenMember.Class;
        request->Race = wokenMember.Race;
        request->Level = wokenMember.Level;
        request->Name = wokenMember.Name;
        request->ExistingGuid = wokenMember.Guid;

        _reuseTried[plan.HumanGuid].insert(wokenMember.Guid);

        FillRow(*request, "reusing").Emit();

        _generations.push_back(std::move(request));
    }

    for (BotLfgFillPlan::Generated const& generated : plan.ToGenerate)
    {
        if (uint32& covering = inFlight[generated.Role]; covering)
        {
            --covering;
            continue;
        }

        std::shared_ptr<BotLfgGeneration> request = std::make_shared<BotLfgGeneration>();
        request->HumanGuid = plan.HumanGuid;
        request->HumanName = plan.HumanName;
        request->DungeonId = plan.TargetDungeonId;
        request->Role = generated.Role;
        request->Class = generated.Class;
        request->Level = generated.Level;
        // The race the plan resolved for the wait's faction: `GenerateBotName` draws
        // from `NameGen.db2` for a race/gender pair, so it has to be known before the
        // character is named.
        request->Race = generated.Race;

        if (!request->Race)
        {
            FillRow(*request, "error").Str("error", Trinity::StringFormat("this client creates no character of class {} ({}) "
                "on its faction", uint32(generated.Class), generated.ClassName)).Emit();
            continue;
        }

        FillRow(*request, "creating").UInt("race", generated.Race).UInt("census", generated.Census).Emit();

        _generations.push_back(std::move(request));
    }
}

void BotLfgMgr::ProcessGenerations()
{
    for (std::vector<std::shared_ptr<BotLfgGeneration>>::iterator it = _generations.begin(); it != _generations.end();)
    {
        std::shared_ptr<BotLfgGeneration> request = *it;
        bool const wasGrown = request->Grown;

        bool const done = AdvanceGeneration(*request);

        // The bot is finally grown: let this wait's fill run *now* rather than at the
        // next tick of its retry gate. The seat itself is `ApplyFill`'s, because that
        // is the one place that seats a bot - era match, individual join, assignment
        // and the fill's own bookkeeping - and duplicating it here is what would let
        // the two paths disagree about who covers what.
        if (!wasGrown && request->Grown && !done)
            if (std::map<ObjectGuid, HumanFill>::iterator fill = _fills.find(request->HumanGuid); fill != _fills.end())
                fill->second.NextAttemptMs = 0;

        if (done)
            it = _generations.erase(it);
        else
            ++it;
    }
}

void BotLfgMgr::SyncPoolHolds()
{
    // What holds a bot online beyond `Bot.AutoLogin.Max` this sweep: a bot this
    // manager has seated in a *wait's* queue (never the `QueueWithoutPlayer`
    // party's own - that party is the pool's business, not a real player's wait),
    // and one it is still creating for a wait (the request is the hold during the
    // create -> seat window, before an assignment exists).
    std::set<ObjectGuid> held;
    for (std::pair<ObjectGuid const, Assignment> const& entry : _assignment)
        if (!entry.second.SelfQueue)
            held.insert(entry.first);

    for (std::shared_ptr<BotLfgGeneration> const& request : _generations)
        if (ObjectGuid const guid = GenerationBotGuid(*request); !guid.IsEmpty())
            held.insert(guid);

    // Release first: a bot that stopped qualifying goes back under the cap, which is
    // what makes `Bot.AutoLogin.Max` the steady state again once no wait needs it.
    for (ObjectGuid const& guid : _heldBots)
        if (held.find(guid) == held.end())
            sBotPoolMgr->SetBotHeld(guid, false);

    for (ObjectGuid const& guid : held)
        if (_heldBots.find(guid) == _heldBots.end())
        {
            sBotPoolMgr->SetBotHeld(guid, true);
            BotEvent("Pool", "park", "held").Guid(guid).By("framework").Str("why", "serving_wait_beyond_max").Emit();
        }

    _heldBots = std::move(held);
}

bool BotLfgMgr::AdvanceGeneration(BotLfgGeneration& request)
{
    switch (request.Step)
    {
        case BotLfgGeneration::Phase::Start:
        {
            // A request that will never be seated is not worth the two database
            // commits it costs: if the wait is gone (the player logged out, or the
            // finder no longer holds the entry at all), drop it before anything is
            // created. From here on the request runs to the end - a character that has
            // been created is finished and logged in even if the wait ended while it
            // was being made, because half a character in the roster is worse than a
            // whole one (it stays a pool member).
            Player* human = ObjectAccessor::FindConnectedPlayer(request.HumanGuid);
            if (!human || !human->IsInWorld())
            {
                FillRow(request, "gone").Str("why", "wait_gone_before_create").Emit();
                return true;
            }

            // A reuse: the member already exists, so there is no
            // character to create - hold it against the cap and wake it through the
            // pool, then let the ordinary phases take over. The hold is placed before
            // the wake because the pool's reconcile runs on its own clock.
            if (!request.ExistingGuid.IsEmpty())
            {
                sBotPoolMgr->SetBotHeld(request.ExistingGuid, true);

                std::string why;
                if (!sBotPoolMgr->WakeMember(request.ExistingGuid, why))
                {
                    FillRow(request, "error").Str("error", why).Emit();
                    return true;
                }

                FillRow(request, "waking").Emit();

                request.Step = BotLfgGeneration::Phase::Online;
                return false;
            }

            uint8 const gender = uint8(sConfigMgr->GetIntDefault("Bot.Test.Gender", GENDER_MALE));
            request.Gender = gender;

            std::string const name = sBotMgr->GenerateBotName(request.Race, gender);
            if (name.empty())
            {
                FillRow(request, "error").Str("error", Trinity::StringFormat("no free random name for race {} gender {}",
                    uint32(request.Race), uint32(gender))).Emit();
                return true;
            }

            request.Creation = sBotMgr->BeginBotCreation(name, request.Race, request.Class, gender,
                sConfigMgr->GetBoolDefault("Bot.Test.UseNPE", false));
            if (!request.Creation.Error.empty())
            {
                FillRow(request, "error").Str("error", request.Creation.Error).Emit();
                return true;
            }

            request.Name = request.Creation.Name;

            request.Step = BotLfgGeneration::Phase::Commit;
            return false;
        }

        case BotLfgGeneration::Phase::Commit:
        {
            // The two commits are polled, never waited on: this runs inside the world
            // tick, and `EnsureCharacter`'s blocking form would stall the whole world
            // on a database round trip.
            if (!sBotMgr->CharacterCreationCommitted(request.Creation))
                return false;

            sBotMgr->FinishCharacterCreation(request.Creation);
            if (!request.Creation.Ready)
            {
                FillRow(request, "error").Str("error", request.Creation.Error.empty() ? "the character was not committed"
                    : request.Creation.Error).Emit();
                return true;
            }

            // The roster row: the bot is a pool member exactly like
            // one the pool created itself, so the pool keeps it online after the wait
            // is over - within `Bot.AutoLogin.Max`, except while a wait holds it (see
            // the hold below). That hold is the whole reason the cap can stop bounding
            // *idle* growth without starving a real player's wait.
            sBotPoolMgr->RegisterBot(request.Creation.Guid, request.Creation.GameAccountId);

            // Declare the login this manager is about to issue and hold the bot
            // against the cap *before* the login: the pool's reconcile runs every few
            // seconds, and a registered-but-not-yet-online bot is otherwise read as
            // "enabled, beyond Max, no session" - it would issue a second login on top
            // of this one, or log the bot out again with the seat it was created for.
            sBotPoolMgr->MarkBotLoginIssued(request.Creation.Guid);
            sBotPoolMgr->SetBotHeld(request.Creation.Guid, true);

            std::string const email = sConfigMgr->GetStringDefault("Bot.Test.Email", "bot@bot");
            if (!sBotMgr->LoginBot(request.Creation.GameAccountId, request.Creation.BnetAccountId, email, request.Creation.Guid, "lfg_fill", "framework"))
            {
                FillRow(request, "error").Str("error", "login_failed").Emit();
                return true;
            }

            BotPoolStatus const pool = sBotPoolMgr->GetStatus();
            FillRow(request, "created").Str("account", request.Creation.GameAccountName)
                .Bool("held_beyond_max", pool.Max && pool.Enabled > pool.Max).UInt("pool_max", pool.Max).Emit();

            request.Step = BotLfgGeneration::Phase::Online;
            return false;
        }

        case BotLfgGeneration::Phase::Online:
        {
            Player* bot = ObjectAccessor::FindConnectedPlayer(GenerationBotGuid(request));
            if (!bot || !bot->IsInWorld())
                return false;       // the login holder is still resolving (World::UpdateSessions drives it)

            // A reused pool member keeps its own level and gear: it is a character
            // with its own history, not a fresh one built for this slot, and the
            // ordinary per-bot paths already own its specialization
            // (`AnswerRoleCheck`/`ApplyQueuedRoleSpec`) and its gear (the pool's
            // autogear sweep). All the reuse owes the fill is the era policy every
            // pool bot gets, applied now so the fill's era match decides on it.
            if (!request.ExistingGuid.IsEmpty())
            {
                sBotMgr->EnsureChromieTime(bot);

                FillRow(request, "ready").Emit();

                request.Grown = true;
                request.SeatSinceMs = getMSTime();
                request.Step = BotLfgGeneration::Phase::Seat;
                return false;
            }

            // The level is the waiting human's own. Both of `CandidateLevelFits`' gates
            // follow from that by construction: the dungeon's band already admitted the
            // human (the finder queued them for it), and the delta to the human is 0,
            // which no `Bot.Dungeon.MaxLevelDelta` can tighten.
            //
            // Applied to the *live* player, after the login, deliberately: a level
            // written into the character row before the login is a race the login's own
            // query holder can lose, and `GiveLevel` is the core's path for a level
            // change (stats, skills, spells, talents) rather than a raw column write.
            if (bot->GetLevel() != request.Level)
                bot->GiveLevel(request.Level);

            // The era: the policy's (`Bot.ChromieTime.Expansion`), the same timeline
            // every pool bot gets, applied right away instead of at the AI's next
            // throttle window. A bot with no timeline cannot be era-locked at all, and
            // the fill's own era match moves a policy timeline into the dungeon's era
            // before the join - which is exactly the "era = the
            // policy's, the fill then covers the dungeon" split.
            sBotMgr->EnsureChromieTime(bot);

            // The role's specialization (the same `GetRoleSpec` -> `ApplyRoleSpec`
            // path a seated bot takes) and its gear set, so the core's own `JoinLfg`
            // accepts it - and so the bot is a useful party member rather than one
            // more under-geared low-level body. Both are the framework's existing
            // pieces; the request adds creating the character they land on.
            uint32 const specId = sBotRotationMgr->ApplyRoleSpec(bot, request.Role);
            uint32 const pieces = sBotGearMgr->ProvisionRoleSet(bot, request.Role);
            float const roleSetItemLevel = bot->GetAverageItemLevel();

            // The dungeon's required average item level (`LFGMgr::GetRequiredItemLevel`) is the finder's join
            // gate. A role set short of it is provisioned again as dungeon drops, Heroic context first, then
            // Mythic, and the first context whose pieces reach it stands. A bot no context brings to it is not
            // seated: the slot is given up for this wait with the reason, as a bot the finder would refuse.
            uint16 const requiredItemLevel = sLFGMgr->GetRequiredItemLevel(request.DungeonId);
            float itemLevel = roleSetItemLevel;
            std::string_view topUpContext = "none";
            if (requiredItemLevel && itemLevel < float(requiredItemLevel))
            {
                std::string error;
                uint32 const topUpSpec = sBotRotationMgr->GetRoleSpec(bot->GetClass(), request.Role);
                if (!topUpSpec)
                    error = Trinity::StringFormat("{} has no {} spec to provision.", bot->GetName(), lfg::GetRolesString(request.Role));
                else
                    itemLevel = sBotGearMgr->TopUpToItemLevel(bot, topUpSpec, request.Role, requiredItemLevel, topUpContext, error);

                if (itemLevel < float(requiredItemLevel))
                {
                    _generationGaveUp[request.HumanGuid] |= request.Role;
                    FillRow(request, "gear_short").UInt("spec", specId).Real("role_set_item_level", roleSetItemLevel)
                        .Real("item_level", itemLevel).UInt("required_item_level", requiredItemLevel)
                        .Str("top_up_context", topUpContext)
                        .Str("why", error.empty()
                            ? Trinity::StringFormat("its average item level {:.1f} after the role set and the Heroic and Mythic "
                                "dungeon context sets is below dungeon {}'s required item level {}", itemLevel, request.DungeonId,
                                uint32(requiredItemLevel))
                            : error).Emit();
                    return true;
                }
            }

            FillRow(request, "ready").UInt("spec", specId).Str("spec_name", BotRotationMgr::GetSpecName(specId))
                .UInt("gear_pieces", pieces).Real("role_set_item_level", roleSetItemLevel).Real("item_level", itemLevel)
                .UInt("required_item_level", requiredItemLevel).Str("top_up_context", topUpContext).Emit();

            request.Grown = true;
            request.SeatSinceMs = getMSTime();
            request.Step = BotLfgGeneration::Phase::Seat;
            return false;
        }

        case BotLfgGeneration::Phase::Seat:
            break;
    }

    ObjectGuid const guid = GenerationBotGuid(request);
    if (std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid); assigned != _assignment.end())
    {
        // The slot is covered: a give-up recorded for an earlier slot of this wait
        // (before it was released and re-queued) does not outlive the seat that
        // answered it.
        _generationGaveUp.erase(request.HumanGuid);
        _reuseTried.erase(request.HumanGuid);
        FillRow(request, "seated").Str("seated_role", lfg::GetRolesString(assigned->second.Role))
            .UInt("seated_dungeon", assigned->second.DungeonId).Emit();
        return true;
    }

    // The wait is over (or moved to another dungeon): the fill's release path owns
    // the bot from here and the pool keeps it, so there is nothing left to watch.
    Player* human = ObjectAccessor::FindConnectedPlayer(request.HumanGuid);
    if (!human || !human->IsInWorld())
    {
        FillRow(request, "gone").Str("why", "wait_over_before_seat").Emit();
        return true;
    }

    uint32 const seatTimeout = request.ExistingGuid.IsEmpty()
        ? BOT_LFG_GENERATION_SEAT_TIMEOUT_MS : BOT_LFG_REUSE_SEAT_TIMEOUT_MS;
    if (getMSTimeDiff(request.SeatSinceMs, getMSTime()) > seatTimeout)
    {
        // Remember it, so the next plan reports the slot instead of creating a
        // second bot for it: the bot exists and the fill simply never picked it (a
        // dungeon it cannot queue, a gate the finder applies), and a slot retried
        // every timeout would grow the roster without ever filling the wait. The
        // hold the bot was created with is dropped with this request
        // (`SyncPoolHolds`), so it goes back under `Bot.AutoLogin.Max`.
        // A reused member the fill never seated (the finder refused it, it was dead,
        // grouped or parked elsewhere): put it back under the cap, keep it off this
        // wait's reuse list, and let the *next* offline match - or, once the matches
        // run out, a created character - have the slot. Deliberately not
        // `_generationGaveUp`: that flag would block the creation that is the
        // fallback.
        if (!request.ExistingGuid.IsEmpty())
        {
            _refusedUntilMs[guid] = getMSTime() + BOT_LFG_REFUSED_BACKOFF_MS;
            FillRow(request, "not_seated").UInt("timeout_s", BOT_LFG_REUSE_SEAT_TIMEOUT_MS / 1000).Emit();
            return true;
        }

        _generationGaveUp[request.HumanGuid] |= request.Role;
        FillRow(request, "not_seated").UInt("timeout_s", BOT_LFG_GENERATION_SEAT_TIMEOUT_MS / 1000).Emit();
        return true;
    }

    return false;
}

BotLfgFillPlan BotLfgMgr::FillPlayer(Player* human)
{
    BotLfgFillPlan plan = PlanFill(human);
    if (plan.Chosen.empty())
    {
        // The sweep re-plans a wait it cannot fill (`BOT_LFG_HUMAN_RETRY_MS`), and the
        // reason is a function of the pool, the target and the wait - none of which
        // change between two attempts in the general case. Naming it once per
        // distinct reason is what keeps an unfillable wait to one line instead of one
        // per attempt; the reason is always recomputed on demand for `.bots dungeon
        // status` / `plan <name>`, which is where an operator reads it.
        if (!plan.Reason.empty())
        {
            std::string& logged = _noFillReasonLogged[plan.HumanGuid];
            if (logged != plan.Reason)
            {
                logged = plan.Reason;
                GroupRowOf("finder", "queue", ObjectGuid::Empty, plan.SelectedDungeonId, ObjectGuid::Empty, 0).Str("result", "none")
                    .Str("wait_of", plan.HumanGuid.ToString()).Str("wait_of_name", plan.HumanName)
                    .Str("lfg_state", LfgStateName(plan.HumanState)).Str("why", plan.Reason).Emit();
            }
        }
    }
    else
    {
        _noFillReasonLogged.erase(plan.HumanGuid);
        ApplyFill(plan);
    }

    // The slots no candidate could cover are created. Queued
    // here, and never created here: a character creation's two commits are waited on
    // by `EnsureCharacter`, and this runs on the world thread (`WorldTick`, from `BotMgr::Update`). `ProcessGenerations`
    // advances them, one step per human sweep, and the fill seats each bot when it is
    // ready - so the plan this call returns is honest about *why* it is short while
    // the bots that fix it are on their way.
    QueueGeneration(plan);
    return plan;
}

std::vector<BotLfgFillPlan> BotLfgMgr::GetHumanPlans()
{
    std::vector<BotLfgFillPlan> plans;
    if (!sConfigMgr->GetBoolDefault("Bot.Dungeon.Enabled", false))
        return plans;

    for (SessionMap::const_iterator it = sWorld->GetAllSessions().begin(); it != sWorld->GetAllSessions().end(); ++it)
    {
        WorldSession* session = it->second;
        if (!session || sBotMgr->IsSocketlessBotSession(session))
            continue;

        Player* human = session->GetPlayer();
        if (!human || !human->IsInWorld())
            continue;

        if (sLFGMgr->GetState(human->GetGUID()) != lfg::LFG_STATE_QUEUED)
            continue;

        plans.push_back(PlanFill(human));
    }
    return plans;
}

void BotLfgMgr::StopBot(ObjectGuid guid, bool shutdown)
{
    // A logging-out bot leaves the finder (the finder drops a logged-out player
    // itself), so a timeline a wait fill moved goes back now: the logout is what
    // saves the character row, and a bot whose row still held the era of a wait it
    // no longer fills would come back looking like an operator's explicit choice
    // (and never be moved again). `BotMgr::LogoutBot` calls this before
    // `WorldSession::LogoutPlayer`, so the player is still there to read.
    if (Player* bot = ObjectAccessor::FindConnectedPlayer(guid))
    {
        // The spec restore is not parked at a logout - the tables below
        // drop a parked one with the bot. `WorldSession::LogoutPlayer` ends the
        // bot's fights anyway; ending them first lets `TakeSpecialization` run.
        // A shutdown of the worldserver is not the bot leaving its run - the
        // core saves the run (`lfg_data`) and puts the party back into it at the next
        // boot, but not the seats. A bot inside the run keeps its seat spec and era, and
        // the seat with its pending restore is saved for its next login
        // (`AdoptSavedSeat`); restored here, the run would come back with no tank.
        uint8 const lfgState = uint8(sLFGMgr->GetState(guid));
        std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
        if (shutdown && assigned != _assignment.end()
            && (lfgState == lfg::LFG_STATE_DUNGEON || lfgState == lfg::LFG_STATE_FINISHED_DUNGEON))
        {
            Assignment const& seat = assigned->second;
            // Synchronous: the shutdown closes the database right after the logouts.
            BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(Trinity::StringFormat(
                "REPLACE INTO bot_lfg_seat_restore (guid, role, dungeon_id, self_queue, restore_spec_id, restore_era_record_id) "
                "VALUES ({}, {}, {}, {}, {}, {})", guid.GetCounter(), uint32(seat.Role), seat.DungeonId, seat.SelfQueue ? 1 : 0,
                seat.RestoreSpecId, seat.RestoreEraRecordId).c_str()); });
            _seatRows.insert(guid);
            GroupRow("finder", "queue", bot, seat.DungeonId).Str("result", "seat_kept").Str("why", "shutdown")
                .Str("lfg_state", LfgStateNameText(lfgState)).Str("role", lfg::GetRolesString(seat.Role))
                .UInt("spec", uint32(bot->GetPrimarySpecialization())).UInt("restore_spec", seat.RestoreSpecId)
                .UInt("restore_era", seat.RestoreEraRecordId).Emit();
        }
        else
        {
            if (GetPendingRestoreSpec(guid) && bot->IsInCombat())
                bot->CombatStop();

            RestoreAfterLfg(bot, guid, "it is logging out");
        }

        // A restore parked by an earlier exit (the bot left the finder mid-fight).
        if (std::map<ObjectGuid, uint32>::const_iterator deferred = _deferredSpecRestore.find(guid);
            deferred != _deferredSpecRestore.end())
            TryRestoreSpec(bot, deferred->second, "it is logging out with a deferred restore");
    }

    _assignment.erase(guid);
    _deferredSpecRestore.erase(guid);
    _refusedUntilMs.erase(guid);
    _seenProposals.erase(guid);
    _staleDungeonSinceMs.erase(guid);
    _staleReturnTried.erase(guid);
    _refusedLfgTeleports.erase(guid);
    _noFillReasonLogged.erase(guid);
    _generationGaveUp.erase(guid);
    _reuseTried.erase(guid);
    // The on-change log state and the instance watches of the bot end with the session too.
    _waitKeptLogged.erase(guid);
    _queueKeptLogged.erase(guid);
    std::erase_if(_candidateLogged, [guid](auto const& entry) { return entry.first.first == guid; });
    _botsToSendOut.erase(guid);
    _parkedBots.erase(guid);
    // A bot that left the world is not a seat any more; `SyncPoolHolds` would release
    // it on its next pass, and doing it here keeps the pool's own view current for the
    // rest of this tick.
    _heldBots.erase(guid);
    sBotPoolMgr->SetBotHeld(guid, false);

    // A fill must not keep a name that has left, or the release would look for it.
    for (std::map<ObjectGuid, HumanFill>::iterator it = _fills.begin(); it != _fills.end(); ++it)
        it->second.Bots.erase(guid);
}

std::size_t BotLfgMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    kept = _savedSeats.count(guid) + _seatRows.count(guid) + _stagedRunDone.count(guid) + _stagedFinderRole.count(guid);
    return _deferredSpecRestore.count(guid) + _assignment.count(guid) + _waitKeptLogged.count(guid)
        + _refusedUntilMs.count(guid) + _seenProposals.count(guid) + _staleDungeonSinceMs.count(guid)
        + _staleReturnTried.count(guid) + _refusedLfgTeleports.count(guid) + _botsToSendOut.count(guid)
        + _parkedBots.count(guid) + _queueKeptLogged.count(guid) + _heldBots.count(guid)
        + (std::ranges::any_of(_candidateLogged, [guid](auto const& entry) { return entry.first.first == guid; }) ? 1 : 0);
}

uint8 BotLfgMgr::GetRole(ObjectGuid guid) const
{
    uint8 const finderRole = sLFGMgr->GetRoles(guid);
    if (finderRole)
        return finderRole;

    std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(guid);
    return assigned == _assignment.end() ? 0 : assigned->second.Role;
}

uint8 BotLfgMgr::GetRole(Player const* member) const
{
    if (!member)
        return 0;

    // The finder's group holds the role each member was seated in when it made the group (`LFGMgr::MakeNewGroup`);
    // it is the run's own record and is read first.
    if (Group const* group = member->GetGroup(); group && group->isLFGGroup())
        if (uint8 const seated = uint8(group->GetLfgRoles(member->GetGUID()) & uint8(~lfg::PLAYER_ROLE_LEADER)))
            return seated;

    return uint8(GetRole(member->GetGUID()) & uint8(~lfg::PLAYER_ROLE_LEADER));
}

uint8 BotLfgMgr::GetStagedFinderRole(ObjectGuid guid) const
{
    std::map<ObjectGuid, uint8>::const_iterator staged = _stagedFinderRole.find(guid);
    return staged == _stagedFinderRole.end() ? 0 : staged->second;
}

void BotLfgMgr::SetStagedFinderRole(ObjectGuid guid, uint8 role)
{
    if (role)
        _stagedFinderRole[guid] = role;
    else
        _stagedFinderRole.erase(guid);
}

uint8 BotLfgMgr::QueuedRole(Player const* bot) const
{
    if (uint8 const staged = GetStagedFinderRole(bot->GetGUID()))
        return staged;
    return SpecLfgRole(bot);
}

uint8 BotLfgMgr::ClassFinderRoles(uint8 charClass)
{
    return ClassLfgRoles(charClass);
}

bool BotLfgMgr::ClassCanFillHealer(Player const* bot)
{
    if (!bot)
        return false;

    return (AllowedLfgRoles(bot) & lfg::PLAYER_ROLE_HEALER) != 0;
}

bool BotLfgMgr::IsPartyTank(Player const* member) const
{
    if (!member)
        return false;

    // An explicit role - the finder's for this run, or the seat a fill put the
    // member in - decides on its own, and it decides *both* ways: a member a role
    // is held for is a tank when that role carries the tank bit and is not one
    // when it does not. The specialization is the fallback for a member no role
    // is held for (an all-bot party, a solo run), never a second opinion that can
    // override the seat: a hybrid class may declare tank while specced damage,
    // and a damage-seated member specced into tank is not this run's tank.
    // `PLAYER_ROLE_LEADER` is queue bookkeeping, not a role, so it is masked out
    // before the role is asked whether it says anything at all.
    uint8 const role = GetRole(member);
    if (role)
        return (role & lfg::PLAYER_ROLE_TANK) != 0;

    // The specialization's own role - the same `ChrSpecialization` column
    // `AllowedLfgRoles` and the finder's seating read. A member with no
    // specialization (a very low level character) is not a tank by spec.
    uint32 const spec = uint32(member->GetPrimarySpecialization());
    if (ChrSpecializationEntry const* entry = sChrSpecializationStore.LookupEntry(spec))
        return entry->Role == uint8(ChrSpecializationRole::Tank);

    return false;
}

std::vector<BotLfgStatus> BotLfgMgr::GetStatus() const
{
    std::vector<BotLfgStatus> statuses;
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        BotLfgStatus status;
        status.Guid = info.Guid;
        status.Name = info.Name;
        status.State = uint8(sLFGMgr->GetState(info.Guid));
        status.OldState = uint8(sLFGMgr->GetOldState(info.Guid));
        status.ProposalId = sLFGMgr->GetActiveProposalIdForPlayer(info.Guid);

        std::map<ObjectGuid, Assignment>::const_iterator assigned = _assignment.find(info.Guid);
        if (assigned != _assignment.end())
        {
            status.AssignedRole = assigned->second.Role;
            status.AssignedDungeonId = assigned->second.DungeonId;
            status.AssignedSelfQueue = assigned->second.SelfQueue;
            status.EraRestoreRecordId = assigned->second.RestoreEraRecordId;
        }

        // The live timeline: the update field `LFGMgr`'s era gate reads, so the two
        // lines together show a bot that is queued in an era that is not its own.
        if (Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid))
            status.EraRecordId = uint32(bot->m_activePlayerData->UiChromieTimeExpansionID);

        // Both getters are read-only now (they answer the defaults for a guid not
        // in LFG), so the whole fleet can be polled without growing the stores.
        status.Roles = sLFGMgr->GetRoles(info.Guid);
        lfg::LfgDungeonSet const& dungeons = sLFGMgr->GetSelectedDungeons(info.Guid);
        if (!dungeons.empty())
            status.DungeonId = *dungeons.begin();

        statuses.push_back(status);
    }

    return statuses;
}
