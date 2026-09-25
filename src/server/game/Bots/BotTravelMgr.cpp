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

#include "BotTravelMgr.h"
#include "Config.h"
#include "Duration.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "PathGenerator.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include <cmath>
#include <string>

namespace
{
    /// Fallback run speed (yd/s) when the bot's own speed is unusable (rooted,
    /// deeply slowed). The core's own player base run speed is 7 yd/s.
    constexpr float MIN_RUN_SPEED = 0.5f;

    /// Ground-mount speed as a multiple of the bot's own run speed: +60 %
    /// (Apprentice Riding). This is the same figure LibRover prices: its run is
    /// 7 yd/s and its ground mount 11.2 yd/s = 7 x 1.6.
    constexpr float MOUNT_SPEED_MULTIPLIER = 1.6f;

    /// Time (in seconds) to summon the mount before it can move. LibRover's
    /// `COST_MOUNTUP = 2`.
    constexpr float MOUNT_UP_SECONDS = 2.0f;

    /// Level from which a mount is reachable (Apprentice Riding). This slice does
    /// not summon anything, so the level is the whole availability rule; the
    /// executor slice adds the riding skill / carried mount checks.
    constexpr uint8 MOUNT_MIN_LEVEL = 10;

    /// Hearthstone: spell 8690, cast by the item every character starts with.
    constexpr uint32 HEARTHSTONE_SPELL_ID = 8690;
    constexpr uint32 HEARTHSTONE_ITEM_ID = ITEM_HEARTHSTONE;

    /// Hearthstone cast time (seconds) used when the spell data cannot be read.
    /// The live cast time comes from `SpellInfo::CalcCastTime` when available,
    /// which is what the log reports; this only guards against missing DB2 data.
    constexpr float HEARTH_CAST_SECONDS = 10.0f;

    /// Zygor's deliberate hearthstone price (`LibRover`'s `hearthlink.cost = 55`),
    /// tuned so a hearth does not beat a short taxi even though it teleports. It
    /// is added on top of the cast time and of the walk from the bind.
    constexpr float HEARTH_PRICE_SECONDS = 55.0f;

    /// How much closer to the homebind than to the bot the destination has to be
    /// for a hearth to be worth pricing at all (yards). A hearth that only saves
    /// a few steps is pure waste, so the mode is dropped below this gain.
    constexpr float HEARTH_MIN_GAIN_YD = 100.0f;

    /// The note of a mode priced off a fallback great-circle distance.
    constexpr char const* APPROX_NOTE = "approx: great-circle distance, no mmaps path";

    std::string FormatMode(char const* name, BotTravelModeEstimate const& mode)
    {
        std::string text(name);
        if (mode.IsReady())
            text += " " + std::to_string(uint32(mode.Seconds + 0.5f)) + " s";
        else
            text += " n/a";

        if (!mode.Note.empty())
            text += " (" + mode.Note + ")";

        return text;
    }
}

BotTravelMgr* BotTravelMgr::instance()
{
    static BotTravelMgr instance;
    return &instance;
}

void BotTravelMgr::Load()
{
    if (_loaded)
        return;
    _loaded = true;

    // The cast time is read from the spell data instead of being hardcoded: the
    // hearthstone is item-driven, so both the spell and its item are reported,
    // and a build whose DB2 spell data is missing falls back to the constant.
    SpellInfo const* hearthInfo = sSpellMgr->GetSpellInfo(HEARTHSTONE_SPELL_ID, DIFFICULTY_NONE);
    uint32 const castMs = hearthInfo ? hearthInfo->CalcCastTime() : 0;
    _hearthCastSeconds = castMs ? float(castMs) / float(IN_MILLISECONDS) : HEARTH_CAST_SECONDS;

        MOUNT_SPEED_MULTIPLIER, MOUNT_MIN_LEVEL, MOUNT_UP_SECONDS, HEARTHSTONE_SPELL_ID, HEARTHSTONE_ITEM_ID,
}

bool BotTravelMgr::EstimatesEnabled() const
{
    return sConfigMgr->GetBoolDefault("Bot.Travel.Estimates", true);
}

float BotTravelMgr::MeasurePathLength(Player* bot, float srcX, float srcY, float srcZ, WorldLocation const& dest,
    bool& approximate) const
{
    approximate = false;

    Position const src(srcX, srcY, srcZ);
    float const direct = src.GetExactDist(dest);

    // The core's own pathfinder, on the bot's map: exactly the path the movement
    // generators would walk (navmesh polygons, terrain shortcuts, ...).
    if (bot->GetMap())
    {
        PathGenerator path(bot);
        if (path.CalculatePath(srcX, srcY, srcZ, dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ()))
        {
            PathType const type = path.GetPathType();

            // A shortcut / "not using path" result is a straight line to the
            // destination, i.e. no better than the great-circle fallback, and an
            // unfinished path is a lower bound; only a real polygon path is
            // reported as measured.
            if (!(type & (PATHFIND_NOPATH | PATHFIND_BLANK | PATHFIND_SHORTCUT | PATHFIND_SHORT | PATHFIND_NOT_USING_PATH)))
                return path.GetPathLength();
        }
    }

    approximate = true;
    return direct;
}

{
    BotTravelEstimate estimate;
    estimate.Destination = dest;
    if (!bot)
        return estimate;

    // The speed the server would actually move this bot with (run speed plus its
    // speed auras, in yd/s). A mounted bot is divided back down to its on-foot
    // figure, so the walk mode stays the walk mode and the mount mode applies the
    // mounted multiplier exactly once.
    if (runSpeed < MIN_RUN_SPEED)
        runSpeed = MIN_RUN_SPEED;

    WorldLocation const& homebind = bot->m_homebind;
    bool const destOnBotMap = dest.GetMapId() == bot->GetMapId();

    // Walk and mount: both need the bot and the destination on one map, so they
    // share the cross-map verdict.
    if (!destOnBotMap)
    {
        std::string const note = "destination on map " + std::to_string(dest.GetMapId())
            + ", bot on map " + std::to_string(bot->GetMapId());
        estimate.Walk.State = BotTravelState::DifferentMap;
        estimate.Walk.Note = note;
        estimate.Mount.State = BotTravelState::DifferentMap;
        estimate.Mount.Note = note;
    }
    else
    {
        bool approximate = false;
        float const pathLength = MeasurePathLength(bot, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
            dest, approximate);
        estimate.PathLength = pathLength;
        estimate.Approximate = approximate;

        estimate.Walk.State = BotTravelState::Ready;
        estimate.Walk.Seconds = pathLength / runSpeed;
        if (approximate)
            estimate.Walk.Note = APPROX_NOTE;

        if (bot->GetLevel() < MOUNT_MIN_LEVEL)
        {
            estimate.Mount.State = BotTravelState::LevelTooLow;
            estimate.Mount.Note = "needs level " + std::to_string(MOUNT_MIN_LEVEL) + ", Apprentice Riding";
        }
        else
        {
            estimate.Mount.State = BotTravelState::Ready;
            if (approximate)
                estimate.Mount.Note += ", approx path";
        }
    }

    // Hearthstone: the bot has to carry the item, the spell has to be off
    // cooldown, and the homebind has to be on the same map as the bot and the
    // destination (the walk from the bind is measured on the bot's navmesh).
    if (!bot->HasItemCount(HEARTHSTONE_ITEM_ID))
    {
        estimate.Hearth.State = BotTravelState::MissingItem;
        estimate.Hearth.Note = "no hearthstone (item " + std::to_string(HEARTHSTONE_ITEM_ID) + ")";
    }
    else if (SpellInfo const* hearthInfo = sSpellMgr->GetSpellInfo(HEARTHSTONE_SPELL_ID, DIFFICULTY_NONE))
    {
        {
            estimate.Hearth.State = BotTravelState::OnCooldown;
        }
        else if (!destOnBotMap || homebind.GetMapId() != bot->GetMapId())
        {
            estimate.Hearth.State = BotTravelState::DifferentMap;
            estimate.Hearth.Note = destOnBotMap
                ? "homebind on map " + std::to_string(homebind.GetMapId())
                : "destination on map " + std::to_string(dest.GetMapId());
        }
        else
        {
            float const botDistance = Position(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()).GetExactDist(dest);
            float const bindDistance = homebind.GetExactDist(dest);
            if (botDistance - bindDistance < HEARTH_MIN_GAIN_YD)
            {
                estimate.Hearth.State = BotTravelState::DestinationFar;
                estimate.Hearth.Note = "not closer to the homebind (bot "
                    + std::to_string(uint32(botDistance)) + " yd, bind " + std::to_string(uint32(bindDistance)) + " yd)";
            }
            else
            {
                bool approximate = false;
                float const fromBind = MeasurePathLength(bot, homebind.GetPositionX(), homebind.GetPositionY(),
                    homebind.GetPositionZ(), dest, approximate);

                estimate.Hearth.State = BotTravelState::Ready;
                estimate.Hearth.Seconds = _hearthCastSeconds + HEARTH_PRICE_SECONDS + fromBind / runSpeed;
                estimate.Hearth.Note = "cast " + std::to_string(uint32(_hearthCastSeconds + 0.5f)) + " s + "
                    + std::to_string(uint32(HEARTH_PRICE_SECONDS)) + " s price, " + std::to_string(uint32(fromBind))
                    + " yd from the bind" + (approximate ? ", approx path" : "");
            }
        }
    }
    else
    {
        // Spell data missing: the cooldown cannot be checked, so the mode is not
        // offered rather than priced blindly.
        estimate.Hearth.State = BotTravelState::OnCooldown;
        estimate.Hearth.Note = "hearth spell " + std::to_string(HEARTHSTONE_SPELL_ID) + " unknown";
    }

    return estimate;
}

std::string BotTravelEstimate::Describe() const
{
    return "travel estimate to (" + std::to_string(int32(Destination.GetPositionX())) + ", "
        + std::to_string(int32(Destination.GetPositionY())) + ") map " + std::to_string(Destination.GetMapId()) + ": "
}

std::string BotTravelEstimate::ThrottleKey() const
{
    return std::to_string(int32(Destination.GetPositionX())) + ","
        + std::to_string(int32(Destination.GetPositionY())) + ","
        + std::to_string(Destination.GetMapId()) + "|"
        + std::to_string(uint32(Walk.State)) + "|" + std::to_string(uint32(Mount.State)) + "|"
}
