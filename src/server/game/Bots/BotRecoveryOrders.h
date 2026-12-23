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

#ifndef TRINITYCORE_BOT_RECOVERY_ORDERS_H
#define TRINITYCORE_BOT_RECOVERY_ORDERS_H

#include "BotDungeonMgr.h"
#include "Define.h"
#include <optional>

class BotInstanceController;
class InstanceMap;
class Player;

/// The recovery lane of the instance's order board: a party member's death and a wipe. The controller keeps the run's
/// cleared route (the leader's walked positions, `Run::Recovery.Route`), latches a wipe (`Bot.Dungeon.WipeDeaths` inside
/// `Bot.Dungeon.WipeWindowSeconds`) and ends a run that cannot recover (`Bot.Dungeon.WipeRecoverySeconds`,
/// `Bot.Dungeon.WipeMaxRecoveries`), and gives each member one recovery order (`BotOrder::RecoveryFields`):
/// - a dead member: its call (`BotRecoveryRules::DecideDeath`) - wait for a battle resurrection, wait for a resurrection
///   after the fight, or release to the entrance; the corpse's own tick (`BotAI::HandleDungeonDeath`) carries it out;
/// - a member that released: run back along the cleared route to the regroup point, one route leg at a time;
/// - a living member, once the fight is over: walk to the regroup point and hold there.
/// The regroup point is the living party's leader after a member's death, and the route a stretch before the wiped pull
/// after a wipe. The party resumes (`BotRecoveryRules::ResumeState`) once every member stands there alive, rebuffed and
/// topped up; the puller's pull is held until then.
class TC_GAME_API BotRecoveryOrders
{
public:
    /// The controller's tick: every run of the instance.
    static void Plan(BotInstanceController& controller, InstanceMap* map);
    /// \a bot's tick (`BotDungeonMgr::UpdateBot`, the controller held, \a bot alive): carries out its open recovery order.
    /// Returns true while the order owns the bot's movement (the run-back, the regroup hold).
    static bool Execute(BotInstanceController& controller, Player* bot, BotDungeonMgr::Run& run, uint32 now, bool movementOverridden);
    /// The controller's call for \a bot's corpse (`BotRecoveryRules::DeathCall`), or none when no run decides it.
    static std::optional<uint8> DeathCallOf(Player* bot);
    /// Whether the recovery owns \a bot's movement and target (`BotRecoveryRules::OwnsMember`). The party layer asks it before
    /// it re-acquires a target (`BotAI::UpdatePartyAssist`) or walks a member back to the puller (`BotAI::UpdateInstanceParty`).
    static bool Owns(Player* bot);
    /// The run's roster on its map this tick, and a member's death: the wipe latch's book (`BotDungeonMgr::SyncRun`).
    static void NoteRoster(BotDungeonMgr::Run& run, uint32 members, uint32 dead);
    static void NoteDeath(BotDungeonMgr::Run& run, ObjectGuid const& member, uint32 now);
    /// \a member lives again: its deaths leave the wipe window.
    static void NoteRaised(BotDungeonMgr::Run& run, ObjectGuid const& member);
    /// Ends the run's wipe and recovery without a resume (a staged start moved the party); the cleared route stays.
    static void Reset(BotDungeonMgr::Run& run);

private:
    /// One run's recovery tick. Returns false when the run was handed to the finder's leave (\a run is gone).
    static bool PlanRun(BotInstanceController& controller, InstanceMap* map, BotDungeonMgr::Run& run, uint32 now);
    /// The wipe latch and the run's recovery bound (`Bot.Dungeon.WipeRecoverySeconds`, `Bot.Dungeon.WipeMaxRecoveries`).
    /// Returns true when the run was handed to the finder's leave.
    static bool UpdateWipeLatch(BotDungeonMgr::Run& run, Player* voice, uint32 now);
};

#endif // TRINITYCORE_BOT_RECOVERY_ORDERS_H
