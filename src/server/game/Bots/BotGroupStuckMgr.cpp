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

#include "BotGroupStuckMgr.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "BotDungeonMgr.h"
#include "BotDungeonMgrInternal.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "Log.h"
#include <algorithm>
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>

namespace
{
    /// The scan's own throttle. The geometry a stuck state is read from does not change
    /// meaningfully inside a second, and the path probe is the one costly step, so
    /// three seconds is the shortest cadence that keeps the watchdog cheap.
    constexpr uint32 BOT_GROUP_STUCK_SCAN_INTERVAL_MS = 3000;


    float Distance(float ax, float ay, float az, float bx, float by, float bz)
    {
        float const dx = ax - bx;
        float const dy = ay - by;
        float const dz = az - bz;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    /// The fightable creatures already attacking \a bot - the reference's
    /// `fightable_attackers_count()`, counted with the very predicate the pull
    /// density gate's `Engaged` uses (`IsFightableHostile`). \a maxDistanceYards bounds it to attackers within that
    /// many yards of the bot (or in melee range); a value <= 0 counts every attacker. The classifier asks whether the
    /// tank's combat is a real fight or a false one, and the bounded count is its "within the party's reach" progress
    /// test.
    uint32 CountFightableAttackers(Player* bot, float maxDistanceYards)
    {
        if (!bot)
            return 0;

        // The fightable creatures already attacking \a bot, counted per creature with
        // the very predicate the pull density gate's `Engaged` uses (three members
        // hitting one mob is one attacker, not three). `IsFightableHostile` stays
        // file-local; this is the reference's `fightable_attackers_count()` exposed
        // for the group stuck watchdog. `maxDistanceYards <= 0` counts every attacker (the
        // false-combat test's unbounded meaning); a positive bound keeps only the
        // attackers the party can actually reach (the group stuck watchdog's "within reach" gate).
        uint32 count = 0;
        std::set<ObjectGuid> seen;
        for (Unit* attacker : bot->getAttackers())
        {
            Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
            if (!creature || !IsFightableHostile(bot, creature))
                continue;

            if (maxDistanceYards > 0.0f
                && !bot->IsWithinDist(creature, maxDistanceYards)
                && !bot->IsWithinMeleeRange(creature))
                continue;

            if (seen.insert(creature->GetGUID()).second)
                ++count;
        }

        return count;
    }
}

BotGroupStuckMgr* BotGroupStuckMgr::instance()
{
    static BotGroupStuckMgr instance;
    return &instance;
}

std::vector<BotGroupStuckMgr::GroupStuckKind> const& BotGroupStuckMgr::GetGroupStuckKinds()
{
    // The one vocabulary: the scan produces these pairs, the writer refuses
    // anything else, and `.bots stuck group` reads the table they populate. Adding a
    // kind is one entry here and one sentence in the table's SQL header.
    static std::vector<GroupStuckKind> const kinds =
    {
        { "false_combat",    "tank_no_fightable", "the tank is in combat but has no fightable attacker (the SFK shape)" },
        { "stranded",        "nopath",            "a member is far from the body with no walkable path back to it" },
        { "split",           "haspath",           "the farthest member is far from the body but can still walk back" },
        { "split",           "tank_forward",      "the tank is far ahead of the body's own centroid" },
        { "cohered_idle",    "idle",              "the party stands together and nothing advances" },
        { "stranded_member", "parked",            "a bot inside an instance with no group and no LFG state (the 0296 state)" },
    };
    return kinds;
}

bool BotGroupStuckMgr::IsKnownGroupStuckKind(std::string_view classification, std::string_view detail)
{
    for (GroupStuckKind const& kind : GetGroupStuckKinds())
        if (kind.Classification == classification && kind.Detail == detail)
            return true;

    return false;
}

std::string BotGroupStuckMgr::MakeGroupStuckKey(uint32 mapId, std::string const& classification,
    std::string const& detail)
{
    // Same tuple as the table's primary key (map_id, classification, detail), so
    // the in-memory set and the ledger cannot disagree about "already seen".
    return std::to_string(mapId) + ':' + classification + ':' + detail;
}

void BotGroupStuckMgr::Load()
{
    _known.clear();
    _closed.clear();
    _groups.clear();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GROUP_STUCKS);
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();
            std::string const key = MakeGroupStuckKey(fields[0].GetUInt32(), fields[1].GetString(),
                fields[2].GetString());

            // `fixed` travels with the known set: a row an operator closed is still
            // "seen before" (so a recurrence is a debug sighting, not a new error).
            if (fields[3].GetUInt8() != 0)
                _closed.insert(key);

            _known.insert(std::move(key));
        } while (result->NextRow());
    }

    // Worded so the moved `group stuck` sighting lines' pattern does not match this startup line (it stays text).
    BotEvent("Debug", "startup", "group_stuck_ledger").By("framework").UInt("known", _known.size()).UInt("closed", _closed.size()).Emit();
}

void BotGroupStuckMgr::Update(uint32 now)
{
    BotPerf::Scope const perfScope(BotPerf::Id::GroupStuckUpdate);
    if (!sBotConfig->Dungeon.GroupStuck.Enabled)
        return;

    if (_lastScanMs && getMSTimeDiff(_lastScanMs, now) < BOT_GROUP_STUCK_SCAN_INTERVAL_MS)
        return;
    _lastScanMs = now;

    // Read the knobs live each scan so an operator can widen or narrow the window
    // without a restart.
    float const moveYards = std::max(0.0f, sBotConfig->Dungeon.GroupStuck.MoveYards);
    float const cohereYards = std::max(0.0f, sBotConfig->Dungeon.GroupStuck.CohereYards);
    float const splitYards = std::max(0.0f, sBotConfig->Dungeon.GroupStuck.SplitYards);
    uint32 const windowSeconds = uint32(std::clamp<int32>(sBotConfig->Dungeon.GroupStuck.WindowSeconds, 1, 86400));
    uint32 const windowMs = windowSeconds * 1000;

    // The widen: a fightable attacker farther than the
    // party's pull range is not progress, so it no longer resets the window. The
    // existing pull key, read live like the rest (never a new one).
    float const pullRange = sBotConfig->Dungeon.PullRange;

    // Step 1: bucket every grouped bot on a dungeon map - *all* of them, not only
    // the runs BotDungeonMgr drives (Voidspark's own bucketing, so a human premade
    // with bots in it is watched too).
    struct Bucket
    {
        Group* Group = nullptr;
        uint32 MapId = 0;
    };
    std::unordered_map<uint64, Bucket> buckets;

    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(info.Guid);
        if (!bot || !bot->IsInWorld())
            continue;

        Group* group = bot->GetGroup();
        if (!group || !bot->GetMap()->IsDungeon())
            continue;

        uint64 const key = (group->GetGUID().GetCounter() << 16) ^ bot->GetMapId();
        Bucket& bucket = buckets[key];
        bucket.Group = group;
        bucket.MapId = bot->GetMapId();
    }

    // Step 2: forget the buckets that are gone, then classify each remaining one.
    for (auto it = _groups.begin(); it != _groups.end();)
        if (!buckets.count(it->first))
            it = _groups.erase(it);
        else
            ++it;

    // Decision 1: enrich from the run bookkeeping once per scan, not per bucket.
    std::vector<BotDungeonMgr::RunStatus> const runs = sBotDungeonMgr->GetRuns();

    for (auto const& [key, bucket] : buckets)
    {
        Group* const group = bucket.Group;
        uint32 const mapId = bucket.MapId;

        // Alive, same-map members only: a corpse-runner or a cross-map laggard is
        // not the party being stuck.
        std::vector<Player*> members;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || !member->IsAlive())
                continue;
            if (member->GetMapId() != mapId)
                continue;
            members.push_back(member);
        }

        if (members.size() < 2)
        {
            _groups.erase(key);
            continue;
        }

        // Step 4: the party's own geometry.
        float cx = 0.0f, cy = 0.0f, cz = 0.0f;
        for (Player* const member : members)
        {
            cx += member->GetPositionX();
            cy += member->GetPositionY();
            cz += member->GetPositionZ();
        }
        cx /= float(members.size());
        cy /= float(members.size());
        cz /= float(members.size());

        float spread = 0.0f;
        Player* farthest = members.front();
        for (Player* const member : members)
        {
            float const d = Distance(member->GetPositionX(), member->GetPositionY(), member->GetPositionZ(), cx, cy, cz);
            if (d > spread)
            {
                spread = d;
                farthest = member;
            }
        }

        // The tank is the framework's own predicate (never a second one); the body
        // is the non-tank members' centroid.
        Player* tank = nullptr;
        for (Player* const member : members)
            if (sBotLfgMgr->IsPartyTank(member))
                tank = member;

        float bx = 0.0f, by = 0.0f, bz = 0.0f;
        uint32 nb = 0;
        for (Player* const member : members)
        {
            if (member == tank)
                continue;
            bx += member->GetPositionX();
            by += member->GetPositionY();
            bz += member->GetPositionZ();
            ++nb;
        }
        if (nb)
        {
            bx /= float(nb);
            by /= float(nb);
            bz /= float(nb);
        }

        float const tankToBody = (tank && nb)
            ? Distance(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(), bx, by, bz)
            : 0.0f;

        // Step 5: the reference's fightable_attackers_count(), counted two ways -
        // -1 means unknown (no tank to measure around). `fightable` is unbounded
        // (the false-combat test's "in combat with nothing fightable"); the gate
        // uses `fightableNear`, bounded to the party's reach, so a remote attacker
        // cannot suppress a genuinely stuck episode.
        int32 fightable = -1;
        int32 fightableNear = -1;
        if (tank)
        {
            fightable = int32(CountFightableAttackers(tank, 0.0f));
            fightableNear = int32(CountFightableAttackers(tank, pullRange));
        }
        bool const realCombat = fightableNear > 0;

        // Step 6: anchor bookkeeping.
        GroupState& state = _groups[key];
        state.Group = group->GetGUID();
        state.MapId = mapId;

        if (!state.Anchored)
        {
            state.Anchored = true;
            state.AnchorX = cx;
            state.AnchorY = cy;
            state.AnchorZ = cz;
            state.ProgressMs = now;
            continue;
        }

        if (Distance(cx, cy, cz, state.AnchorX, state.AnchorY, state.AnchorZ) > moveYards)
        {
            state.AnchorX = cx;
            state.AnchorY = cy;
            state.AnchorZ = cz;
            state.ProgressMs = now;
            continue;
        }

        if (realCombat)
        {
            // A body legitimately stands still while it fights.
            state.ProgressMs = now;
            continue;
        }

        // A run that holds its pull on purpose (the healers' bounded `ready` hold) is waiting, not stuck.
        if (std::any_of(runs.begin(), runs.end(), [group](BotDungeonMgr::RunStatus const& candidate)
            { return candidate.Group == group->GetGUID() && candidate.Holding; }))
        {
            state.ProgressMs = now;
            continue;
        }

        if (getMSTimeDiff(state.ProgressMs, now) < windowMs)
            continue;

        if (state.LastLogMs && getMSTimeDiff(state.LastLogMs, now) < windowMs)
            continue;

        // Step 7: Voidspark's classification order.
        std::string classification;
        std::string detail;
        std::string tail;

        if (tank && tank->IsInCombat() && fightable == 0)
        {
            classification = "false_combat";
            detail = "tank_no_fightable";
            tail = Trinity::StringFormat("the tank is in combat but nothing fightable is attacking it");
            // The tank's victim as the core holds it - in combat, engaged (a threat list), its motion and
            // the counts of its threat list and combat references - so the row says which side holds the fight.
            if (Unit* const victim = tank->GetVictim())
                tail += Trinity::StringFormat("; victim '{}' in combat {}, engaged {}, motion {}, threat list {}, combat refs {}, tank combat refs {}",
                    victim->GetName(), victim->IsInCombat() ? 1 : 0, victim->IsEngaged() ? 1 : 0,
                    uint32(victim->GetMotionMaster()->GetCurrentMovementGeneratorType()),
                    uint32(victim->GetThreatManager().GetThreatListSize()),
                    uint32(victim->GetCombatManager().GetPvECombatRefs().size()),
                    uint32(tank->GetCombatManager().GetPvECombatRefs().size()));
        }
        else if (spread > splitYards)
        {
            // The one costly step: at most one probe per bucket per scan, and only
            // for a bucket that already crossed the window.
            PathGenerator path(farthest);
            path.CalculatePath(cx, cy, cz);
            PathType const type = path.GetPathType();
            // An incomplete path is one longer than the pathfinder's polygon cap (a member a long walk back along the
            // route), not one the member cannot walk: only no path, or no polygon near either end, strands it.
            bool const noPath = (type & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY)) != 0;

            if (noPath)
            {
                classification = "stranded";
                detail = "nopath";
                tail = Trinity::StringFormat("Bot '{}' is {:.0f} yd from the party with no walkable path back (path type {})",
                    farthest->GetName(), spread, uint32(type));
            }
            else
            {
                classification = "split";
                detail = "haspath";
                tail = Trinity::StringFormat("the farthest member is {:.0f} yd from the party but has a walkable path back", spread);
            }
        }
        else if (nb >= 2 && tank && tankToBody > splitYards)
        {
            classification = "split";
            detail = "tank_forward";
            tail = Trinity::StringFormat("the tank is {:.0f} yd ahead of the body's centroid", tankToBody);
        }
        else if (spread < cohereYards && (!tank || !tank->IsInCombat()))
        {
            classification = "cohered_idle";
            detail = "idle";
            tail = "the party stands together and nothing advances";
        }
        else
            continue;

        // Decision 1: the group's run, when this process drives one.
        BotDungeonMgr::RunStatus const* run = nullptr;
        for (BotDungeonMgr::RunStatus const& candidate : runs)
            if (candidate.Group == group->GetGUID())
            {
                run = &candidate;
                break;
            }

        uint32 const dungeonId = run ? run->DungeonId : 0;
        uint32 const stuckSeconds = getMSTimeDiff(state.ProgressMs, now) / 1000;

        std::string const measurement = Trinity::StringFormat(
            "{} member(s), spread {:.0f} yd, tank {:.0f} yd from the body, farthest {:.0f} yd, stuck {} s "
            "(tank in combat {}, has victim {}, fightable {}, fightable_near {}); {}",
            uint32(members.size()), spread, tankToBody, spread, stuckSeconds,
            (tank && tank->IsInCombat()) ? 1 : 0,
            (tank && tank->GetVictim()) ? 1 : 0,
            fightable, fightableNear, tail);

        std::string context = measurement;
        if (run)
            context += Trinity::StringFormat("; run {} pull(s), {} kill(s), {} death(s), pack '{}'",
                run->Pulls, run->Kills, run->Deaths, run->Pack);

        state.LastLogMs = now;
        state.ProgressMs = now;

        // One `Group.stuck.stuck` row per stuck, written by `RecordGroupStuck` (first sighting or repeat).
        Sighting sighting;
        sighting.Bot = tank ? tank : farthest;
        sighting.Group = group->GetGUID();
        sighting.Members = uint32(group->GetMembersCount());
        sighting.LfgDungeon = dungeonId;
        sighting.Measurement = measurement;
        RecordGroupStuck(mapId, classification, detail, context, &sighting);
    }
}

namespace
{
    /// The one `Group.stuck.stuck` row of a stuck group (`result` recorded, or refused for a kind outside the
    /// vocabulary).
    void EmitGroupStuck(uint32 mapId, std::string const& classification, std::string const& detail, std::string const& context,
        BotGroupStuckMgr::Sighting const* sighting, char const* result, bool known)
    {
        BotEvent ev("Group", "stuck", "stuck");
        if (sighting && sighting->Bot)
            ev.Bot(sighting->Bot);
        ev.By("framework");
        GroupJoinKey(ev, sighting ? sighting->Group : ObjectGuid::Empty,
            sighting ? GroupInstanceIdOf(sighting->Bot, mapId) : 0);
        ev.Str("result", result).Str("classification", classification).Str("detail", detail)
            .Str("measurement", sighting && !sighting->Measurement.empty() ? sighting->Measurement : context)
            .Bool("known", known).UInt("members", sighting ? sighting->Members : 0)
            .UInt("lfg_dungeon", sighting ? sighting->LfgDungeon : 0).UInt("map", mapId).Emit();
    }
}

bool BotGroupStuckMgr::RecordGroupStuck(uint32 mapId, std::string const& classification,
    std::string const& detail, std::string const& context, Sighting const* sighting)
{
    if (classification.empty() || detail.empty())
        return false;

    if (!IsKnownGroupStuckKind(classification, detail))
    {
        EmitGroupStuck(mapId, classification, detail, context, sighting, "refused", false);
        return false;
    }

    bool const firstSighting = _known.insert(MakeGroupStuckKey(mapId, classification, detail)).second;

    // One statement for both cases: the insert creates the row (occurrences = 1),
    // a duplicate counts the known kind up and refreshes its context. The `proof`
    // column is never assigned, and the duplicate branch freezes `context` once a
    // proof is set (the CHAR_UPS_BOT_PROBLEM rule).
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPS_BOT_GROUP_STUCK);
    stmt->setUInt32(0, mapId);
    stmt->setString(1, classification);
    stmt->setString(2, detail);
    stmt->setString(3, context);
    CharacterDatabase.Execute(stmt);

    EmitGroupStuck(mapId, classification, detail, context, sighting, "recorded", !firstSighting);

    return true;
}

bool BotGroupStuckMgr::RecordStrandedMember(uint32 mapId, std::string const& context, Player const* bot)
{
    Sighting sighting;
    sighting.Bot = bot;
    if (bot && bot->IsInWorld())
        sighting.LfgDungeon = GroupLfgDungeonOfMap(mapId, uint32(bot->GetMap()->GetDifficultyID()));
    if (bot && bot->GetGroup())
    {
        sighting.Group = bot->GetGroup()->GetGUID();
        sighting.Members = uint32(bot->GetGroup()->GetMembersCount());
    }
    return RecordGroupStuck(mapId, "stranded_member", "parked", context, &sighting);
}

std::vector<BotGroupStuckRow> BotGroupStuckMgr::GetStuckRows(bool fixed, uint32 limit)
{
    std::vector<BotGroupStuckRow> rows;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GROUP_STUCK_LIST);
    stmt->setBool(0, fixed);
    stmt->setUInt32(1, limit);
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();

            BotGroupStuckRow row;
            row.MapId          = fields[0].GetUInt32();
            row.Classification = fields[1].GetString();
            row.Detail         = fields[2].GetString();
            row.Context        = fields[3].GetString();
            row.Occurrences    = fields[4].GetUInt32();
            row.FirstSeen      = fields[5].GetString();
            row.LastSeen       = fields[6].GetString();
            row.Decision       = fields[7].GetString();
            row.Proof          = fields[8].IsNull() ? std::string() : fields[8].GetString();
            rows.push_back(std::move(row));
        } while (result->NextRow());
    }

    return rows;
}

bool BotGroupStuckMgr::MarkGroupStuckFixed(uint32 mapId, std::string const& classification,
    std::string const& detail, std::string& error)
{
    std::string const key = MakeGroupStuckKey(mapId, classification, detail);
    if (!_known.count(key))
    {
        error = Trinity::StringFormat("No stuck row for map {} / classification '{}' / detail '{}'.",
            mapId, classification, detail);
        return false;
    }

    CharacterDatabasePreparedStatement* update = CharacterDatabase.GetPreparedStatement(CHAR_UPD_BOT_GROUP_STUCK_FIXED);
    update->setUInt32(0, mapId);
    update->setString(1, classification);
    update->setString(2, detail);
    // Blocking execute: the caller is a command that reports the result, so the
    // next `.bots stuck group` read has to see the new `fixed` value.
    BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(update); });

    // Still "seen before" (the row stays as history): a recurrence is a debug
    // sighting, and the decision path stays open on a fixed row.
    _closed.insert(key);

    TC_LOG_INFO("bots", "Group stuck (map {}, classification '{}', detail '{}') marked fixed",
        mapId, classification, detail);
    return true;
}

bool BotGroupStuckMgr::SetGroupStuckDecision(uint32 mapId, std::string const& classification,
    std::string const& detail, std::string_view decision, std::string& error)
{
    std::string canonical;
    for (std::string_view known : BotMgr::GetProblemDecisions())
    {
        if (StringEqualI(decision, known))
        {
            canonical = std::string(known);
            break;
        }
    }

    if (canonical.empty())
    {
        error = Trinity::StringFormat("Unknown decision '{}' for map {} / classification '{}' / detail '{}'. Known decisions: {}.",
            decision, mapId, classification, detail, BotMgr::GetProblemDecisionNames());
        return false;
    }

    std::string const key = MakeGroupStuckKey(mapId, classification, detail);
    if (!_known.count(key))
    {
        error = Trinity::StringFormat("No stuck row for map {} / classification '{}' / detail '{}'.",
            mapId, classification, detail);
        return false;
    }

    CharacterDatabasePreparedStatement* update = CharacterDatabase.GetPreparedStatement(CHAR_UPD_BOT_GROUP_STUCK_DECISION);
    update->setString(0, canonical);
    update->setUInt32(1, mapId);
    update->setString(2, classification);
    update->setString(3, detail);
    // Blocking execute, like MarkGroupStuckFixed: the caller reports the result, so the
    // next read has to see the new value. `fixed` is untouched, and so is the
    // in-memory set: a decision changes what an operator concluded, not whether the
    // kind has been seen before.
    BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(update); });

    TC_LOG_INFO("bots", "Group stuck (map {}, classification '{}', detail '{}') is now '{}'",
        mapId, classification, detail, canonical);
    return true;
}
