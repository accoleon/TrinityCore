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

// BotLfgMgr: the fill of a waiting human, from its plan to the generated bots.

#include "BotLfgMgr.h"
#include "BotConfig.h"
#include "BotDungeonMgr.h"
#include "BotEventLog.h"
#include "BotGearMgr.h"
#include "BotGroupEvent.h"
#include "BotLfgMgrInternal.h"
#include "BotMgr.h"
#include "BotPoolMgr.h"
#include "BotRotationMgr.h"
#include "BotStageMgr.h"
#include "BotTalentMgr.h"
#include "CharacterCache.h"
#include "ConditionMgr.h"
#include "DB2Stores.h"
#include "Group.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "StringFormat.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>

using namespace BotLfgDetail;

namespace
{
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
        uint8 const preferred = uint8(sBotConfig->Test.Race);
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

    /// The first configured id (the single-dungeon readers: the wait fill's pin).
    uint32 FirstConfiguredDungeonId()
    {
        std::vector<uint32> const& ids = sBotConfig->Dungeon.DungeonIds;
        return ids.empty() ? 0 : ids.front();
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

            uint8 const gender = uint8(sBotConfig->Test.Gender);
            request.Gender = gender;

            std::string const name = sBotMgr->GenerateBotName(request.Race, gender);
            if (name.empty())
            {
                FillRow(request, "error").Str("error", Trinity::StringFormat("no free random name for race {} gender {}",
                    uint32(request.Race), uint32(gender))).Emit();
                return true;
            }

            // A bot made for a group is raised to the group's level at once: it has no use for Exile's Reach.
            request.Creation = sBotMgr->BeginBotCreation(name, request.Race, request.Class, gender, /*useNPE*/ false);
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

            std::string const email = sBotConfig->Test.Email;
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
    if (!sBotConfig->Dungeon.Enabled)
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
