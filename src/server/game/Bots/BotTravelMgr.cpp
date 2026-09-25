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
#include "ConditionMgr.h"
#include "Config.h"
#include "DB2Stores.h"
#include "Duration.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "TaxiPathGraph.h"
#include "Timer.h"
#include "World.h"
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

    /// Seconds the hearthstone has to beat the best no-action mode by before the
    /// executor spends it. Zygor's 55 s price already keeps a hearth from winning
    /// a short hop; this is the executor's own margin on top, because a hearth
    /// costs a 30 minute cooldown: a saving of a few seconds is not worth having
    /// no hearthstone when the next guide step really needs one.
    constexpr float HEARTH_EXECUTE_SAVING_SECONDS = 60.0f;

    /// The note of a mode priced off a fallback great-circle distance.
    constexpr char const* APPROX_NOTE = "approx: great-circle distance, no mmaps path";

    /// Flight speed of a taxi, from `FlightPathMovementGenerator`
    /// (`PLAYER_FLIGHT_SPEED`): the flight is a server-side movement generator,
    /// so its speed is the core's own constant, not an addon estimate.
    constexpr float TAXI_SPEED = 32.0f;

    /// Seconds a flight master's menu and the boarding take.
    constexpr float TAXI_BOARD_SECONDS = 3.0f;

    /// How close the bot has to be to a flight master's node to board (yd). The
    /// interaction range of a service NPC is a few yards; the walk has to land
    /// inside this, and `MoveTo` stops on arrival.
    constexpr float TAXI_BOARD_RANGE_YD = 12.0f;

    /// A flight master farther than this from the bot is not worth walking to:
    /// the price includes the walk, but a node the bot has to cross a zone for is
    /// not "the flight master it is standing next to" (yd).
    constexpr float TAXI_SOURCE_MAX_WALK_YD = 400.0f;

    /// Same for the node nearest the destination: beyond this the last leg is a
    /// long walk, which the plain walk mode already prices (yd).
    constexpr float TAXI_DEST_MAX_WALK_YD = 400.0f;

    /// Seconds a taxi has to beat the walk by before the controller boards it
    /// (the boarding is an interaction, and the flight cannot be interrupted
    /// once it has started - it must not win by a rounding error).
    constexpr float TAXI_EXECUTE_SAVING_SECONDS = 30.0f;

    /// Apprentice Riding: the riding skill value a level-10 character's client
    /// grants, and the value the core compares a mount capability's
    /// `ReqRidingSkill` against (`Unit::GetMountCapability`). Journeyman (level 20)
    /// is the second tier.
    constexpr uint16 MOUNT_RIDING_SKILL = 75;
    constexpr uint16 MOUNT_JOURNEYMAN_RIDING_SKILL = 150;

    /// How often a bot's riding/mount state is checked (the mount lookup scans the
    /// mount store for one it can actually summon, so it is not a per-tick cost).
    constexpr uint32 MOUNT_CHECK_INTERVAL_MS = 10000;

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

    /// Horizontal distance between two points (the height of a taxi node's
    /// position is not what makes it the node next to the bot, and a node's Z can
    /// differ from the terrain the destination was sampled at).
    float Dist2D(float ax, float ay, float bx, float by)
    {
        float const dx = ax - bx;
        float const dy = ay - by;
        return std::sqrt(dx * dx + dy * dy);
    }

    float Dist3D(DBCPosition3D const& a, DBCPosition3D const& b)
    {
        float const dx = a.X - b.X;
        float const dy = a.Y - b.Y;
        float const dz = a.Z - b.Z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    /// A node a flight master of the bot's faction stands at: shown on the
    /// faction's flight map, and its own condition (if any) met. The hidden
    /// network hubs (`TaxiNodesEntry::IsPartOfTaxiNetwork`'s whitelist) are not
    /// flight masters, so the faction flag is what counts, not that helper.
    bool IsUsableTaxiNode(Player* bot, TaxiNodesEntry const* node)
    {
        auto const flags = node->GetFlags();
        bool const shown = bot->GetTeam() == ALLIANCE
            ? flags.HasFlag(TaxiNodeFlags::ShowOnAllianceMap)
            : flags.HasFlag(TaxiNodeFlags::ShowOnHordeMap);
        if (!shown)
            return false;

        return !node->ConditionID || ConditionMgr::IsPlayerMeetingCondition(bot, uint32(node->ConditionID));
    }

    /// Length of one taxi path (the `TaxiPathNode` chain the flight generator
    {
        delaySeconds = 0.0f;
        if (pathId >= sTaxiPathNodesByPath.size())
            return 0.0f;

        TaxiPathNodeList const& nodes = sTaxiPathNodesByPath[pathId];
        float length = 0.0f;
        for (std::size_t i = 1; i < nodes.size(); ++i)
        {
            TaxiPathNodeEntry const* prev = nodes[i - 1];
            TaxiPathNodeEntry const* node = nodes[i];
            if (!prev || !node)
                continue;

            delaySeconds += float(node->Delay) / float(IN_MILLISECONDS);
            if (prev->ContinentID != node->ContinentID)

            length += Dist3D(prev->Loc, node->Loc);
        }

        return length;
    }

    /// The fare of a node route, in copper, and its air time in seconds.
    bool PriceTaxiRoute(std::vector<uint32> const& route, uint32& fare, float& airSeconds)
    {
        fare = 0;
        airSeconds = 0.0f;
        for (std::size_t i = 1; i < route.size(); ++i)
        {
            uint32 path = 0;
            uint32 cost = 0;
            sObjectMgr->GetTaxiPath(route[i - 1], route[i], path, cost);
            if (!path)
                return false;

            float delay = 0.0f;

            fare += cost;
        }

        return route.size() >= 2;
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

    TC_LOG_INFO("bots", "BotTravelMgr: walk speed from Player::GetSpeed(MOVE_RUN); mount x{} from level {} (+{} s mount-up); hearth spell {} (item {}) cast {} s from {} + {} s Zygor price + walk from the homebind; taxi {} node(s), {} yd/s flight speed + {} s boarding, priced from the core's flight graph",
        MOUNT_SPEED_MULTIPLIER, MOUNT_MIN_LEVEL, MOUNT_UP_SECONDS, HEARTHSTONE_SPELL_ID, HEARTHSTONE_ITEM_ID,
        _hearthCastSeconds, castMs ? "SpellInfo" : "the fallback constant", HEARTH_PRICE_SECONDS,
        sTaxiNodesStore.GetNumRows(), TAXI_SPEED, TAXI_BOARD_SECONDS);
}

bool BotTravelMgr::EstimatesEnabled() const
{
    return sConfigMgr->GetBoolDefault("Bot.Travel.Estimates", true);
}

bool BotTravelMgr::TravelEnabled() const
{
    return sConfigMgr->GetBoolDefault("Bot.Travel.Enabled", true);
}

bool BotTravelMgr::TryStartTravel(Player* bot, BotTravelEstimate const& estimate, std::string& summary)
{
    summary.clear();

    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat())
        return false;

    // The baseline a teleport has to beat: the walk, which is what the movement
    // generators do anyway and needs no action from the bot. The mount estimate
    // is deliberately *not* part of the baseline: bots own no mount, so a mount
    // the bot cannot summon must not talk the executor out of a hearthstone the
    // bot really could cast (the mount estimate is the "if it were mounted"
    // figure - see the class comment; the mounting slice makes it a real mode).
    if (!estimate.Walk.IsReady())
        return false;                       // nothing priced (a cross-map destination, ...)

    if (!estimate.Hearth.IsReady() || estimate.Hearth.Seconds + HEARTH_EXECUTE_SAVING_SECONDS > estimate.Walk.Seconds)
        return false;

    // A cast-time spell with the Movement interrupt flag does not survive the
    // bot's own walk, and the hearthstone's charge is spent when the cast
    // *starts*: a cast begun mid-walk burns the charge and teleports nobody
    // (observed live - the charge row appeared while the bot stayed put). So the
    // walk is stopped first and the cast is started on a later tick, once the bot
    // is standing still; the caller's once-per-step guard is not armed, so the
    // attempt is repeated until it lands.
    if (bot->isMoving())
    {
        bot->StopMoving();
        return false;
    }

    // Cast the spell the item's on-use triggers. The bot must carry the item
    // (checked above) and the spell history must be ready, which in this dataset
    // means the hearthstone's *charge* category has a charge left - live evidence:
    // a successful cast wrote two `character_spell_charges` rows (category 2309,
    // 25 min recharge each) for the bot. The estimate gates on the same
    // `SpellHistory::IsReady` the cast itself enforces, so a charge the bot does
    // not have is reported as `recharging` instead of failing the cast.
    //
    // The bot is usually riding (the mount executor keeps it mounted while it
    // travels) and a mounted player is refused every non-mount spell, so the
    // hearthstone is cast from the ground.
    if (bot->IsMounted())
        bot->Dismount();

    SpellCastResult const result = bot->CastSpell(bot, HEARTHSTONE_SPELL_ID);
    if (result != SPELL_CAST_OK)
    {
        TC_LOG_DEBUG("bots", "Bot '{}' hearthstone cast failed with result {}", bot->GetName(), uint32(result));
        return false;
    }

    summary = fmt::format("hearth {} s beats walk {} s ({})",
        uint32(estimate.Hearth.Seconds + 0.5f), uint32(estimate.Walk.Seconds + 0.5f), estimate.Hearth.Note);
    return true;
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

BotTravelEstimate BotTravelMgr::EstimateTravelTime(Player* bot, WorldLocation const& dest, bool walkAllowed) const
{
    BotTravelEstimate estimate;
    estimate.Destination = dest;
    estimate.WalkAllowed = walkAllowed;
    if (!bot)
        return estimate;

    // The speed the server would actually move this bot with (run speed plus its
    // speed auras, in yd/s). A mounted bot is divided back down to its on-foot
    // figure, so the walk mode stays the walk mode and the mount mode applies the
    // mounted multiplier exactly once.
    float const serverSpeed = bot->GetSpeed(MOVE_RUN);
    bool const mounted = bot->IsMounted();
    // The speed the server would move this bot with right now, and the on-foot
    // figure the walk mode is priced at. A mounted bot's speed includes the
    // mount's own capability aura (`SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED`), and
    // there is no core accessor for "the rate without the mount", so the walk
    // price divides the mount multiplier back out - an approximation the walk
    // mode shares with the not-yet-mounted mount price below, and the reason the
    // mount note carries the real figure.
    float runSpeed = mounted ? serverSpeed / MOUNT_SPEED_MULTIPLIER : serverSpeed;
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
        if (!walkAllowed)
        {
            if (!estimate.Walk.Note.empty())
                estimate.Walk.Note += ", ";
            estimate.Walk.Note += "the guide marks this hop as not walkable";
        }

        if (bot->GetLevel() < MOUNT_MIN_LEVEL)
        {
            estimate.Mount.State = BotTravelState::LevelTooLow;
            estimate.Mount.Note = "needs level " + std::to_string(MOUNT_MIN_LEVEL) + ", Apprentice Riding";
        }
        else if (auto itr = _mountSpellByBot.find(bot->GetGUID());
            itr != _mountSpellByBot.end() && itr->second == 0)
        {
            // The grant looked for a mount this bot could summon here and found
            // none (the area's mount flags, a capability condition, ...).
            estimate.Mount.State = BotTravelState::MissingMount;
            estimate.Mount.Note = "no mount this bot can summon here";
        }
        else
        {
            estimate.Mount.State = BotTravelState::Ready;
            // An already-mounted bot is priced at the speed it *has* (a mount's
            // capability decides the multiplier, and this dataset's own grants are
            // +100 %, not the Apprentice +60 % the not-yet-mounted price assumes),
            // so the mode's price is exact whenever the bot is riding. Summoning
            // first costs the mount-up and buys at least the Apprentice multiplier.
            estimate.Mount.Seconds = mounted
                ? pathLength / std::max(serverSpeed, MIN_RUN_SPEED)
                : pathLength / (runSpeed * MOUNT_SPEED_MULTIPLIER) + MOUNT_UP_SECONDS;
            // The mounted note carries the speed the bot *actually* has right now:
            // a mount whose capability aura did not apply (a spot the area's mount
            // flags refuse) would otherwise be invisible - the price would assume
            // the multiplier while the bot still walks at its own speed.
            estimate.Mount.Note = mounted
                ? fmt::format("already mounted, {:.1f} yd/s", serverSpeed)
                : fmt::format("x{}, +{} s mount-up", MOUNT_SPEED_MULTIPLIER, uint32(MOUNT_UP_SECONDS));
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
        // The core's own readiness test for the item's use, not
        // `GetRemainingCooldown` alone: the hearthstone's 30 minute cooldown
        // lives on the *item* (`ItemEffect`), so a spell-only lookup reported
        // "ready" while the cast kept being refused with `SPELL_FAILED_NOT_READY`
        // (observed live). `BotTravelMgr::TryStartTravel` starts the same
        // item-based cast, so the two agree.
        if (!bot->GetSpellHistory()->IsReady(hearthInfo, HEARTHSTONE_ITEM_ID))
        {
            // Name the mechanism: this dataset's hearthstone is *charge* based
            // (`ChargeCategoryId` + `MaxCharges`), so the spell history reports no
            // cooldown at all while its charges are spent - a cooldown-only test
            // called it ready and the cast was refused with SPELL_FAILED_NOT_READY
            // (`IsReady` is what `Spell::CheckCast` itself asks).
            Milliseconds const remaining = bot->GetSpellHistory()->GetRemainingCooldown(hearthInfo);
            estimate.Hearth.State = BotTravelState::OnCooldown;
            if (!bot->GetSpellHistory()->HasCharge(hearthInfo->ChargeCategoryId))
                estimate.Hearth.Note = "recharging";
            else if (remaining > Milliseconds::zero() && remaining != Milliseconds::max())
                estimate.Hearth.Note = "on cooldown "
                    + std::to_string(uint32(std::chrono::duration_cast<std::chrono::seconds>(remaining).count())) + " s";
            else
                estimate.Hearth.Note = "not ready";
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

    // Taxi (flight master): everything the mode needs is server-side - the DB2
    // node list, the taxi graph the flight master's own menu is built from, and
    // the flight path nodes the movement generator flies. The price is the walk
    // to the flight master + the flight (path length at the flight generator's
    // own speed, plus the per-node scheduled waits) + the walk from the landing
    // node to the destination.
    else
    {
        TaxiNodesEntry const* sourceNode = nullptr;
        TaxiNodesEntry const* destNode = nullptr;
        float sourceDist = TAXI_SOURCE_MAX_WALK_YD;
        float destDist = TAXI_DEST_MAX_WALK_YD;

        for (TaxiNodesEntry const* node : sTaxiNodesStore)
        {
                continue;

            {
            }

            {
            }
        }

        if (!sourceNode)
        {
            estimate.Taxi.State = BotTravelState::NoFlightMaster;
            estimate.Taxi.Note = "no flight master node within "
                + std::to_string(uint32(TAXI_SOURCE_MAX_WALK_YD)) + " yd";
        }
        else if (!destNode)
        {
            estimate.Taxi.State = BotTravelState::NoTaxiRoute;
            estimate.Taxi.Note = "no taxi node within " + std::to_string(uint32(TAXI_DEST_MAX_WALK_YD))
                + " yd of the destination";
        }
        else if (sourceNode == destNode)
        {
            // The nearest flight master to the bot is also the nearest one to the
            // destination: there is nothing to fly, the bot walks the hop.
            estimate.Taxi.State = BotTravelState::NoTaxiRoute;
            estimate.Taxi.Note = "the bot is already at the node nearest the destination (node "
                + std::to_string(sourceNode->ID) + ")";
        }
        else
        {
            std::vector<uint32> route;
            if (TaxiPathGraph::GetCompleteNodeRoute(sourceNode, destNode, bot, route) < 2)
            {
                estimate.Taxi.State = BotTravelState::NoTaxiRoute;
                estimate.Taxi.Note = "no taxi route from node " + std::to_string(sourceNode->ID)
                    + " to node " + std::to_string(destNode->ID);
            }
            else
            {
                uint32 fare = 0;
                float airSeconds = 0.0f;
                if (!PriceTaxiRoute(route, fare, airSeconds))
                {
                    estimate.Taxi.State = BotTravelState::NoTaxiRoute;
                    estimate.Taxi.Note = "the taxi route has no path data";
                }
                else if (bot->GetMoney() < fare)
                {
                    estimate.Taxi.State = BotTravelState::MissingMoney;
                    estimate.Taxi.Note = "fare " + std::to_string(fare) + " copper, bot has "
                        + std::to_string(bot->GetMoney());
                }
                else
                {
                    bool approxToMaster = false;
                    bool approxFromNode = false;
                    WorldLocation sourcePos;
                    WorldLocation destPos;
                    GetTaxiNodePosition(sourceNode->ID, sourcePos);
                    GetTaxiNodePosition(destNode->ID, destPos);

                    float const walkToMaster = MeasurePathLength(bot, bot->GetPositionX(), bot->GetPositionY(),
                        bot->GetPositionZ(), sourcePos, approxToMaster);

                    estimate.Taxi.State = BotTravelState::Ready;
                    estimate.Taxi.Seconds = walkToMaster / runSpeed + airSeconds + walkFromNode / runSpeed;
                    estimate.TaxiSourceNode = sourceNode->ID;
                    estimate.TaxiDestNode = destNode->ID;
                    estimate.TaxiHops = uint32(route.size() - 1);
                    estimate.Taxi.Note = "node " + std::to_string(sourceNode->ID) + " -> "
                        + std::to_string(destNode->ID) + ", " + std::to_string(route.size() - 1) + " hop(s), "
                        + " copper, walk " + std::to_string(uint32(walkToMaster)) + " yd to the master + "
                        + std::to_string(uint32(walkFromNode)) + " yd from the landing"
                        + ((approxToMaster || approxFromNode) ? ", approx path" : "");
                }
            }
        }
    }

    return estimate;
}

BotTravelMode BotTravelMgr::PickTravelMode(BotTravelEstimate const& estimate) const
{
    bool const walkReady = estimate.Walk.IsReady();
    bool const walkAllowed = walkReady && estimate.WalkAllowed;
    float const walkSeconds = walkReady ? estimate.Walk.Seconds : 0.0f;

    // An actionable mode has to beat the walk by its own margin. When the guide


    // The mount does not replace the walk, it speeds it up: its price already
    // includes the mount-up, so any saving at all is a saving. It needs a walk to
    // speed up in the first place - a destination on another map is not fixed by
    // riding - and it is only reached when no teleport mode won, so a flight or a
    // hearthstone is never talked out of by a mount the bot then walks with.
    bool const mountWins = walkReady && estimate.Mount.IsReady() && estimate.Mount.Seconds < walkSeconds;
    if (mountWins)
        return BotTravelMode::Mount;

    if (walkAllowed)
        return BotTravelMode::Walk;

    return BotTravelMode::None;
}

bool BotTravelMgr::TaxiEnabled() const
{
    return sConfigMgr->GetBoolDefault("Bot.Travel.Taxi", true);
}

bool BotTravelMgr::GetTaxiNodePosition(uint32 nodeId, WorldLocation& pos)
{
    TaxiNodesEntry const* node = sTaxiNodesStore.LookupEntry(nodeId);
    if (!node)
        return false;

    pos = WorldLocation(node->ContinentID, node->Pos.X, node->Pos.Y, node->Pos.Z);
    return true;
}

float BotTravelMgr::TaxiBoardRange()
{
    return TAXI_BOARD_RANGE_YD;
}

bool BotTravelMgr::BoardTaxi(Player* bot, uint32 sourceNode, uint32 destNode, std::string& summary)
{
    summary.clear();

    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat())
        return false;

    TaxiNodesEntry const* from = sTaxiNodesStore.LookupEntry(sourceNode);
    TaxiNodesEntry const* to = sTaxiNodesStore.LookupEntry(destNode);
    if (!from || !to)
    {
        summary = "unknown taxi node";
        return false;
    }

    std::vector<uint32> route;
    if (TaxiPathGraph::GetCompleteNodeRoute(from, to, bot, route) < 2)
    {
        summary = "no taxi route from node " + std::to_string(sourceNode) + " to node " + std::to_string(destNode);
        return false;
    }

    // Standing at a flight master is what teaches a player the nodes it flies
    // over; a bot has no gossip window, so it learns the route here - the same
    // "the bot gets what the client would have given it" model as the synthetic
    // quest-accept packets and the granted off-hand flags (patch 0054). The
    // flight itself does not check the mask; the column is what a client's UI and
    // a later early-landing decision read.
    for (uint32 nodeId : route)
        bot->m_taxi.SetTaximaskNode(nodeId);

    // A bot that was logged out mid-flight resumes with the taxi path restored
    // (`Player::LoadFromDB` reloads `characters.taxi_path`), and the core's own
    // flight refuses to start while one is pending - a socket-less session never
    // clears it the way a client's landing does. A pending path with no flight
    // motion behind it is stale, so the core's own cleanup clears it first; the
    // bot-side pool logs bots out at shutdown, so this is a normal state.
    if (!bot->m_taxi.empty()
        && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != FLIGHT_MOTION_TYPE)
    {
        TC_LOG_INFO("bots", "Bot '{}' had a stale taxi path restored from a logout mid-flight; clearing it before boarding",
            bot->GetName());
        bot->CleanupAfterTaxiFlight();
    }

    // The core's own flight. `npc == nullptr` is its scripted/spell entry point:
    // no flight master, no known-node check, no distance check and no level
    // check - valid node ids, existing TaxiPath rows and the fare are the whole
    // set of requirements (`Player::ActivateTaxiPathTo`). With
    // `InstantFlightPaths` on, the core teleports to the last node and returns
    // false, so the return value alone is not the verdict.
    bool const instant = sWorld->getBoolConfig(CONFIG_INSTANT_TAXI);
    bool const started = bot->ActivateTaxiPathTo(route, nullptr, 0);
    if (!started && !instant)
    {
        // Name the state the core's own preconditions read, because a refused
        // flight replies to the client (`SendActivateTaxiReply`) and a bot has no
        // client: the packet is dropped and the refusal would be invisible.
        summary = fmt::format("the core refused the flight (node {} -> {}, {} hop(s); taxi mount display {}, money {}, in combat {}, rooted {}, stunned {}, taxi path {})",
            sourceNode, destNode, route.size() - 1,
            sObjectMgr->GetTaxiMountDisplayId(sourceNode, bot->GetTeam(), true), bot->GetMoney(),
            bot->IsInCombat(), bot->HasUnitState(UNIT_STATE_ROOT), bot->HasUnitState(UNIT_STATE_STUNNED),
            bot->m_taxi.empty() ? "idle" : "pending");
        return false;
    }

    summary = std::to_string(route.size() - 1) + " hop(s), node " + std::to_string(sourceNode) + " -> "
        + std::to_string(destNode);
    return true;
}

void BotTravelMgr::EnsureMountAbility(Player* bot)
{
    if (!bot || !bot->IsInWorld() || bot->GetLevel() < MOUNT_MIN_LEVEL)
        return;

    // Called from the AI tick (and from the travel hook): the skill/spell work is
    // cheap but not free, and the mount lookup costs a capability scan, so once
    // per bot per interval is enough.
    uint32 const now = getMSTime();
    uint32& nextCheck = _nextMountCheckMs[bot->GetGUID()];
    if (nextCheck && now < nextCheck)
        return;

    nextCheck = now + MOUNT_CHECK_INTERVAL_MS;

    // Riding is a *fallback*: the client's own data already gives a level-10
    // character the riding skill and the mount spells it rewards (verified live -
    // a fresh level-12 bot had SKILL_RIDING 150 and knew the ground mount spell
    // 458 without any bot-side grant), so this only fills the gap for a character
    // the data did not. The value is the tier the client teaches at this level
    // (Apprentice from 10, Journeyman from 20), because the *skill value* is what
    // `Unit::GetMountCapability` compares a capability's `ReqRidingSkill` against.
    uint16 const targetRiding = bot->GetLevel() >= 20 ? MOUNT_JOURNEYMAN_RIDING_SKILL : MOUNT_RIDING_SKILL;
    uint16 const riding = bot->GetSkillValue(SKILL_RIDING);
    if (riding < targetRiding)
    {
        bot->SetSkill(SKILL_RIDING, targetRiding > MOUNT_RIDING_SKILL ? 2 : 1, targetRiding, targetRiding);
        TC_LOG_INFO("bots", "Bot '{}' granted riding (SKILL_RIDING {} -> {})",
            bot->GetName(), riding, bot->GetSkillValue(SKILL_RIDING));
    }

    // The mount to summon: a mount entry whose capability set the bot passes *here
    // and now* - the exact lookup the summoning aura itself performs - learned
    // once and remembered. A bot has no mount journal; picking by data instead of
    // a hardcoded id means a mount whose capability this character or area cannot
    // satisfy is never the one it learns.
    if (!_mountSpellByBot.contains(bot->GetGUID()) || _mountSpellByBot[bot->GetGUID()] == 0)
    {
        uint32 const mountSpell = FindRidableMountSpell(bot);
        if (mountSpell)
        {
            _mountSpellByBot[bot->GetGUID()] = mountSpell;
            if (!bot->HasSpell(mountSpell))
            {
                bot->LearnSpell(mountSpell, false);
                TC_LOG_INFO("bots", "Bot '{}' learned its ground mount (spell {})", bot->GetName(), mountSpell);
            }
        }
        else
            _mountSpellByBot[bot->GetGUID()] = 0;   // retried on the next check
    }
}

uint32 BotTravelMgr::FindRidableMountSpell(Player* bot) const
{
    for (MountEntry const* mount : sMountStore)
    {
        uint32 const spellId = uint32(mount->SourceSpellID);
        if (!spellId || !sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
            continue;

        // `GetMountCapability` is the core's own answer to "can this mount type be
        // summoned by this unit in this place": riding skill, the area's mount
        // flags, water/ground state and the capability's conditions. Non-null
        // means the summon is allowed right now.
        if (!bot->GetMountCapability(mount->MountTypeID))
            continue;

        return spellId;
    }

    return 0;
}

bool BotTravelMgr::TryStartMount(Player* bot, BotTravelEstimate const& estimate, std::string& summary)
{
    summary.clear();

    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat() || bot->IsMounted())
        return false;

    if (!estimate.Mount.IsReady())
        return false;

    uint32 mountSpell = 0;
    if (auto itr = _mountSpellByBot.find(bot->GetGUID()); itr != _mountSpellByBot.end())
        mountSpell = itr->second;
    if (!mountSpell)
        EnsureMountAbility(bot);
    if (auto itr = _mountSpellByBot.find(bot->GetGUID()); itr != _mountSpellByBot.end())
        mountSpell = itr->second;

    if (!mountSpell)
    {
        TC_LOG_DEBUG("bots", "Bot '{}' has no mount it can summon here", bot->GetName());
        return false;
    }

    SpellCastResult const result = bot->CastSpell(bot, mountSpell);
    // The mounted aura can still be dropped right after a successful cast (a
    // capability that resolved to nothing in this area), so the verdict is
    // `IsMounted()`, not the cast result alone.
    if (result != SPELL_CAST_OK || !bot->IsMounted())
    {
        TC_LOG_DEBUG("bots", "Bot '{}' could not mount (spell {}, result {}, mounted {})",
            bot->GetName(), mountSpell, uint32(result), bot->IsMounted());
        return false;
    }

    summary = fmt::format("mount {} s beats walk {} s (spell {}, run speed now {:.1f} yd/s)",
        uint32(estimate.Mount.Seconds + 0.5f), uint32(estimate.Walk.Seconds + 0.5f), mountSpell,
        bot->GetSpeed(MOVE_RUN));
    return true;
}

void BotTravelMgr::StopBot(ObjectGuid guid)
{
    _mountSpellByBot.erase(guid);
    _nextMountCheckMs.erase(guid);
}

std::string BotTravelEstimate::Describe() const
{
    return "travel estimate to (" + std::to_string(int32(Destination.GetPositionX())) + ", "
        + std::to_string(int32(Destination.GetPositionY())) + ") map " + std::to_string(Destination.GetMapId()) + ": "
        + FormatMode("walk", Walk) + ", " + FormatMode("mount", Mount) + ", " + FormatMode("hearth", Hearth)
}

std::string BotTravelEstimate::ThrottleKey() const
{
    return std::to_string(int32(Destination.GetPositionX())) + ","
        + std::to_string(int32(Destination.GetPositionY())) + ","
        + std::to_string(Destination.GetMapId()) + "|"
        + std::to_string(uint32(Walk.State)) + "|" + std::to_string(uint32(Mount.State)) + "|"
        + (WalkAllowed ? "" : "|nowalk");
}
