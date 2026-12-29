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
// Bot commands: places, paths, floors, the router and walk checks.

#include "GameTables.h"
#include "BotBoonOrders.h"
#include "BotBurstOrders.h"
#include "BotGateOrders.h"
#include "BotPullChainOrders.h"
#include "BotPullerOrders.h"
#include "BotRoutePhase.h"
#include "BotStrikeOrder.h"
#include "BotTargetBoard.h"
#include "ItemBonusMgr.h"
#include "StringConvert.h"
#include "Util.h"
#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "BotInstanceController.h"
#include "BotGuideMgr.h"
#include "BotNavLinks.h"
#include "BotRouter.h"
#include "BotHealPredict.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceLockMgr.h"
#include "InstanceScript.h"
#include "InstancePackets.h"
#include "BotLfgMgr.h"
#include "CombatManager.h"
#include "GameObject.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotQuestMgr.h"
#include "BotSteer.h"
#include "BotTravelMgr.h"
#include "BotWalkValidator.h"
#include "GameObjectModel.h"
#include "BotEventLog.h"
#include "VMapManager.h"
#include "VMapFactory.h"
#include "DatabaseEnv.h"
#include "BotStageMgr.h"
#include "CellImpl.h"
#include "CharacterCache.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "DB2Stores.h"
#include "Formulas.h"
#include "GridNotifiers.h"
#include "Item.h"
#include "LFGMgr.h"
#include "Loot.h"
#include "MapManager.h"
#include "MoveSpline.h"
#include "Map.h"
#include "CreatureAI.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "TemporarySummon.h"
#include "PathGenerator.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "PreyHuntMgr.h"
#include "MMapManager.h"
#include "DetourNavMeshQuery.h"
#include "DetourCommon.h"
#include "GridDefines.h"
#include "RaceMask.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "TerrainMgr.h"
#include "Transport.h"
#include "Util.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <charconv>
#include <cstring>
#include <map>
#include <sstream>
#include "BotCommandHandlers.h"

using namespace Trinity::ChatCommands;

namespace
{
    /// Split the trailing argument text on whitespace. `.bots teleport` mixes
    /// coordinate and named forms (`<x> <y>`, `quest <id>`, a `game_tele` name with
    /// spaces), which one argument list cannot express, so the handler reads the
    /// tail itself.
    std::vector<std::string> TokenizeArguments(std::string_view args)
    {
        std::vector<std::string> tokens;
        std::string current;

        for (char c : args)
        {
            bool const separator = c == ' ' || c == '\t' || c == '\r' || c == '\n';
            if (separator)
            {
                if (!current.empty())
                {
                    tokens.push_back(current);
                    current.clear();
                }
            }
            else
                current += c;
        }

        if (!current.empty())
            tokens.push_back(current);

        return tokens;
    }

    Optional<float> ParseFloatArgument(std::string const& text)
    {
        float value = 0.0f;
        auto const [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (ec != std::errc() || ptr != text.data() + text.size())
            return {};

        return value;
    }

    Optional<uint32> ParseUIntArgument(std::string const& text)
    {
        uint32 value = 0;
        auto const [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (ec != std::errc() || ptr != text.data() + text.size())
            return {};

        return value;
    }

    /// Terrain height at (map, x, y) - what `.go xyz` and `.go quest` use when the
    /// caller does not give a z, so a bot teleported by coordinates lands on the
    /// ground instead of at the height of whatever it was standing on before.
    float ResolveGroundHeight(uint32 mapId, float x, float y)
    {
        std::shared_ptr<TerrainInfo> terrain = sTerrainMgr.LoadTerrain(mapId);
        return std::max(terrain->GetStaticHeight(PhasingHandler::GetEmptyPhaseShift(), mapId, x, y, MAX_HEIGHT),
            terrain->GetWaterLevel(PhasingHandler::GetEmptyPhaseShift(), mapId, x, y));
    }
}

namespace BotCommands
{
    /// `.bots navlinks [list|reload]` — the authored traversal links of
    /// `characters.bot_nav_link`. `list` prints every
    /// `verified = 1` link by map (the acceptance evidence); `reload` re-reads
    /// the table through `BotNavLinks::Load` (the same atomic swap the
    /// startup load uses) and then prints the same list.
    bool HandleBotsNavLinksCommand(ChatHandler* handler, Optional<std::string_view> what)
    {
        std::string_view const subcommand = what ? *what : "list";
        if (!StringEqualI(subcommand, "list") && !StringEqualI(subcommand, "reload"))
        {
            handler->SendSysMessage("Usage: .bots navlinks [list | reload]");
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (StringEqualI(subcommand, "reload"))
        {
            BotNavLinks::Load(true);
            BotBoonOrders::LoadDungeonBoons(true);
            BotPullChainOrders::LoadPullChains(true);
            BotPullerOrders::LoadRoutes(true);
            BotPullerOrders::LoadCorridors(true);
            BotInstanceController::LoadKillFirst(true);
            BotInstanceController::LoadReflect(true);
            BotInstanceController::LoadFocus(true);
            BotInstanceController::LoadCarryKill(true);
            BotInstanceController::LoadKeystoneLust(true);
            BotBurstOrders::Load(true);
            BotStrikeOrder::Load(true);
            BotRoutePhase::Load(true);
            BotInstanceController::LoadNamedRoutes(true);
        }

        std::vector<uint32> const maps = BotNavLinks::Maps();
        if (maps.empty())
        {
            handler->SendSysMessage("No verified traversal links are loaded (characters.bot_nav_link, verified = 1).");
            return true;
        }

        for (uint32 const mapId : maps)
        {
            std::vector<BotNavLinks::Link> const links = BotNavLinks::Copy(mapId);
            handler->PSendSysMessage("Map %u: %u verified traversal link(s).", mapId, uint32(links.size()));

            for (BotNavLinks::Link const& link : links)
                handler->PSendSysMessage("  link %u: A (%.1f, %.1f, %.1f) <-> B (%.1f, %.1f, %.1f), radius %.1f, %s, kind '%s'",
                    link.Id, link.Ax, link.Ay, link.Az, link.Bx, link.By, link.Bz,
                    link.Radius, link.Bidirectional ? "bidirectional" : "one-way", link.Kind.c_str());
        }

        for (uint32 const mapId : BotGateOrders::GateMaps())
            for (BotGateOrders::Gate const& gate : BotGateOrders::GatesOf(mapId))
                handler->PSendSysMessage("Map %u: gate of boss %u, world state %u >= %d, %u spawn entr(ies).",
                    mapId, gate.BossEntry, gate.WsId, gate.WsValue, uint32(gate.Uses.size()));

        return true;
    }

    bool HandleBotsTeleportCommand(ChatHandler* handler, std::string_view name, Tail destination)
    {
        std::vector<std::string> const args = TokenizeArguments(destination);
        if (name.empty() || args.empty())
        {
            handler->SendSysMessage("Usage: .bots teleport <botname> <x> <y> [z] [map] | <game_tele name> | quest <id> | creature <entry>");
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string const botName(name);

        uint32 mapId = 0;
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        bool haveZ = false;
        std::string source;
        char const* sourceKind = "coords";

        if (StringEqualI(args[0], "quest"))
        {
            if (args.size() < 2)
            {
                handler->SendSysMessage("Usage: .bots teleport <botname> quest <questId>");
                handler->SetSentErrorMessage(true);
                return false;
            }

            Optional<uint32> const questId = ParseUIntArgument(args[1]);
            if (!questId || !sObjectMgr->GetQuestTemplate(*questId))
            {
                handler->PSendSysMessage("No quest with id '%s'.", args[1].c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            // The quest's own point of interest - what `.go quest` uses.
            QuestPOIData const* poiData = sObjectMgr->GetQuestPOIData(*questId);
            if (!poiData || poiData->Blobs.empty() || poiData->Blobs.front().Points.empty())
            {
                handler->PSendSysMessage("Quest %u has no point of interest to teleport to.", *questId);
                handler->SetSentErrorMessage(true);
                return false;
            }

            QuestPOIBlobData const& blob = poiData->Blobs.front();
            mapId = blob.MapID;
            x = blob.Points.front().X;
            y = blob.Points.front().Y;
            z = blob.Points.front().Z;
            haveZ = true;
            source = Trinity::StringFormat("the point of interest of quest {}", *questId);
            sourceKind = "quest";
        }
        else if (StringEqualI(args[0], "creature"))
        {
            if (args.size() < 2)
            {
                handler->SendSysMessage("Usage: .bots teleport <botname> creature <entry>");
                handler->SetSentErrorMessage(true);
                return false;
            }

            Optional<uint32> const entry = ParseUIntArgument(args[1]);
            if (!entry)
            {
                handler->PSendSysMessage("'%s' is not a creature entry.", args[1].c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            // Nearest spawn of the entry, preferring the map the bot is on: a
            // test wants "the mob", not the first spawn in the world DB (which
            // may be on another continent).
            std::string locationError;
            BotMgr::BotLocation location;
            bool const haveLocation = sBotMgr->GetBotLocation(botName, location, locationError);

            CreatureData const* best = nullptr;
            uint64 bestSpawnId = 0;
            float bestDistance = 0.0f;
            bool bestOnBotMap = false;

            for (auto const& pair : sObjectMgr->GetAllCreatureData())
            {
                CreatureData const& spawn = pair.second;
                if (spawn.id != *entry)
                    continue;

                bool const onBotMap = haveLocation && spawn.mapId == location.MapId;
                float distance = 0.0f;
                if (onBotMap)
                {
                    float const dx = spawn.spawnPoint.GetPositionX() - location.X;
                    float const dy = spawn.spawnPoint.GetPositionY() - location.Y;
                    distance = dx * dx + dy * dy;
                }

                if (!best || (onBotMap && !bestOnBotMap) || (onBotMap == bestOnBotMap && onBotMap && distance < bestDistance))
                {
                    best = &spawn;
                    bestSpawnId = pair.first;
                    bestDistance = distance;
                    bestOnBotMap = onBotMap;
                }
            }

            if (!best)
            {
                handler->PSendSysMessage("No spawn of creature entry %u exists.", *entry);
                handler->SetSentErrorMessage(true);
                return false;
            }

            mapId = best->mapId;
            x = best->spawnPoint.GetPositionX();
            y = best->spawnPoint.GetPositionY();
            z = best->spawnPoint.GetPositionZ();
            haveZ = true;
            source = Trinity::StringFormat("creature entry {} (spawn {})", *entry, bestSpawnId);
            sourceKind = "creature";
        }
        else if (Optional<float> const parsedX = ParseFloatArgument(args[0]))
        {
            Optional<float> const parsedY = args.size() < 2 ? Optional<float>() : ParseFloatArgument(args[1]);
            if (!parsedY)
            {
                handler->SendSysMessage("Usage: .bots teleport <botname> <x> <y> [z] [map]");
                handler->SetSentErrorMessage(true);
                return false;
            }

            x = *parsedX;
            y = *parsedY;

            // The bot's own map unless one is given, exactly like `.go xyz`.
            std::string locationError;
            BotMgr::BotLocation location;
            mapId = sBotMgr->GetBotLocation(botName, location, locationError) ? location.MapId : 0;

            size_t next = 2;
            if (next < args.size())
                if (Optional<float> const parsedZ = ParseFloatArgument(args[next]))
                {
                    z = *parsedZ;
                    haveZ = true;
                    ++next;
                }

            if (next < args.size())
                if (Optional<uint32> const parsedMap = ParseUIntArgument(args[next]))
                {
                    mapId = *parsedMap;
                    ++next;
                }

            if (next < args.size())
            {
                handler->PSendSysMessage("Unexpected argument '%s'. Usage: .bots teleport <botname> <x> <y> [z] [map] - the map id comes last.",
                    args[next].c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            source = "the given coordinates";
        }
        else
        {
            // A `game_tele` name, which may contain spaces: the whole tail is the
            // name.
            std::string teleName;
            for (std::string const& token : args)
            {
                if (!teleName.empty())
                    teleName += ' ';
                teleName += token;
            }

            GameTele const* tele = sObjectMgr->GetGameTeleExactName(teleName);
            if (!tele)
            {
                handler->PSendSysMessage("No game_tele named '%s' (see `.lookup tele`).", teleName.c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            mapId = tele->mapId;
            x = tele->position_x;
            y = tele->position_y;
            z = tele->position_z;
            haveZ = true;
            source = Trinity::StringFormat("game_tele '{}'", tele->name);
            sourceKind = "tele";
        }

        if (!haveZ)
            z = ResolveGroundHeight(mapId, x, y);

        // Report what the bot is, not only where it goes: a live bot is teleported
        // at once, a parked one gets the position its next login loads.
        std::string locationError;
        BotMgr::BotLocation before;
        bool const known = sBotMgr->GetBotLocation(botName, before, locationError);

        std::string error;
        if (!sBotMgr->TeleportBotTo(botName, mapId, x, y, z, error, sourceKind))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (known && !before.Online)
            handler->PSendSysMessage("Bot '%s' is parked; moved to (%.1f, %.1f, %.1f) map %u from %s, which its next login will load.",
                botName.c_str(), x, y, z, mapId, source.c_str());
        else if (known)
            handler->PSendSysMessage("Bot '%s' teleported from (%.1f, %.1f) map %u to (%.1f, %.1f, %.1f) map %u (%s).",
                botName.c_str(), before.X, before.Y, before.MapId, x, y, z, mapId, source.c_str());
        else
            handler->PSendSysMessage("Bot '%s' teleported to (%.1f, %.1f, %.1f) map %u (%s).",
                botName.c_str(), x, y, z, mapId, source.c_str());

        return true;
    }

    /// `.bots router parity` - plans every online bot's routed destination with the precomputed links and with the
    /// per-pair reference scan; one line per bot and a summary.
    bool HandleBotsRouterParityCommand(ChatHandler* handler)
    {
        if (!sBotRouter->EnsureLoaded())
        {
            handler->SendSysMessage("router parity: the router tables are not loaded");
            return true;
        }
        std::vector<BotRouter::ParityTarget> targets;
        sBotQuestMgr->CollectRouterParityTargets(targets);
        for (std::string const& line : sBotRouter->Parity(targets))
            handler->SendSysMessage(line);
        return true;
    }

    /// `.bots router plan <bot> <map> <x> <y> <z> [<fromMap> <fromX> <fromY> <fromZ>]` - the route the router plans for the
    /// bot from where it stands (or from the given point) to the point, one line per hop. Read-only.
    bool HandleBotsRouterPlanCommand(ChatHandler* handler, std::string_view botName, uint32 map, float x, float y, float z,
        Optional<uint32> fromMap, Optional<float> fromX, Optional<float> fromY, Optional<float> fromZ)
    {
        Player* bot = FindStagedBot(handler, botName);
        if (!bot)
            return false;
        BotRouterPos from{ bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), 0 };
        if (fromMap && fromX && fromY && fromZ)
            from = { *fromMap, *fromX, *fromY, *fromZ, 0 };
        BotRouterConfig cfg;
        cfg.CanFly = BotTravelMgr::CanFlyByTravel(bot);
        BotRouterResult const r = sBotRouter->Plan(bot, from, { map, x, y, z, 0 }, cfg);
        handler->SendSysMessage(Trinity::StringFormat("router plan {} ({:.1f},{:.1f},{:.1f}) uimap {} -> {} ({:.1f},{:.1f},{:.1f}) uimap {}: found={} "
            "hops={} cost={:.1f}s", from.Map, from.X, from.Y, from.Z, r.FromUiMap, map, x, y, z, r.ToUiMap, r.Found ? 1 : 0, r.Hops.size(), r.TotalS));
        for (BotRouterHop const& h : r.Hops)
            handler->SendSysMessage(Trinity::StringFormat("  {} edge={}{} {} ({:.1f},{:.1f},{:.1f}) -> {} ({:.1f},{:.1f},{:.1f}) {:.1f}s '{}'", h.Kind, h.EdgeId,
                h.Reverse ? " reverse" : "", h.Src.Map, h.Src.X, h.Src.Y, h.Src.Z, h.Dst.Map, h.Dst.X, h.Dst.Y, h.Dst.Z, h.CostS, h.Title));
        return true;
    }

    /// `.bots underworld [online]` - read-only: every `character_bot_roster` character (online from
    /// the world object, offline from its saved position against the map's terrain and navmesh) through the
    /// under-the-world detector. One line per hit, then the total.
    bool HandleBotsUnderworldCommand(ChatHandler* handler, Optional<std::string_view> scope)
    {
        bool const onlineOnly = scope && *scope == "online";
        if (scope && !onlineOnly)
        {
            handler->SendSysMessage("Usage: .bots underworld [online]");
            handler->SetSentErrorMessage(true);
            return false;
        }

        QueryResult result = CharacterDatabase.Query("SELECT c.guid, c.name, c.map, c.position_x, c.position_y, c.position_z, "
            "c.playerFlags, c.health, c.transguid FROM characters c INNER JOIN character_bot_roster r ON r.guid = c.guid ORDER BY c.guid");
        uint32 total = 0, hits = 0, unchecked = 0;
        std::map<std::string, uint32> skips;
        if (result)
        {
            do
            {
                Field* fields = result->Fetch();
                ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(fields[0].GetUInt64());
                std::string const name = fields[1].GetString();
                Player* bot = ObjectAccessor::FindConnectedPlayer(guid);
                bool const online = bot && bot->IsInWorld();
                if (onlineOnly && !online)
                    continue;
                ++total;

                uint32 mapId;
                float x, y, z;
                BotSteer::UnderworldProbe probe;
                if (online)
                {
                    mapId = bot->GetMapId();
                    x = bot->GetPositionX();
                    y = bot->GetPositionY();
                    z = bot->GetPositionZ();
                    probe = BotSteer::ProbeUnderworld(bot);
                }
                else
                {
                    mapId = fields[2].GetUInt16();
                    x = fields[3].GetFloat();
                    y = fields[4].GetFloat();
                    z = fields[5].GetFloat();
                    if (fields[6].GetUInt32() & PLAYER_FLAGS_GHOST || !fields[7].GetUInt32())
                        probe.Skip = "dead";
                    else if (fields[8].GetUInt64())
                        probe.Skip = "transport";
                    else
                        probe = BotSteer::ProbeUnderworldAt(mapId, x, y, z);
                }

                if (!probe.Checked)
                {
                    ++unchecked;
                    ++skips[probe.Skip];
                    continue;
                }
                if (!probe.Under && !probe.Above)
                    continue;

                ++hits;
                handler->PSendSysMessage("  %s guid %s %s %s map %u (%.1f %.1f %.2f) ground_z %.2f floor_below %.2f nearest_poly_dist %s",
                    name.c_str(), std::to_string(guid.GetCounter()).c_str(), online ? "online" : "offline", probe.Under ? "under" : "above",
                    mapId, x, y, z, probe.GroundZ, probe.FloorBelow,
                    probe.Nearest.Found ? Trinity::StringFormat("{:.1f} (poly z {:.2f})", probe.Nearest.Dist, probe.Nearest.Z).c_str() : "none_within_50");
            } while (result->NextRow());
        }

        if (unchecked)
        {
            std::string why;
            for (auto const& [skip, n] : skips)
                why += Trinity::StringFormat("{}{} {}", why.empty() ? "" : ", ", n, skip);
            handler->PSendSysMessage("  not checked: %u (%s)", unchecked, why.c_str());
        }
        if (onlineOnly)
            handler->PSendSysMessage("underworld: %u of %u online", hits, total);
        else
            handler->PSendSysMessage("underworld: %u of %u roster characters", hits, total);
        return true;
    }

    /// `.bots place <bot> <map> <x> <y> <z>` - staging: teleport an online bot to exactly that
    /// point, no ground snapping and no under-the-world probe (so a bot can be staged under the world).
    /// `.bots walkcheck <bot> <x1> <y1> <z1> <x2> <y2> <z2> [drop|jump]` - replay one straight leg
    /// through BotWalkValidator on the bot's map and phase (the bot only lends its map, phase and collision height).
    bool HandleBotsWalkCheckCommand(ChatHandler* handler, std::string_view botName, float x1, float y1, float z1,
        float x2, float y2, float z2, Optional<std::string_view> kind)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        BotWalkValidator::Options options;
        options.FromPath = true;
        options.DeliberateDrop = kind && *kind == "drop";
        options.Jump = kind && *kind == "jump";
        std::string trace;
        if (kind && *kind == "trace")
            options.Trace = &trace;
        Movement::PointsArray const path = { G3D::Vector3(x1, y1, z1), G3D::Vector3(x2, y2, z2) };
        bool const loaded = bot->GetMap()->IsGridLoaded(x1, y1) && bot->GetMap()->IsGridLoaded(x2, y2);
        BotWalkValidator::Result const r = BotWalkValidator::Validate(bot, path, options);
        std::string const line = Trinity::StringFormat("walkcheck map {} ({:.1f},{:.1f},{:.1f}) -> ({:.1f},{:.1f},{:.1f}) {}: verdict={} validated={} "
            "segment={} at=({:.1f},{:.1f}) ground_z={:.1f} line_z={:.1f} detail={:.2f} steps={} probes={} rays={} max_below={:.2f} max_above={:.2f} hit=({:.1f},{:.1f},{:.1f}){} slides={} us={:.1f} grids_loaded={}",
            bot->GetMapId(), x1, y1, z1, x2, y2, z2, kind ? std::string(*kind) : std::string("walk"), BotWalkValidator::ReasonName(r.Why),
            r.Validated ? 1 : 0, r.Segment, r.X, r.Y, r.GroundZ, r.LineZ, r.Detail, r.Steps, r.Probes, r.Rays, r.MaxBelow, r.MaxAbove,
            r.HitX, r.HitY, r.HitZ, r.HitGo ? "go" : "", r.Slides, double(r.Ns) / 1000.0, loaded ? 1 : 0);
        if (sBotEventLog->Enabled())
            BotEvent("Travel", "steer", "walk_check").Bot(bot).By("gm").Str("kind", kind ? std::string(*kind) : std::string("walk"))
                .UInt("map", bot->GetMapId()).Bool("grids_loaded", loaded).UInt("probes", r.Probes).UInt("rays", r.Rays)
                .Real("max_below", r.MaxBelow).Real("max_above", r.MaxAbove).Real("hit_x", r.HitX).Real("hit_y", r.HitY).Real("hit_z", r.HitZ)
                .Bool("hit_go", r.HitGo).UInt("slides", r.Slides).Str("trace", trace)
                .Str("reason", BotWalkValidator::ReasonName(r.Why)).Bool("validated", r.Validated)
                .Real("from_x", x1).Real("from_y", y1).Real("from_z", z1).Real("to_x", x2).Real("to_y", y2).Real("to_z", z2)
                .UInt("segment", r.Segment).Real("at_x", r.X).Real("at_y", r.Y).Real("ground_z", r.GroundZ).Real("line_z", r.LineZ)
                .Real("detail", r.Detail).UInt("steps", r.Steps).Real("walk_us", double(r.Ns) / 1000.0).Emit();
        handler->SendSysMessage(line);
        return true;
    }

    // The liquid the core reads at (x, y, z) for a unit of `height` (Map::GetLiquidStatus): its LiquidType row and the
    // spell that row casts on a unit in it, and the vmap ground under the point.
    std::string LiquidLine(Map* map, PhaseShift const& phaseShift, float x, float y, float z, float height)
    {
        LiquidData liquid;
        ZLiquidStatus const status = map->GetLiquidStatus(phaseShift, x, y, z, {}, &liquid, height);
        LiquidTypeEntry const* type = status != LIQUID_MAP_NO_WATER ? sLiquidTypeStore.LookupEntry(liquid.entry) : nullptr;
        return Trinity::StringFormat("  liquid: status 0x{:X}{}; ground under {:.2f}", uint32(status), status == LIQUID_MAP_NO_WATER ? std::string(" (none)")
            : Trinity::StringFormat(" entry {} type_flags 0x{:X} level {:.2f} depth_level {:.2f}; LiquidType SoundBank {} SpellID {} MaxDarkenDepth {:.1f}",
                liquid.entry, uint32(liquid.type_flags.AsUnderlyingType()), liquid.level, liquid.depth_level,
                type ? uint32(type->SoundBank) : 0u, type ? type->SpellID : 0u, type ? type->MaxDarkenDepth : 0.0f),
            map->GetHeight(phaseShift, x, y, z + 0.5f, true, MAX_FALL_DISTANCE));
    }

    /// `.bots liquidscan <bot> <x> <y> <z> <radius> <step>` - read-only: the liquid the core reads on a square grid of
    /// `step` yards within `radius` of (x, y) on the bot's map, 0.5 yd above the floor under z (Map::GetHeight with vmaps,
    /// 100 yd search): one line per point with liquid (at most 300) and a count line with the points per LiquidType.
    bool HandleBotsLiquidScanCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z, float radius, float step)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld() || step < 0.25f || radius < 0.0f || radius / step > 200.0f)
        {
            handler->PSendSysMessage("Bot '%s' is not online, or the grid is out of range (step >= 0.25, radius / step <= 200).", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        Map* map = bot->GetMap();
        PhaseShift const& phaseShift = bot->GetPhaseShift();
        uint32 points = 0, wet = 0, printed = 0;
        std::map<uint32, uint32> byEntry;
        int32 const n = int32(radius / step);
        for (int32 i = -n; i <= n; ++i)
        {
            for (int32 j = -n; j <= n; ++j)
            {
                float const px = x + i * step;
                float const py = y + j * step;
                float const floorZ = map->GetHeight(phaseShift, px, py, z, true, 100.0f);
                if (floorZ <= INVALID_HEIGHT)
                    continue;
                ++points;
                LiquidData liquid;
                ZLiquidStatus const status = map->GetLiquidStatus(phaseShift, px, py, floorZ + 0.5f, {}, &liquid, bot->GetCollisionHeight());
                if (status == LIQUID_MAP_NO_WATER)
                    continue;
                ++wet;
                ++byEntry[liquid.entry];
                if (printed++ < 300)
                    handler->SendSysMessage(Trinity::StringFormat("  ({:.1f}, {:.1f}) floor {:.2f} status 0x{:X} entry {} level {:.2f}", px, py, floorZ,
                        uint32(status), liquid.entry, liquid.level));
            }
        }
        std::string counts;
        for (auto const& [entry, count] : byEntry)
            counts += Trinity::StringFormat(" {}:{}", entry, count);
        handler->SendSysMessage(Trinity::StringFormat("liquidscan map {} ({:.1f}, {:.1f}, {:.1f}) radius {:.1f} step {:.1f}: {} points with a floor, {} with liquid;{}",
            map->GetId(), x, y, z, radius, step, points, wet, counts.empty() ? std::string(" none") : counts));
        return true;
    }

    /// `.bots navpath <bot> <x> <y> <z> [nodes] [polys] [corners]` - whether the navmesh connects the bot's
    /// spot to a point: the corridor on a private query with `nodes` search nodes (default 65535) and up to `polys`
    /// polygons (default 8192), then the same with the production query's 1024 nodes and MAX_PATH_LENGTH polygons, and
    /// the bot's own PathGenerator answer.
    bool HandleBotsNavPathCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z,
        Optional<uint32> nodes, Optional<uint32> polys, Optional<uint32> corners)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        PathGenerator path(bot);
        path.CalculatePath(x, y, z, false);
        G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        G3D::Vector3 const to(x, y, z);
        std::string const wide = path.DescribeLongPath(from, to, nodes.value_or(65535), polys.value_or(8192), corners.value_or(24));
        std::string const prod = path.DescribeLongPath(from, to, 1024, MAX_PATH_LENGTH, corners.value_or(24));
        // The same wider search with every polygon flag allowed (is a NAV_* flag what separates the two ends?).
        path.SetProbeAnyFlags(true);
        std::string const any = path.DescribeLongPath(from, to, nodes.value_or(65535), polys.value_or(8192), corners.value_or(24));
        path.SetProbeAnyFlags(false);
        G3D::Vector3 const& pe = path.GetActualEndPosition();
        Movement::PointsArray const& pts = path.GetPath();
        G3D::Vector3 const last = pts.empty() ? from : pts.back();
        std::string const gen = Trinity::StringFormat("type={} points={} polys={} end=({:.1f},{:.1f},{:.1f}) last=({:.1f},{:.1f},{:.1f}) {}",
            uint32(path.GetPathType()), pts.size(), path.GetPolyLength(), pe.x, pe.y, pe.z, last.x, last.y, last.z, path.DescribePolyDiag());
        handler->SendSysMessage(Trinity::StringFormat("navpath map {} ({:.1f},{:.1f},{:.1f}) -> ({:.1f},{:.1f},{:.1f})", bot->GetMapId(),
            from.x, from.y, from.z, x, y, z));
        handler->SendSysMessage("  wide: " + wide);
        handler->SendSysMessage("  prod: " + prod);
        handler->SendSysMessage("  any : " + any);
        handler->SendSysMessage("  gen : " + gen);
        handler->SendSysMessage(LiquidLine(bot->GetMap(), bot->GetPhaseShift(), x, y, z, bot->GetCollisionHeight()));
        BotEvent("Travel", "steer", "nav_path").Bot(bot).By("gm").UInt("map", bot->GetMapId())
            .Real("x", from.x).Real("y", from.y).Real("z", from.z).Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
            .Str("wide", wide).Str("prod", prod).Str("any", any).Str("gen", gen).Emit();
        return true;
    }

    /// `.bots unitpos <bot> [<map>:<instanceId>] <spawnId> [<spawnId> ...]` - read-only: each named creature spawn on the bot's map
    /// instance, its position, alive/combat/engaged state, victim, current movement generator and whether its threat list
    /// holds the bot; one console line and one Debug.test.unitpos row per spawn.
    bool HandleBotsUnitPosCommand(ChatHandler* handler, std::string_view botName, Tail spawnIds)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        // A leading `<map>:<instanceId>` word reads that map instance instead of the bot's own (the bot may have left it).
        std::string_view rest = spawnIds;
        while (!rest.empty() && std::isspace(static_cast<unsigned char>(rest.front()))) rest.remove_prefix(1);
        Map* map = bot->GetMap();
        if (size_t const colon = rest.find(':'); colon != std::string_view::npos && colon < rest.find(' '))
        {
            Optional<uint32> const mapId = Trinity::StringTo<uint32>(rest.substr(0, colon));
            size_t const end = rest.find(' ');
            Optional<uint32> const instanceId = Trinity::StringTo<uint32>(rest.substr(colon + 1, end == std::string_view::npos ? std::string_view::npos : end - colon - 1));
            map = mapId && instanceId ? sMapMgr->FindMap(*mapId, *instanceId) : nullptr;
            if (!map)
            {
                handler->SendSysMessage(Trinity::StringFormat("unitpos map {} not loaded", rest.substr(0, end)));
                handler->SetSentErrorMessage(true);
                return false;
            }
            rest = end == std::string_view::npos ? std::string_view() : rest.substr(end);
        }
        std::istringstream words{ std::string(rest) };
        std::string word;
        while (words >> word)
        {
            Optional<uint64> const spawnId = Trinity::StringTo<uint64>(word);
            Creature* creature = spawnId ? map->GetCreatureBySpawnId(*spawnId) : nullptr;
            if (!spawnId || !creature)
            {
                handler->SendSysMessage(Trinity::StringFormat("unitpos {} not found on map {} instance {}", word, map->GetId(), map->GetInstanceId()));
                continue;
            }
            bool const threatBot = creature->GetThreatManager().IsThreatenedBy(bot->GetGUID(), true);
            float const distBot = bot->GetMap() == map ? bot->GetDistance(creature) : -1.0f;
            uint32 const motion = uint32(creature->GetMotionMaster()->GetCurrentMovementGeneratorType());
            handler->SendSysMessage(Trinity::StringFormat("unitpos {} entry {} alive {} pos ({:.2f},{:.2f},{:.2f}) combat {} engaged {} victim {} motion {} threat_bot {} dist_bot {:.1f}",
                word, creature->GetEntry(), creature->IsAlive() ? 1 : 0, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(),
                creature->IsInCombat() ? 1 : 0, creature->IsEngaged() ? 1 : 0, creature->GetVictim() ? creature->GetVictim()->GetName() : std::string("none"),
                motion, threatBot ? 1 : 0, distBot));
            BotEvent("Debug", "test", "unitpos").Bot(bot).By("gm").UInt("spawn", *spawnId).UInt("entry", creature->GetEntry())
                .Bool("alive", creature->IsAlive()).Real("unit_x", creature->GetPositionX()).Real("unit_y", creature->GetPositionY())
                .Real("unit_z", creature->GetPositionZ()).Bool("combat", creature->IsInCombat()).Bool("engaged", creature->IsEngaged())
                .Str("victim", creature->GetVictim() ? creature->GetVictim()->GetName() : std::string("none")).UInt("motion", motion)
                .Bool("threat_bot", threatBot).Emit();
        }
        return true;
    }

    /// `.bots widepath <bot> <x> <y> <z>` - the wider search's way from the bot to (x, y, z) as WideWay walks it
    /// (PathGenerator::SearchLongPath, 8192 nodes, 2048 polygons: crossing vertices plus getPolyHeight fills), one line per
    /// point with the navmesh height at its (x, y) (`nav`, NavFloorZ) and the first collision surface down from 4 yd over it
    /// (`top`); then the surface line BuildSurfacePath makes of it, sampled every 0.5 yd for the deepest point under `top`.
    bool HandleBotsWidePathCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        Map* const map = bot->GetMap();
        PhaseShift const& ps = bot->GetPhaseShift();
        PathGenerator gen(bot);
        G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        Movement::PointsArray pts;
        PathGenerator::LongPathResult const r = gen.SearchLongPath(from, G3D::Vector3(x, y, z), 8192, 2048, nullptr, 0, &pts);
        handler->SendSysMessage(Trinity::StringFormat("widepath map {} ({:.2f},{:.2f},{:.2f}) -> ({:.2f},{:.2f},{:.2f}): reached={} polys={} points={}",
            bot->GetMapId(), from.x, from.y, from.z, x, y, z, uint32(r.Reached), r.Polys, pts.size()));
        auto top = [&](float px, float py, float pz) { return map->GetHeight(ps, px, py, pz + 4.0f, true, 8.0f); };
        float len = 0.0f;
        for (size_t i = 0; i < pts.size(); ++i)
        {
            G3D::Vector3 const& p = pts[i];
            if (i)
                len += (p - pts[i - 1]).length();
            float const nav = BotSteer::NavFloorZ(map, ps, p.x, p.y, p.z, 0.5f, 6.0f);
            float const t = top(p.x, p.y, p.z);
            handler->SendSysMessage(Trinity::StringFormat("  p{} len={:.1f} ({:.2f},{:.2f},{:.2f}) nav={:.2f} top={:.2f} top-z={:.2f} headroom={}",
                i, len, p.x, p.y, p.z, nav, t, t > INVALID_HEIGHT ? t - p.z : 0.0f,
                uint32(t > INVALID_HEIGHT && BotSteer::HasHeadroom(map, ps, p.x, p.y, t))));
            if (len > 90.0f)
                break;
        }
        if (pts.size() < 2)
            return true;
        pts.front() = from;
        Movement::PointsArray surface;
        uint32 const added = BotSteer::BuildSurfacePath(map, ps, pts, surface);
        float worst = 0.0f;
        G3D::Vector3 worstAt = from;
        float walked = 0.0f;
        for (size_t i = 1; i < surface.size() && walked <= 90.0f; ++i)
        {
            G3D::Vector3 const a = surface[i - 1], b = surface[i];
            float const seg = (b - a).length();
            uint32 const n = std::max<uint32>(1, uint32(std::ceil(std::hypot(b.x - a.x, b.y - a.y) / 0.5f)));
            for (uint32 k = 0; k < n; ++k)
            {
                G3D::Vector3 const p = a + (b - a) * (float(k) / float(n));
                float const t = top(p.x, p.y, p.z);
                if (t > INVALID_HEIGHT && t - p.z > worst)
                {
                    worst = t - p.z;
                    worstAt = p;
                }
            }
            walked += seg;
        }
        BotWalkValidator::Result const v = BotWalkValidator::Validate(bot, surface);
        handler->SendSysMessage(Trinity::StringFormat("  surface: points={} added={} deepest_under_top={:.2f} at ({:.2f},{:.2f},{:.2f}) walk={} max_below={:.2f}",
            surface.size(), added, worst, worstAt.x, worstAt.y, worstAt.z, BotWalkValidator::ReasonName(v.Why), v.MaxBelow));
        for (size_t i = 0; i < surface.size() && i < 160; ++i)
        {
            G3D::Vector3 const& p = surface[i];
            if (std::hypot(p.x - from.x, p.y - from.y) > 30.0f)
                break;
            float const t = top(p.x, p.y, p.z);
            handler->SendSysMessage(Trinity::StringFormat("  s{} ({:.2f},{:.2f},{:.2f}) top={:.2f}", i, p.x, p.y, p.z, t));
        }
        return true;
    }

    /// `.bots islandreload [on|off]` - whether a stalled walk hop's island test may load the grid of a navmesh
    /// tile its search ran into unloaded (on by default; off shows the `unloaded_edge` verdict, which does not recover).
    bool HandleBotsIslandReloadCommand(ChatHandler* handler, Optional<std::string_view> mode)
    {
        if (mode)
        {
            if (*mode == "on")
                BotTravelMgr::SetIslandReloadEnabled(true);
            else if (*mode == "off")
                BotTravelMgr::SetIslandReloadEnabled(false);
            else
            {
                handler->SendSysMessage("usage: .bots islandreload [on|off]");
                handler->SetSentErrorMessage(true);
                return false;
            }
        }
        handler->SendSysMessage(Trinity::StringFormat("islandreload {}", BotTravelMgr::IslandReloadEnabled() ? "on" : "off"));
        return true;
    }

    /// `.bots walkprobe <bot> <x> <y> <z>` - the height sources the walk validator reads at one point.
    bool HandleBotsWalkProbeCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        Map* const map = bot->GetMap();
        PhaseShift const& phase = bot->GetPhaseShift();
        uint32 const terrainMapId = PhasingHandler::GetTerrainMapId(phase, map->GetId(), map->GetTerrain(), x, y);
        float const vmapH = VMAP::VMapFactory::createOrGetVMapManager()->getHeight(terrainMapId, x, y, z, 60.0f);
        float const goFloor = map->GetGameObjectFloor(phase, x, y, z, 60.0f);
        float goFloorDoorsOpen, heightDoorsOpen;
        {
            // What the walk validator reads: a closed door a player opens by use is passed through.
            GameObjectModel::PlayerOpenedDoorsScope const passOpenableDoors;
            goFloorDoorsOpen = map->GetGameObjectFloor(phase, x, y, z, 60.0f);
            heightDoorsOpen = map->GetHeight(phase, x, y, z, true, 60.0f);
        }
        std::string const line = Trinity::StringFormat("walkprobe map {} ({:.2f},{:.2f},{:.2f}): grid={:.2f} vmap={:.2f} go_floor={:.2f} height={:.2f} height_novmap={:.2f} go_floor_doors_open={:.2f} height_doors_open={:.2f}",
            map->GetId(), x, y, z, map->GetGridHeight(phase, x, y), vmapH, goFloor,
            map->GetHeight(phase, x, y, z, true, 60.0f), map->GetHeight(phase, x, y, z, false, 60.0f), goFloorDoorsOpen, heightDoorsOpen);
        BotEvent("Travel", "steer", "walk_probe").Bot(bot).By("gm").UInt("map", map->GetId()).Real("x", x).Real("y", y).Real("z", z)
            .Real("grid", map->GetGridHeight(phase, x, y)).Real("vmap", vmapH).Real("go_floor", goFloor)
            .Real("height", map->GetHeight(phase, x, y, z, true, 60.0f)).Real("height_novmap", map->GetHeight(phase, x, y, z, false, 60.0f))
            .Real("go_floor_doors_open", goFloorDoorsOpen).Real("height_doors_open", heightDoorsOpen).Emit();
        handler->SendSysMessage(line);
        return true;
    }

    /// `.bots flyplan <bot> <x> <y> <z> [<fromX> <fromY> <fromZ>]` - the flight plan TryFlyTo would fly from the
    /// bot (or from the given point) to (x, y, z): its shape, refusal and path. Read-only: nothing is launched.
    bool HandleBotsFlyPlanCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z,
        Optional<float> fromX, Optional<float> fromY, Optional<float> fromZ)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        G3D::Vector3 from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        if (fromX && fromY && fromZ)
            from = G3D::Vector3(*fromX, *fromY, *fromZ);
        BotTravelMgr::FlightPlan const plan = sBotTravelMgr->PlanFlightLine(bot, x, y, z, /*covered*/ true, &from);
        std::string pts;
        for (G3D::Vector3 const& p : plan.Path)
            pts += Trinity::StringFormat("{}({:.1f},{:.1f},{:.1f})", pts.empty() ? "" : " ", p.x, p.y, p.z);
        handler->SendSysMessage(Trinity::StringFormat("flyplan map {} ({:.1f},{:.1f},{:.1f}) -> ({:.1f},{:.1f},{:.1f}): ok={} shape={} smooth={} "
            "cruise={:.1f} length={:.1f} detail={} refusal={} path={}", bot->GetMapId(), from.x, from.y, from.z, x, y, z, plan.Ok ? 1 : 0,
            plan.Shape, plan.Smooth ? 1 : 0, plan.Cruise, plan.Length, plan.ShapeDetail.empty() ? "-" : plan.ShapeDetail,
            plan.Refusal.empty() ? "-" : plan.Refusal, pts.empty() ? "-" : pts));
        // A start under a roof is left on foot, for the open place the flight is clear from.
        if (!plan.Ok && plan.StartCovered && !fromX)
        {
            G3D::Vector3 launch;
            std::string why;
            bool const found = sBotTravelMgr->FindFlightGate(bot, from, G3D::Vector3(x, y, z), /*wayOut*/ true, launch, why);
            handler->SendSysMessage(found ? Trinity::StringFormat("flyplan launch: ({:.1f},{:.1f},{:.1f}): {}", launch.x, launch.y, launch.z, why)
                : Trinity::StringFormat("flyplan launch: none: {}", why));
        }
        // A target indoors, or under a roof no covered shape reaches, is landed at the open-sky point TryFlyTo cuts the
        // leg back to, and walked from there.
        if (!plan.Ok && (plan.TargetIndoors || plan.TargetCovered))
        {
            float ex = x, ey = y, ez = z;
            std::string why;
            if (!sBotTravelMgr->CutBackToOpenSky(bot, from, x, y, z, ex, ey, ez, why))
            {
                handler->SendSysMessage(Trinity::StringFormat("flyplan open_sky: none ({}): {}", plan.TargetIndoors ? "indoors" : "covered", why));
                return true;
            }
            BotTravelMgr::FlightPlan cut = sBotTravelMgr->PlanFlightLine(bot, ex, ey, ez, /*covered*/ true, &from);
            G3D::Vector3 landing;
            if (!cut.Ok && !cut.StartCovered && sBotTravelMgr->FindFlightGate(bot, G3D::Vector3(x, y, z), from, /*wayOut*/ false, landing, why))
            {
                ex = landing.x;
                ey = landing.y;
                ez = landing.z;
                cut = sBotTravelMgr->PlanFlightLine(bot, ex, ey, ez, /*covered*/ true, &from);
            }
            std::string cutPts;
            for (G3D::Vector3 const& p : cut.Path)
                cutPts += Trinity::StringFormat("{}({:.1f},{:.1f},{:.1f})", cutPts.empty() ? "" : " ", p.x, p.y, p.z);
            handler->SendSysMessage(Trinity::StringFormat("flyplan open_sky ({}): end=({:.1f},{:.1f},{:.1f}) {:.1f} yd from the target; cut={}; "
                "ok={} shape={} length={:.1f} detail={} refusal={} path={}", plan.TargetIndoors ? "indoors" : "covered", ex, ey, ez,
                std::sqrt((ex - x) * (ex - x) + (ey - y) * (ey - y) + (ez - z) * (ez - z)), why, cut.Ok ? 1 : 0, cut.Shape, cut.Length,
                cut.ShapeDetail.empty() ? "-" : cut.ShapeDetail, cut.Refusal.empty() ? "-" : cut.Refusal, cutPts.empty() ? "-" : cutPts));
        }
        return true;
    }

    /// `.bots walkstats [reset]` - the walk validator's exact per-leg cost since the last reset.
    bool HandleBotsWalkStatsCommand(ChatHandler* handler, Optional<std::string_view> reset)
    {
        bool const doReset = reset && *reset == "reset";
        BotWalkValidator::Stats const st = BotWalkValidator::ReadStats(doReset);
        double const secs = std::max(double(st.WindowMs) / 1000.0, 0.001);
        std::string reasons;
        for (uint32 i = 0; i < 9; ++i)
            if (st.ByReason[i])
                reasons += Trinity::StringFormat("{}{}={}", reasons.empty() ? "" : ",", BotWalkValidator::ReasonName(BotWalkValidator::Reason(i)), st.ByReason[i]);
        std::string const line = Trinity::StringFormat("WALKSTATS bots={} window_s={:.1f} legs={} legs_per_s={:.2f} rejected={} p50_us={:.1f} p90_us={:.1f} "
            "p99_us={:.1f} max_us={:.1f} mean_us={:.1f} total_us={:.0f} core_pct={:.4f} steps_per_leg={:.1f} probes_per_leg={:.1f} rays_per_leg={:.1f} reasons={}{}",
            sBotMgr->GetBotCount(), secs, st.Legs, double(st.Legs) / secs, st.Rejected, st.P50Us, st.P90Us, st.P99Us, st.MaxUs, st.MeanUs,
            st.TotalUs, st.TotalUs / (secs * 1e6) * 100.0,
            st.Legs ? double(st.Steps) / double(st.Legs) : 0.0, st.Legs ? double(st.Probes) / double(st.Legs) : 0.0,
            st.Legs ? double(st.Rays) / double(st.Legs) : 0.0, reasons.empty() ? "-" : reasons, doReset ? " (reset)" : "");
        handler->SendSysMessage(line);
        return true;
    }

    /// `.bots moveto <bot> <x> <y> <z> [timeoutSec] [walk|steer|fly]`
    bool HandleBotsMoveToCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z,
        Optional<uint32> timeoutSec, Optional<std::string_view> mode)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string_view const m = mode ? *mode : std::string_view();
        std::string error;
        if (!sBotQuestMgr->StartMoveTo(bot, x, y, z, timeoutSec.value_or(300), m, error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }
        BotEvent("Travel", "steer", "moveto").Bot(bot).By("gm").Real("x", x).Real("y", y).Real("z", z)
            .UInt("timeout_s", timeoutSec.value_or(300)).Str("mode", m.empty() ? std::string_view("fly") : m).Emit();
        handler->PSendSysMessage("Bot '%s' moveto (%.2f, %.2f, %.2f) started (%s).", std::string(botName).c_str(), x, y, z, m.empty() ? "fly" : std::string(m).c_str());
        return true;
    }

    bool HandleBotsPlaceCommand(ChatHandler* handler, std::string_view botName, uint32 mapId, float x, float y, float z)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string error;
        if (!sBotMgr->TeleportBotTo(std::string(botName), mapId, x, y, z, error, "place"))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("Bot '%s' placed at (%.2f, %.2f, %.2f) map %u (exact point).", std::string(botName).c_str(), x, y, z, mapId);
        return true;
    }

    /// The surfaces at (x, y) on a loaded map (`.bots floors <map> <x> <y> [instanceId|botName]`), top-down. Each probe searches the full depth from SURFACE_EPS_YD under the last
    /// hit, so the underside of a floor slab is listed under its top face. Per surface: what the core reads there
    /// (GetFullTerrainStatusForPosition: area, outdoors, WMO root/group), its standing room (BotSteer::HasHeadroom) and
    /// the gap to the surface above.
    void ListFloors(Map* map, float x, float y, std::vector<std::pair<float, PositionFullTerrainStatus>>& out)
    {
        PhaseShift const& ps = PhasingHandler::GetEmptyPhaseShift();
        constexpr uint32 MAX_PROBES = 64;
        float from = MAX_HEIGHT;
        for (uint32 i = 0; i < MAX_PROBES; ++i)
        {
            float const h = map->GetHeight(ps, x, y, from, true, 2.0f * MAX_HEIGHT);
            if (!std::isfinite(h) || h <= INVALID_HEIGHT || h >= from)
                break;
            PositionFullTerrainStatus status;
            map->GetFullTerrainStatusForPosition(ps, x, y, h, status);
            out.emplace_back(h, status);
            from = h - BotSteer::SURFACE_EPS_YD;
        }
    }

    /// The map a floors/wmoscan command reads. `where` is an instance id (digits) or an online bot's name (its map must be
    /// `mapId`); without it: the invoking player's map when it is on `mapId`, else instance 0, else the single loaded
    /// instance of the map. Several loaded instances are refused, listing their ids.
    Map* ResolveCommandMap(ChatHandler* handler, uint32 mapId, Optional<std::string_view> where, std::string& error)
    {
        if (where && !where->empty())
        {
            std::string const arg(*where);
            if (arg.find_first_not_of("0123456789") == std::string::npos)
            {
                uint32 const instanceId = uint32(std::strtoul(arg.c_str(), nullptr, 10));
                Map* map = sMapMgr->FindMap(mapId, instanceId);
                if (!map)
                    error = Trinity::StringFormat("Map {} instance {} is not loaded.", mapId, instanceId);
                return map;
            }
            Player* player = ObjectAccessor::FindConnectedPlayerByName(arg);
            if (!player || !player->IsInWorld())
            {
                error = Trinity::StringFormat("Bot '{}' is not online in world.", arg);
                return nullptr;
            }
            if (player->GetMapId() != mapId)
            {
                error = Trinity::StringFormat("Bot '{}' is on map {}, not map {}.", arg, player->GetMapId(), mapId);
                return nullptr;
            }
            return player->GetMap();
        }
        if (WorldSession* session = handler->GetSession())
            if (Player* me = session->GetPlayer(); me && me->IsInWorld() && me->GetMapId() == mapId)
                return me->GetMap();
        if (Map* map = sMapMgr->FindMap(mapId, 0))
            return map;
        std::vector<Map*> loaded;
        sMapMgr->DoForAllMapsWithMapId(mapId, [&](Map* m) { loaded.push_back(m); });
        if (loaded.size() == 1)
            return loaded.front();
        if (loaded.empty())
            error = Trinity::StringFormat("Map {} has no loaded instance.", mapId);
        else
        {
            error = Trinity::StringFormat("Map {} has {} loaded instances, name one (instance ids:", mapId, loaded.size());
            for (Map* m : loaded)
                error += Trinity::StringFormat(" {}", m->GetInstanceId());
            error += ") or a bot on it.";
        }
        return nullptr;
    }

    bool HandleBotsFloorsCommand(ChatHandler* handler, uint32 mapId, float x, float y, Optional<std::string_view> where)
    {
        std::string error;
        Map* map = ResolveCommandMap(handler, mapId, where, error);
        if (!map || !MapManager::IsValidMapCoord(mapId, x, y))
        {
            handler->PSendSysMessage("%s", map ? Trinity::StringFormat("({:.1f}, {:.1f}) is off map {}.", x, y, mapId).c_str() : error.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::vector<std::pair<float, PositionFullTerrainStatus>> floors;
        ListFloors(map, x, y, floors);
        handler->PSendSysMessage("Surfaces at (%.2f, %.2f) map %u instance %u, top-down (grid height %.2f):", x, y, mapId, map->GetInstanceId(),
            map->GetGridHeight(PhasingHandler::GetEmptyPhaseShift(), x, y));
        float above = MAX_HEIGHT;
        for (auto const& [h, st] : floors)
        {
            PositionFullTerrainStatus raw;
            map->GetFullTerrainStatusForPosition(PhasingHandler::GetEmptyPhaseShift(), x, y, h - Z_OFFSET_FIND_HEIGHT, raw);
            handler->PSendSysMessage("  z %.2f gap_above %.2f headroom %u | area %u outdoors %u wmo root %d group %d | at z-%.1f: area %u outdoors %u group %d",
                h, above - h, uint32(BotSteer::HasHeadroom(map, PhasingHandler::GetEmptyPhaseShift(), x, y, h)),
                st.areaId, uint32(st.outdoors), st.wmoLocation ? st.wmoLocation->RootId : -1, st.wmoLocation ? st.wmoLocation->GroupId : -1,
                Z_OFFSET_FIND_HEIGHT, raw.areaId, uint32(raw.outdoors), raw.wmoLocation ? raw.wmoLocation->GroupId : -1);
            above = h;
        }
        return true;
    }

    /// `.bots eyes <map> <ax> <ay> <az> <bx> <by> <bz> [instanceId|botName]`: the two-way eye-height sight test
    /// (BotSteer::EyesMeetAt) between two feet points, split per direction into the static (vmap, M2 ignored) and the
    /// dynamic (gameobject) test, with each blocked ray's first hit point, the clear height over each foot and the eye
    /// heights at which the eyes meet (read-only). The eye height is the named bot's collision height, else 2.0.
    bool HandleBotsEyesCommand(ChatHandler* handler, uint32 mapId, float ax, float ay, float az, float bx, float by, float bz, Optional<std::string_view> where)
    {
        std::string error;
        Map* map = ResolveCommandMap(handler, mapId, where, error);
        if (!map)
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }
        float eye = 2.0f;
        PhaseShift const* phase = &PhasingHandler::GetEmptyPhaseShift();
        if (where && !where->empty() && std::string(*where).find_first_not_of("0123456789") != std::string::npos)
            if (Player* p = ObjectAccessor::FindConnectedPlayerByName(std::string(*where)))
            {
                eye = p->GetCollisionHeight();
                phase = &p->GetPhaseShift();
            }
        auto los = [&](G3D::Vector3 const& s, G3D::Vector3 const& e, LineOfSightChecks checks)
        {
            return map->isInLineOfSight(*phase, s.x, s.y, s.z, e.x, e.y, e.z, checks, VMAP::ModelIgnoreFlags::M2);
        };
        // The first blocked point along s->e: the shortest prefix of the ray that fails (a longer prefix holds every
        // surface a shorter one does).
        auto firstHit = [&](G3D::Vector3 const& s, G3D::Vector3 const& e, LineOfSightChecks checks, G3D::Vector3& hit)
        {
            if (los(s, e, checks))
                return false;
            float lo = 0.0f, hi = 1.0f;
            for (int i = 0; i < 30; ++i)
            {
                float const mid = 0.5f * (lo + hi);
                if (los(s, s + (e - s) * mid, checks))
                    lo = mid;
                else
                    hi = mid;
            }
            hit = s + (e - s) * hi;
            return true;
        };
        G3D::Vector3 const A(ax, ay, az + eye), B(bx, by, bz + eye);
        handler->PSendSysMessage("Eyes map %u instance %u eye %.3f: A (%.2f, %.2f, %.2f) eye z %.2f, B (%.2f, %.2f, %.2f) eye z %.2f, dist %.2f; EyesMeetAt %u",
            mapId, map->GetInstanceId(), eye, ax, ay, az, A.z, bx, by, bz, B.z, (A - B).magnitude(),
            uint32(BotSteer::EyesMeetAt(map, *phase, A.x, A.y, A.z, B.x, B.y, B.z)));
        struct Kind { char const* Name; LineOfSightChecks Checks; };
        Kind const kinds[] = { { "static", LINEOFSIGHT_CHECK_VMAP }, { "dynamic", LINEOFSIGHT_CHECK_GOBJECT } };
        for (int dir = 0; dir < 2; ++dir)
        {
            G3D::Vector3 const& s = dir ? B : A;
            G3D::Vector3 const& e = dir ? A : B;
            for (Kind const& k : kinds)
            {
                G3D::Vector3 hit;
                if (firstHit(s, e, k.Checks, hit))
                    handler->PSendSysMessage("  %s %s: blocked, first hit (%.3f, %.3f, %.3f) %.3f yd from the start",
                        dir ? "B->A" : "A->B", k.Name, hit.x, hit.y, hit.z, (hit - s).magnitude());
                else
                    handler->PSendSysMessage("  %s %s: clear", dir ? "B->A" : "A->B", k.Name);
            }
            float rx, ry, rz;
            bool const vh = VMAP::VMapFactory::createOrGetVMapManager()->getObjectHitPos(PhasingHandler::GetTerrainMapId(*phase, map->GetId(),
                map->GetTerrain(), s.x, s.y), s.x, s.y, s.z, e.x, e.y, e.z, rx, ry, rz, 0.0f);
            float dx, dy, dz;
            bool const dh = map->getObjectHitPos(*phase, s.x, s.y, s.z, e.x, e.y, e.z, dx, dy, dz, 0.0f);
            handler->PSendSysMessage("  %s getObjectHitPos: vmap (M2 included) %u (%.3f, %.3f, %.3f); dynamic %u (%.3f, %.3f, %.3f)",
                dir ? "B->A" : "A->B", uint32(vh), rx, ry, rz, uint32(dh), dx, dy, dz);
        }
        for (int end = 0; end < 2; ++end)
        {
            float const x = end ? bx : ax, y = end ? by : ay, z = end ? bz : az;
            G3D::Vector3 const s(x, y, z + 0.1f), e(x, y, z + 10.1f);
            std::string line = Trinity::StringFormat("  {} clear height over the feet (from z+0.1, up to 10):", end ? "B" : "A");
            for (Kind const& k : kinds)
            {
                G3D::Vector3 hit;
                if (firstHit(s, e, k.Checks, hit))
                    line += Trinity::StringFormat(" {} {:.3f}", k.Name, hit.z - z);
                else
                    line += Trinity::StringFormat(" {} >10", k.Name);
                G3D::Vector3 down;
                if (firstHit({ x, y, z + eye }, { x, y, z + 0.1f }, k.Checks, down))
                    line += Trinity::StringFormat(" (eye->down hit at +{:.3f})", down.z - z);
            }
            handler->SendSysMessage(line);
        }
        // The eye heights unscaled and scaled up by 30% (Avatar's SPELL_AURA_MOD_SCALE): the raw eye (z + height) and the
        // clear eye (BotSteer::EyeZ) at each end.
        for (float scale : { 1.0f, 1.3f })
        {
            float const h = eye * scale;
            float const ea = BotSteer::EyeZ(map, *phase, ax, ay, az, h), eb = BotSteer::EyeZ(map, *phase, bx, by, bz, h);
            handler->PSendSysMessage("  height %.3f (x%.1f): raw eyes z %.3f / %.3f meet %u; EyeZ %.3f / %.3f meet %u",
                h, scale, az + h, bz + h, uint32(BotSteer::EyesMeetAt(map, *phase, ax, ay, az + h, bx, by, bz + h)),
                ea, eb, uint32(BotSteer::EyesMeetAt(map, *phase, ax, ay, ea, bx, by, eb)));
        }
        float const heights[] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 1.75f, eye, eye * 1.3f };
        handler->SendSysMessage("  EyesMeetAt by raw eye height (rows A, columns B): 0.25 0.5 0.75 1.0 1.25 1.5 1.75 eye eye*1.3");
        for (float ha : heights)
        {
            std::string row = Trinity::StringFormat("   A {:.2f}:", ha);
            for (float hb : heights)
                row += BotSteer::EyesMeetAt(map, *phase, ax, ay, az + ha, bx, by, bz + hb) ? " 1" : " 0";
            handler->SendSysMessage(row);
        }
        return true;
    }

    /// `.bots wmoscan <map> <x0> <y0> <x1> <y1> <step> [instanceId|botName]`: every WMO group the surfaces of a grid of points over a box read (ListFloors at each point), with the
    /// points' 2D bounds and z range per root/group and whether the core reads it outdoors.
    bool HandleBotsWmoScanCommand(ChatHandler* handler, uint32 mapId, float x0, float y0, float x1, float y1, float step, Optional<std::string_view> where)
    {
        std::string error;
        Map* map = ResolveCommandMap(handler, mapId, where, error);
        if (!error.empty())
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!map || step < 0.5f || std::fabs(x1 - x0) / step * std::fabs(y1 - y0) / step > 40000.0f)
        {
            handler->SendSysMessage("Usage: .bots wmoscan <map> <x0> <y0> <x1> <y1> <step >= 0.5> [instanceId|botName], at most 40000 points, on a loaded map.");
            handler->SetSentErrorMessage(true);
            return false;
        }
        struct Box { float MinX, MaxX, MinY, MaxY, MinZ, MaxZ; uint32 Points; bool Out, In; uint32 Area; };
        std::map<std::pair<int32, int32>, Box> boxes;
        for (float x = std::min(x0, x1); x <= std::max(x0, x1); x += step)
            for (float y = std::min(y0, y1); y <= std::max(y0, y1); y += step)
            {
                std::vector<std::pair<float, PositionFullTerrainStatus>> floors;
                ListFloors(map, x, y, floors);
                for (auto const& [h, st] : floors)
                {
                    if (!st.wmoLocation)
                        continue;
                    auto [it, fresh] = boxes.try_emplace({ st.wmoLocation->RootId, st.wmoLocation->GroupId }, Box{ x, x, y, y, h, h, 0, false, false, st.areaId });
                    Box& b = it->second;
                    b.MinX = std::min(b.MinX, x); b.MaxX = std::max(b.MaxX, x);
                    b.MinY = std::min(b.MinY, y); b.MaxY = std::max(b.MaxY, y);
                    b.MinZ = std::min(b.MinZ, h); b.MaxZ = std::max(b.MaxZ, h);
                    ++b.Points;
                    (st.outdoors ? b.Out : b.In) = true;
                }
            }
        handler->PSendSysMessage("WMO groups over (%.1f, %.1f)-(%.1f, %.1f) step %.1f map %u instance %u: %u", x0, y0, x1, y1, step, mapId, map->GetInstanceId(), uint32(boxes.size()));
        for (auto const& [key, b] : boxes)
            handler->PSendSysMessage("  root %d group %d area %u: x %.1f..%.1f y %.1f..%.1f z %.2f..%.2f points %u outdoors %s",
                key.first, key.second, b.Area, b.MinX, b.MaxX, b.MinY, b.MaxY, b.MinZ, b.MaxZ, b.Points,
                b.Out && b.In ? "mixed" : b.Out ? "yes" : "no");
        return true;
    }

    /// `.bots position <botname>` - where the bot is *now*. An online bot answers
    /// from the world object; a parked one from its character row, which is what
    /// its next login will load. Needed because the `characters` row is only a
    /// snapshot (periodic save, logout or `.saveall`), so reading the DB during a
    /// test can show where the bot *was*.
    bool HandleBotsPositionCommand(ChatHandler* handler, std::string_view botName)
    {
        BotMgr::BotLocation location;
        std::string error;
        if (!sBotMgr->GetBotLocation(std::string(botName), location, error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("Bot '%s' is %s at (%.1f, %.1f, %.1f) map %u, orientation %.2f.",
            std::string(botName).c_str(), location.Online ? "online" : "parked",
            location.X, location.Y, location.Z, location.MapId, location.Orientation);

        if (!location.Online)
            handler->SendSysMessage("(parked: the saved position, i.e. where the next login starts)");
        else if (Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName)); bot && bot->IsInWorld())
        {
            // Ground and navmesh at the bot (the steering diagnostics): the floor with and without vmaps,
            // the grid cell, and the nearest navmesh poly within a growing horizontal box (50 yd vertical).
            Map* map = bot->GetMap();
            float const x = bot->GetPositionX(), y = bot->GetPositionY(), z = bot->GetPositionZ();
            GridCoord const grid = Trinity::ComputeGridCoord(x, y);
            // The area the terrain reads here now (GetZoneAndAreaId) and the bot's cached one (its last area update),
            // with the terrain map the phase shift picks (a terrain swap's child map, or the map itself).
            uint32 terrainZone = 0, terrainArea = 0;
            map->GetZoneAndAreaId(bot->GetPhaseShift(), terrainZone, terrainArea, x, y, z);
            handler->PSendSysMessage("  area: terrain area %u zone %u (terrain map %u); bot area %u zone %u",
                terrainArea, terrainZone, PhasingHandler::GetTerrainMapId(bot->GetPhaseShift(), map->GetId(), map->GetTerrain(), x, y),
                bot->GetAreaId(), bot->GetZoneId());
            handler->PSendSysMessage("  ground: vmap %.2f, no-vmap %.2f, from top %.2f; grid [%u, %u]; flying %u can_fly %u swimming %u",
                map->GetHeight(bot->GetPhaseShift(), x, y, z, true, MAX_FALL_DISTANCE),
                map->GetHeight(bot->GetPhaseShift(), x, y, z, false, MAX_FALL_DISTANCE),
                map->GetHeight(bot->GetPhaseShift(), x, y, MAX_HEIGHT, true, MAX_FALL_DISTANCE),
                63 - grid.x_coord, 63 - grid.y_coord, uint32(bot->IsFlying()), uint32(bot->CanFly()), uint32(bot->IsInWater()));
            // The fall state the dungeon finder's teleport reads (`LFGMgr::TeleportPlayer` refuses
            // `IsFalling() || UNIT_STATE_JUMPING`): the movement flags a client would clear on landing, and the
            // spline's own fall.
            handler->PSendSysMessage("  fall: falling %u (flag falling %u, falling_far %u), jumping %u, spline %s falling %u; movement flags 0x%X",
                uint32(bot->IsFalling()), uint32(bot->HasUnitMovementFlag(MOVEMENTFLAG_FALLING)),
                uint32(bot->HasUnitMovementFlag(MOVEMENTFLAG_FALLING_FAR)), uint32(bot->HasUnitState(UNIT_STATE_JUMPING)),
                bot->movespline->Finalized() ? "finalized" : "live", uint32(bot->movespline->isFalling()),
                uint32(bot->GetUnitMovementFlags()));
            // The transport the bot rides (its frame offset and the transport's live position), or none.
            if (TransportBase* const ridden = bot->GetTransport())
            {
                Transport const* const tr = map->GetTransport(ridden->GetTransportGUID());
                Position const& local = bot->m_movementInfo.transport.pos;
                handler->SendSysMessage(Trinity::StringFormat("  transport: {} entry {} counter {} spawn map {}; local ({:.2f}, {:.2f}, {:.2f}, {:.2f}); ship ({:.2f}, {:.2f}, {:.2f}, {:.3f}); server ms {}",
                    tr ? tr->GetName() : std::string("?"), tr ? tr->GetEntry() : 0u, ridden->GetTransportGUID().GetCounter(),
                    tr ? tr->GetMapIdForSpawning() : -1, local.GetPositionX(), local.GetPositionY(), local.GetPositionZ(), local.GetOrientation(),
                    tr ? tr->GetPositionX() : 0.0f, tr ? tr->GetPositionY() : 0.0f, tr ? tr->GetPositionZ() : 0.0f, tr ? tr->GetOrientation() : 0.0f,
                    getMSTime()));
            }
            else
                handler->PSendSysMessage("  transport: none; server ms %u", getMSTime());
            uint32 meshMapId = 0;
            if (dtNavMeshQuery const* query = BotSteer::NavQuery(map, bot->GetPhaseShift(), x, y, &meshMapId))
            {
                BotSteer::PolyHit const hit = BotSteer::NearestPoly(query, x, y, z, { 3.0f, 10.0f, 25.0f, 50.0f }, 50.0f);
                std::string const found = hit.Found
                    ? Trinity::StringFormat("box {:.0f} yd: poly at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd away", hit.Box, hit.X, hit.Y, hit.Z, hit.Dist)
                    : std::string("none within 50 yd");
                handler->PSendSysMessage("  navmesh (map %u): nearest poly %s", meshMapId, found.c_str());
            }
            else
                handler->PSendSysMessage("  navmesh (map %u): no query (mmaps not loaded)", meshMapId);

            // The surface the position stands in, and what the core reads there.
            BotSteer::SurfaceRead const surface = BotSteer::ReadSurface(map, bot->GetPhaseShift(), x, y, z);
            handler->PSendSysMessage("  surface: %.2f (under by %.2f, headroom %u), floor below %.2f; outdoors %u, wmo group %d",
                surface.Surface, surface.Depth, uint32(surface.Headroom), surface.FloorBelow, uint32(bot->IsOutdoors()),
                bot->GetCurrentWmo() ? bot->GetCurrentWmo()->GroupId : -1);

            // The liquid the core reads at the bot.
            handler->SendSysMessage(LiquidLine(map, bot->GetPhaseShift(), x, y, z, bot->GetCollisionHeight()));

            // The under-the-world detector's verdict on the same spot.
            BotSteer::UnderworldProbe const probe = BotSteer::ProbeUnderworld(bot);
            handler->PSendSysMessage("  underworld: %s (floor below %.2f, top-down ground %.2f, poly within %.0f yd %s)",
                !probe.Checked ? (std::string("not checked: ") + probe.Skip).c_str() : probe.Under ? "yes" : probe.Above ? "above (off the navmesh over its floor)"
                    : probe.Below ? "below (off the navmesh on a floor under it; travel trigger)" : "no",
                probe.FloorBelow, probe.GroundZ, BotSteer::UNDERWORLD_POLY_YD,
                probe.NearPolyDist >= 0.0f ? Trinity::StringFormat("{:.1f} yd", probe.NearPolyDist).c_str() : "none");
        }

        return true;
    }
}
