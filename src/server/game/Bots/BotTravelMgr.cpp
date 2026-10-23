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
#include "BotRouter.h"
#include "BotGuideCondition.h"
#include "AreaTriggerPackets.h"
#include "CollectionMgr.h"
#include "ConditionMgr.h"
#include "CreatureAI.h"
#include "CryptoHash.h"
#include "Config.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "Duration.h"
#include "GameObject.h"
#include "GossipDef.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "Map.h"
#include "SpellAuraEffects.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "NPCPackets.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpawnData.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "TaxiPathGraph.h"
#include "Timer.h"
#include "Transport.h"
#include "TransportMgr.h"
#include "Util.h"
#include "World.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <cmath>
#include <list>
#include <mutex>
#include <numeric>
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

    /// Time (in seconds) to summon the mount before it can move: the mount cast time, which
    /// nothing reduces (user 2026-10-13; it was mod-playerbots' `COST_MOUNTUP = 2`).
    constexpr float MOUNT_UP_SECONDS = 1.5f;

    /// Level from which a mount is reachable (Apprentice Riding). This slice does
    /// not summon anything, so the level is the whole availability rule; the
    /// executor slice adds the riding skill / carried mount checks.
    constexpr uint8 MOUNT_MIN_LEVEL = 10;

    /// Item 474: the Skyriding trait spell the air mode requires (see the mount grant).
    constexpr uint32 AIR_SKYRIDING_SPELL_ID = 376777;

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

    /// Seconds a flight's map change costs. A taxi path whose nodes sit on two
    /// maps is flown with the client's loading screen in between (the server
    /// teleports at the boundary), so the hop is priced with LibRover's own
    /// cross-continent figure instead of the meaningless distance between two
    /// coordinate spaces.
    constexpr float TAXI_MAP_CHANGE_SECONDS = 20.0f;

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
    constexpr uint32 SKYRIDING_BASICS_SPELL = 376777;
    /// Item 474 (user 2026-10-13): "grant the bot account a one-time flying mount (that awards it
    /// to the warband) and the bots always use that" / "Pick the smallest (graphically) mount ...
    /// (red flying cloud)". Mount 509, MountType 437.
    constexpr uint32 BOT_MOUNT_SPELL = 130092;
    constexpr uint32 BOT_MOUNT_TYPE = 437;

    /// Portal: LibRover's fixed portal price (`portal 10`), added on top of the
    /// walk to the portal. A portal is an interaction plus a cast, not a walk.
    constexpr float PORTAL_SECONDS = 10.0f;
    /// Seconds a portal has to beat the walk by before the controller uses it: a
    /// portal that saves a handful of seconds is not worth the detour to its
    /// gameobject (and the walk back to the route).
    constexpr float PORTAL_EXECUTE_SAVING_SECONDS = 20.0f;
    /// How far a portal's spawn may be from the bot to be considered at all (yd,
    /// great-circle, before any path is measured): beyond this the walk is priced
    /// out anyway, and the bound keeps the path queries to the handful of portals
    /// that could still win.
    constexpr float PORTAL_SOURCE_MAX_WALK_YD = 1500.0f;
    /// How close the bot has to be to a portal to use it (yd, horizontal). The
    /// only real gate is that the bot must stand at the object, so this is the
    /// reach of a *large* gameobject: a walk that stops against the portal's own
    /// collision 4-5 yd short must still count as "there" (observed live: a bot
    /// stuck 4 yd from a mole machine's row, never arriving). `GameObject::Use`
    /// itself checks no distance at all, so this is the whole rule.
    constexpr float PORTAL_USE_RANGE_YD = 10.0f;

// A teleport spell's own price: LibRover charges the same 10 s for a portal, and a
// cast is the whole trip (there is no source to walk to, unlike a portal).
constexpr float TELEPORT_PRICE_SECONDS = 10.0f;

// A teleport has to beat the walk by this much before the bot spends it. The cast
// is cheaper than a flight, but it has a cooldown and a cast time, so the margin
// matches the portal's.
constexpr float TELEPORT_EXECUTE_SAVING_SECONDS = 20.0f;

// The landing has to be this much nearer the destination than the bot is, or the
// bot would spend a cooldown to arrive where it already stands.
constexpr float TELEPORT_MIN_GAIN_YD = 100.0f;
    /// How far the grid search for the portal's live spawn reaches (yd). The plan
    /// walks the bot to the indexed source first, so this only has to cover the
    /// spawn's own footprint.
    constexpr float PORTAL_SEARCH_RANGE_YD = 100.0f;
    /// Item 748: within this of a hop's source the grid around the bot holds the hop's object if it exists at all,
    /// so its absence is the verdict (no walk to the edge's coordinate, whose z can be NULL).
    constexpr float HOP_NEAR_SOURCE_YD = 50.0f;
    /// Portals ranked by their rough (great-circle) price: only this many are
    /// measured with a real path query per estimate.
    constexpr std::size_t PORTAL_MEASURE_LIMIT = 3;

    /// How far from the bot a dock may be to be the pier it walks to (yd).
    constexpr float TRANSIT_DOCK_MAX_WALK_YD = 700.0f;
    /// How far from the destination a dock may be to be its landing pier (yd).
    constexpr float TRANSIT_DEST_MAX_WALK_YD = 900.0f;
    /// How close the transport has to be to a dock waypoint to count as "docked
    /// there": the hull is large and the dock node is the transport's anchor, so
    /// the tolerance is the hull's own size (yd).
    constexpr float TRANSIT_BOARD_RANGE_YD = 30.0f;
    /// Seconds a transit has to beat the walk by before the controller boards it
    /// (a boat cannot be turned around, so it must not win by a rounding error).
    constexpr float TRANSIT_EXECUTE_SAVING_SECONDS = 30.0f;
    /// Boarding and stepping off, in seconds (the same figure the taxi uses).
    constexpr float TRANSIT_BOARD_SECONDS = 3.0f;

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
    /// flies) in yards, the scheduled waits at its nodes in seconds, and how many
    /// times the path changes map (each of those is a loading screen the price
    /// accounts for instead of a distance between two coordinate spaces).
    float MeasureTaxiPath(uint32 pathId, float& delaySeconds, uint32& mapChanges)
    {
        delaySeconds = 0.0f;
        mapChanges = 0;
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
            {
                ++mapChanges;           // the node list carries another map's leg
                continue;
            }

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
            uint32 mapChanges = 0;
            float const length = MeasureTaxiPath(path, delay, mapChanges);
            if (!length && !mapChanges)
                return false;           // the path has no usable node data

            airSeconds += length / TAXI_SPEED + delay + TAXI_BOARD_SECONDS
                + float(mapChanges) * TAXI_MAP_CHANGE_SECONDS;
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

    // The two mode indexes that need data the core has not already indexed for
    // its own use: the world's portal gameobjects and the docks of its transport
    // paths.
    LoadPortals();
    LoadTransit();
    LoadTeleports();
    LoadTravelHops();
    LoadPlanner();

    TC_LOG_INFO("bots", "BotTravelMgr: 7 travel modes loaded (walk, mount, hearth, taxi, portal, transit, teleport); estimates {}; taxi {}; portal {}; transit {}; teleport {}",
        EstimatesEnabled() ? "enabled" : "disabled", TaxiEnabled() ? "enabled" : "disabled",
        PortalEnabled() ? "enabled" : "disabled", TransitEnabled() ? "enabled" : "disabled",
        TeleportEnabled() ? "enabled" : "disabled");
    TC_LOG_INFO("bots", "BotTravelMgr: walk speed from Player::GetSpeed(MOVE_RUN); mount x{} from level {} (+{} s mount-up); hearth spell {} (item {}) cast {} s from {} + {} s Zygor price + walk from the homebind; taxi {} node(s), {} yd/s flight speed + {} s boarding, priced from the core's flight graph",
        MOUNT_SPEED_MULTIPLIER, MOUNT_MIN_LEVEL, MOUNT_UP_SECONDS, HEARTHSTONE_SPELL_ID, HEARTHSTONE_ITEM_ID,
        _hearthCastSeconds, castMs ? "SpellInfo" : "the fallback constant", HEARTH_PRICE_SECONDS,
        sTaxiNodesStore.GetNumRows(), TAXI_SPEED, TAXI_BOARD_SECONDS);
    TC_LOG_INFO("bots", "BotTravelMgr: portal {} edge(s) ({} s price, {} yd max walk to it, {} yd use range) and transit {} route(s) / {} dock(s) ({} yd max walk to a pier, {} yd board range)",
        _portals.size(), uint32(PORTAL_SECONDS), uint32(PORTAL_SOURCE_MAX_WALK_YD), uint32(PORTAL_USE_RANGE_YD),
        _transitRoutes.size(), std::accumulate(_transitRoutes.begin(), _transitRoutes.end(), std::size_t(0),
            [](std::size_t sum, auto const& kv) { return sum + kv.second.Stops.size(); }),
        uint32(TRANSIT_DOCK_MAX_WALK_YD), uint32(TRANSIT_BOARD_RANGE_YD));
}

void BotTravelMgr::LoadTravelHops()
{
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    _measuredHops.clear();

    // The table is local (`local_sql_fixes/characters/...`), so it may not exist on a stack that has
    // never restarted since it was added: a missing table is not an error here, it only means no hop
    // has ever been measured.
    QueryResult result = CharacterDatabase.Query("SELECT kind, source, destination, stop_a, stop_b, seconds FROM bot_travel_hop");
    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        uint8 const kind = fields[0].GetUInt8();
        uint64 const source = fields[1].GetUInt64();
        uint64 const destination = fields[2].GetUInt64();
        uint32 const stopA = fields[3].GetUInt32();
        uint32 const stopB = fields[4].GetUInt32();
        uint32 const seconds = fields[5].GetUInt32();

        _measuredHops.emplace(std::make_tuple(kind, source, destination, stopA, stopB), float(seconds));
    }
    while (result->NextRow());

    TC_LOG_INFO("bots", "BotTravelMgr: {} measured travel hop(s) loaded (the estimator prefers them over its own formula)",
        _measuredHops.size());
}

float BotTravelMgr::MeasuredHop(BotTravelKind kind, uint64 source, uint64 destination, uint32 stopA, uint32 stopB) const
{
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    auto itr = _measuredHops.find(std::make_tuple(uint8(kind), source, destination, stopA, stopB));
    return itr == _measuredHops.end() ? 0.0f : itr->second;
}

void BotTravelMgr::RecordTravelHop(BotTravelKind kind, uint64 source, uint64 destination, uint32 stopA, uint32 stopB, uint32 seconds)
{
    // A hop that took no time at all is not a measurement (the bot logged out mid-flight, the
    // transport teleported it): keep it out of the average.
    if (!seconds)
        return;

    auto const key = std::make_tuple(uint8(kind), source, destination, stopA, stopB);

    // The running average: a hop's time varies with the route's own conditions (a flight waits for
    // its node delays), so one sample must not overwrite a hundred.
    float average = float(seconds);
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        auto itr = _measuredHops.find(key);
        if (itr != _measuredHops.end())
            average = (itr->second + float(seconds)) / 2.0f;

        _measuredHops[key] = average;
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_BOT_TRAVEL_HOP);
    stmt->setUInt8(0, uint8(kind));
    stmt->setUInt64(1, source);
    stmt->setUInt64(2, destination);
    stmt->setUInt32(3, stopA);
    stmt->setUInt32(4, stopB);
    stmt->setUInt32(5, seconds);
    stmt->setUInt32(6, uint32(average + 0.5f));      // the new average, computed here
    CharacterDatabase.Execute(stmt);

    TC_LOG_INFO("bots", "BotTravelMgr: measured hop kind {} ({} -> {}, stops {}/{}) took {} s; its average is now {:.0f} s",
        uint8(kind), source, destination, stopA, stopB, seconds, average);
}

void BotTravelMgr::LoadTeleports()
{
    _teleports.clear();
    _teleportSkipReasons.clear();

    // `spell_target_position` names a spell's destination; the spell has to *really*
    // teleport, the same test the portal index applies to a gameobject's spell: a
    // TELEPORT_UNITS effect in the slot the row names. Nothing here is per bot -
    // whether a bot may cast one (it knows the spell, or carries an item whose on-use
    // spell it is) is decided in PriceTeleport, because a bot's spellbook and bags
    // are its own.
    QueryResult result = WorldDatabase.Query(
        "SELECT ID, EffectIndex, MapID, PositionX, PositionY, PositionZ "
        "FROM spell_target_position ORDER BY ID, EffectIndex");
    if (!result)
    {
        TC_LOG_INFO("bots", "BotTravelMgr: no spell_target_position rows; no teleport mode");
        return;
    }

    uint32 instance = 0;
    uint32 notATeleporter = 0;
    uint32 noLanding = 0;
    uint32 portalSpells = 0;

    do
    {
        Field* fields = result->Fetch();
        uint32 const spellId = fields[0].GetUInt32();
        int32 const effIndex = fields[1].GetInt32();
        uint32 const map = fields[2].GetUInt32();
        float const x = fields[3].GetFloat();
        float const y = fields[4].GetFloat();
        float const z = fields[5].GetFloat();

        if (_teleports.count(spellId) || _teleportSkipReasons.count(spellId))
            continue;                       // one landing per spell is enough

        MapEntry const* mapEntry = sMapStore.LookupEntry(map);
        if (!mapEntry || mapEntry->Instanceable())
        {
            ++instance;                     // a dungeon/raid landing is not world travel
            _teleportSkipReasons[spellId] = "the landing is instance-bound";
            continue;
        }

        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info)
        {
            ++notATeleporter;
            _teleportSkipReasons[spellId] = "this client has no spell with that id";
            continue;
        }

        // The row names the effect slot its destination belongs to. A player teleport spell often
        // has a single TELEPORT_UNITS effect in slot 0 while the row says 1 (and vice versa), so
        // the slot is checked first and the spell's own effect list is searched as the fallback -
        // the spell still has to *really* teleport either way.
        // The effect has to teleport *the caster*: a `Portal: <city>` spell has the same
        // TELEPORT_UNITS effect but moves whoever walks into the portal it creates, so casting it
        // would leave the bot standing where it was. `TargetA` is the caster for a teleport spell
        // and a destination for a portal one.
        // A `Portal: <city>` spell carries the same effect but *creates* something (the portal
        // object) that teleports whoever walks into it, so casting it would leave the bot where it
        // was. A travel teleport neither creates nor summons anything - that is the structural
        // difference, and unlike the spell's name it is locale- and data-independent.
        auto createsSomething = [](SpellEffectInfo const& effect)
        {
            switch (effect.Effect)
            {
                case SPELL_EFFECT_SUMMON:
                case SPELL_EFFECT_SUMMON_OBJECT_WILD:
                case SPELL_EFFECT_SUMMON_OBJECT_SLOT1:
                case SPELL_EFFECT_SUMMON_PERSONAL_GAMEOBJECT:
                case SPELL_EFFECT_TRANS_DOOR:
                    return true;
                default:
                    return false;
            }
        };

        bool portalLike = false;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (createsSomething(effect))
            {
                portalLike = true;
                break;
            }

        // Any TELEPORT_UNITS effect qualifies. Its implicit target is *not* a reliable test: a
        // travel teleport the client ships ("Dustwallow to Stormwind Teleport", 42710) does not
        // name the caster as its target, so requiring that filtered real teleports out. Whether a
        // cast really moves the bot is decided by the plan, which retires a spell that does not
        // (see MarkTeleportSpellBad) - one wasted cast per spell per session, and no silent
        // assumption in either direction.
        auto teleportsSomething = [](SpellEffectInfo const& effect)
        {
            return effect.Effect == SPELL_EFFECT_TELEPORT_UNITS;
        };

        if (portalLike)
        {
            ++portalSpells;
            _teleportSkipReasons[spellId] = "the spell creates an object (a portal for others)";
            continue;
        }

        bool teleports = false;
        if (effIndex >= 0 && uint32(effIndex) < info->GetEffects().size())
            teleports = teleportsSomething(info->GetEffect(SpellEffIndex(effIndex)));

        if (!teleports)
            for (SpellEffectInfo const& effect : info->GetEffects())
                if (teleportsSomething(effect))
                {
                    teleports = true;
                    break;
                }

        if (!teleports)
        {
            ++notATeleporter;
            _teleportSkipReasons[spellId] = "its effects do not teleport";
            continue;
        }

        if (x == 0.0f && y == 0.0f && z == 0.0f)
        {
            ++noLanding;                    // a "return" spell with no fixed destination
            _teleportSkipReasons[spellId] = "the row has no landing coordinates";
            continue;
        }

        // `SpellInfo::SpellName` is a `LocalizedString const*` (the spell's name row), so the
        // name is taken per locale and stored as the engine's own string type.
        std::string name = info->SpellName ? (*info->SpellName)[LOCALE_enUS] : "";
        _teleports.emplace(spellId, TeleportSpell{ WorldLocation(map, x, y, z, 0.0f), std::move(name) });
    }
    while (result->NextRow());

    TC_LOG_INFO("bots", "BotTravelMgr: {} teleport spell(s) indexed ({} instance-bound, {} have no teleport effect, {} portals, {} without a fixed landing skipped)",
        _teleports.size(), instance, notATeleporter, portalSpells, noLanding);

    // A few examples with their names: the *ids* are what a test or a condition has to use, and a
    // spell id that no longer exists in this client is indistinguishable from a non-teleporter
    // everywhere else (`spell_target_position` keeps rows for spells the client has retired).
    // The examples prefer spells named "Teleport: ..." (the travel ones a person can recognise);
    // the rest fill up the list. The *ids* are the point: a test or a condition needs them, and a
    // spell id the client has retired looks exactly like a non-teleporter everywhere else.
    std::string examples;
    uint32 shown = 0;
    auto append = [&](uint32 spellId, TeleportSpell const& teleport)
    {
        if (shown++ == 12)
            return false;

        examples += (examples.empty() ? "" : ", ") + std::to_string(spellId) + " '" + teleport.Name
            + "' -> map " + std::to_string(teleport.Dest.GetMapId());
        return true;
    };

    for (auto const& [spellId, teleport] : _teleports)
        if (teleport.Name.rfind("Teleport:", 0) == 0 && !append(spellId, teleport))
            break;

    for (auto const& [spellId, teleport] : _teleports)
        if (teleport.Name.rfind("Teleport:", 0) != 0 && !append(spellId, teleport))
            break;

    if (_teleports.size() > shown)
        examples += ", ...";

    TC_LOG_INFO("bots", "BotTravelMgr: teleport examples: {}", examples);
}

BotTravelModeEstimate BotTravelMgr::PriceTeleport(Player* bot, WorldLocation const& dest, float runSpeed, uint32& spellId) const
{
    spellId = 0;

    BotTravelModeEstimate mode;
    if (!TeleportEnabled())
    {
        mode.State = BotTravelState::NoTeleport;
        mode.Note = "teleport mode disabled (Bot.Travel.Teleport = 0)";
        return mode;
    }

    if (_teleports.empty())
    {
        mode.State = BotTravelState::NoTeleport;
        mode.Note = "no teleport spells are indexed";
        return mode;
    }

    // `BotTravelModeEstimate` defaults to `Ready`, so an unpriced mode has to be
    // marked unusable explicitly - otherwise it reads as a 0-second trip.
    mode.State = BotTravelState::NoTeleport;

    // A single hop lands where the spell's data says: a destination on another map is
    // what the portal and transit modes are for (the route travel drives those).
    if (dest.GetMapId() != bot->GetMapId())
    {
        mode.State = BotTravelState::DifferentMap;
        mode.Note = "destination is on another map; a teleport lands where its spell says";
        return mode;
    }

    // The bot's own teleports: the spells it knows, and the on-use spells of the items
    // it carries (a Dalaran Hearthstone, a timepiece - the items the guides name).
    // Both are the same shape from here on: a spell id that is in the index.
    struct Candidate
    {
        uint32 SpellId = 0;
        float LandingDistance = 0.0f;
    };

    std::vector<Candidate> candidates;
    auto considerSpell = [&](uint32 candidateSpellId)
    {
        auto itr = _teleports.find(candidateSpellId);
        if (itr == _teleports.end() || _badTeleports.count(candidateSpellId))
            return;                       // not indexed, or a cast that never moved the bot

        WorldLocation const& landing = itr->second.Dest;
        float const fromLanding = Dist2D(landing.GetPositionX(), landing.GetPositionY(),
            dest.GetPositionX(), dest.GetPositionY());
        float const fromBot = Dist2D(bot->GetPositionX(), bot->GetPositionY(),
            dest.GetPositionX(), dest.GetPositionY());

        if (fromLanding + TELEPORT_MIN_GAIN_YD > fromBot)
            return;                         // no real gain

        candidates.push_back({ candidateSpellId, fromLanding });
    };

    for (auto const& [candidateSpellId, playerSpell] : bot->GetSpellMap())
    {
        if (playerSpell.state == PLAYERSPELL_REMOVED || !playerSpell.active)
            continue;

        considerSpell(candidateSpellId);
    }

    bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
    {
        if (item)
            for (ItemEffectEntry const* effect : item->GetEffects())
                if (effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE)
                    considerSpell(uint32(effect->SpellID));

        return ItemSearchCallbackResult::Continue;
    });

    if (candidates.empty())
    {
        mode.State = BotTravelState::NoTeleport;
        mode.Note = "the bot knows no teleport spell and carries no item that casts one towards the destination";
        // Name a known spell the client has a landing row for and say why it is unusable: without
        // this, "the bot knows no teleport spell" covers both "it knows none" and "what it knows
        // was filtered out at load", which are very different to a reader.
        std::string refused;
        for (auto const& [knownSpellId, playerSpell] : bot->GetSpellMap())
            if (auto reason = _teleportSkipReasons.find(knownSpellId); reason != _teleportSkipReasons.end())
            {
                refused = " (e.g. its spell " + std::to_string(knownSpellId) + ": " + reason->second + ")";
                break;
            }

        TC_LOG_DEBUG("bots", "Bot '{}' teleport price: none of its {} known spell(s) is one of the {} indexed teleport(s) with a landing closer to the destination than it is{}",
            bot->GetName(), bot->GetSpellMap().size(), _teleports.size(), refused);
        return mode;
    }

    // The one that lands closest to the destination wins; its spell still has to be
    // ready (a teleport is a spell with a cooldown, and some have charges).
    Candidate const* best = nullptr;
    for (Candidate const& candidate : candidates)
        if (!best || candidate.LandingDistance < best->LandingDistance)
            best = &candidate;

    SpellInfo const* info = sSpellMgr->GetSpellInfo(best->SpellId, DIFFICULTY_NONE);
    if (!info)
    {
        mode.State = BotTravelState::NoTeleport;
        mode.Note = "the teleport spell has no data";
        return mode;
    }

    if (!bot->GetSpellHistory()->IsReady(info))
    {
        mode.State = BotTravelState::OnCooldown;
        mode.Note = "the teleport spell is recharging";
        return mode;
    }

    uint32 const castMs = info->CalcCastTime();
    float const castSeconds = castMs ? float(castMs) / float(IN_MILLISECONDS) : 0.0f;
    float const walkSeconds = runSpeed > 0.0f ? best->LandingDistance / runSpeed : 0.0f;

    mode.State = BotTravelState::Ready;
    mode.Seconds = castSeconds + TELEPORT_PRICE_SECONDS + walkSeconds;
    mode.Note = "teleport '" + _teleports.at(best->SpellId).Name + "' (spell " + std::to_string(best->SpellId)
        + "), " + std::to_string(uint32(best->LandingDistance)) + " yd from the landing";

    spellId = best->SpellId;
    return mode;
}

void BotTravelMgr::LoadPortals()
{
    _portals.clear();
    _portalsBySourceMap.clear();

    // A portal is a gameobject of type SPELLCASTER (22) whose spell teleports:
    // the template names the spell, `spell_target_position` its destination and
    // the `gameobject` row the spot the bot has to walk to. All three are
    // server-side, so no addon data is compiled (unlike the client addon's own
    // `data_transit.lua`, which the guide uses for the same decision).
    // A spawn a game event adds (`game_event_gameobject.eventEntry > 0`) exists
    // only while that event runs; the index is built once, so it is left out
    // (item 717: the Love is in the Air portals 411616/414929 were map 870's only
    // exits and every trip walked to a portal that was never there). A bandaid
    // until the router gates edges by their event (items 617, 753).
    QueryResult result = WorldDatabase.Query(
        "SELECT g.id, g.map, g.position_x, g.position_y, g.position_z, g.PhaseId, g.PhaseUseFlags, "
        "gt.name, gt.data0, stp.EffectIndex, stp.MapID, stp.PositionX, stp.PositionY, stp.PositionZ "
        "FROM gameobject g "
        "JOIN gameobject_template gt ON gt.entry = g.id "
        "JOIN spell_target_position stp ON stp.ID = gt.data0 AND stp.OrderIndex = 0 "
        "WHERE gt.type = 22 AND gt.data0 <> 0 "
        "AND NOT EXISTS (SELECT 1 FROM game_event_gameobject ge WHERE ge.guid = g.guid AND ge.eventEntry > 0) "
        "ORDER BY g.map, g.id, stp.EffectIndex");
    if (!result)
    {
        TC_LOG_INFO("bots", "BotTravelMgr: no portal gameobjects in the world DB");
        return;
    }

    uint32 phased = 0;
    uint32 instance = 0;
    uint32 notATeleport = 0;
    uint32 spawns = 0;
    std::unordered_map<uint64, std::size_t> seen;   // (entry << 32 | map) -> edge index

    do
    {
        Field* fields = result->Fetch();
        uint32 const entry = fields[0].GetUInt32();
        uint32 const map = fields[1].GetUInt32();
        float const x = fields[2].GetFloat();
        float const y = fields[3].GetFloat();
        float const z = fields[4].GetFloat();
        int32 const phaseId = fields[5].GetInt32();
        uint8 const phaseUseFlags = fields[6].GetUInt8();
        std::string const name = fields[7].GetString();
        uint32 const spellId = fields[8].GetUInt32();
        uint32 const effIndex = fields[9].GetUInt32();
        uint32 const destMap = fields[10].GetUInt32();
        float const destX = fields[11].GetFloat();
        float const destY = fields[12].GetFloat();
        float const destZ = fields[13].GetFloat();

        // A spawn only a phase or an instance difficulty can see is not a portal
        // a bot in the default phase on a world map can ever reach.
        if (phaseId != 0 || phaseUseFlags != 0)
        {
            ++phased;
            continue;
        }

        MapEntry const* sourceEntry = sMapStore.LookupEntry(map);
        MapEntry const* destEntry = sMapStore.LookupEntry(destMap);
        if (!sourceEntry || !destEntry)
            continue;
        if (sourceEntry->Instanceable() || destEntry->Instanceable())
        {
            ++instance;         // a dungeon/raid/scenario portal is not world travel
            continue;
        }

        // The spell has to actually teleport: a SPELLCASTER gameobject can cast
        // anything, and only a `TELEPORT_UNITS` effect moves the bot.
        // `effIndex` comes from the world DB, so it can name a slot the spell does not have:
        // `SpellInfo::GetEffect` asserts then, and an assert here would take the server down while
        // it loads - the row is simply not a teleporter.
        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info || effIndex < 0 || uint32(effIndex) >= info->GetEffects().size()
            || info->GetEffect(SpellEffIndex(effIndex)).Effect != SPELL_EFFECT_TELEPORT_UNITS)
        {
            ++notATeleport;
            continue;
        }

        if (destMap == map && Dist2D(x, y, destX, destY) < 100.0f)
            continue;           // teleports in place: nothing to travel

        ++spawns;

        uint64 const key = (uint64(entry) << 32) | map;
        if (seen.contains(key))
            continue;           // the entry is already indexed for this map

        PortalEdge edge;
        edge.Entry = entry;
        edge.SourceMap = map;
        edge.Source = WorldLocation(map, x, y, z);
        edge.Dest = WorldLocation(destMap, destX, destY, destZ);
        edge.SpellId = spellId;

        // Name the edge after its template name, so a log line says which portal
        // the bot used ("Portal to the Exodar").
        edge.Name = name;
        seen[key] = _portals.size();
        _portals.push_back(edge);
    } while (result->NextRow());

    for (PortalEdge const& edge : _portals)
        _portalsBySourceMap[edge.SourceMap].push_back(&edge);

    TC_LOG_INFO("bots", "BotTravelMgr: {} portal edge(s) from {} spawn(s) ({} phased, {} instance, {} not a teleporter skipped)",
        _portals.size(), spawns, phased, instance, notATeleport);
}

void BotTravelMgr::LoadTransit()
{
    _transitRoutes.clear();

    // The transports (ships, zeppelins, trams) come from the world DB, and their
    // path - including the docks, which are the path nodes the core marks with
    // the STOP flag, and the scheduled times it computes per segment - from the
    // `TransportTemplate` the core already builds for them.
    QueryResult result = WorldDatabase.Query("SELECT guid, entry, name FROM transports ORDER BY guid");
    if (!result)
    {
        TC_LOG_INFO("bots", "BotTravelMgr: no transports in the world DB");
        return;
    }

    uint32 skipped = 0;
    uint32 timestampsRejected = 0;
    do
    {
        Field* fields = result->Fetch();
        uint64 const spawnId = fields[0].GetUInt64();
        uint32 const entry = fields[1].GetUInt32();
        std::string const name = fields[2].GetString();

        GameObjectTemplate const* goInfo = sObjectMgr->GetGameObjectTemplate(entry);
        TransportTemplate const* tInfo = sTransportMgr->GetTransportTemplate(entry);
        if (!goInfo || !tInfo || !tInfo->TotalPathTime)
        {
            ++skipped;
            continue;
        }

        uint32 const pathId = goInfo->moTransport.taxiPathID;
        if (pathId >= sTaxiPathNodesByPath.size())
        {
            ++skipped;
            continue;
        }

        TaxiPathNodeList const& nodes = sTaxiPathNodesByPath[pathId];
        if (nodes.size() < 2)
        {
            ++skipped;
            continue;
        }

        TransitRoute route;
        route.SpawnId = spawnId;
        route.Entry = entry;
        route.Name = name;
        route.Speed = std::max(0.1f, float(goInfo->moTransport.moveSpeed));
        route.PeriodSeconds = float(tInfo->TotalPathTime) / 1000.0f;

        // Replay `TransportMgr::GeneratePath`'s leg grouping - a new leg starts
        // at a map change or right after a teleport node - so every STOP node can
        // be paired with the scheduled segment end the core computed for it.
        // Without that pairing the wait for a boat would only be guessable.
        std::size_t legIndex = 0;
        uint32 legMap = nodes[0]->ContinentID;
        std::size_t legStop = 0;
        std::size_t legNodes = 0;
        bool prevTeleport = false;
        float ride = 0.0f;

        for (std::size_t i = 0; i < nodes.size(); ++i)
        {
            TaxiPathNodeEntry const* node = nodes[i];
            if (!node)
                continue;

            if (legNodes && (node->ContinentID != legMap || prevTeleport))
            {
                ++legIndex;
                legMap = node->ContinentID;
                legStop = 0;
                legNodes = 0;
                ride = 0.0f;
            }
            else if (legNodes)
            {
                TaxiPathNodeEntry const* prev = nodes[i - 1];
                if (prev && prev->ContinentID == node->ContinentID)
                    ride += Dist3D(prev->Loc, node->Loc) / route.Speed;
            }

            ride += float(node->Delay) / float(IN_MILLISECONDS);

            if (legNodes && (node->Flags & TAXI_PATH_NODE_FLAG_STOP))
            {
                TransitStop stop;
                stop.Index = uint32(i);
                stop.MapId = node->ContinentID;
                stop.Pos = WorldLocation(node->ContinentID, node->Loc.X, node->Loc.Y, node->Loc.Z);
                stop.RideSeconds = ride;
                ride = 0.0f;

                if (legIndex < tInfo->PathLegs.size())
                {
                    TransportPathLeg const& leg = tInfo->PathLegs[legIndex];
                    if (legStop < leg.Segments.size())
                    {
                        stop.ArrivalMs = leg.Segments[legStop].SegmentEndArrivalTimestamp;
                        stop.DepartureMs = stop.ArrivalMs + leg.Segments[legStop].Delay;
                        stop.HasTimestamp = true;
                    }
                }

                ++legStop;
                route.Stops.push_back(stop);
            }

            ++legNodes;
            prevTeleport = (node->Flags & TAXI_PATH_NODE_FLAG_TELEPORT) != 0;
        }

        if (route.Stops.size() < 2)
        {
            ++skipped;
            continue;
        }

        // The leg/stop pairing is a replication of the core's own grouping; if it
        // did not line up the scheduled times are meaningless, so they are
        // dropped (the wait then falls back to half the cycle) rather than
        // trusted.
        uint32 previous = 0;
        bool monotonic = true;
        for (TransitStop const& stop : route.Stops)
        {
            if (!stop.HasTimestamp || stop.ArrivalMs < previous)
            {
                monotonic = false;
                break;
            }
            previous = stop.ArrivalMs;
        }
        if (!monotonic || float(previous) / 1000.0f > route.PeriodSeconds)
        {
            ++timestampsRejected;
            for (TransitStop& stop : route.Stops)
                stop.HasTimestamp = false;
        }

        _transitRoutes[spawnId] = std::move(route);
    } while (result->NextRow());

    if (timestampsRejected)
        TC_LOG_WARN("bots", "BotTravelMgr: {} transport route(s) had dock times that did not line up with the core's own path segments; their wait is priced at half the cycle", timestampsRejected);

    TC_LOG_INFO("bots", "BotTravelMgr: {} transport route(s) loaded from the world DB ({} skipped)",
        _transitRoutes.size(), skipped);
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
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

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
        else if ([&] { std::lock_guard<std::recursive_mutex> lock(_stateMutex); auto itr = _mountSpellByBot.find(bot->GetGUID());
            return itr != _mountSpellByBot.end() && itr->second == 0; }())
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
                : fmt::format("x{}, +{} s mount-up", MOUNT_SPEED_MULTIPLIER, MOUNT_UP_SECONDS);
            if (approximate)
                estimate.Mount.Note += ", approx path";
        }
    }

    // Item 474: air. Ready only when flight is on, the bot knows Skyriding, a flying-capable
    // mount resolves here, the area lets it fly, the hop is on one map and long enough for
    // `TryFlyTo` (it ignores anything under Bot.Travel.Fly.MinDistance). The leg itself is
    // flown by MoveToArriving -> TryFlyTo; this only prices it.
    {
        BotTravelModeEstimate& air = estimate.Air;
        auto refuseAir = [&](BotTravelState state, std::string note)
        {
            air.State = state;
            air.Note = std::move(note);
        };
        float const minDist = sConfigMgr->GetFloatDefault("Bot.Travel.Fly.MinDistance", 150.0f);
        float const flightSpeed = std::max(sConfigMgr->GetFloatDefault("Bot.Travel.Fly.Speed", 65.0f), MIN_RUN_SPEED);
        float const dist2d = destOnBotMap ? bot->GetExactDist2d(dest.GetPositionX(), dest.GetPositionY()) : 0.0f;
        if (!sConfigMgr->GetBoolDefault("Bot.Travel.Fly.Enable", true))
            refuseAir(BotTravelState::NoFlight, "Bot.Travel.Fly.Enable is off");
        else if (!destOnBotMap)
            refuseAir(BotTravelState::DifferentMap, "destination on another map");
        else if (bot->GetLevel() < MOUNT_MIN_LEVEL)
            refuseAir(BotTravelState::LevelTooLow, "needs level " + std::to_string(MOUNT_MIN_LEVEL));
        else if (!bot->HasSpell(AIR_SKYRIDING_SPELL_ID))
            refuseAir(BotTravelState::NoFlight, "Skyriding (" + std::to_string(AIR_SKYRIDING_SPELL_ID) + ") not known");
        else if (dist2d < minDist)
            refuseAir(BotTravelState::NoFlight, fmt::format("hop {:.0f} yd is under Bot.Travel.Fly.MinDistance {:.0f}", dist2d, minDist));
        else
        {
            AreaTableEntry const* here = sAreaTableStore.LookupEntry(bot->GetAreaId());
            bool const noFly = here && !here->GetMountFlags().HasFlag(AreaMountFlags::AllowFlyingMounts);
            // Does the bot ride a flying capability right now?
            bool flyingNow = false;
            if (mounted)
                for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED))
                    if (MountCapabilityEntry const* c = sMountCapabilityStore.LookupEntry(eff->GetAmountAsInt()))
                        if (c->Flags & MOUNT_CAPABILITY_FLAG_FLYING)
                            flyingNow = true;
            bool flyingMountReady = false;
            if (!flyingNow)
            {
                uint32 spell = 0;
                {
                    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
                    if (auto itr = _mountSpellByBot.find(bot->GetGUID()); itr != _mountSpellByBot.end())
                        spell = itr->second;
                }
                if (MountEntry const* me = spell ? sDB2Manager.GetMount(spell) : nullptr)
                    if (MountCapabilityEntry const* c = bot->GetMountCapability(me->MountTypeID))
                        flyingMountReady = (c->Flags & MOUNT_CAPABILITY_FLAG_FLYING) != 0;
            }
            if (noFly)
                refuseAir(BotTravelState::NoFlight, fmt::format("no-fly area (area {} mountflags lack AllowFlyingMounts)", bot->GetAreaId()));
            else if (!flyingNow && !flyingMountReady)
                refuseAir(BotTravelState::MissingMount, "no flying-capable mount this bot can summon here");
            else
            {
                // Bots stay on skyriding (item 472: cond 96927 = NOT aura 404468), so no flight-style
                // switch is priced. The line is the one TryFlyTo will fly.
                FlightPlan const plan = PlanFlightLine(bot, dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ());
                if (!plan.Ok)
                    refuseAir(BotTravelState::NoFlight, plan.Refusal);
                else
                {
                    air.State = BotTravelState::Ready;
                    air.Seconds = plan.Length / flightSpeed + (flyingNow ? 0.0f : MOUNT_UP_SECONDS);
                    air.Note = fmt::format("{:.1f} yd/s, cruise z {:.0f}, {:.0f} yd line, +{} s mount-up", flightSpeed,
                        plan.Cruise, plan.Length, flyingNow ? 0.0f : MOUNT_UP_SECONDS);
                }
            }
        }
    }

    // Item 474: indoors (caves, buildings) or in an area without ground mounts a bot that is
    // not already riding cannot mount: neither the mount nor the air mode is available.
    // The walk is unchanged; the estimate is re-run per step, so it is priced again outside.
    if (!bot->IsMounted() && (estimate.Mount.IsReady() || estimate.Air.IsReady()))
    {
        AreaTableEntry const* hereArea = sAreaTableStore.LookupEntry(bot->GetAreaId());
        bool const noGround = hereArea && !hereArea->GetMountFlags().HasFlag(AreaMountFlags::AllowGroundMounts);
        if (!bot->IsOutdoors() || noGround)
        {
            std::string const why = !bot->IsOutdoors() ? "indoors: no mount here"
                : fmt::format("no mount here (area {} mountflags lack AllowGroundMounts)", bot->GetAreaId());
            if (estimate.Mount.IsReady())
            {
                estimate.Mount.State = BotTravelState::MissingMount;
                estimate.Mount.Note = why;
            }
            if (estimate.Air.IsReady())
            {
                estimate.Air.State = BotTravelState::MissingMount;
                estimate.Air.Note = why;
            }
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
    if (!TaxiEnabled())
    {
        estimate.Taxi.State = BotTravelState::NoTaxiRoute;
        estimate.Taxi.Note = "taxi mode disabled (Bot.Travel.Taxi = 0)";
    }
    else
    {
        // A cross-map hop prices the same way as an on-map one: the *source* node
        // has to be on the bot's map (it walks to that flight master), the
        // destination node on the destination's map. The core's own graph decides
        // whether a route exists, and a route whose legs change maps carries the
        // flight's map change (completed by BotMgr::ContinueTaxiAtMapBoundary).
        uint32 const botMapId = bot->GetMapId();
        uint32 const destMapId = dest.GetMapId();

        TaxiNodesEntry const* sourceNode = nullptr;
        TaxiNodesEntry const* destNode = nullptr;
        float sourceDist = TAXI_SOURCE_MAX_WALK_YD;
        float destDist = TAXI_DEST_MAX_WALK_YD;

        for (TaxiNodesEntry const* node : sTaxiNodesStore)
        {
            if (!IsUsableTaxiNode(bot, node))
                continue;

            if (node->ContinentID == botMapId)
            {
                float const toBot = Dist2D(node->Pos.X, node->Pos.Y, bot->GetPositionX(), bot->GetPositionY());
                if (toBot < sourceDist)
                {
                    sourceDist = toBot;
                    sourceNode = node;
                }
            }

            if (node->ContinentID == destMapId)
            {
                float const toDest = Dist2D(node->Pos.X, node->Pos.Y, dest.GetPositionX(), dest.GetPositionY());
                if (toDest < destDist)
                {
                    destDist = toDest;
                    destNode = node;
                }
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
            bool taxiMeasured = false;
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
                    // This exact flight may have been taken before: the measured wall-clock time
                    // then replaces the estimate (the fare and the walks stay the core's numbers).
                    if (float const measured = MeasuredHop(BotTravelKind::Taxi, sourceNode->ID, destNode->ID, 0, 0))
                    {
                        airSeconds = measured;
                        taxiMeasured = true;
                    }

                    bool approxToMaster = false;
                    bool approxFromNode = false;
                    WorldLocation sourcePos;
                    WorldLocation destPos;
                    GetTaxiNodePosition(sourceNode->ID, sourcePos);
                    GetTaxiNodePosition(destNode->ID, destPos);

                    float const walkToMaster = MeasurePathLength(bot, bot->GetPositionX(), bot->GetPositionY(),
                        bot->GetPositionZ(), sourcePos, approxToMaster);

                    // The landing node of a cross-map hop is on another map, where
                    // there is neither a navmesh nor a path from here: that walk is
                    // the great-circle distance, and marked as an approximation.
                    float walkFromNode = 0.0f;
                    if (destPos.GetMapId() == botMapId)
                        walkFromNode = MeasurePathLength(bot, destPos.GetPositionX(), destPos.GetPositionY(),
                            destPos.GetPositionZ(), dest, approxFromNode);
                    else
                    {
                        approxFromNode = true;
                        walkFromNode = destPos.GetExactDist(dest);
                    }

                    estimate.Taxi.State = BotTravelState::Ready;
                    estimate.Taxi.Seconds = walkToMaster / runSpeed + airSeconds + walkFromNode / runSpeed;
                    estimate.TaxiSourceNode = sourceNode->ID;
                    estimate.TaxiDestNode = destNode->ID;
                    estimate.TaxiHops = uint32(route.size() - 1);
                    estimate.Taxi.Note = "node " + std::to_string(sourceNode->ID) + " -> "
                        + std::to_string(destNode->ID) + ", " + std::to_string(route.size() - 1) + " hop(s), "
                        + std::to_string(uint32(airSeconds)) + " s in the air" + (taxiMeasured ? " (measured)" : "") + ", fare " + std::to_string(fare)
                        + " copper, walk " + std::to_string(uint32(walkToMaster)) + " yd to the master + "
                        + std::to_string(uint32(walkFromNode)) + " yd from the landing"
                        + ((approxToMaster || approxFromNode) ? ", approx path" : "");
                }
            }
        }
    }

    // Portal and transit: the two modes that can change the map. They are priced
    // by their own helpers because each walks an edge index (the portal
    // gameobjects of the bot's map, the docks of the transport routes).
    estimate.Portal = PricePortal(bot, dest, runSpeed, estimate.PortalEntry, estimate.PortalSourceMap);
    estimate.Transit = PriceTransit(bot, dest, runSpeed, estimate.TransitSpawnId, estimate.TransitSourceStop, estimate.TransitDestStop);
    estimate.Teleport = PriceTeleport(bot, dest, runSpeed, estimate.TeleportSpellId);

    // Item 521: the multi-hop planner prices a cross-map destination as the sum of its hops.
    if (PlannerEnabled() && dest.GetMapId() != bot->GetMapId())
    {
        std::vector<PlanHop> hops;
        float total = 0.0f;
        if (PlanTravel(bot, dest.GetMapId(), hops, &total, &dest))
        {
            estimate.Planned.State = BotTravelState::Ready;
            estimate.Planned.Seconds = total;
            estimate.Planned.Note = std::to_string(hops.size()) + " hop(s), first '" + hops.front().Title + "'";
        }
    }

    return estimate;
}

BotTravelModeEstimate BotTravelMgr::PricePortal(Player* bot, WorldLocation const& dest, float runSpeed,
    uint32& entry, uint32& sourceMap) const
{
    entry = 0;
    sourceMap = 0;

    BotTravelModeEstimate mode;
    if (!PortalEnabled())
    {
        mode.State = BotTravelState::NoPortal;
        mode.Note = "portal mode disabled (Bot.Travel.Portal = 0)";
        return mode;
    }

    // `BotTravelModeEstimate` defaults to `Ready` (its `State` is the first
    // member), so a mode that has not been priced yet has to be marked unusable
    // explicitly - otherwise an unsold mode reads as a 0-second trip.
    mode.State = BotTravelState::NoPortal;

    // A portal can only serve a destination on the map it lands on: a single hop
    // has to arrive (a chain of portals is not walked yet).
    struct Candidate
    {
        PortalEdge const* Edge = nullptr;
        float Rough = 0.0f;
        float WalkToPortal = 0.0f;
        float WalkFromLanding = 0.0f;
        bool ApproxToPortal = false;
        bool ApproxFromLanding = false;
    };

    std::vector<Candidate> candidates;
    if (auto itr = _portalsBySourceMap.find(bot->GetMapId()); itr != _portalsBySourceMap.end())
    {
        for (PortalEdge const* edge : itr->second)
        {
            if (edge->Dest.GetMapId() != dest.GetMapId())
                continue;

            // Cheap filter first (the rough price is the great-circle pair), then
            // a measured path for the few that could still win: the estimate runs
            // on every step entry and a measurement is a path query.
            float const toPortal = Dist2D(edge->Source.GetPositionX(), edge->Source.GetPositionY(),
                bot->GetPositionX(), bot->GetPositionY());
            if (toPortal > PORTAL_SOURCE_MAX_WALK_YD)
                continue;

            float const fromLanding = Dist2D(edge->Dest.GetPositionX(), edge->Dest.GetPositionY(),
                dest.GetPositionX(), dest.GetPositionY());
            candidates.push_back({ edge, toPortal + fromLanding, 0.0f, 0.0f, false, false });
        }
    }

    if (candidates.empty())
    {
        mode.State = BotTravelState::NoPortal;
        mode.Note = "no portal on map " + std::to_string(bot->GetMapId()) + " lands on map "
            + std::to_string(dest.GetMapId()) + " within " + std::to_string(uint32(PORTAL_SOURCE_MAX_WALK_YD)) + " yd of the bot";
        return mode;
    }

    std::sort(candidates.begin(), candidates.end(),
        [](Candidate const& a, Candidate const& b) { return a.Rough < b.Rough; });
    std::size_t const limit = std::min(candidates.size(), PORTAL_MEASURE_LIMIT);

    Candidate const* best = nullptr;
    for (std::size_t i = 0; i < limit; ++i)
    {
        Candidate& candidate = candidates[i];
        PortalEdge const& edge = *candidate.Edge;

        candidate.WalkToPortal = MeasurePathLength(bot, bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ(), edge.Source, candidate.ApproxToPortal);

        if (edge.Dest.GetMapId() == bot->GetMapId())
            candidate.WalkFromLanding = MeasurePathLength(bot, edge.Dest.GetPositionX(), edge.Dest.GetPositionY(),
                edge.Dest.GetPositionZ(), dest, candidate.ApproxFromLanding);
        else
        {
            // The landing is on another map: the bot's own navmesh cannot path
            // there (and the route travel's destination carries no height), so the
            // last leg is a *horizontal* great-circle distance and says so - a 3D
            // one would add the landing's height difference to a walk.
            candidate.ApproxFromLanding = true;
            candidate.WalkFromLanding = Dist2D(edge.Dest.GetPositionX(), edge.Dest.GetPositionY(),
                dest.GetPositionX(), dest.GetPositionY());
        }

        float const seconds = candidate.WalkToPortal / runSpeed + PORTAL_SECONDS + candidate.WalkFromLanding / runSpeed;
        if (!best || seconds < mode.Seconds)
        {
            best = &candidate;
            mode.State = BotTravelState::Ready;
            mode.Seconds = seconds;
            entry = edge.Entry;
            sourceMap = edge.SourceMap;
            mode.Note = "portal '" + edge.Name + "' (entry " + std::to_string(edge.Entry) + ", spell "
                + std::to_string(edge.SpellId) + "), walk " + std::to_string(uint32(candidate.WalkToPortal))
                + " yd to it + " + std::to_string(uint32(candidate.WalkFromLanding)) + " yd from the landing"
                + ((candidate.ApproxToPortal || candidate.ApproxFromLanding) ? ", approx path" : "");
        }
    }

    if (!mode.IsReady())
        mode.Note = "no portal on map " + std::to_string(bot->GetMapId()) + " lands on map "
            + std::to_string(dest.GetMapId()) + " with a measured walk";

    return mode;
}

float BotTravelMgr::RideSeconds(TransitRoute const& route, std::size_t board, std::size_t land)
{
    TransitStop const& from = route.Stops[board];
    TransitStop const& to = route.Stops[land];

    // The core's own schedule is the exact figure when the leg grouping lined up:
    // every dock carries the arrival the core computed for it inside the
    // transport's cycle, so the ride is the difference between the two arrivals,
    // wrapped around the cycle (a landing pier that comes first on the path means
    // the transport has to complete one).
    if (from.HasTimestamp && to.HasTimestamp && route.PeriodSeconds > 0.0f)
    {
        if (board == land)
            return route.PeriodSeconds;         // the same pier again: a whole cycle

        if (uint32 const periodMs = uint32(route.PeriodSeconds * 1000.0f))
            return float((to.ArrivalMs + periodMs - from.ArrivalMs) % periodMs) / 1000.0f;
    }

    // Fallback for a route whose schedule could not be mapped onto the path: the
    // geometry at the transport's own speed plus the scheduled waits, summed over
    // the stops the trip passes (the transport always sails its cycle forward, so
    // the range wraps when the landing pier comes first on the path).
    float seconds = 0.0f;
    std::size_t const count = route.Stops.size();
    for (std::size_t k = (board + 1) % count; ; k = (k + 1) % count)
    {
        seconds += route.Stops[k].RideSeconds;
        if (k == land || k == board)
            break;
    }

    return seconds;
}

BotTravelModeEstimate BotTravelMgr::PriceTransit(Player* bot, WorldLocation const& dest, float runSpeed,
    uint64& spawnId, uint32& sourceStop, uint32& destStop) const
{
    spawnId = 0;
    sourceStop = 0;
    destStop = 0;

    BotTravelModeEstimate mode;
    if (!TransitEnabled())
    {
        mode.State = BotTravelState::NoTransit;
        mode.Note = "transit mode disabled (Bot.Travel.Transit = 0)";
        return mode;
    }

    // Same trap as PricePortal: the struct defaults to `Ready`, so an unpriced
    // mode would read as a 0-second trip.
    mode.State = BotTravelState::NoTransit;

    float best = std::numeric_limits<float>::max();

    // A destination on another map can *only* be reached by a mode like this one,
    // so there every pier is a candidate and the price (which includes the walk
    // from it) decides. On the bot's own map a pier that is near neither end is
    // not a mode at all, so the bounds keep a pointless 3 000 yd detour out of the
    // comparison.
    bool const crossMap = dest.GetMapId() != bot->GetMapId();
    float const dockBound = crossMap ? std::numeric_limits<float>::max() : TRANSIT_DOCK_MAX_WALK_YD;
    float const destBound = crossMap ? std::numeric_limits<float>::max() : TRANSIT_DEST_MAX_WALK_YD;

    for (auto const& [routeSpawn, route] : _transitRoutes)
    {
        // The piers that flank the trip: one the bot can walk to on its own map,
        // one on the destination's map near the destination.
        std::vector<std::size_t> boardStops;
        std::vector<std::size_t> landStops;
        for (std::size_t i = 0; i < route.Stops.size(); ++i)
        {
            TransitStop const& stop = route.Stops[i];
            if (stop.MapId == bot->GetMapId()
                && Dist2D(stop.Pos.GetPositionX(), stop.Pos.GetPositionY(), bot->GetPositionX(), bot->GetPositionY()) <= dockBound)
                boardStops.push_back(i);

            if (stop.MapId == dest.GetMapId()
                && Dist2D(stop.Pos.GetPositionX(), stop.Pos.GetPositionY(), dest.GetPositionX(), dest.GetPositionY()) <= destBound)
                landStops.push_back(i);
        }

        if (boardStops.empty() || landStops.empty())
            continue;

        for (std::size_t bi : boardStops)
        {
            bool approxToDock = false;
            float const walkToDock = MeasurePathLength(bot, bot->GetPositionX(), bot->GetPositionY(),
                bot->GetPositionZ(), route.Stops[bi].Pos, approxToDock);

            bool waitEstimated = false;
            float const wait = EstimateDockWait(bot, route, route.Stops[bi], waitEstimated);

            for (std::size_t li : landStops)
            {
                bool approxFromDock = false;
                float walkFromDock;
                if (route.Stops[li].MapId == bot->GetMapId())
                    walkFromDock = MeasurePathLength(bot, route.Stops[li].Pos.GetPositionX(),
                        route.Stops[li].Pos.GetPositionY(), route.Stops[li].Pos.GetPositionZ(), dest, approxFromDock);
                else
                {
                    // A landing pier on another map than the bot: the walk from it
                    // cannot be measured on the bot's navmesh, so it is a
                    // horizontal great-circle distance (marked approximate).
                    approxFromDock = true;
                    walkFromDock = Dist2D(route.Stops[li].Pos.GetPositionX(), route.Stops[li].Pos.GetPositionY(),
                        dest.GetPositionX(), dest.GetPositionY());
                }

                // A ride the bots have actually taken beats the schedule: the measured average for
                // this exact (transport, boarding dock, landing dock) is what the trip costs here.
                float ride = MeasuredHop(BotTravelKind::Transit, routeSpawn, route.Entry, route.Stops[bi].Index, route.Stops[li].Index);
                bool const rideMeasured = ride > 0.0f;
                if (!rideMeasured)
                    ride = RideSeconds(route, bi, li);
                float const seconds = walkToDock / runSpeed + TRANSIT_BOARD_SECONDS + wait + ride + walkFromDock / runSpeed;
                if (seconds >= best)
                    continue;

                best = seconds;
                mode.State = BotTravelState::Ready;
                mode.Seconds = seconds;
                spawnId = routeSpawn;
                sourceStop = route.Stops[bi].Index;
                destStop = route.Stops[li].Index;
                mode.Note = "boat '" + route.Name + "' (guid " + std::to_string(routeSpawn) + ", entry "
                    + std::to_string(route.Entry) + "): walk " + std::to_string(uint32(walkToDock)) + " yd to the pier + "
                    + std::to_string(uint32(wait + 0.5f)) + " s wait" + (waitEstimated ? " (half its "
                    + std::to_string(uint32(route.PeriodSeconds)) + " s cycle, the transport is off this map)" : "")
                    + " + " + std::to_string(uint32(ride + 0.5f)) + " s ride" + (rideMeasured ? " (measured)" : "")
                    + " (dock " + std::to_string(route.Stops[bi].Index)
                    + " -> " + std::to_string(route.Stops[li].Index) + ") + " + std::to_string(uint32(walkFromDock))
                    + " yd from the landing" + ((approxToDock || approxFromDock) ? ", approx path" : "");
            }
        }
    }

    if (!mode.IsReady())
    {
        mode.State = BotTravelState::NoTransit;
        mode.Note = "no transport from map " + std::to_string(bot->GetMapId()) + " to map "
            + std::to_string(dest.GetMapId()) + " with a pier within " + std::to_string(uint32(TRANSIT_DOCK_MAX_WALK_YD))
            + " yd of the bot and one within " + std::to_string(uint32(TRANSIT_DEST_MAX_WALK_YD)) + " yd of the destination";
    }

    return mode;
}

Transport* BotTravelMgr::GetLiveTransport(Player* bot, uint64 spawnId) const
{
    if (!bot || !bot->GetMap())
        return nullptr;

    Transport* transport = bot->GetMap()->GetTransport(ObjectGuid::Create<HighGuid::Transport>(uint32(spawnId)));
    if (!transport || !transport->IsInWorld() || transport->GetMapId() != bot->GetMapId())
        return nullptr;     // the transport exists on every map of its path, but is only in world on its current one

    return transport;
}

float BotTravelMgr::EstimateDockWait(Player* bot, TransitRoute const& route, TransitStop const& stop, bool& estimated) const
{
    estimated = true;
    if (route.PeriodSeconds <= 0.0f)
        return 0.0f;

    Transport* transport = GetLiveTransport(bot, route.SpawnId);
    if (!transport || !stop.HasTimestamp)
        return route.PeriodSeconds * 0.5f;      // off this map (or no schedule): half a cycle

    // Already standing at the pier: nothing to wait for.
    if (Dist2D(stop.Pos.GetPositionX(), stop.Pos.GetPositionY(), transport->GetPositionX(), transport->GetPositionY()) <= TRANSIT_BOARD_RANGE_YD)
    {
        estimated = false;
        return 0.0f;
    }

    uint32 const periodMs = uint32(route.PeriodSeconds * 1000.0f);
    if (!periodMs)
        return 0.0f;

    // The transport's own cycle timer against the arrival the core scheduled for
    // the pier (both are milliseconds into the cycle, so a modular difference is
    // exactly the wait).
    uint32 const timer = transport->GetTimer() % periodMs;
    uint32 const arrival = stop.ArrivalMs % periodMs;
    uint32 const waitMs = arrival >= timer ? arrival - timer : periodMs - (timer - arrival);
    estimated = false;
    return float(waitMs) / 1000.0f;
}

BotTravelMode BotTravelMgr::PickTravelMode(BotTravelEstimate const& estimate) const
{
    bool const walkReady = estimate.Walk.IsReady();
    bool const walkAllowed = walkReady && estimate.WalkAllowed;
    float const walkSeconds = walkReady ? estimate.Walk.Seconds : 0.0f;

    // An actionable mode has to beat the walk by its own margin. When the guide
    // forbids walking - or the walk is not even possible (a destination on another
    // map, which is what a portal or a boat is for) - there is no baseline to beat:
    // any ready mode is the only way the step can proceed. Among those, the
    // cheapest wins.
    BotTravelMode best = BotTravelMode::None;
    float bestSeconds = 0.0f;
    auto consider = [&](BotTravelMode mode, BotTravelModeEstimate const& candidate, float margin)
    {
        if (!candidate.IsReady())
            return;
        if (walkAllowed && !(candidate.Seconds + margin < walkSeconds))
            return;
        if (best == BotTravelMode::None || candidate.Seconds < bestSeconds)
        {
            best = mode;
            bestSeconds = candidate.Seconds;
        }
    };

    consider(BotTravelMode::Taxi, estimate.Taxi, TAXI_EXECUTE_SAVING_SECONDS);
    consider(BotTravelMode::Hearth, estimate.Hearth, HEARTH_EXECUTE_SAVING_SECONDS);
    consider(BotTravelMode::Portal, estimate.Portal, PORTAL_EXECUTE_SAVING_SECONDS);
    consider(BotTravelMode::Transit, estimate.Transit, TRANSIT_EXECUTE_SAVING_SECONDS);
    consider(BotTravelMode::Teleport, estimate.Teleport, TELEPORT_EXECUTE_SAVING_SECONDS);

    // Item 474: air competes on price against the winning teleport-like mode and the
    // walk/mount. A flight is the mount path (TryStartMount, then MoveToArriving ->
    // TryFlyTo), so it needs a walk to beat only when the guide allows one.
    bool const airBeatsTeleport = best == BotTravelMode::None || estimate.Air.Seconds < bestSeconds;
    // The ground baseline: the cheaper of a Ready mount and the walk; with neither, air needs nothing to beat.
    float groundSeconds = std::numeric_limits<float>::max();
    if (estimate.Mount.IsReady())
        groundSeconds = std::min(groundSeconds, estimate.Mount.Seconds);
    if (walkReady)
        groundSeconds = std::min(groundSeconds, walkSeconds);
    bool const airBeatsGround = estimate.Air.Seconds < groundSeconds;
    if (estimate.Air.IsReady() && airBeatsTeleport && airBeatsGround)
        return BotTravelMode::Air;

    if (best != BotTravelMode::None)
        return best;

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

bool BotTravelMgr::PortalEnabled() const
{
    return sConfigMgr->GetBoolDefault("Bot.Travel.Portal", true);
}

bool BotTravelMgr::TeleportEnabled() const
{
    return sConfigMgr->GetBoolDefault("Bot.Travel.Teleport", true);
}

bool BotTravelMgr::GetTeleportLanding(uint32 spellId, WorldLocation& landing) const
{
    auto itr = _teleports.find(spellId);
    if (itr == _teleports.end())
        return false;

    landing = itr->second.Dest;
    return true;
}

bool BotTravelMgr::TransitEnabled() const
{
    return sConfigMgr->GetBoolDefault("Bot.Travel.Transit", true);
}

float BotTravelMgr::PortalUseRange()
{
    return PORTAL_USE_RANGE_YD;
}

bool BotTravelMgr::GetPortalSource(uint32 entry, uint32 map, WorldLocation& pos) const
{
    if (auto itr = _portalsBySourceMap.find(map); itr != _portalsBySourceMap.end())
        for (PortalEdge const* edge : itr->second)
            if (edge->Entry == entry)
            {
                pos = edge->Source;
                return true;
            }

    return false;
}

bool BotTravelMgr::GetPortalDestination(uint32 entry, uint32 map, WorldLocation& pos) const
{
    if (auto itr = _portalsBySourceMap.find(map); itr != _portalsBySourceMap.end())
        for (PortalEdge const* edge : itr->second)
            if (edge->Entry == entry)
            {
                pos = edge->Dest;
                return true;
            }

    return false;
}

float BotTravelMgr::PortalSearchRange()
{
    return PORTAL_SEARCH_RANGE_YD;
}

float BotTravelMgr::HorizontalDistance(WorldObject const* obj, Position const& pos)
{
    if (!obj)
        return 0.0f;

    return Dist2D(obj->GetPositionX(), obj->GetPositionY(), pos.GetPositionX(), pos.GetPositionY());
}

bool BotTravelMgr::GetLivePortalPosition(Player* bot, uint32 entry, WorldLocation& pos) const
{
    if (!bot || !bot->GetMap())
        return false;

    std::list<GameObject*> gameObjects;
    bot->GetGameObjectListWithEntryInGrid(gameObjects, entry, PORTAL_SEARCH_RANGE_YD);

    GameObject* nearest = nullptr;
    float best = 0.0f;
    for (GameObject* go : gameObjects)
    {
        if (!go || !go->isSpawned())
            continue;

        float const distance = go->GetDistance(bot);
        if (!nearest || distance < best)
        {
            nearest = go;
            best = distance;
        }
    }

    if (!nearest)
        return false;

    pos = WorldLocation(bot->GetMapId(), nearest->GetPositionX(), nearest->GetPositionY(), nearest->GetPositionZ());
    return true;
}

bool BotTravelMgr::UsePortal(Player* bot, uint32 entry, std::string& summary)
{
    HopFailReason reason = HopFailReason::None;
    return UsePortalImpl(bot, entry, summary, reason, /*classify*/ false);
}

bool BotTravelMgr::UsePortal(Player* bot, uint32 entry, std::string& summary, HopFailReason& reason)
{
    return UsePortalImpl(bot, entry, summary, reason, /*classify*/ true);
}

// classify = false is the old portal mode's and the old planner's behaviour, kept exactly (the spell read from
// spellCaster.spell whatever the gameobject type); true is the router executor's (item 748).
bool BotTravelMgr::UsePortalImpl(Player* bot, uint32 entry, std::string& summary, HopFailReason& reason, bool classify)
{
    summary.clear();
    reason = HopFailReason::BotState;

    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;

    // The live spawn of the portal entry, nearest the bot. The grid search is
    // phase-filtered by the core, so a portal the bot cannot see is not found.
    std::list<GameObject*> gameObjects;
    bot->GetGameObjectListWithEntryInGrid(gameObjects, entry, PORTAL_SEARCH_RANGE_YD);

    GameObject* portal = nullptr;
    float nearest = 0.0f;
    for (GameObject* go : gameObjects)
    {
        if (!go || !go->isSpawned())
            continue;

        float const distance = go->GetDistance(bot);
        if (!portal || distance < nearest)
        {
            portal = go;
            nearest = distance;
        }
    }

    if (!portal)
    {
        summary = "no spawned portal (entry " + std::to_string(entry) + ") within "
            + std::to_string(uint32(PORTAL_SEARCH_RANGE_YD)) + " yd";
        reason = HopFailReason::NoSpawnedObject;
        return false;
    }

    // The use range is horizontal: the gameobject's row can sit above the ground
    // the bot walks on, and a 3D test would then never be satisfiable.
    float const horizontal = HorizontalDistance(bot, portal->GetPosition());

    if (horizontal > PORTAL_USE_RANGE_YD)
    {
        summary = "the portal (entry " + std::to_string(entry) + ") is " + std::to_string(uint32(horizontal))
            + " yd away; the bot has to walk there first";
        return false;
    }

    // The client's own click gate (`GetGameObjectIfCanInteractWith`) is *not* used
    // here: it ends in a display-box containment test (`IsAtInteractDistance`),
    // which a bot standing right next to a portal can fail for reasons that have
    // nothing to do with the interaction (the box versus a click ray - observed
    // live on a Portal to Valdrakken at 3 yd: "cannot be interacted with"). What
    // the interaction actually needs is the bot being in the gameobject's world
    // and phase, and close enough; whether the portal fires is `Use`'s own verdict
    // (the teleport state it leaves behind).
    if (!portal->IsInWorld() || portal->GetMapId() != bot->GetMapId() || !portal->InSamePhase(bot))
    {
        summary = "the portal (entry " + std::to_string(entry) + ") is not in the bot's world or phase";
        return false;
    }

    // A mounted player is refused the gameobject's spell (the same
    // SPELL_FAILED_NOT_MOUNTED gate patch 0059 removed from the rotation).
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    bot->StopMoving();

    // Exactly what a client's right-click runs: the gameobject casts its own
    // teleport spell at the user. The cast can have a cast time, so the verdict is
    // "the teleport is pending" - either the bot is already being teleported, or a
    // cast of the portal's spell is in flight (which the plan then waits out). A
    // verdict taken immediately after the call would cancel the cast on the next
    // tick and look exactly like a portal that does nothing (observed live).
    // The spell sits in a per-type field: a spellcaster's `spellCaster.spell` (Data0) and a goober's `goober.spell`
    // (Data10; the Rut'theran "Portal to Stormwind" 293886 is one). Item 748: reading Data0 for a goober named
    // spell 0 and made the fallback cast below meaningless.
    GameObjectTemplate const* goInfo = portal->GetGOInfo();
    uint32 const spellId = !classify ? goInfo->spellCaster.spell
        : portal->GetGoType() == GAMEOBJECT_TYPE_GOOBER ? goInfo->goober.spell
        : portal->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER ? goInfo->spellCaster.spell : 0;
    portal->Use(bot);

    bool pending = bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING);
    SpellCastResult result = SPELL_CAST_OK;
    if (classify && !pending && !spellId)
    {
        summary = "the portal (entry " + std::to_string(entry) + ", type " + std::to_string(uint32(portal->GetGoType()))
            + ") has no spell and did not start a teleport";
        reason = HopFailReason::NoSpellOnObject;
        return false;
    }
    if (!pending)
    {
        // `GameObject::Use` swallows its `SpellCastResult`, so a portal whose cast
        // the core refuses looks exactly like one that is not a portal at all. The
        // spell is therefore cast the way the gameobject would have (a normal cast,
        // the gameobject as the original caster) and its result named in the log
        // and the reason: same effect, and a refusal becomes visible.
        result = bot->CastSpell(bot, spellId,
            CastSpellExtraArgs(TRIGGERED_NONE).SetOriginalCaster(portal->GetGUID()));
        pending = bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING)
            || result == SPELL_FAILED_SPELL_IN_PROGRESS;
    }

    if (!pending)
    {
        // Name the state the core refused for: `SPELL_FAILED_PREVENTED_BY_MECHANIC`
        // is the *masked* result of a silence/pacify/fear/confuse on the caster, and
        // a number in a log line is not a reason.
        TC_LOG_DEBUG("bots", "Bot '{}' portal cast refused (result {}): silenced {}, pacified {}, fleeing {}, confused {}, stunned {}, rooted {}",
            bot->GetName(), uint32(result),
            bot->IsSilenced(SPELL_SCHOOL_MASK_ALL), bot->HasUnitFlag(UNIT_FLAG_PACIFIED),
            bot->HasUnitFlag(UNIT_FLAG_FLEEING), bot->HasUnitFlag(UNIT_FLAG_CONFUSED),
            bot->HasUnitState(UNIT_STATE_STUNNED), bot->HasUnitState(UNIT_STATE_ROOT));

        summary = "the portal (entry " + std::to_string(entry) + ", spell " + std::to_string(spellId)
            + ") did not start a teleport (cast result " + std::to_string(uint32(result)) + ")";
        reason = result == SPELL_CAST_OK ? HopFailReason::DidNotMove : ClassifyCastResult(bot, spellId, result);
        return false;
    }

    summary = "stepped into portal '" + portal->GetGOInfo()->name + "' (entry " + std::to_string(entry)
        + ", spell " + std::to_string(spellId) + "), the teleport is in flight";
    reason = HopFailReason::None;
    return true;
}

float BotTravelMgr::TransitBoardRange()
{
    return TRANSIT_BOARD_RANGE_YD;
}

bool BotTravelMgr::CanTravelTo(Player* bot, uint32 mapId) const
{
    // Note the explicit comparison: map 0 is the Eastern Kingdoms, so `!mapId`
    // would refuse travel to the game's largest continent.
    if (!bot || mapId == bot->GetMapId())
        return false;

    // Item 521: with the planner on, any multi-hop route to the map counts; otherwise (or when it finds nothing)
    // the old single-hop test below decides.
    if (PlannerEnabled())
    {
        std::vector<PlanHop> hops;
        if (PlanTravel(bot, mapId, hops))
            return true;
    }

    if (PortalEnabled())
        if (auto itr = _portalsBySourceMap.find(bot->GetMapId()); itr != _portalsBySourceMap.end())
            for (PortalEdge const* edge : itr->second)
                if (edge->Dest.GetMapId() == mapId
                    && Dist2D(edge->Source.GetPositionX(), edge->Source.GetPositionY(),
                        bot->GetPositionX(), bot->GetPositionY()) <= PORTAL_SOURCE_MAX_WALK_YD)   // same filter as EstimateTravelTime (item 503)
                    return true;

    if (TransitEnabled())
        for (auto const& [spawnId, route] : _transitRoutes)
        {
            bool fromBot = false;
            bool toDestination = false;
            for (TransitStop const& stop : route.Stops)
            {
                if (stop.MapId == bot->GetMapId())
                    fromBot = true;
                if (stop.MapId == mapId)
                    toDestination = true;
            }

            if (fromBot && toDestination)
                return true;
        }

    return false;
}

bool BotTravelMgr::CanHearthTo(Player* bot, uint32 mapId) const
{
    if (!bot || mapId == bot->GetMapId() || bot->m_homebind.GetMapId() != mapId)
        return false;

    if (!bot->HasItemCount(HEARTHSTONE_ITEM_ID))
        return false;

    SpellInfo const* hearthInfo = sSpellMgr->GetSpellInfo(HEARTHSTONE_SPELL_ID, DIFFICULTY_NONE);
    return hearthInfo && bot->GetSpellHistory()->IsReady(hearthInfo, HEARTHSTONE_ITEM_ID);
}

bool BotTravelMgr::CastHearth(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat())
        return false;

    if (bot->IsNonMeleeSpellCast(false))
        return true;                        // the cast is running

    // Same constraints as TryStartTravel: a walk interrupts the cast and burns the
    // charge, and a mounted player is refused the spell.
    if (bot->isMoving())
    {
        bot->StopMoving();
        return true;
    }

    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    SpellCastResult const result = bot->CastSpell(bot, HEARTHSTONE_SPELL_ID);
    if (result != SPELL_CAST_OK)
    {
        TC_LOG_DEBUG("bots", "Bot '{}' hearthstone cast failed with result {}", bot->GetName(), uint32(result));
        return false;
    }

    return true;
}

void BotTravelMgr::RecordTransitHop(uint64 spawnId, uint32 boardStop, uint32 landStop, uint32 seconds)
{
    auto itr = _transitRoutes.find(spawnId);
    if (itr == _transitRoutes.end())
        return;

    RecordTravelHop(BotTravelKind::Transit, spawnId, itr->second.Entry, boardStop, landStop, seconds);
}

bool BotTravelMgr::GetTransitDock(uint64 spawnId, uint32 stopIndex, WorldLocation& pos) const
{
    auto itr = _transitRoutes.find(spawnId);
    if (itr == _transitRoutes.end())
        return false;

    for (TransitStop const& stop : itr->second.Stops)
        if (stop.Index == stopIndex)
        {
            pos = stop.Pos;
            return true;
        }

    return false;
}

bool BotTravelMgr::IsTransitAtDock(Player* bot, uint64 spawnId, uint32 stopIndex, bool& docked) const
{
    docked = false;

    auto itr = _transitRoutes.find(spawnId);
    if (itr == _transitRoutes.end())
        return false;

    TransitStop const* stop = nullptr;
    for (TransitStop const& candidate : itr->second.Stops)
        if (candidate.Index == stopIndex)
        {
            stop = &candidate;
            break;
        }

    if (!stop)
        return false;

    Transport* transport = GetLiveTransport(bot, spawnId);
    if (!transport)
        return false;

    float const distance = transport->GetDistance(stop->Pos.GetPositionX(), stop->Pos.GetPositionY(), stop->Pos.GetPositionZ());
    docked = distance <= TRANSIT_BOARD_RANGE_YD;
    return true;
}

Transport* BotTravelMgr::GetRidingTransport(Player* bot)
{
    if (!bot)
        return nullptr;

    return dynamic_cast<Transport*>(bot->GetTransport());
}

bool BotTravelMgr::BoardTransit(Player* bot, uint64 spawnId, uint32 stopIndex, std::string& summary)
{
    summary.clear();

    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat())
        return false;

    auto itr = _transitRoutes.find(spawnId);
    if (itr == _transitRoutes.end())
    {
        summary = "unknown transport (guid " + std::to_string(spawnId) + ")";
        return false;
    }

    TransitRoute const& route = itr->second;

    TransitStop const* stop = nullptr;
    for (TransitStop const& candidate : route.Stops)
        if (candidate.Index == stopIndex)
        {
            stop = &candidate;
            break;
        }

    if (!stop)
    {
        summary = "transport '" + route.Name + "' has no dock " + std::to_string(stopIndex);
        return false;
    }

    if (stop->MapId != bot->GetMapId())
    {
        summary = "dock " + std::to_string(stopIndex) + " is on map " + std::to_string(stop->MapId);
        return false;
    }

    float const toDock = bot->GetDistance(stop->Pos);
    if (toDock > TRANSIT_BOARD_RANGE_YD)
    {
        summary = "the bot is " + std::to_string(uint32(toDock)) + " yd from dock " + std::to_string(stopIndex);
        return false;
    }

    Transport* transport = GetLiveTransport(bot, spawnId);
    if (!transport)
    {
        summary = "the transport is on its other map right now";
        return false;
    }

    float const transportToDock = transport->GetDistance(stop->Pos.GetPositionX(), stop->Pos.GetPositionY(), stop->Pos.GetPositionZ());
    if (transportToDock > TRANSIT_BOARD_RANGE_YD)
    {
        summary = "the transport is " + std::to_string(uint32(transportToDock)) + " yd from dock "
            + std::to_string(stopIndex) + " (not docked)";
        return false;
    }

    bot->StopMoving();

    // Board where the bot stands - the same offset a client reports when it walks
    // onto the deck - and let the transport carry it. `AddPassenger` relocates the
    // bot to that offset on every transport tick, so nothing else may move it.
    Position const offset = transport->GetPositionOffsetTo(bot->GetPosition());
    transport->AddPassenger(bot, offset);
    if (GetRidingTransport(bot) != transport)
    {
        summary = "the core did not board the bot";
        return false;
    }

    summary = "aboard '" + route.Name + "' (dock " + std::to_string(stopIndex) + ")";
    return true;
}

bool BotTravelMgr::LeaveTransit(Player* bot, uint64 spawnId, std::string& summary)
{
    summary.clear();

    if (!bot)
        return false;

    Transport* transport = GetRidingTransport(bot);
    if (!transport)
    {
        summary = "the bot is not on a transport";
        return false;
    }

    if (spawnId && transport->GetGUID().GetCounter() != spawnId)
    {
        summary = "the bot is on another transport (guid " + std::to_string(transport->GetGUID().GetCounter()) + ")";
        return false;
    }

    transport->RemovePassenger(bot);
    if (GetRidingTransport(bot))
    {
        summary = "the core did not release the bot";
        return false;
    }

    bot->StopMoving();
    summary = fmt::format("stepped off '{}' at ({:.0f}, {:.0f}) map {}",
        transport->GetGOInfo()->name, bot->GetPositionX(), bot->GetPositionY(), bot->GetMapId());
    return true;
}

void BotTravelMgr::EnsureMountAbility(Player* bot)
{
    if (!bot || !bot->IsInWorld() || bot->GetLevel() < MOUNT_MIN_LEVEL)
        return;

    NoteArrival(bot);                                  // item 472: log the landing of an air leg

    // Called from the AI tick (and from the travel hook): the skill/spell work is
    // cheap but not free, and the mount lookup costs a capability scan, so once
    // per bot per interval is enough.
    uint32 const now = getMSTime();
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        uint32& nextCheck = _nextMountCheckMs[bot->GetGUID()];
        if (nextCheck && now < nextCheck)
            return;

        nextCheck = now + MOUNT_CHECK_INTERVAL_MS;
    }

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

    // Item 472: Skyriding Basics is taught by the 12.x client at level 10 (SpellLevels
    // BaseLevel 10). Its mount capabilities need it *known* (ReqSpellKnownID) and the
    // PlayerCondition 96927 is satisfied by the absence of the Steady-flight style aura
    // 404468 (AuraSpellLogic 65536 inverts the single result), so no aura is applied.
    if (sConfigMgr->GetBoolDefault("Bot.Travel.Fly.Enable", true) && !bot->HasSpell(SKYRIDING_BASICS_SPELL))
    {
        bot->LearnSpell(SKYRIDING_BASICS_SPELL, false);
        TC_LOG_INFO("bots", "Bot '{}' learned skyriding (spell {}, known now {}, spellinfo {})", bot->GetName(),
            SKYRIDING_BASICS_SPELL, bot->HasSpell(SKYRIDING_BASICS_SPELL), sSpellMgr->GetSpellInfo(SKYRIDING_BASICS_SPELL, DIFFICULTY_NONE) != nullptr);
    }

    // Item 474 (user 2026-10-13): "grant the bot account a one-time flying mount (that awards it
    // to the warband) and the bots always use that" - the smallest mount, Red Flying Cloud.
    // AddMount records it account-wide (the warband) and teaches the spell; idempotent: an
    // account that already holds it, or a bot that already knows it, is left alone.
    if (WorldSession* session = bot->GetSession())
        if (CollectionMgr* collection = session->GetCollectionMgr())
            if (!collection->GetAccountMounts().contains(BOT_MOUNT_SPELL) && [&]
                {
                    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
                    return _warbandMountGranted.insert(session->GetBattlenetAccountId()).second;
                }())
            {
                // AddMount returns false when the mount's own PlayerCondition fails (it still
                // records the mount), so the verdict is the collection, not the return value.
                collection->AddMount(BOT_MOUNT_SPELL, MOUNT_STATUS_NONE);
                if (collection->GetAccountMounts().contains(BOT_MOUNT_SPELL))
                    TC_LOG_INFO("bots", "Bot '{}' granted warband mount {} (Red Flying Cloud)", bot->GetName(), BOT_MOUNT_SPELL);
            }
    if (!bot->HasSpell(BOT_MOUNT_SPELL))
        bot->LearnSpell(BOT_MOUNT_SPELL, false);

    // A journal-mount aura restored at login (an old ground mount) is replaced: the bots always use
    // the cloud. Only collection mounts (Mount.db2) are dismounted (user 2026-10-13: "Only collection
    // mounts"); a quest or other non-journal mount aura is not in Mount.db2 and is left alone.
    if (bot->IsMounted() && !bot->IsInFlight() && !bot->GetVehicle())
    {
        uint32 foreign = 0;
        for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED))
            if (eff->GetId() != BOT_MOUNT_SPELL && sDB2Manager.GetMount(eff->GetId()) != nullptr)
                foreign = eff->GetId();
        if (foreign)
        {
            bot->RemoveAurasDueToSpell(foreign);
            TC_LOG_INFO("bots", "Bot '{}' dismounted from spell {} (the bots use warband mount {})", bot->GetName(), foreign, BOT_MOUNT_SPELL);
        }
    }

    // The mount is always the cloud; 0 where its type has no capability here (indoors), which
    // is the MissingMount meaning, re-evaluated on every check.
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        _mountSpellByBot[bot->GetGUID()] = bot->GetMountCapability(BOT_MOUNT_TYPE) ? BOT_MOUNT_SPELL : 0;
    }
}

void BotTravelMgr::NoteArrival(Player* bot)
{
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    auto itr = _flightByBot.find(bot->GetGUID());
    if (itr == _flightByBot.end() || itr->second.Done || itr->second.Refused || itr->second.X == 0.0f)
        return;
    if (getMSTime() - itr->second.AtMs < 2000 || !bot->movespline->Finalized())
        return;
    itr->second.Done = true;
    TC_LOG_INFO("bots", "Bot '{}' landed at {:.0f},{:.0f},{:.0f} ({:.0f} yd from the target), ground z {:.0f}",
        bot->GetName(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
        bot->GetDistance(itr->second.X, itr->second.Y, itr->second.Z),
        bot->GetMap()->GetHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()));
    bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanFlightLine(Player const* bot, float x, float y, float z) const
{
    FlightPlan plan;
    auto fail = [&](std::string why)
    {
        plan.Refusal = std::move(why);
        return plan;
    };
    Map* map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const sx = bot->GetPositionX(), sy = bot->GetPositionY(), sz = bot->GetPositionZ();
    constexpr float CLEARANCE = 40.0f;
    float const dist2d = bot->GetExactDist2d(x, y);
    float const stepLen = 25.0f;
    uint32 const samples = std::max<uint32>(2, uint32(dist2d / stepLen));
    float maxGround = std::max(sz, z);
    for (uint32 i = 0; i <= samples; ++i)
    {
        float const t = float(i) / float(samples);
        float const px = sx + (x - sx) * t, py = sy + (y - sy) * t;
        float const g = map->GetHeight(ps, px, py, MAX_HEIGHT, true, 2000.0f);
        if (g > INVALID_HEIGHT)
            maxGround = std::max(maxGround, g);
        // Is the point itself inside an area that refuses flying?
        if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(map->GetAreaId(ps, px, py, std::max(g, sz))))
            if (!area->GetMountFlags().HasFlag(AreaMountFlags::AllowFlyingMounts))
                return fail("an area on the line refuses flying mounts");
    }
    float const cruise = maxGround + CLEARANCE;
    if (cruise - std::min(sz, z) > 400.0f)
        return fail("terrain on the line too high");

    // Climb above the start, cruise, then descend onto the target; each sampled point
    // must be clear above ground (vmap line of sight along the cruise line).
    float const dx = x - sx, dy = y - sy, len = std::sqrt(dx * dx + dy * dy);
    float const climbDist = std::min(60.0f, len * 0.2f), descDist = std::min(80.0f, len * 0.25f);
    float const ux = dx / len, uy = dy / len;
    if (!map->isInLineOfSight(ps, sx + ux * climbDist, sy + uy * climbDist, cruise,
            x - ux * descDist, y - uy * descDist, cruise, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
        return fail("vmap obstacle on the cruise line");

    plan.Ok = true;
    plan.Cruise = cruise;
    plan.Dist2d = len;
    std::vector<G3D::Vector3>& path = plan.Path;
    path.emplace_back(sx, sy, sz);
    path.emplace_back(sx + ux * climbDist, sy + uy * climbDist, cruise);
    path.emplace_back(x - ux * descDist, y - uy * descDist, cruise);
    path.emplace_back(x, y, z);

    for (size_t i = 1; i < path.size(); ++i)
        plan.Length += (path[i] - path[i - 1]).length();
    return plan;
}

bool BotTravelMgr::TryFlyTo(Player* bot, float x, float y, float z)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Travel.Fly.Enable", true) || !bot->IsMounted())
        return false;

    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    FlightLeg& leg = _flightByBot[bot->GetGUID()];
    TC_LOG_DEBUG("bots", "Bot '{}' TryFlyTo leg ({:.0f},{:.0f}) done {} refused {}", bot->GetName(), leg.X, leg.Y, leg.Done, leg.Refused);
    bool sameTarget = std::fabs(leg.X - x) < 1.0f && std::fabs(leg.Y - y) < 1.0f;
    if (sameTarget && leg.Refused)
    {
        if (getMSTime() - leg.AtMs < 30000)
            return false;
        sameTarget = false;                                // retry after 30 s
    }
    if (sameTarget && !leg.Done)
    {
        if (!bot->movespline->Finalized() || getMSTime() - leg.AtMs < 2000)
            return true;                                   // still in the air leg (the launch is queued a tick)
        leg.Done = true;
        TC_LOG_INFO("bots", "Bot '{}' landed at {:.0f},{:.0f},{:.0f} ({:.0f} yd from the target)",
            bot->GetName(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetDistance(x, y, z));
        bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
        return false;
    }
    if (sameTarget && leg.Done)
        return false;

    leg = FlightLeg{ x, y, z, false, false, getMSTime() };

    float const minDist = sConfigMgr->GetFloatDefault("Bot.Travel.Fly.MinDistance", 150.0f);
    float const dist2d = bot->GetExactDist2d(x, y);
    if (dist2d < minDist)
    {
        leg.X = leg.Y = 0.0f;                              // too short: not a remembered refusal
        return false;
    }

    auto refuse = [&](char const* why)
    {
        leg.Refused = true;
        TC_LOG_INFO("bots", "Bot '{}' flight blocked/not allowed, ground mount: {}", bot->GetName(), why);
        return false;
    };

    // Does the mount's capability resolve to a flying one *here*?
    // A mount summoned before the bot knew Skyriding (or in a ground-only area) carries a
    // ground capability; recompute it for the current place and skills first.
    auto currentCap = [&]() -> MountCapabilityEntry const*
    {
        MountCapabilityEntry const* found = nullptr;
        for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED))
            if (MountCapabilityEntry const* c = sMountCapabilityStore.LookupEntry(eff->GetAmountAsInt()))
                if (!found || (c->Flags & MOUNT_CAPABILITY_FLAG_FLYING))
                    found = c;
        return found;
    };
    MountCapabilityEntry const* cap = currentCap();
    if (!cap || !(cap->Flags & MOUNT_CAPABILITY_FLAG_FLYING))
    {
        bot->UpdateMountCapability();
        cap = currentCap();
    }
    // Item 474: a flight only when it pays. The line is probed first (cheap, no mmaps); the
    // flight is flown only when it beats riding the leg at the bot's current mounted ground
    // speed (2D straight line = the ground lower bound). The warband cloud (BOT_MOUNT_SPELL) is
    // always flying-capable where flight is allowed, so there is no re-summon to count; a
    // non-flying capability here was refused above, with its id.
    FlightPlan const plan = PlanFlightLine(bot, x, y, z);
    if (!plan.Ok)
        return refuse(plan.Refusal.c_str());
    if (!cap || !(cap->Flags & MOUNT_CAPABILITY_FLAG_FLYING))
    {
        AreaTableEntry const* here = sAreaTableStore.LookupEntry(bot->GetAreaId());
        bool const noFly = here && !here->GetMountFlags().HasFlag(AreaMountFlags::AllowFlyingMounts);
        return refuse(fmt::format("{}mount capability {} here is not a flying one (area {}, mountflags {})",
            noFly ? "no-fly area (mountflags lack AllowFlyingMounts): " : "", cap ? cap->ID : 0, bot->GetAreaId(),
            uint32(here ? here->GetMountFlags().AsUnderlyingType() : 0)).c_str());
    }
    {
        float const flySpeed = std::max(sConfigMgr->GetFloatDefault("Bot.Travel.Fly.Speed", 65.0f), MIN_RUN_SPEED);
        float const airSeconds = plan.Length / flySpeed;
        float const rideSeconds = dist2d / std::max(bot->GetSpeed(MOVE_RUN), MIN_RUN_SPEED);
        if (airSeconds >= rideSeconds)
        {
            TC_LOG_DEBUG("bots", "Bot '{}' flight not worth it: air {:.1f} s vs ride {:.1f} s", bot->GetName(), airSeconds, rideSeconds);
            leg.Refused = true;
            return false;
        }
    }
    std::vector<G3D::Vector3> const& path = plan.Path;
    float const cruise = plan.Cruise, len = plan.Dist2d, sz = bot->GetPositionZ();

    TC_LOG_INFO("bots", "Bot '{}' travelling by air: {:.0f} yd, cruise z {:.0f} (start z {:.0f}, target z {:.0f}), capability {}",
        bot->GetName(), len, cruise, sz, z, cap->ID);
    float const flySpeed = std::max(sConfigMgr->GetFloatDefault("Bot.Travel.Fly.Speed", 65.0f), MIN_RUN_SPEED);
    bot->GetMotionMaster()->LaunchMoveSpline([path, flySpeed](Movement::MoveSplineInit& init)
    {
        init.MovebyPath(path);
        init.SetFly();
        init.SetVelocity(flySpeed);
        init.SetSmooth();
    }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
    return true;
}

void BotTravelMgr::Dismount(Player* bot)
{
    if (!bot)
        return;

    uint32 removedSpell = 0;
    if (bot->HasAuraType(SPELL_AURA_MOUNTED))
    {
        Unit::AuraEffectList const& mounted = bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED);
        if (!mounted.empty())
            removedSpell = mounted.front()->GetId();
        // HandleAuraMounted's remove branch runs Dismount(), drops the capability speed aura and the flight capability
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    }
    else
        bot->Dismount();
    bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);

    TC_LOG_DEBUG("bots", "Bot '{}' dismount: mount aura {} removed", bot->GetName(), removedSpell);
}

bool BotTravelMgr::TryStartMount(Player* bot, BotTravelEstimate const& estimate, std::string& summary)
{
    summary.clear();

    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat() || bot->IsMounted())
        return false;

    if (bot->HasAuraType(SPELL_AURA_MOUNTED))
        Dismount(bot);

    if (!estimate.Mount.IsReady() && !estimate.Air.IsReady())
        return false;

    uint32 mountSpell = 0;
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        if (auto itr = _mountSpellByBot.find(bot->GetGUID()); itr != _mountSpellByBot.end())
            mountSpell = itr->second;
    }
    if (!mountSpell)
        EnsureMountAbility(bot);
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        if (auto itr = _mountSpellByBot.find(bot->GetGUID()); itr != _mountSpellByBot.end())
            mountSpell = itr->second;
    }

    if (!mountSpell)
    {
        TC_LOG_DEBUG("bots", "Bot '{}' has no mount it can summon here", bot->GetName());
        return false;
    }

    // A mount with a cast time fails with SPELL_FAILED_MOVING while the bot walks; stop first (item 472).
    if (bot->isMoving())
        bot->StopMoving();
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
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    _mountSpellByBot.erase(guid);
    _nextMountCheckMs.erase(guid);
}

std::string BotTravelEstimate::Describe() const
{
    return "travel estimate to (" + std::to_string(int32(Destination.GetPositionX())) + ", "
        + std::to_string(int32(Destination.GetPositionY())) + ") map " + std::to_string(Destination.GetMapId()) + ": "
        + FormatMode("walk", Walk) + ", " + FormatMode("mount", Mount) + ", " + FormatMode("hearth", Hearth)
        + ", " + FormatMode("taxi", Taxi) + ", " + FormatMode("portal", Portal)
        + ", " + FormatMode("transit", Transit) + ", " + FormatMode("teleport", Teleport)
        + ", " + FormatMode("air", Air);
}

std::string BotTravelEstimate::ThrottleKey() const
{
    return std::to_string(int32(Destination.GetPositionX())) + ","
        + std::to_string(int32(Destination.GetPositionY())) + ","
        + std::to_string(Destination.GetMapId()) + "|"
        + std::to_string(uint32(Walk.State)) + "|" + std::to_string(uint32(Mount.State)) + "|"
        + std::to_string(uint32(Hearth.State)) + "|" + std::to_string(uint32(Taxi.State)) + "|"
        + std::to_string(uint32(Portal.State)) + "|" + std::to_string(uint32(Transit.State))
        + "|" + std::to_string(uint32(Teleport.State)) + "|" + std::to_string(uint32(Air.State))
        + (WalkAllowed ? "" : "|nowalk");
}

// ====================================================================================================
// Item 521, planner slice 1: the multi-hop travel planner (Bot.Travel.Planner).
// Design contract: docs/librover-travel.md section 6. Tables: characters.bot_travel_edge, gates in bot_condition (owner 'travel', item 745).
// ====================================================================================================

#include "GameEventMgr.h"
#include "Creature.h"
#include "PhaseShift.h"
#include <chrono>
#include <functional>
#include <queue>
#include <unordered_set>

namespace
{
    /// Cluster radius of the planner's nodes: endpoints on one map closer than this share a node.
    constexpr float PLANNER_CLUSTER_YD = 40.0f;
    /// Cost of an edge with no engine data, no cost_s and no coordinates to measure (a cross-map hop), seconds.
    constexpr float PLANNER_DEFAULT_EDGE_S = 30.0f;
    /// Walk links are priced on the straight line: a navmesh query per node pair is not affordable.
    constexpr float PLANNER_WALK_DETOUR = 1.3f;
    constexpr uint32 PLANNER_SYNTH_PORTAL = 0x80000000u;
    constexpr uint32 PLANNER_SYNTH_TELEPORT = 0xC0000000u;
}

namespace
{
    /// PlayerTaxi::IsTaximaskNodeKnown indexes the mask unchecked: node 0 or an id past the mask reads out of bounds.
    bool BotKnowsTaxiNode(Player* bot, uint32 node)
    {
        if (!node || !sTaxiNodesStore.LookupEntry(node))
            return false;
        if ((node - 1) / (sizeof(TaxiMask::value_type) * 8) >= bot->m_taxi.GetTaxiMask().size())
            return false;
        return bot->m_taxi.IsTaximaskNodeKnown(node);
    }

    /// Item 748: a spawn row of \a entry near \a at, whatever its phase. The grid search a hop uses is phase-filtered
    /// (and skips a despawned object), so an object it cannot see is "absent" only when no row exists at all; a
    /// phased or respawning spawn is bot state (Hyjal's Grove of Aessina flight master 41860 is phase 194).
    template <class Container>
    SpawnData const* FindSpawnRowNear(Container const& rows, uint32 entry, WorldLocation const& at, float range)
    {
        for (auto const& [spawnId, data] : rows)
            if (data.id == entry && data.mapId == at.GetMapId()
                && std::hypot(data.spawnPoint.GetPositionX() - at.GetPositionX(), data.spawnPoint.GetPositionY() - at.GetPositionY()) <= range)
                return &data;
        return nullptr;
    }
}

bool BotTravelMgr::KnowsTaxiNode(Player* bot, int32 node)
{
    // Signed: the compiler writes a negative id for a node it could not resolve (2e3856ea35's validation).
    return bot && node > 0 && BotKnowsTaxiNode(bot, uint32(node));
}

bool BotTravelMgr::PlannerEnabled() const
{
    return _plannerOn;
}

uint32 BotTravelMgr::PlannerNodeFor(uint32 map, float x, float y, float z)
{
    for (uint32 i = 0; i < _plannerNodes.size(); ++i)
        if (_plannerNodes[i].Map == map && Dist2D(_plannerNodes[i].X, _plannerNodes[i].Y, x, y) <= PLANNER_CLUSTER_YD)
            return i;
    _plannerNodes.push_back({ map, x, y, z });
    return uint32(_plannerNodes.size() - 1);
}

void BotTravelMgr::LoadPlanner()
{
    _plannerEdges.clear();
    _plannerNodes.clear();
    _plannerOut.clear();
    _plannerInstant.clear();
    _plannerByMap.clear();
    _plannerRefused = 0;
    _plannerMalformed = 0;

    // Read once (not hot-reloaded). With the planner off the tables are not even queried: a missing table
    // makes the MySQL connection abort, so only a stack that has applied the planner migration may turn it on.
    _plannerOn = sConfigMgr->GetBoolDefault("Bot.Travel.Planner", false);
    // Item 751: BotRouter resolves its edge hops (GetPlanHop) and the global ban set from this edge list, so the
    // rows are read with Bot.Travel.Router = 1 as well; PlannerEnabled() still answers Bot.Travel.Planner alone.
    bool const routerOn = sConfigMgr->GetBoolDefault("Bot.Travel.Router", false);
    if (!_plannerOn && !routerOn)
    {
        TC_LOG_INFO("bots", "BotTravelMgr: planner disabled (Bot.Travel.Planner = 0); bot_travel_edge not read");
        return;
    }

    uint32 dbEdges = 0;
    if (QueryResult edges = CharacterDatabase.Query(
        "SELECT id, kind, src_map, src_x, src_y, src_z, dst_map, dst_x, dst_y, dst_z, two_way, faction, gate_id, "
        "db_ref_type, db_ref_id, spell_id, cost_s, title, content_key, taxi_src_node, taxi_dst_node, gossip_menu_id, gossip_option_id, "
        "walk_mode FROM bot_travel_edge"))
    {
        do
        {
            Field* f = edges->Fetch();
            PlannerEdge e;
            e.Id = f[0].GetUInt32();
            e.Kind = f[1].GetUInt8();
            e.HasSrc = !f[2].IsNull();                      // src_map NULL = instant travel (contract)
            if (e.HasSrc)
            {
                if (f[3].IsNull() || f[4].IsNull())
                {
                    ++_plannerMalformed;                    // a source map without a position cannot be walked to
                    continue;
                }
                e.Src = WorldLocation(f[2].GetUInt16(), f[3].GetFloat(), f[4].GetFloat(), f[5].IsNull() ? 0.0f : f[5].GetFloat(), 0.0f);
            }
            e.HasDstZ = !f[9].IsNull();
            e.Dst = WorldLocation(f[6].GetUInt16(), f[7].GetFloat(), f[8].GetFloat(), e.HasDstZ ? f[9].GetFloat() : 0.0f, 0.0f);
            e.TwoWay = f[10].GetUInt8() != 0;
            e.Faction = f[11].GetUInt8();
            e.HasGate = !f[12].IsNull();
            e.GateId = e.HasGate ? f[12].GetUInt32() : 0;
            e.RefType = f[13].GetUInt8();
            e.RefId = f[14].GetUInt32();
            e.SpellId = f[15].IsNull() ? 0 : f[15].GetUInt32();
            e.CostS = f[16].IsNull() ? -1.0f : f[16].GetFloat();
            e.Title = f[17].GetString();
            e.ContentKey = f[18].IsNull() ? std::string() : f[18].GetString();
            // Signed columns: the compiler writes a negative id for a node it could not resolve (8 rows), and a node
            // id must exist in TaxiNodes.db2 before it may index a taximask.
            int32 const taxiSrc = f[19].IsNull() ? 0 : f[19].GetInt32();
            int32 const taxiDst = f[20].IsNull() ? 0 : f[20].GetInt32();
            e.HasTaxiNodes = taxiSrc > 0 && taxiDst > 0 && sTaxiNodesStore.LookupEntry(uint32(taxiSrc)) && sTaxiNodesStore.LookupEntry(uint32(taxiDst));
            e.TaxiSrcNode = e.HasTaxiNodes ? uint32(taxiSrc) : 0;
            e.TaxiDstNode = e.HasTaxiNodes ? uint32(taxiDst) : 0;
            e.HasGossip = !f[21].IsNull();
            e.GossipMenuId = f[21].IsNull() ? 0 : f[21].GetUInt32();
            e.GossipOptionId = f[22].IsNull() ? 0 : f[22].GetUInt32();
            e.WalkPortal = !f[23].IsNull() && f[23].GetString() == "PORTAL";
            _plannerEdges.push_back(std::move(e));
            ++dbEdges;
        }
        while (edges->NextRow());
    }

    // The engine's own portals ride along as synthetic edges (kind 1, a gameobject ref).
    uint32 portalEdges = 0;
    for (PortalEdge const& p : _portals)
    {
        PlannerEdge e;
        e.Id = PLANNER_SYNTH_PORTAL + uint32(portalEdges++);
        e.Kind = 1;
        e.HasSrc = true;
        e.Src = p.Source;
        e.Dst = p.Dest;
        e.RefType = 2;
        e.RefId = p.Entry;
        e.SpellId = p.SpellId;
        e.CostS = PORTAL_SECONDS;
        e.Title = p.Name;
        e.ContentKey = SyntheticContentKey(2, p.Entry);     // item 748: sha256("synthetic|2:<GO entry>")[:16]
        _plannerEdges.push_back(std::move(e));
    }

    // Edges with no executor stay in the data but are not traversable until one exists.
    for (PlannerEdge const& e : _plannerEdges)
        if (!HasPlannerExecutor(e))
            ++_plannerRefused;

    for (PlannerEdge& e : _plannerEdges)
    {
        if (!HasPlannerExecutor(e))
            continue;
        if (e.HasSrc)
            e.SrcNode = PlannerNodeFor(e.Src.GetMapId(), e.Src.GetPositionX(), e.Src.GetPositionY(), e.Src.GetPositionZ());
        e.DstNode = PlannerNodeFor(e.Dst.GetMapId(), e.Dst.GetPositionX(), e.Dst.GetPositionY(), e.Dst.GetPositionZ());
    }

    _plannerOut.assign(_plannerNodes.size(), {});
    for (uint32 i = 0; i < _plannerEdges.size(); ++i)
    {
        PlannerEdge const& e = _plannerEdges[i];
        if (!HasPlannerExecutor(e))
            continue;
        if (!e.HasSrc)
        {
            _plannerInstant.push_back(i);
            continue;
        }
        _plannerOut[e.SrcNode].push_back({ i, false });
        if (e.TwoWay && e.Kind != 2)       // a spellclick is not reversible: the creature sits at the source
            _plannerOut[e.DstNode].push_back({ i, true });
    }
    for (uint32 n = 0; n < _plannerNodes.size(); ++n)
        _plannerByMap[_plannerNodes[n].Map].push_back(n);

    // Item 745: an edge's gate_id is a bot_condition cond_id (owner 'travel'); a gate with no rows stays closed.
    uint32 gatedEdges = 0, gatesMissing = 0;
    std::unordered_set<uint32> gateIds;
    for (PlannerEdge const& e : _plannerEdges)
    {
        if (!e.HasGate)
            continue;
        ++gatedEdges;
        gateIds.insert(e.GateId);
        if (!FindBotCondition(BotConditionOwner::Travel, e.GateId))
            ++gatesMissing;
    }
    TC_LOG_INFO("bots", "BotTravelMgr: planner {}: {} edge(s) loaded ({} from bot_travel_edge, {} engine portal(s)), {} refused (no executor yet), {} malformed rejected, {} gated edge(s) over {} bot_condition gate(s) ({} edge(s) name a missing gate: closed), {} node(s) (cluster radius {} yd); teleport spells ({}) join per bot at plan time",
        _plannerOn ? "enabled" : "disabled (Bot.Travel.Planner = 0; edges read for Bot.Travel.Router)",
        _plannerEdges.size(), dbEdges, portalEdges, _plannerRefused, _plannerMalformed, gatedEdges, gateIds.size(), gatesMissing,
        _plannerNodes.size(), uint32(PLANNER_CLUSTER_YD), _teleports.size());

    // Item 748: the persisted bans, now that the edge list (and its synthetic twins) exists.
    LoadTravelBans();
}

bool BotTravelMgr::HasPlannerExecutor(PlannerEdge const& e) const
{
    return HopExecutable(e.Kind, e.RefType, e.HasSrc, e.SpellId);
}

BotTravelMgr::HopShape BotTravelMgr::ShapeOf(PlanHop const& hop)
{
    HopShape shape;
    shape.Kind = hop.Kind; shape.RefType = hop.RefType; shape.HasSrc = hop.HasSrc; shape.SpellId = hop.SpellId;
    shape.HasTaxiNodes = hop.TaxiSrcNode && hop.TaxiDstNode; shape.HasGossip = hop.HasGossip; shape.WalkPortal = hop.WalkPortal;
    return shape;
}

bool BotTravelMgr::HopExecutable(uint8 kind, uint8 refType, bool hasSrc, uint32 spellId)
{
    // Mirrors ExecutePlanHop: spellclick on a creature, a portal gameobject, an instant spell cast.
    if (kind == 2 && refType == 1 && hasSrc)
        return true;
    if (kind == 1 && refType == 2 && hasSrc)
        return true;
    if (kind == 8 && !hasSrc && spellId)
        return true;
    return false;
}

bool BotTravelMgr::RouterHopExecutable(HopShape const& s)
{
    // Mirrors the router executor (ExecutePlanHop's HopOutcome overload), one line per executor (item 748).
    switch (s.Kind)
    {
        case 1:  return s.HasSrc && s.RefType == 2;                        // portal gameobject
        case 2:  return s.HasSrc && s.RefType == 1;                        // spellclick on a creature
        case 3:  return s.HasSrc && s.RefType == 4;                        // walk into an AreaTrigger.db2 entry
        case 4:  return s.HasSrc && s.RefType == 1 && s.HasGossip;         // gossip option of a creature
        case 8:  return !s.HasSrc && s.SpellId;                            // instant spell cast
        case 9:  return !s.HasSrc && s.RefType == 5 && s.SpellId;          // use an item (its on-use spell)
        case 10: return s.HasSrc && (s.RefType == 4 || s.RefType == 2);    // dungeon entrance: areatrigger or gameobject
                                                                           // (ref 1 = creature: no executor)
        case 11: return s.HasSrc && s.RefType == 1 && s.HasTaxiNodes;      // flight from a flight master
        case 12:
        case 13: return s.HasSrc && s.WalkPortal;                          // walk-on teleport pad / portal
        default: return false;                                             // 5-7 transports: no executor here
    }
}

void BotTravelMgr::MarkPlanHopBad(Player* bot, uint32 edgeId)
{
    if (!bot)
        return;
    constexpr uint32 BAD_HOP_MS = 5 * MINUTE * IN_MILLISECONDS;
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    _badHops[bot->GetGUID()][edgeId] = getMSTime() + BAD_HOP_MS;
    _planCache.clear();
}

void BotTravelMgr::BackOffPlanHop(Player* bot, uint32 edgeId)
{
    // The router's bot-state failure (item 748): the old planner's per-bot skip list, read by BotRouter::Plan.
    MarkPlanHopBad(bot, edgeId);
}

std::unordered_set<uint32> BotTravelMgr::BackedOffHops(Player* bot) const
{
    std::unordered_set<uint32> out;
    if (!bot)
        return out;
    uint32 const nowMs = getMSTime();
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    if (auto b = _badHops.find(bot->GetGUID()); b != _badHops.end())
        for (auto const& [edgeId, untilMs] : b->second)
            if (int32(untilMs - nowMs) > 0)
                out.insert(edgeId);
    return out;
}

bool BotTravelMgr::EdgeUsable(Player* bot, PlannerEdge const& e) const
{
    if (e.Faction == 1 && bot->GetTeamId() != TEAM_ALLIANCE)
        return false;
    if (e.Faction == 2 && bot->GetTeamId() != TEAM_HORDE)
        return false;
    if (e.HasGate)
    {
        // Item 745: the shared evaluator; an Unknown/unparsed row (or a missing gate) keeps the edge closed.
        std::vector<BotGuideStepCondition> const* gate = FindBotCondition(BotConditionOwner::Travel, e.GateId);
        if (!gate || !EvaluateBotConditionRows(bot, *gate, /*unknownValue*/ false))
            return false;
    }
    if (e.Kind == 8 && e.SpellId && !bot->HasSpell(e.SpellId))
        return false;
    if (e.Kind == 9 && e.RefType == 5 && !bot->HasItemCount(e.RefId))
        return false;
    return true;
}

float BotTravelMgr::EdgeSeconds(Player* bot, PlannerEdge const& e, bool /*reverse*/, float runSpeed) const
{
    // 1. the engine's own data: a measured hop (kind 3 = planner edge, keyed by the edge id) ...
    if (float const measured = MeasuredHop(BotTravelKind(3), e.Id, 0, 0, 0); measured > 0.0f)
        return measured;
    // ... or the spell's cast time plus its remaining cooldown.
    if (e.SpellId && e.Kind != 2)
        if (SpellInfo const* info = sSpellMgr->GetSpellInfo(e.SpellId, DIFFICULTY_NONE))
        {
            float const cast = float(info->CalcCastTime()) / float(IN_MILLISECONDS);
            float const cd = std::chrono::duration<float>(bot->GetSpellHistory()->GetRemainingCooldown(info)).count();
            if (cast > 0.0f || cd > 0.0f)
                return cast + cd;
        }
    // 2. the compiler's cost.
    if (e.CostS >= 0.0f)
        return e.CostS;
    // 3. distance / run speed when both ends are on one map, else a flat default.
    if (e.HasSrc && e.Src.GetMapId() == e.Dst.GetMapId())
        return Dist2D(e.Src.GetPositionX(), e.Src.GetPositionY(), e.Dst.GetPositionX(), e.Dst.GetPositionY()) / std::max(runSpeed, 1.0f);
    return PLANNER_DEFAULT_EDGE_S;
}

bool BotTravelMgr::PlanTravel(Player* bot, uint32 destMap, std::vector<PlanHop>& hops, float* totalSeconds, WorldLocation const* destPos) const
{
    hops.clear();
    if (!bot || !_plannerOn || bot->GetMapId() == destMap)
        return false;

    uint32 const nowMs = getMSTime();
    auto const key = std::make_tuple(bot->GetGUID().GetCounter(), destMap,
        destPos ? int32(destPos->GetPositionX()) : INT32_MIN, destPos ? int32(destPos->GetPositionY()) : INT32_MIN);
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        auto itr = _planCache.find(key);
        if (itr != _planCache.end() && int32(itr->second.ExpiresMs - nowMs) > 0)
        {
            if (!itr->second.Found)
                return false;
            hops = itr->second.Hops;
            if (totalSeconds)
                *totalSeconds = itr->second.Total;
            return true;
        }
    }

    auto const t0 = std::chrono::steady_clock::now();
    float const runSpeed = std::max(bot->GetSpeed(MOVE_RUN), 1.0f);

    // Node ids: [0, N) the static clusters; N the bot's position; then the destination point and the bot's teleport landings.
    uint32 const N = uint32(_plannerNodes.size());
    std::vector<PlannerNode> extra;
    extra.push_back({ bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() });
    uint32 const start = N;
    uint32 dest = UINT32_MAX;
    if (destPos)
    {
        extra.push_back({ destMap, destPos->GetPositionX(), destPos->GetPositionY(), destPos->GetPositionZ() });
        dest = N + 1;
    }
    std::vector<std::pair<uint32, uint32>> teleportNodes;       // (node, spell)
    for (auto const& [spellId, tp] : _teleports)
    {
        if (tp.Dest.GetMapId() == bot->GetMapId() || _badTeleports.count(spellId) || !bot->HasSpell(spellId))
            continue;
        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info || !bot->GetSpellHistory()->IsReady(info))       // would fail now: not offered
            continue;
        extra.push_back({ tp.Dest.GetMapId(), tp.Dest.GetPositionX(), tp.Dest.GetPositionY(), tp.Dest.GetPositionZ() });
        teleportNodes.emplace_back(N + uint32(extra.size()) - 1, spellId);
    }
    auto node = [&](uint32 i) -> PlannerNode const& { return i < N ? _plannerNodes[i] : extra[i - N]; };
    uint32 const total = N + uint32(extra.size());

    std::unordered_map<uint32, uint32> bad;
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        if (auto b = _badHops.find(bot->GetGUID()); b != _badHops.end())
        {
            for (auto it = b->second.begin(); it != b->second.end();)
                if (int32(it->second - nowMs) <= 0) it = b->second.erase(it); else { bad.emplace(it->first, it->second); ++it; }
        }
    }

    // Per-edge usability and price, computed once per call and only for edges the search touches.
    std::vector<int8> usable(_plannerEdges.size(), -1);
    std::vector<float> secs(_plannerEdges.size(), 0.0f);
    auto edgeOk = [&](uint32 i) -> bool
    {
        if (usable[i] < 0)
        {
            PlannerEdge const& e = _plannerEdges[i];
            bool ok = !bad.count(e.Id) && EdgeUsable(bot, e);
            if (ok && e.SpellId && e.Kind == 8)
            {
                SpellInfo const* info = sSpellMgr->GetSpellInfo(e.SpellId, DIFFICULTY_NONE);
                ok = info && bot->GetSpellHistory()->IsReady(info);
            }
            usable[i] = ok ? 1 : 0;
            if (ok)
                secs[i] = EdgeSeconds(bot, e, false, runSpeed);
        }
        return usable[i] == 1;
    };

    struct Prev { uint32 From = UINT32_MAX; int32 Edge = -1; bool Reverse = false; uint32 TeleportSpell = 0; float Seconds = 0.0f; };
    std::vector<float> dist(total, std::numeric_limits<float>::infinity());
    std::vector<Prev> prev(total);
    std::vector<bool> done(total, false);
    using QItem = std::pair<float, uint32>;
    std::priority_queue<QItem, std::vector<QItem>, std::greater<QItem>> queue;
    auto relax = [&](uint32 u, uint32 v, float cost, int32 e, bool rev, uint32 tp)
    {
        if (dist[u] + cost < dist[v])
        {
            dist[v] = dist[u] + cost;
            prev[v] = { u, e, rev, tp, cost };
            queue.emplace(dist[v], v);
        }
    };
    auto walkCost = [&](uint32 a, uint32 b)
    {
        PlannerNode const& A = node(a);
        PlannerNode const& B = node(b);
        return Dist2D(A.X, A.Y, B.X, B.Y) * PLANNER_WALK_DETOUR / runSpeed;
    };

    dist[start] = 0.0f;
    queue.emplace(0.0f, start);
    uint32 goal = UINT32_MAX;
    while (!queue.empty())
    {
        auto [d, u] = queue.top();
        queue.pop();
        if (done[u] || d > dist[u])
            continue;
        done[u] = true;

        // Terminate at the destination point, or (map-only query) at the first node on the destination map.
        if (destPos ? u == dest : (u != start && node(u).Map == destMap))
        {
            goal = u;
            break;
        }

        uint32 const map = node(u).Map;
        if (auto m = _plannerByMap.find(map); m != _plannerByMap.end())
            for (uint32 v : m->second)
                if (v != u && !done[v])
                    relax(u, v, walkCost(u, v), -1, false, 0);
        for (uint32 v = N; v < total; ++v)           // the few extra nodes on this map
            if (v != u && !done[v] && extra[v - N].Map == map)
                relax(u, v, walkCost(u, v), -1, false, 0);

        if (u == start)
        {
            for (auto const& [tn, spell] : teleportNodes)
            {
                SpellInfo const* info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
                float const cost = float(info->CalcCastTime()) / float(IN_MILLISECONDS);
                relax(u, tn, cost > 0.0f ? cost : 1.0f, -1, false, spell);
            }
            for (uint32 i : _plannerInstant)
                if (edgeOk(i))
                    relax(u, _plannerEdges[i].DstNode, secs[i], int32(i), false, 0);
        }

        if (u < N)
            for (PlannerOut const& o : _plannerOut[u])
                if (edgeOk(o.Edge))
                {
                    PlannerEdge const& e = _plannerEdges[o.Edge];
                    relax(u, o.Reverse ? e.SrcNode : e.DstNode, secs[o.Edge], int32(o.Edge), o.Reverse, 0);
                }
    }

    bool found = goal != UINT32_MAX;
    std::vector<PlanHop> rev;
    float totalS = 0.0f;
    if (found)
    {
        totalS = dist[goal];
        for (uint32 n = goal; prev[n].From != UINT32_MAX; n = prev[n].From)
        {
            Prev const& pr = prev[n];
            if (pr.Edge < 0 && !pr.TeleportSpell)
                continue;                                   // a walk link: the next hop walks to its source
            PlanHop h;
            h.Seconds = pr.Seconds;
            if (pr.Edge >= 0)
            {
                PlannerEdge const& e = _plannerEdges[pr.Edge];
                h.EdgeId = e.Id; h.Reverse = pr.Reverse; h.Kind = e.Kind; h.HasSrc = e.HasSrc; h.HasDstZ = e.HasDstZ;
                h.Src = pr.Reverse ? e.Dst : e.Src; h.Dst = pr.Reverse ? e.Src : e.Dst;
                h.RefType = e.RefType; h.RefId = e.RefId; h.SpellId = e.SpellId; h.Title = e.Title;
            }
            else
            {
                auto const& tp = _teleports.at(pr.TeleportSpell);
                h.EdgeId = PLANNER_SYNTH_TELEPORT | pr.TeleportSpell; h.Kind = 8; h.RefType = 3; h.RefId = pr.TeleportSpell;
                h.SpellId = pr.TeleportSpell; h.Dst = tp.Dest; h.Title = tp.Name;
            }
            rev.push_back(std::move(h));
        }
        hops.assign(rev.rbegin(), rev.rend());
        found = !hops.empty();
    }

    auto const us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count();
    TC_LOG_DEBUG("bots", "planner: PlanTravel {} -> map {} took {} us ({} node(s), {})", bot->GetName(), destMap, us, total,
        found ? "found" : "none");

    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        if (_planCache.size() > 4096)
            _planCache.clear();
        PlanCacheEntry& entry = _planCache[key];
        entry.ExpiresMs = nowMs + 5000;                 // negative results are cached too
        entry.Found = found;
        entry.Total = totalS;
        entry.Hops = hops;
    }
    if (found && totalSeconds)
        *totalSeconds = totalS;
    return found;
}

bool BotTravelMgr::GetPlanHop(uint32 edgeId, bool reverse, PlanHop& h) const
{
    if ((edgeId & PLANNER_SYNTH_TELEPORT) == PLANNER_SYNTH_TELEPORT)
    {
        auto itr = _teleports.find(edgeId & ~PLANNER_SYNTH_TELEPORT);
        if (itr == _teleports.end())
            return false;
        h = PlanHop();
        h.EdgeId = edgeId; h.Kind = 8; h.RefType = 3; h.RefId = itr->first; h.SpellId = itr->first;
        h.Dst = itr->second.Dest; h.Title = itr->second.Name;
        h.ContentKey = SyntheticContentKey(3, itr->first);
        return true;
    }
    for (PlannerEdge const& e : _plannerEdges)
        if (e.Id == edgeId)
        {
            h = PlanHop();
            FillPlanHop(e, reverse, h);
            return true;
        }
    return false;
}

void BotTravelMgr::FillPlanHop(PlannerEdge const& e, bool reverse, PlanHop& h) const
{
    h.EdgeId = e.Id; h.Reverse = reverse; h.Kind = e.Kind; h.HasSrc = e.HasSrc; h.HasDstZ = e.HasDstZ;
    h.Src = reverse ? e.Dst : e.Src; h.Dst = reverse ? e.Src : e.Dst;
    h.RefType = e.RefType; h.RefId = e.RefId; h.SpellId = e.SpellId; h.Title = e.Title;
    h.ContentKey = e.ContentKey;
    h.TaxiSrcNode = reverse ? e.TaxiDstNode : e.TaxiSrcNode;
    h.TaxiDstNode = reverse ? e.TaxiSrcNode : e.TaxiDstNode;
    h.HasGossip = e.HasGossip; h.GossipMenuId = e.GossipMenuId; h.GossipOptionId = e.GossipOptionId;
    h.WalkPortal = e.WalkPortal;
}

char const* BotTravelMgr::HopFailReasonName(HopFailReason r)
{
    switch (r)
    {
        case HopFailReason::None:                  return "none";
        case HopFailReason::BotState:              return "bot_state";
        case HopFailReason::Moving:                return "moving";
        case HopFailReason::InProgress:            return "in_progress";
        case HopFailReason::Combat:                return "combat";
        case HopFailReason::Dead:                  return "dead";
        case HopFailReason::MountedOrVehicle:      return "mounted_or_vehicle";
        case HopFailReason::TaxiNodeUnknown:       return "taxi_node_unknown";
        case HopFailReason::CannotEnter:           return "cannot_enter";
        case HopFailReason::Cooldown:              return "cooldown";
        case HopFailReason::CastResult:            return "cast_result";
        case HopFailReason::DidNotMove:            return "did_not_move";
        // The deterministic names are bot_travel_edge_defect.reason's ENUM values.
        case HopFailReason::NoSpawnedObject:       return "no_spawned_object";
        case HopFailReason::NoClickSpell:          return "no_click_spell";
        case HopFailReason::SpellclickRefused:     return "spellclick_refused";
        case HopFailReason::ConditionRefused:      return "condition_refused";
        case HopFailReason::SpellUnavailable:      return "spell_unavailable";
        case HopFailReason::NoSpellOnObject:       return "no_spell_on_object";
        case HopFailReason::NoGossipOption:        return "no_gossip_option";
        case HopFailReason::AreaTriggerNoTeleport: return "areatrigger_no_teleport";
        case HopFailReason::TransportNeverArrives: return "transport_never_arrives";
    }
    return "bot_state";
}

BotTravelMgr::HopFailReason BotTravelMgr::ClassifyCastResult(Player* bot, uint32 spellId, SpellCastResult result)
{
    // docs/librover-port.md sections 8 and 10.1. The 617 numbers are this enum: 75 SPELL_FAILED_MOVING,
    // 126 SPELL_FAILED_SPELL_IN_PROGRESS, 128 SPELL_FAILED_SPELL_UNAVAILABLE, 129 SPELL_FAILED_STUNNED,
    // 172 SPELL_FAILED_PREVENTED_BY_MECHANIC.
    switch (result)
    {
        case SPELL_CAST_OK:
            return HopFailReason::None;
        case SPELL_FAILED_SPELL_UNAVAILABLE:
            return HopFailReason::SpellUnavailable;
        case SPELL_FAILED_PREVENTED_BY_MECHANIC:
            // The same code is a silence/pacify/fear/confuse on the caster (bot state) and the ErrorType of a
            // `conditions` SourceType 17 row (world DB: 65728's level >= 58 row carries ErrorType 172). It is a
            // condition refusal only when the spell's own conditions fail for this bot.
            if (!sConditionMgr->IsObjectMeetingNotGroupedConditions(CONDITION_SOURCE_TYPE_SPELL, spellId, bot))
                return HopFailReason::ConditionRefused;
            return HopFailReason::CastResult;
        case SPELL_FAILED_MOVING:
            return HopFailReason::Moving;
        case SPELL_FAILED_SPELL_IN_PROGRESS:
            return HopFailReason::InProgress;
        case SPELL_FAILED_AFFECTING_COMBAT:
            return HopFailReason::Combat;
        case SPELL_FAILED_NOT_MOUNTED:
        case SPELL_FAILED_NOT_ON_TAXI:
            return HopFailReason::MountedOrVehicle;
        case SPELL_FAILED_NOT_READY:
        case SPELL_FAILED_ITEM_NOT_READY:
            return HopFailReason::Cooldown;
        case SPELL_FAILED_STUNNED:            // 129 (the Valdrakken clicks of item 617): unclassified, bot state
        default:
            return HopFailReason::CastResult;
    }
}

std::string BotTravelMgr::SyntheticContentKey(uint8 refType, uint32 refId)
{
    std::string const text = "synthetic|" + std::to_string(uint32(refType)) + ":" + std::to_string(refId);
    return ByteArrayToHexStr(Trinity::Crypto::SHA256::GetDigestOf(text)).substr(0, 16);
}

std::shared_ptr<BotTravelMgr::BanSnapshot const> BotTravelMgr::GetBans() const
{
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    if (!_bans)
        return std::make_shared<BanSnapshot const>();
    return _bans;
}

bool BotTravelMgr::IsContentKeyBanned(std::string const& key) const
{
    if (key.empty())
        return false;
    std::shared_ptr<BanSnapshot const> const bans = GetBans();
    return bans->Keys.count(key) != 0;
}

void BotTravelMgr::RebuildBansLocked()
{
    auto snap = std::make_shared<BanSnapshot>();
    snap->Keys = _bannedKeys;

    // A portal gameobject is one object however many rows name it: a banned kind-1 edge also covers every other
    // portal edge of the same GO entry whose source is the same spot (its key joins the snapshot), so the twin cannot
    // keep the failing loop alive. Only BotRouter reads the snapshot; the old planner never sees a ban.
    struct Twin { uint32 Entry; uint32 Map; float X, Y; };
    std::vector<Twin> twins;
    for (PlannerEdge const& e : _plannerEdges)
        if (!e.ContentKey.empty() && _bannedKeys.count(e.ContentKey) && e.Kind == 1 && e.RefType == 2 && e.HasSrc)
            twins.push_back({ e.RefId, e.Src.GetMapId(), e.Src.GetPositionX(), e.Src.GetPositionY() });
    if (!twins.empty())
        for (PlannerEdge const& e : _plannerEdges)
        {
            if (e.ContentKey.empty() || snap->Keys.count(e.ContentKey) || e.Kind != 1 || e.RefType != 2 || !e.HasSrc)
                continue;
            for (Twin const& t : twins)
                if (t.Entry == e.RefId && t.Map == e.Src.GetMapId()
                    && Dist2D(t.X, t.Y, e.Src.GetPositionX(), e.Src.GetPositionY()) <= PORTAL_SEARCH_RANGE_YD)
                {
                    snap->Keys.insert(e.ContentKey);
                    break;
                }
        }
    _bans = std::move(snap);
}

void BotTravelMgr::LoadTravelBans()
{
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    _bannedKeys.clear();
    if (QueryResult result = CharacterDatabase.Query("SELECT content_key FROM bot_travel_edge_defect WHERE banned = 1"))
    {
        do
            _bannedKeys.insert(result->Fetch()[0].GetString());
        while (result->NextRow());
    }
    RebuildBansLocked();
    uint32 const twinKeys = uint32(_bans->Keys.size() - _bannedKeys.size());
    TC_LOG_INFO("server.loading", "travel bans: loaded {} (bot_travel_edge_defect banned = 1; {} portal twin key(s) covered)", _bannedKeys.size(), twinKeys);
    TC_LOG_INFO("bots", "travel bans: loaded {} (bot_travel_edge_defect banned = 1; {} portal twin key(s) covered)", _bannedKeys.size(), twinKeys);
}

uint32 BotTravelMgr::UnbanTravelEdges(std::string const& keyOrAll)
{
    uint32 lifted = 0;
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    if (keyOrAll == "all")
    {
        lifted = uint32(_bannedKeys.size());
        _bannedKeys.clear();
        CharacterDatabase.DirectExecute("UPDATE bot_travel_edge_defect SET banned = 0 WHERE banned = 1");
    }
    else
    {
        lifted = uint32(_bannedKeys.erase(keyOrAll));
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_BOT_TRAVEL_EDGE_DEFECT_UNBAN);
        stmt->setString(0, keyOrAll);
        CharacterDatabase.DirectExecute(stmt);
    }
    RebuildBansLocked();
    TC_LOG_INFO("bots", "travel unban: {} key(s) lifted ({})", lifted, keyOrAll);
    return lifted;
}

void BotTravelMgr::BanPlanHop(Player* bot, PlanHop const& hop, HopFailReason reason, std::string const& detail)
{
    if (!bot)
        return;
    if (hop.ContentKey.empty())
    {
        // No key to ban by (cannot happen for a bot_travel_edge row: content_key is never NULL there).
        TC_LOG_INFO("bots", "travel ban: edge {} has no content key; backing off for '{}' only ({})", hop.EdgeId, bot->GetName(), HopFailReasonName(reason));
        BackOffPlanHop(bot, hop.EdgeId);
        return;
    }
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        _bannedKeys.insert(hop.ContentKey);
        RebuildBansLocked();
    }
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPS_BOT_TRAVEL_EDGE_DEFECT);
    stmt->setString(0, hop.ContentKey);
    stmt->setUInt32(1, hop.EdgeId);
    stmt->setString(2, std::string(HopFailReasonName(reason)));
    stmt->setUInt32(3, uint32(bot->GetGUID().GetCounter()));
    stmt->setUInt16(4, uint16(bot->GetMapId()));
    stmt->setString(5, detail.substr(0, 255));
    CharacterDatabase.Execute(stmt);
    TC_LOG_INFO("bots", "travel ban: edge {} key {} reason {} by '{}': {}", hop.EdgeId, hop.ContentKey, HopFailReasonName(reason), bot->GetName(), detail);
}

void BotTravelMgr::ReportPlanHopFailure(Player* bot, PlanHop const& hop, HopFailReason reason, std::string const& detail)
{
    if (IsDeterministic(reason))
        BanPlanHop(bot, hop, reason, detail);
    else
        BackOffPlanHop(bot, hop.EdgeId);
}

bool BotTravelMgr::ExecutePlanHop(Player* bot, PlanHop const& hop, bool& needsWalk, WorldLocation& walkTo, std::string& summary)
{
    needsWalk = false;
    summary.clear();
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;

    // Spell and item hops (kinds 8/9) are instant from anywhere: cast the spell.
    if (!hop.HasSrc)
    {
        if (!hop.SpellId)
        {
            summary = "TODO: instant hop without a spell (item/hearth) is not executed in slice 1";
            return false;
        }
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        bot->StopMoving();
        SpellCastResult const r = bot->CastSpell(bot, hop.SpellId, TRIGGERED_NONE);
        summary = "cast spell " + std::to_string(hop.SpellId) + " (result " + std::to_string(uint32(r)) + ")";
        return r == SPELL_CAST_OK;
    }

    if (hop.Src.GetMapId() != bot->GetMapId())
    {
        summary = "the hop starts on map " + std::to_string(hop.Src.GetMapId()) + ", the bot is on " + std::to_string(bot->GetMapId());
        return false;
    }

    switch (hop.Kind)
    {
        case 2:     // spellclick on a creature
        {
            std::list<Creature*> found;
            bot->GetCreatureListWithEntryInGrid(found, hop.RefId, PORTAL_SEARCH_RANGE_YD);
            Creature* target = nullptr;
            float best = 0.0f;
            for (Creature* c : found)
            {
                float const d = c->GetDistance(bot);
                if (c->IsAlive() && (!target || d < best)) { target = c; best = d; }
            }
            if (!target)
            {
                // Not in the grid yet: walk to the edge's source coordinate.
                walkTo = hop.Src;
                needsWalk = HorizontalDistance(bot, hop.Src) > PORTAL_USE_RANGE_YD;
                if (needsWalk)
                    return true;
                summary = "no live creature " + std::to_string(hop.RefId) + " near the hop source";
                return false;
            }
            if (HorizontalDistance(bot, target->GetPosition()) > PORTAL_USE_RANGE_YD)
            {
                walkTo = WorldLocation(bot->GetMapId(), target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), 0.0f);
                needsWalk = true;
                return true;
            }
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);
            bot->StopMoving();
            target->HandleSpellClick(bot);
            summary = "spellclicked creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "' (spell " + std::to_string(hop.SpellId) + ")";
            return true;
        }
        case 1:     // portal gameobject: the existing executor
            if (hop.RefType == 2)
            {
                if (HorizontalDistance(bot, hop.Src) > PORTAL_USE_RANGE_YD)
                {
                    walkTo = hop.Src;
                    needsWalk = true;
                    return true;
                }
                return UsePortal(bot, hop.RefId, summary);
            }
            [[fallthrough]];
        default:
            summary = "TODO: edge kind " + std::to_string(hop.Kind) + " has no executor in slice 1";
            return false;
    }
}

BotTravelMgr::HopOutcome BotTravelMgr::ExecutePlanHop(Player* bot, PlanHop const& hop, WorldLocation& walkTo, std::string& summary, HopFailReason& reason)
{
    summary.clear();
    reason = HopFailReason::None;
    auto fail = [&](HopFailReason r, std::string text) { reason = r; summary = std::move(text); return HopOutcome::Failed; };
    auto walk = [&](WorldLocation const& to) { walkTo = to; return HopOutcome::Walk; };
    auto here = [&](Position const& p) { return WorldLocation(bot->GetMapId(), p.GetPositionX(), p.GetPositionY(), p.GetPositionZ(), 0.0f); };

    if (!bot || !bot->IsInWorld())
        return fail(HopFailReason::BotState, "the bot is not in the world");
    if (!bot->IsAlive())
        return fail(HopFailReason::Dead, "the bot is dead");
    if (bot->GetVehicle())
        return fail(HopFailReason::MountedOrVehicle, "the bot is on a vehicle");
    if (bot->IsInFlight())
        return fail(HopFailReason::InProgress, "the bot is on a flight");

    // Get ready for the action itself (never for a walk): a mounted player is refused most of these, a moving one
    // every cast. Combat is bot state: the hop is tried again once the fight is over.
    auto prepareAction = [&](char const* what) -> bool
    {
        if (bot->IsInCombat())
        {
            fail(HopFailReason::Combat, std::string("the bot is in combat at the ") + what);
            return false;
        }
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        bot->StopMoving();
        return true;
    };
    auto castVerdict = [&](SpellCastResult r, std::string text) -> HopOutcome
    {
        summary = text + " (result " + std::to_string(uint32(r)) + ")";
        if (r == SPELL_CAST_OK)
            return HopOutcome::Executed;
        reason = ClassifyCastResult(bot, hop.SpellId, r);
        return HopOutcome::Failed;
    };

    // Spell and item hops (kinds 8/9) are instant from anywhere.
    if (!hop.HasSrc)
    {
        SpellInfo const* info = hop.SpellId ? sSpellMgr->GetSpellInfo(hop.SpellId, DIFFICULTY_NONE) : nullptr;
        if (!info)
            return fail(HopFailReason::NoSpellOnObject, "kind " + std::to_string(uint32(hop.Kind)) + " hop names no valid spell (" + std::to_string(hop.SpellId) + ")");
        if (hop.Kind == 9)
        {
            Item* item = bot->GetItemByEntry(hop.RefId);
            if (!item)
                return fail(HopFailReason::BotState, "the bot does not carry item " + std::to_string(hop.RefId));
            if (!bot->GetSpellHistory()->IsReady(info, item->GetEntry()))
                return fail(HopFailReason::Cooldown, "item " + std::to_string(hop.RefId) + " (spell " + std::to_string(hop.SpellId) + ") is on cooldown");
            if (!prepareAction("item use"))
                return HopOutcome::Failed;
            SpellCastResult const r = bot->CastSpell(bot, hop.SpellId, CastSpellExtraArgs(TRIGGERED_NONE).SetCastItem(item));
            return castVerdict(r, "used item " + std::to_string(hop.RefId) + " '" + item->GetTemplate()->GetDefaultLocaleName() + "' (spell " + std::to_string(hop.SpellId) + ")");
        }
        if (!bot->HasSpell(hop.SpellId))
            return fail(HopFailReason::BotState, "the bot does not know spell " + std::to_string(hop.SpellId));
        if (!bot->GetSpellHistory()->IsReady(info))
            return fail(HopFailReason::Cooldown, "spell " + std::to_string(hop.SpellId) + " is on cooldown");
        if (!prepareAction("spell cast"))
            return HopOutcome::Failed;
        SpellCastResult const r = bot->CastSpell(bot, hop.SpellId, TRIGGERED_NONE);
        return castVerdict(r, "cast spell " + std::to_string(hop.SpellId));
    }

    if (hop.Src.GetMapId() != bot->GetMapId())
        return fail(HopFailReason::BotState, "the hop starts on map " + std::to_string(hop.Src.GetMapId()) + ", the bot is on " + std::to_string(bot->GetMapId()));

    // The live creature an NPC hop needs: walk to the source until the grid holds it.
    auto findCreature = [&](uint32 entry, bool& anyDead) -> Creature*
    {
        std::list<Creature*> found;
        bot->GetCreatureListWithEntryInGrid(found, entry, PORTAL_SEARCH_RANGE_YD);
        Creature* target = nullptr;
        float best = 0.0f;
        anyDead = false;
        for (Creature* c : found)
        {
            if (!c->IsAlive()) { anyDead = true; continue; }
            float const d = c->GetDistance(hop.Src);
            if (!target || d < best) { target = c; best = d; }
        }
        return target;
    };
    // Walk to the hop's creature (kinds 2, 4, 11). nullptr + Walk/Failed outcome when it is not usable yet.
    auto reachCreature = [&](HopOutcome& out) -> Creature*
    {
        bool anyDead = false;
        Creature* target = findCreature(hop.RefId, anyDead);
        if (!target)
        {
            if (HorizontalDistance(bot, hop.Src) > HOP_NEAR_SOURCE_YD)
                out = walk(hop.Src);
            else if (anyDead)
                out = fail(HopFailReason::BotState, "creature " + std::to_string(hop.RefId) + " near the hop source is dead (respawn pending)");
            else if (SpawnData const* row = FindSpawnRowNear(sObjectMgr->GetAllCreatureData(), hop.RefId, hop.Src, PORTAL_SEARCH_RANGE_YD))
                out = fail(HopFailReason::BotState, "creature " + std::to_string(hop.RefId) + " has a spawn near the hop source (phase "
                    + std::to_string(row->phaseId) + ", group " + std::to_string(row->phaseGroup) + ") the bot cannot see");
            else
                out = fail(HopFailReason::NoSpawnedObject, "no live creature " + std::to_string(hop.RefId) + " near the hop source");
            return nullptr;
        }
        if (HorizontalDistance(bot, target->GetPosition()) > PORTAL_USE_RANGE_YD)
        {
            out = walk(here(target->GetPosition()));
            return nullptr;
        }
        return target;
    };
    // Kinds 3, 10 (ref 4) and the walk-on links: stand inside the AreaTrigger.db2 entry and send what a client sends.
    auto enterAreaTrigger = [&](AreaTriggerEntry const* at) -> HopOutcome
    {
        AreaTriggerTeleport const* tp = sObjectMgr->GetAreaTrigger(at->ID);
        if (tp && tp->Loc.GetMapId() != bot->GetMapId())
            if (TransferAbortParams const deny = Map::PlayerCannotEnter(tp->Loc.GetMapId(), bot))
                return fail(HopFailReason::CannotEnter, "areatrigger " + std::to_string(at->ID) + " leads to map " + std::to_string(tp->Loc.GetMapId())
                    + ", which refuses the bot (transfer abort " + std::to_string(uint32(deny.Reason)) + ")");
        if (!bot->IsInAreaTrigger(at))
        {
            WorldLocation const centre(bot->GetMapId(), at->Pos.X, at->Pos.Y, at->Pos.Z, 0.0f);
            if (HorizontalDistance(bot, centre) > 1.5f)
                return walk(centre);
            return fail(HopFailReason::BotState, "the bot stands at areatrigger " + std::to_string(at->ID) + "'s centre but not inside it");
        }
        if (!prepareAction("areatrigger"))
            return HopOutcome::Failed;
        WorldPackets::AreaTrigger::AreaTrigger packet((WorldPacket(CMSG_AREA_TRIGGER)));
        packet.AreaTriggerID = int32(at->ID);
        packet.Entered = true;
        bot->GetSession()->HandleAreaTriggerOpcode(packet);
        if (bot->IsBeingTeleported())
        {
            summary = "entered areatrigger " + std::to_string(at->ID) + ", the teleport is in flight";
            return HopOutcome::Executed;
        }
        if (!tp)
            return fail(HopFailReason::AreaTriggerNoTeleport, "areatrigger " + std::to_string(at->ID) + " has no areatrigger_teleport row and its script did not move the bot");
        return fail(HopFailReason::DidNotMove, "areatrigger " + std::to_string(at->ID) + " did not teleport the bot (its conditions or script refused)");
    };

    switch (hop.Kind)
    {
        case 1:     // portal gameobject
        case 10:    // dungeon entrance
        {
            if (hop.Kind == 10 && hop.RefType == 4)
            {
                AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(hop.RefId);
                if (!at || uint32(at->ContinentID) != bot->GetMapId())
                    return fail(HopFailReason::AreaTriggerNoTeleport, "no AreaTrigger.db2 entry " + std::to_string(hop.RefId) + " on map " + std::to_string(bot->GetMapId()));
                return enterAreaTrigger(at);
            }
            if (hop.RefType != 2)
                break;
            auto portalVerdict = [&]() -> HopOutcome
            {
                if (UsePortal(bot, hop.RefId, summary, reason))
                    return HopOutcome::Executed;
                if (reason == HopFailReason::NoSpawnedObject)
                    if (SpawnData const* row = FindSpawnRowNear(sObjectMgr->GetAllGameObjectData(), hop.RefId, hop.Src, PORTAL_SEARCH_RANGE_YD))
                    {
                        reason = HopFailReason::BotState;       // phased or despawned, not missing
                        summary += " (a spawn row exists: phase " + std::to_string(row->phaseId) + ", group " + std::to_string(row->phaseGroup) + ")";
                    }
                return HopOutcome::Failed;
            };
            WorldLocation target = hop.Src;
            bool haveLive = false;
            if (HorizontalDistance(bot, hop.Src) <= PORTAL_SEARCH_RANGE_YD)
            {
                WorldLocation live;
                if (GetLivePortalPosition(bot, hop.RefId, live))
                {
                    target = live;
                    haveLive = true;
                }
            }
            // Close to the source and the grid holds no such object: UsePortal names it (no spawned object). Walking on
            // to the edge's exact coordinate would chase a NULL src_z (z = 0) under the map.
            if (!haveLive && HorizontalDistance(bot, hop.Src) <= HOP_NEAR_SOURCE_YD)
            {
                if (!prepareAction("portal"))
                    return HopOutcome::Failed;
                return portalVerdict();
            }
            if (HorizontalDistance(bot, target) > PORTAL_USE_RANGE_YD)
                return walk(target);
            if (!prepareAction("portal"))
                return HopOutcome::Failed;
            return portalVerdict();
        }
        case 2:     // spellclick on a creature
        {
            HopOutcome out = HopOutcome::Failed;
            Creature* target = reachCreature(out);
            if (!target)
                return out;
            auto clicks = sObjectMgr->GetSpellClickInfoMapBounds(target->GetEntry());
            if (clicks.begin() == clicks.end())
                return fail(HopFailReason::NoClickSpell, "creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "' has no npc_spellclick_spells row");
            if (!prepareAction("spellclick"))
                return HopOutcome::Failed;
            // Unit::HandleSpellClick's loop, with its verdict kept: the void overload swallows it.
            bool fit = false, handled = false;
            for (auto const& [entry, info] : clicks)
            {
                if (!info.IsFitToRequirements(bot, target)
                    || !sConditionMgr->IsObjectMeetingSpellClickConditions(target->GetEntry(), info.spellId, bot, target))
                    continue;
                fit = true;
                handled = target->HandleSpellClick(bot, -1, info.spellId, TRIGGERED_NONE, &info) || handled;
            }
            if (target->IsAIEnabled())
                target->AI()->OnSpellClick(bot, handled);
            if (!fit)
                return fail(HopFailReason::SpellclickRefused, "creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "': no spellclick row fits the bot (requirements or conditions)");
            if (!handled && !bot->IsBeingTeleported())
                return fail(HopFailReason::CastResult, "creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "': the spellclick cast was refused");
            summary = "spellclicked creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "' (spell " + std::to_string(hop.SpellId) + ")";
            return HopOutcome::Executed;
        }
        case 3:     // walk into an areatrigger
        {
            AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(hop.RefId);
            if (!at || uint32(at->ContinentID) != bot->GetMapId())
                return fail(HopFailReason::AreaTriggerNoTeleport, "no AreaTrigger.db2 entry " + std::to_string(hop.RefId) + " on map " + std::to_string(bot->GetMapId()));
            return enterAreaTrigger(at);
        }
        case 12:    // walk-on teleport pad / portal (router walk links, walk_mode 'PORTAL')
        case 13:
        {
            if (!hop.WalkPortal)
                break;
            if (HorizontalDistance(bot, hop.Src) > 2.0f)
                return walk(hop.Src);
            AreaTriggerEntry const* pick = nullptr;
            for (AreaTriggerEntry const* at : sAreaTriggerStore)
                if (uint32(at->ContinentID) == bot->GetMapId() && bot->IsInAreaTrigger(at))
                {
                    pick = at;
                    if (sObjectMgr->GetAreaTrigger(at->ID))
                        break;                              // prefer the one with a teleport row
                }
            if (!pick)
                return fail(HopFailReason::AreaTriggerNoTeleport, "no AreaTrigger.db2 entry contains the walk-on source");
            return enterAreaTrigger(pick);
        }
        case 4:     // gossip option of a creature
        {
            HopOutcome out = HopOutcome::Failed;
            Creature* target = reachCreature(out);
            if (!target)
                return out;
            if (!prepareAction("gossip"))
                return HopOutcome::Failed;
            WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
            hello.Unit = target->GetGUID();
            bot->GetSession()->HandleGossipHelloOpcode(hello);
            GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
            uint32 const menuId = menu.GetMenuId();
            GossipMenuItem const* pick = nullptr;
            for (GossipMenuItem const& item : menu.GetMenuItems())
                if (menuId == hop.GossipMenuId && item.OrderIndex == hop.GossipOptionId)
                    pick = &item;
            if (!pick)
            {
                uint32 const offered = uint32(menu.GetMenuItems().size());
                bot->PlayerTalkClass->SendCloseGossip();
                return fail(HopFailReason::NoGossipOption, "creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "' offers menu "
                    + std::to_string(menuId) + " (" + std::to_string(offered) + " option(s)), not menu " + std::to_string(hop.GossipMenuId)
                    + " option " + std::to_string(hop.GossipOptionId));
            }
            std::string const text = pick->OptionText;
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = target->GetGUID();
            select.GossipOptionID = pick->GossipOptionID;
            select.GossipID = int32(menuId);
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
            summary = "chose gossip menu " + std::to_string(menuId) + " option " + std::to_string(hop.GossipOptionId) + " '" + text + "' of creature "
                + std::to_string(hop.RefId) + " '" + target->GetName() + "'";
            return HopOutcome::Executed;
        }
        case 11:    // flight from a flight master
        {
            if (!BotKnowsTaxiNode(bot, hop.TaxiSrcNode) || !BotKnowsTaxiNode(bot, hop.TaxiDstNode))
                return fail(HopFailReason::TaxiNodeUnknown, "taxi node " + std::to_string(hop.TaxiSrcNode) + " or " + std::to_string(hop.TaxiDstNode) + " is not in the bot's taximask");
            HopOutcome out = HopOutcome::Failed;
            Creature* master = reachCreature(out);
            if (!master)
                return out;
            if (!prepareAction("flight master"))
                return HopOutcome::Failed;
            std::string board;
            if (!BoardTaxi(bot, hop.TaxiSrcNode, hop.TaxiDstNode, board))
                return fail(HopFailReason::BotState, "could not board the taxi at '" + master->GetName() + "': " + board);
            summary = "boarded the taxi at '" + master->GetName() + "' (" + board + ")";
            return HopOutcome::Executed;
        }
        default:
            break;
    }
    // HopExecutable admits no other shape, so a plan never holds one.
    return fail(HopFailReason::BotState, "edge kind " + std::to_string(uint32(hop.Kind)) + " ref " + std::to_string(uint32(hop.RefType)) + " has no executor");
}
