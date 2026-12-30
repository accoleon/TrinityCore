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

#include "BotCompletionOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotConfig.h"
#include "BotEncounter.h"
#include "BotEndChest.h"
#include "BotForcesOrders.h"
#include "BotGuideMgr.h"
#include "BotInstanceController.h"
#include "BotInstanceLog.h"
#include "BotLfgMgr.h"
#include "BotLootMgr.h"

namespace
{
    /// How often the kill book looks at the party's surroundings. A kill is
    /// credited from the corpse the book already recorded, so the scan only has
    /// to be faster than a creature's corpse stays: once a second.
    constexpr uint32 BOT_DUNGEON_BOOK_SCAN_MS = 1000;
    /// How often the credited corpses are looted. The pack's own loot window
    /// (`Bot.Dungeon.LootSeconds`) paces the *pack*; the book's loot pass is what
    /// covers a corpse the assist's fight left behind, and it runs on its own
    /// slower clock so a party does not re-open five loot views a tick.
    constexpr uint32 BOT_DUNGEON_LOOT_INTERVAL_MS = 1000;
    /// The reason a run's summary line carries when it ended *completed* rather than
    /// because the party walked out or the group fell apart. From the LFG state
    /// alone the two look identical: one is a finished dungeon, the other an
    /// abandoned one. Every ending this manager starts names its own reason
    /// (`Run::EndingReason` - a full clear, the finder's completion on a map with no
    /// boss list, or the grace's bound on a full clear that never came); this is the
    /// safety net for a run whose reason is somehow empty.
    constexpr char const* BOT_DUNGEON_ENDED_COMPLETE =
        "the dungeon's final encounter is done and the finder declared the run finished - the party left the finder group and the instance";

    /// One event-summoned boss of a map: the creature entry and the source that
    /// summons it (a script path and class, a `smart_scripts` row, or the reason
    /// the boss cannot be reached at all) - the provenance that makes the row
    /// checkable, the way every SQL fix row carries its own.
    struct EventSummonedBoss
    {
        uint32 Entry = 0;
        std::string Source;
    };

    /// The event-summoned bosses of every map that has rows in
    /// `world.instance_event_summoned` (map id -> the rows). Loaded once, read by
    /// `FullClear`.
    std::map<uint32, std::vector<EventSummonedBoss>> _eventSummoned;

    /// The event-summoned bosses of `mapId`, empty for a map with none.
    std::vector<EventSummonedBoss> const& EventSummoned(uint32 mapId);

    /// ... and their one-line rendering, for the completion lines: the map's own
    /// set, named, or the fact that the map has no row at all.
    std::string EventSummonedText(uint32 mapId);

    std::vector<EventSummonedBoss> const& EventSummoned(uint32 mapId)
    {
        static std::vector<EventSummonedBoss> const none;

        std::map<uint32, std::vector<EventSummonedBoss>>::const_iterator const it = _eventSummoned.find(mapId);
        return it == _eventSummoned.end() ? none : it->second;
    }

    std::string EventSummonedText(uint32 mapId)
    {
        std::vector<EventSummonedBoss> const& rows = EventSummoned(mapId);
        if (rows.empty())
            return "no row for this map: every boss its instance script knows has a static spawn";

        std::string text;
        for (EventSummonedBoss const& row : rows)
        {
            if (!text.empty())
                text += "; ";
            text += Trinity::StringFormat("{} ({})", row.Entry, row.Source);
        }

        return text;
    }
}

bool BotCompletionOrders::IsRunFinished(Player* bot)
{
    return uint8(sLFGMgr->GetState(bot->GetGUID())) == lfg::LFG_STATE_FINISHED_DUNGEON;
}

void BotCompletionOrders::EnterEnding(Player* bot, Run& run, uint32 now, std::string const& reason, char const* endedBy)
{
    run.Ending = true;
    run.End.EndingMs = now ? now : 1;
    run.End.EndingReason = reason;

    // The run's one `run.end` row is written when it closes (`EndRun`: the last kill is credited during the
    // ending phase); the decision is latched here and this row marks the ending phase's start.
    run.End.EndedBy = endedBy;
    RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "ending").Str("ended_by", run.End.EndedBy)
        .Str("why", reason).UInt("ending_s", uint32(std::max(0, sBotConfig->Dungeon.EndingSeconds)))
        .Emit();
}

void BotCompletionOrders::UpdateEnding(Player* bot, Run& run, uint32 now)
{
    if (run.End.Departed)
        return;

    // The killing blow is credited, logged and looted by `UpdatePack`, the
    // caller's own call, for `Bot.Dungeon.LootSeconds` exactly as for any other
    // pack: `run.Pack` empties when that window is over. Only then does the
    // departure's own grace start.
    if (!run.Pack.empty())
        return;

    uint32 const endingMs = uint32(std::max(0, sBotConfig->Dungeon.EndingSeconds)) * 1000u;
    if (endingMs && now - run.End.EndingMs < endingMs)
        return;

    Group* const group = bot->GetGroup();
    if (!group || BotEndChest::PartyLoots(group, bot->GetMap()))
        return;

    ObjectGuid const groupGuid = run.Group;
    uint32 const mapId = run.MapId;

    std::vector<ObjectGuid> members;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && member->IsInWorld() && member->GetMapId() == mapId)
            members.push_back(member->GetGUID());
    }

    if (members.empty())
        return;

    run.End.Departed = true;

    WriteRunEnd(run, EndedReason(run), bot);
    RunBlockRow("leave", bot, run.DungeonId, groupGuid, run.InstanceId).Str("result", "ending_over")
        .Str("why", EndedReason(run)).UInt("members", members.size()).Str("to", "entry").Emit();

    // The departure, reused rather than reinvented: the core's own roll-out
    // (`Group::RemoveMember` -> `LFGMgr::LeaveLfg` + the teleport out, with no
    // deserter), and the return-home path for bots a roll-out
    // left stranded on an instance map (`SendBotOutOfInstance`, which the roll-out
    // itself cannot do for a bot that never entered through an entry point). It is
    // the same path the finder janitor's own teardown uses. `run` must not be
    // touched after this call - a member's next tick may close the run. The reason
    // the run left is its own: a full clear and the finder's completion are not the
    // same thing and the summary must say which one happened.
    sBotLfgMgr->QueueLeaveDungeonRun(groupGuid, members, EndedReason(run));
}

void BotCompletionOrders::ScanKillBook(Player* bot, Run& run, uint32 now)
{
    if (run.KillBook.BookScanMs && now - run.KillBook.BookScanMs < BOT_DUNGEON_BOOK_SCAN_MS)
        return;

    run.KillBook.BookScanMs = now ? now : 1;

    float const radius = std::max(0.0f, sBotConfig->Dungeon.KillBookRadius);
    if (radius <= 0.0f)
        return;

    // Observed from the party's march anchor, not from this tick's bot: this runs
    // for every member in turn, and the anchor is where the party *is* - the same
    // point `PickNextPack` searches from (a human in the party is the centre).
    Player* anchor = ObjectAccessor::FindConnectedPlayer(run.Tank);
    if (!anchor || anchor->GetMapId() != run.MapId)
        anchor = bot;

    struct BookScanCheck
    {
        Player* Bot;
        float X;
        float Y;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || !IsFightableHostile(Bot, creature))
                return false;

            return BotDungeonPackMath::InRadius2D(creature->GetPositionX(), creature->GetPositionY(), X, Y, RadiusSq);
        }
    } check{ bot, anchor->GetPositionX(), anchor->GetPositionY(), radius * radius };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(anchor->GetPositionX(), anchor->GetPositionY(), bot->GetMap(), searcher, radius);

    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        if (!creature)
            continue;

        // First sighting wins: the book keeps the entry and the name the creature
        // had when the party met it, and a creature that changed entry under the
        // party (Stratholme's Dathrohan -> Balnazzar) stays one book row.
        // The book entry is on the creature's `pull.kill` row (`booked`), not a row of its own.
        if (run.KillBook.Book.emplace(creature->GetGUID(), Run::KillBookState::BookEntry{ creature->GetEntry(), creature->GetName() }).second)
            run.KillBook.UncountedMap = nullptr;
    }
}

void BotCompletionOrders::CreditKillBook(Player* bot, Run& run)
{
    Map* const map = bot->GetMap();
    if (uint32 const changes = BotEncounter::CreatureChangesOn(map); run.KillBook.UncountedMap != map || run.KillBook.UncountedChanges != changes)
    {
        run.KillBook.UncountedMap = map;
        run.KillBook.UncountedChanges = changes;
        run.KillBook.Uncounted.clear();
        std::erase_if(run.KillBook.Book, [&run, map](std::pair<ObjectGuid const, Run::KillBookState::BookEntry> const& entry)
        {
            if (run.KillBook.BookCounted.contains(entry.first))
                return false;

            // The creature left the world without the party seeing a corpse: nothing
            // to credit and nothing to loot. *Not* credited - crediting a creature
            // the party can no longer see would count a scripted despawn as a kill; a creature that is no longer there is not
            // evidence of a kill, and the book is what the completion reads.
            Creature* const creature = map->GetCreature(entry.first);
            if (creature)
                run.KillBook.Uncounted.push_back(creature);
            return !creature;
        });
    }

    std::erase_if(run.KillBook.Uncounted, [bot, &run](Creature* creature)
    {
        if (creature->IsAlive())
            return false;

        ObjectGuid const guid = creature->GetGUID();
        // Once per creature for the whole run: a creature that respawns under the
        // party is reaped again but is still one kill ("831 killed" after three
        // pulls is what counting death *events* reads like).
        run.KillBook.BookCounted.insert(guid);
        ++run.Kills;

        // The guide's own progress: a `kill` step the guide names is done the
        // moment its creature entry dies, whatever pulled it - the guide's own
        // target, a body that walked into the party, or the assist's own pick.
        run.Walk.GuideKilled.insert(creature->GetEntry());

        run.KillBook.Lootable.insert(guid);

        RunRow("pull", "kill", bot, run.Group, run.InstanceId).UInt("entry", creature->GetEntry())
            .Str("name", creature->GetName()).Str("guid", guid.ToString()).UInt("spawn_id", creature->GetSpawnId())
            .UInt("kill_n", run.Kills).Bool("booked", true).Bool("lootable", creature->HasDynamicFlag(UNIT_DYNFLAG_LOOTABLE))
            .Bool("in_pack", std::find(run.Pack.begin(), run.Pack.end(), guid) != run.Pack.end()).Emit();
        return true;
    });
}

void BotCompletionOrders::LootKillBook(Player* bot, Run& run, uint32 now)
{
    // No creature of a keystone run drops loot.
    if (bot->GetMap()->GetDifficultyID() == DIFFICULTY_MYTHIC_KEYSTONE)
        run.KillBook.Lootable.clear();

    if (run.KillBook.Lootable.empty())
        return;

    if (run.KillBook.LootScanMs && now - run.KillBook.LootScanMs < BOT_DUNGEON_LOOT_INTERVAL_MS)
        return;

    run.KillBook.LootScanMs = now ? now : 1;

    // The pass is run by whichever member ticked first, and that member is not
    // necessarily the one standing next to the corpse: the looter of each corpse is
    // the nearest *alive* member of the party on the run's map, so a kill the
    // assist's fight left behind is still looted (a socket-less bot's loot is
    // silent - the line below is the only record of it).
    Group* const group = bot->GetGroup();
    std::vector<Player*> members;
    if (group)
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (member && member->IsInWorld() && member->IsAlive() && member->GetMapId() == run.MapId)
                members.push_back(member);
        }

    if (members.empty())
        return;

    for (std::set<ObjectGuid>::iterator it = run.KillBook.Lootable.begin(); it != run.KillBook.Lootable.end();)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, *it);
        if (!creature || creature->IsAlive())
        {
            it = run.KillBook.Lootable.erase(it);
            continue;
        }

        // The loot's own gate decides *who* may take a corpse
        // (`Player::isAllowedToLoot` - a group's round-robin owner, a master looter,
        // the loot's own recipient), so every member is offered it, nearest first,
        // and the first the gate lets through takes it. A corpse none of them may
        // take stays in the list until it despawns (and a corpse with no loot at all
        // - The Stockade's trash and its two other bosses carry `LootID = 0` in the
        // shipped data - is simply attempted again until it is gone).
        std::vector<Player*> byDistance = members;
        std::sort(byDistance.begin(), byDistance.end(), [creature](Player* left, Player* right)
        {
            return left->GetDistance(creature) < right->GetDistance(creature);
        });

        Player* looter = nullptr;
        for (Player* const member : byDistance)
            if (sBotLootMgr->LootCreature(member, creature))
            {
                looter = member;
                break;
            }

        if (!looter)
        {
            ++it;
            continue;
        }

        BotEvent("Items", "loot", "looted").Bot(looter).Str("from", "dungeon").UInt("entry", creature->GetEntry())
            .UInt("guid", creature->GetGUID().GetCounter()).Str("name", creature->GetName()).UInt("quest", 0)
            .UInt("item", 0).Emit();
        it = run.KillBook.Lootable.erase(it);
    }
}

bool BotCompletionOrders::FullClear(Player* bot, uint32& outDone, uint32& outTotal, uint32& outExcluded)
{
    outDone = outTotal = outExcluded = 0;

    Map* const map = bot->GetMap();
    InstanceMap* const instance = map ? map->ToInstanceMap() : nullptr;
    if (!instance)
        return false;

    InstanceScript* const script = instance->GetInstanceScript();
    if (!script)
        return false;

    uint32 const encounters = script->GetEncounterCount();
    if (!encounters)
        return false;

    // The reference's own rule (Voidspark's `BotSnapshotBuilder`): "every decided
    // boss is DONE (full clear)", an encounter the script has never decided
    // (`TO_BE_DECIDED`) not being required, and a boss the script *summons*
    // excluded from the count instead of holding the run at "not done" for ever
    // ("a clientless bot squad can never trigger the summon event"). The exclusion
    // list is data here - `world.instance_event_summoned` - not a
    // per-dungeon C++ override, and the count is what the mechanism consumes: a map
    // whose rows do not cover every unkillable encounter simply never reports a
    // full clear, which is the safe direction (the run keeps clearing).
    //
    // A raid finder instance holds one wing of the raid: the encounters of the
    // other wings are never reachable there, and its script holds them shut
    // (`CheckRequiredBosses` false while they are not DONE). Such an encounter is
    // not counted, so the wing's own bosses are the whole count; a wing boss
    // gated on the one before it opens when that one dies, and is counted again
    // from then on.
    bool const wingOnly = instance->IsLFR();
    uint32 decided = 0;
    uint32 done = 0;
    for (uint32 i = 0; i < encounters; ++i)
    {
        EncounterState const state = script->GetBossState(i);
        if (state == TO_BE_DECIDED)
            continue;

        if (wingOnly && state != DONE && !script->CheckRequiredBosses(i))
            continue;

        ++decided;
        if (state == DONE)
            ++done;
    }

    if (!decided)
        return false;

    uint32 excluded = uint32(EventSummoned(bot->GetMapId()).size());
    if (excluded > decided)
        excluded = decided;

    outDone = done;
    outTotal = decided;
    outExcluded = excluded;

    return (decided - done) <= excluded;
}

void BotCompletionOrders::UpdateCompletion(BotInstanceController& controller, Player* bot, Run& run, uint32 now)
{
    uint32 done = 0;
    uint32 total = 0;
    uint32 excluded = 0;
    bool const reached = FullClear(bot, done, total, excluded);
    run.End.BossDone = done;
    run.End.BossTotal = total;

    // A run with a real player in it is *hers* to end, through the finder's own UI:
    // the completion is still read (it is the run's own book, and the numbers are
    // what the log is for) but the departure is never taken for her - the same gate
    // `IsDrivingRun` applies to a finished state, kept here because this decision
    // is read while the run is still in the `dungeon` state.
    Group* const group = bot->GetGroup();
    if (!group || GroupHasRealPlayer(group))
        return;

    if (reached)
    {
        if (!done)
        {
            // Nothing to clear: every boss encounter this map's script knows is one
            // it summons, so a clientless party can never progress here at all.
            // Named as what it is - the run leaves at once rather than standing in
            // an instance it cannot clear - and the line does not pretend that a
            // full clear happened.
            EnterEnding(bot, run, now, Trinity::StringFormat(
                "every boss encounter this map's instance script knows is one it summons ({} of {}, all event-summoned for "
                "map {}: {}) - a clientless party has nothing it can clear here, so the run leaves at once",
                excluded, total, run.MapId, EventSummonedText(run.MapId)));
            return;
        }

        // A keystone is complete with its enemy forces: the party goes on for those that are missing.
        if (BotForcesOrders::GoesOn(controller, run, bot))
            return;

        EnterEnding(bot, run, now, Trinity::StringFormat(
            "the run's own book declared the dungeon a *full clear* - every boss encounter the map's instance script knows "
            "is DONE ({} of {}, the {} the script summons excluded as event-summoned for map {}: {})",
            done, total, excluded, run.MapId, EventSummonedText(run.MapId)));
        return;
    }

    if (!IsRunFinished(bot))
        return;

    // The finder's own completion - the final encounter's killing blow flipped
    // every member to `FINISHED_DUNGEON` - is *not* the decision any more: a run
    // whose final encounter died first keeps clearing until its own full clear. It
    // stays the fallback for a map the run cannot decide, and the clock for the
    // bound below.
    if (!run.End.FinderFinishedMs)
    {
        run.End.FinderFinishedMs = now ? now : 1;

        // A map whose instance script has no boss list cannot be decided by the
        // run at all, so the finder's own completion is the only completion there
        // is - the finder's completion trigger, kept for those maps rather than
        // holding them for ever.
        if (!total)
        {
            EnterEnding(bot, run, now,
                "the finder declared the dungeon complete on its last encounter's killing blow and this map's instance "
                "script carries no boss list, so the finder's own completion is all the run can decide a completion with",
                "finder_complete");
            return;
        }
    }

    if (!run.End.FinderFinishedLogged && total)
    {
        run.End.FinderFinishedLogged = true;
        // The finder's completion while the run's own full clear is not reached does not end the run; it
        // is a drive fact (the run keeps advancing), and its counts go on the run's `run.end` too.
        RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "finder_complete").UInt("done", done)
            .UInt("total", total).UInt("excluded", excluded).Emit();
    }

    uint32 const graceMs = uint32(std::max(0, sBotConfig->Dungeon.CompletionGraceSeconds)) * 1000u;
    if (!graceMs || !run.End.FinderFinishedMs || now - run.End.FinderFinishedMs < graceMs)
        return;

    EnterEnding(bot, run, now, Trinity::StringFormat(
        "the finder declared the dungeon complete on its last encounter's killing blow and the run kept clearing for {} s "
        "without reaching its own full clear - {} of {} boss encounter(s) done on map {} ({} excluded as event-summoned: {}) "
        "- so the party leaves rather than holding the instance (Bot.Dungeon.CompletionGraceSeconds)",
        graceMs / 1000, done, total, run.MapId, excluded, EventSummonedText(run.MapId)), "finder_complete");
}

void BotCompletionOrders::EmitRunLeave(Player* bot, Run const& run)
{
    RunBlockRow("leave", bot, run.DungeonId, run.Group, run.InstanceId).Str("result", "left_run").Str("to", "map")
        .UInt("to_map", bot->GetMapId()).Emit();
}

std::string const& BotCompletionOrders::EndedReason(Run const& run)
{
    static std::string const generic = BOT_DUNGEON_ENDED_COMPLETE;
    return run.End.EndingReason.empty() ? generic : run.End.EndingReason;
}

void BotCompletionOrders::WriteRunEnd(Run& run, std::string const& why, Player* by)
{
    if (run.End.EndWritten)
        return;
    run.End.EndWritten = true;

    // One `run.end` per run, written by the member whose tick ended it (no bot when the sweep closes it). `ended_by`
    // is the decision latched where the end was decided; a run that closed with none latched lost its party.
    std::string const endedBy = run.End.EndedBy.empty() ? (run.Ending ? "finished" : "party_gone") : run.End.EndedBy;
    if (Map* const map = by ? by->FindMap() : nullptr; map && map->GetInstanceId() == run.InstanceId && map->GetBotInstanceLog())
        map->GetBotInstanceLog()->KeystoneRunEnd(endedBy);
    uint32 const ranSeconds = run.StartedMs ? getMSTimeDiff(run.StartedMs, getMSTime()) / 1000 : 0;
    RunBlockRow("end", by, run.DungeonId, run.Group, run.InstanceId)
        .Str("ended_by", endedBy)
        .Str("why", why).UInt("pulls", run.Pulls).UInt("deaths", run.Deaths).UInt("seconds", ranSeconds)
        .UInt("killed", run.Kills).UInt("done", run.End.BossDone).UInt("total", run.End.BossTotal)
        .UInt("wipes", run.WipeWatch.WipeRecoveries).Emit();
}

void BotCompletionOrders::LoadEventSummoned()
{
    _eventSummoned.clear();

    QueryResult result = WorldDatabase.Query("SELECT map, entry, source_script FROM instance_event_summoned");
    if (!result)
    {
        BotEvent("Debug", "startup", "event_summoned").By("framework").UInt("rows", 0).UInt("maps", 0).Emit();
        return;
    }

    uint32 rows = 0;
    do
    {
        Field* const fields = result->Fetch();
        uint32 const mapId = fields[0].GetUInt32();
        uint32 const entry = fields[1].GetUInt32();
        std::string const source = fields[2].IsNull() ? std::string() : fields[2].GetString();
        if (!mapId || !entry)
            continue;

        _eventSummoned[mapId].push_back(EventSummonedBoss{ entry, source });
        ++rows;
    } while (result->NextRow());

    BotEvent("Debug", "startup", "event_summoned").By("framework").UInt("rows", rows).UInt("maps", _eventSummoned.size()).Emit();

    for (std::pair<uint32 const, std::vector<EventSummonedBoss>> const& map : _eventSummoned)
        BotEvent("Debug", "startup", "event_summoned_map").By("framework").UInt("map", map.first).UInt("bosses", map.second.size())
            .Str("text", EventSummonedText(map.first)).Emit();
}
