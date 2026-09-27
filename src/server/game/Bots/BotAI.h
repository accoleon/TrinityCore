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

#ifndef TRINITYCORE_BOT_AI_H
#define TRINITYCORE_BOT_AI_H

#include "ObjectGuid.h"
#include "PlayerAI.h"

class Player;

/// PlayerAI-driven controller for a server-side bot.
///
/// This is the per-bot AI loop referenced in the roadmap: it runs from the
/// regular `Player::Update()` -> `Unit::AIUpdateTick()` path, so a bot is
/// ticked exactly like any other in-world player.
///
/// The current behaviour is deliberately minimal:
///   * a bot that stands inside an instance its own guide route does not belong
///     `BotQuestMgr::HoldsRouteInInstance`: the quest controller freezes the
///     route there, so following the party is what is left to do).
///
/// The follow target is re-evaluated every tick, so the bot reacts to being
/// invited/removed from a group, a leader change, the leader logging out, and
class TC_GAME_API BotAI : public PlayerAI
{
public:
    explicit BotAI(Player* player);

    void UpdateAI(uint32 diff) override;

private:
    void StartFollow(Unit* target);
    void StopFollow();


    /// Behaviour for a bot that stands inside an instance its guide route does
    /// not belong to (roadmap item 49; `BotQuestMgr::HoldsRouteInInstance` froze
    void UpdateInstanceParty();

    /// General, goal-independent corpse recovery. Returns true while the bot is
    /// dead/a ghost (the caller must skip everything else); false once alive.
    bool HandleCorpseRecovery(uint32 diff);

    ObjectGuid _followTarget;
    bool _following = false;
    /// is logged, so a dungeon session produces one line, not one per tick.
    int8 _instancePartyState = -1;
    /// Start of the current death/ghost recovery, 0 when alive.
    uint32 _corpseRecoveryStartMs = 0;
    /// Next scheduled equipment repair check.
    uint32 _nextRepairCheckMs = 0;
    /// Next scheduled "sell what we do not wear" sweep (`Bot.AutoSell.Interval`).
    uint32 _nextSurplusSweepMs = 0;
    /// Next scheduled Chromie Time check (`Bot.ChromieTime.Expansion`).
    uint32 _nextChromieTimeCheckMs = 0;
};

#endif // TRINITYCORE_BOT_AI_H
