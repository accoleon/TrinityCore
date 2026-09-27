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
///   * a bot that is a member of a group follows the group's *real* player -
///     the group leader when it is one, otherwise the first member whose
///     session is not a bot (an LFG fill is led by one of its bots, and
///     following that bot would freeze the whole party);
///   * a bot that is not grouped, is dead, is off-world, or is a bot-led
///     group's own leader with no real player in the party stays idle;
///   * a bot that stands inside an instance its own guide route does not belong
///     to follows that same target *whatever its goal* (see
///     `BotQuestMgr::HoldsRouteInInstance`: the quest controller freezes the
///     route there, so following the party is what is left to do).
///
/// The follow target is re-evaluated every tick, so the bot reacts to being
/// invited/removed from a group, a leader change, the leader logging out, and
/// the target moving to another map.
class TC_GAME_API BotAI : public PlayerAI
{
public:
    explicit BotAI(Player* player);

    void UpdateAI(uint32 diff) override;

private:
    void StartFollow(Unit* target);
    void StopFollow();

    /// Which player the bot walks behind, or nullptr when there is none. The
    /// group's leader when it is a real player, else the party's first real
    Player* ResolveFollowTarget();

    /// Follow `ResolveFollowTarget()` when it is online and on the bot's own
    /// map. Shared by the `Leveling` goal and by the in-instance party
    /// behaviour, so both paths keep one definition of "who we follow"; stops
    /// following in every other case.
    /// @return the player it follows, or nullptr when there is none on this map.
    Player* FollowPartyAnchor();

    /// The in-instance party's anchor: `ResolveFollowTarget()` validated (the
    /// follow layer is enabled, the anchor is online and on the bot's own map),
    /// **without** touching the movement generator. `FollowPartyAnchor()` and the
    /// assist both start from this, so "who we follow" stays one definition.
    /// @return the anchor, or nullptr when there is nobody to follow here.
    Player* ResolvePartyAnchor();

    /// cannot pull, and the target it picks is kept across ticks (`_assistTarget`)
    /// instead of being re-decided every tick.
    /// @return true while it holds a target: the caller must not re-issue the
    ///         follow then, because the chase owns the movement generator.
    bool UpdatePartyAssist(Player* anchor);


    /// Whether `target` is an enemy the assist may keep: alive, attackable for


    ///
    /// @return true while the bot must hold its swing on `target`.
    bool AssistHoldsForThreat(Unit* target, Player* anchor);

    /// Stop the swing the assist itself started, without letting go of the
    /// target it picked (`UpdatePartyAssist`'s ceiling does exactly this and
    /// then re-checks the next tick).
    void StopAssistAttack();

    /// Drop the assist target, and stop the attack only when the victim is the
    /// one the assist itself started - never the quest controller's or the
    /// rotation's own self-defence victim.
    void StopPartyAssist();

    /// Behaviour for a bot that stands inside an instance its guide route does
    /// not belong to (roadmap item 49; `BotQuestMgr::HoldsRouteInInstance` froze
    /// the route): be a party member. It follows the party's real player whatever
    /// its goal is, and when there is no member to follow - no group at all, an
    /// all-bot party's own leader, or a target on another map - it holds where
    void UpdateInstanceParty();

    /// General, goal-independent corpse recovery. Returns true while the bot is
    /// dead/a ghost (the caller must skip everything else); false once alive.
    bool HandleCorpseRecovery(uint32 diff);

    ObjectGuid _followTarget;
    bool _following = false;
    /// The chase angle the running follow was started with (`StartFollow`). The
    /// party's arc has one slot per follower, so a follower whose slot moved -
    /// a member joined or left the group - is re-issued its chase angle.
    float _followSlotAngle = 0.0f;
    /// What the last in-instance tick logged: -1 nothing yet, 0 no member to
    /// follow (holding position), 1 following one. Only the *transition*
    /// is logged, so a dungeon session produces one line, not one per tick.
    int8 _instancePartyState = -1;
    ObjectGuid _assistTarget;
    /// When `_assistTarget` was picked (`Bot.Assist.WaitForAttack` is measured
    /// from here, not from the mob's or the party's combat state, so the count
    /// starts when this follower actually joined the fight).
    uint32 _assistTargetSinceMs = 0;
    /// What the last threat check decided: true while the bot holds its swing on
    /// `_assistTarget` because of the ceiling. Only the *transition* is logged,
    bool _assistThreatHold = false;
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
