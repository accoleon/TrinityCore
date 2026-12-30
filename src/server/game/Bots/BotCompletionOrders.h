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

#ifndef TRINITYCORE_BOT_COMPLETION_ORDERS_H
#define TRINITYCORE_BOT_COMPLETION_ORDERS_H

#include "Define.h"
#include <string>

class BotInstanceController;
class Player;
struct BotDungeonRun;

/// The end of a dungeon run: the kill book and its loot pass, the full clear, the completion and the ending phase. The state
/// it works on is the run's (`BotDungeonRun::KillBook`, `BotDungeonRun::End`), held by the instance's controller.
class TC_GAME_API BotCompletionOrders
{
public:
    using Run = BotDungeonRun;

    /// Load `world.instance_event_summoned` (map, entry, source_script): the bosses
    /// a run's full clear excludes, because the instance script summons them and no
    /// static spawn places them. Called once at world init (`BotMgr::Initialize`,
    /// beside the guide routes, for the same reason - the table is a fact about
    /// instance maps, not about a run), public for that call.
    static void LoadEventSummoned();

    /// Observe what the party is fighting into the run's kill book: every fightable creature of the instance within
    /// `Bot.Dungeon.KillBookRadius` of the run's march anchor is recorded once, by
    /// guid, with the entry and name it was first seen with. Throttled per run.
    static void ScanKillBook(Player* bot, Run& run, uint32 now);

    /// Credit the book's dead creatures: `run.Kills`, the `killed '<name>'` line,
    /// the guide's own `GuideKilled` entry, and the loot list. This *is* the kill
    /// book - the committed pack is credited like anything else in the
    /// book, and the assist's own pickups with it.
    static void CreditKillBook(Player* bot, Run& run);

    /// The party's own "everyone loots" over the book's credited corpses
    /// (`BotLootMgr::LootCreature`), throttled per run. A corpse the *assist's*
    /// fight left behind is looted like a pulled pack's, which is what makes the
    /// book's credit → loot → leave cover the last kill whatever killed it.
    static void LootKillBook(Player* bot, Run& run, uint32 now);

    /// The run's completion decision: a full clear minus
    /// the script's event-summoned bosses starts the ending phase. The finder's own
    /// completion is the fallback (a map with no boss list) and the clock for the
    /// grace that bounds a full clear that never comes, so a boss the party cannot
    /// reach cannot hold the instance for ever either.
    static void UpdateCompletion(BotInstanceController& controller, Player* bot, Run& run, uint32 now);

    /// The ending phase's own tick: hold while the last pack's loot window is
    /// open, then have every member leave the finder group and be returned out of
    /// the instance. The departure is started once - by whichever member ticks
    /// first after the wait is over.
    static void UpdateEnding(Player* bot, Run& run, uint32 now);

    /// The `Group.run.leave` row of \a bot giving its place in \a run up (`BotInstanceController::LeaveRun`).
    static void EmitRunLeave(Player* bot, Run const& run);

    /// The run's one `Group.run.end` row, written where the run's departure is started (the ending phase's
    /// end, the wipe policy's or the human leash's stand-down: the kills are final there and the members' `run.leave`
    /// rows follow), or by `EndRun` for a run that closed without one. No-op once written.
    static void WriteRunEnd(Run& run, std::string const& why, Player* by);

    /// What a run's summary line and its finder departure carry as the reason it
    /// ended: the ending phase's own words when it has them (a full clear, or the
    /// grace's bound on one), and the generic completion text otherwise.
    static std::string const& EndedReason(Run const& run);

private:
    /// The finder's own completion signal: the `LFG_STATE_FINISHED_DUNGEON` every
    /// member is flipped to on the tick of the final encounter's killing blow. No
    /// longer the trigger of the ending phase (that is `FullClear`) - it is the
    /// fallback for a map whose instance script has no boss list, and the clock for
    /// `Bot.Dungeon.CompletionGraceSeconds`.
    static bool IsRunFinished(Player* bot);

    /// Whether the run's dungeon is a *full clear*: every
    /// boss encounter the map's instance script knows is DONE, minus the ones the
    /// script summons - the map's `world.instance_event_summoned` rows, bosses
    /// whose creature no static spawn places and which a clientless party can never
    /// trigger. \a outDone, \a outTotal and \a outExcluded carry the numbers the
    /// decision was made on, for the log. False when the map's script has no boss
    /// list at all (the run cannot decide) and false while any required encounter
    /// is unfinished.
    static bool FullClear(Player* bot, uint32& outDone, uint32& outTotal, uint32& outExcluded);

    /// Start the ending phase: the run stops advancing but keeps its book alive, so
    /// the kill that completed the dungeon is still credited, logged and looted
    /// before the party leaves. \a reason is the completion's own words - it is
    /// what the summary and the finder departure carry.
    static void EnterEnding(Player* bot, Run& run, uint32 now, std::string const& reason, char const* endedBy = "finished");
};

#endif // TRINITYCORE_BOT_COMPLETION_ORDERS_H
