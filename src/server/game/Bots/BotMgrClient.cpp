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

#include "BotMapTick.h"
#include "BotGuideMgr.h"
#include "BotInstanceController.h"
#include "BotMgrInternal.h"
#include "BotPerf.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotSpecMgr.h"
#include "TerrainMgr.h"

namespace
{
    constexpr uint32 AREA_TRIGGER_SCAN_MS = 250;
    constexpr uint32 AREA_TRIGGER_TELEPORT_LOOP_MS = 10 * IN_MILLISECONDS;
    // An unconfirmed teleport trigger's enter is re-sent this often while the bot stays inside, at most
    // AREA_TRIGGER_PORT_RETRIES times: the retries span the loop detector's 10 s window.
    constexpr uint32 AREA_TRIGGER_PORT_RETRY_MS = 2 * IN_MILLISECONDS;
    constexpr uint32 AREA_TRIGGER_PORT_RETRIES = 5;
    /// A scene's Lua text: the SceneScript chain from \a sceneScriptId (NextSceneScriptID), each record's SceneScriptText.
    void AppendSceneScriptChain(int32 sceneScriptId, std::string& out)
    {
        for (uint32 guard = 0; sceneScriptId > 0 && guard < 64; ++guard)
        {
            if (SceneScriptTextEntry const* text = sSceneScriptTextStore.LookupEntry(uint32(sceneScriptId)))
                if (text->Script)
                {
                    out += text->Script;
                    out += '\n';
                }

            SceneScriptEntry const* script = sSceneScriptStore.LookupEntry(uint32(sceneScriptId));
            if (!script)
                break;
            sceneScriptId = int32(script->NextSceneScriptID);
        }
    }

    /// The Lua of a scene package: its members in OrderIndex order, a child package inlined where it is a member.
    void AppendScenePackage(std::unordered_map<uint32, std::vector<SceneScriptPackageMemberEntry const*>> const& members,
        uint32 packageId, std::string& out, uint32 depth)
    {
        if (depth > 4)
            return;
        auto itr = members.find(packageId);
        if (itr == members.end())
            return;
        for (SceneScriptPackageMemberEntry const* member : itr->second)
        {
            if (member->SceneScriptID > 0)
                AppendSceneScriptChain(member->SceneScriptID, out);
            if (member->ChildSceneScriptPackageID > 0 && uint32(member->ChildSceneScriptPackageID) != packageId)
                AppendScenePackage(members, uint32(member->ChildSceneScriptPackageID), out, depth + 1);
        }
    }

    /// Longest a bot holds a scene for its scripted waits before it sends the remaining events at once.
    constexpr uint32 SCENE_TRIGGER_MAX_DELAY_MS = 30 * IN_MILLISECONDS;

    /// `str` with every Lua line comment (`--` to the end of its line, the newline kept) removed. A `--` inside
    /// a string literal counts as a comment too, and a `--[[ ]]` block loses only its first line.
    std::string StripSceneLuaComments(std::string const& lua)
    {
        std::string out;
        out.reserve(lua.size());
        std::size_t pos = 0;
        while (pos < lua.size())
        {
            std::size_t const dash = lua.find("--", pos);
            if (dash == std::string::npos)
            {
                out.append(lua, pos, std::string::npos);
                break;
            }
            out.append(lua, pos, dash - pos);
            pos = lua.find('\n', dash + 2);
            if (pos == std::string::npos)
                break;
        }
        return out;
    }

    bool IsSceneLuaSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }
    bool IsSceneLuaDigit(char c) { return c >= '0' && c <= '9'; }
    bool IsSceneLuaWordChar(char c) { return IsSceneLuaDigit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }

    std::size_t SkipSceneLuaSpace(std::string_view text, std::size_t pos)
    {
        while (pos < text.size() && IsSceneLuaSpace(text[pos]))
            ++pos;
        return pos;
    }

    /// `<name>\s*\(\s*"<arg>"\s*\)` at \a pos: the end of the call, \a arg the text between the quotes (no quote
    /// inside; empty only when \a allowEmpty). 0 when the text at \a pos is not that call.
    std::size_t MatchSceneLuaStringCall(std::string_view text, std::size_t pos, std::string_view name, bool allowEmpty, std::string_view& arg)
    {
        if (text.substr(pos, name.size()) != name)
            return 0;
        pos = SkipSceneLuaSpace(text, pos + name.size());
        if (pos >= text.size() || text[pos] != '(')
            return 0;
        pos = SkipSceneLuaSpace(text, pos + 1);
        if (pos >= text.size() || text[pos] != '"')
            return 0;
        std::size_t const close = text.find('"', pos + 1);
        if (close == std::string_view::npos || (!allowEmpty && close == pos + 1))
            return 0;
        arg = text.substr(pos + 1, close - pos - 1);
        pos = SkipSceneLuaSpace(text, close + 1);
        if (pos >= text.size() || text[pos] != ')')
            return 0;
        return pos + 1;
    }

    /// `Wait\s*\(\s*<number>\s*\)` at \a pos, the number `[0-9]*\.?[0-9]+`: the end of the call, \a number its text.
    /// 0 when the text at \a pos is not that call.
    std::size_t MatchSceneLuaWait(std::string_view text, std::size_t pos, std::string_view& number)
    {
        if (text.substr(pos, 4) != "Wait")
            return 0;
        pos = SkipSceneLuaSpace(text, pos + 4);
        if (pos >= text.size() || text[pos] != '(')
            return 0;
        pos = SkipSceneLuaSpace(text, pos + 1);
        std::size_t const start = pos;
        while (pos < text.size() && IsSceneLuaDigit(text[pos]))
            ++pos;
        if (pos < text.size() && text[pos] == '.')
        {
            std::size_t const fraction = ++pos;
            while (pos < text.size() && IsSceneLuaDigit(text[pos]))
                ++pos;
            if (pos == fraction)
                return 0;
        }
        else if (pos == start)
            return 0;
        number = text.substr(start, pos - start);
        pos = SkipSceneLuaSpace(text, pos);
        if (pos >= text.size() || text[pos] != ')')
            return 0;
        return pos + 1;
    }

    /// The `TriggerServerEvent` calls of a scene package's Lua, in source order, each with the `Wait(<s>)` seconds
    /// before it (capped at \a maxDelayMs) and the last `WaitForTrigger("<x>")` since the previous event. Comments
    /// are stripped first. A `Wait` counts only after a character that is none of a word character, `:` or `.`
    /// (`self:Wait(timer)` and `foo.Wait(1)` are not scene time), or at the start of the text; that character
    /// belongs to the call, so a `Wait` straight after a matched call's `)` does not count. Calls do not overlap:
    /// the scan resumes after a matched call.
    std::vector<BotMgr::SceneTriggerEvent> ScanSceneLuaTriggers(std::string const& luaWithComments, uint32 maxDelayMs)
    {
        constexpr std::string_view waitName = "Wait";
        constexpr std::string_view triggerName = "TriggerServerEvent";
        std::string const stripped = StripSceneLuaComments(luaWithComments);
        std::string_view const text = stripped;
        std::vector<BotMgr::SceneTriggerEvent> list;
        float delaySeconds = 0.0f;
        std::string waitFor;
        std::size_t pos = 0;      // the end of the last matched call
        std::size_t nextWait = text.find(waitName);
        std::size_t nextTrigger = text.find(triggerName);
        while (nextWait != std::string_view::npos || nextTrigger != std::string_view::npos)
        {
            std::string_view arg;
            std::size_t end = 0;
            // A `Wait` call starts at the character before it; whichever call starts first is the one matched.
            std::size_t const waitStart = nextWait == std::string_view::npos ? nextWait : (nextWait ? nextWait - 1 : 0);
            if (waitStart != std::string_view::npos && (nextTrigger == std::string_view::npos || waitStart < nextTrigger))
            {
                std::size_t const at = nextWait;
                if (at == 0 || (at > pos && text[at - 1] != ':' && text[at - 1] != '.' && !IsSceneLuaWordChar(text[at - 1])))
                {
                    if ((end = MatchSceneLuaWait(text, at, arg)) != 0)
                        delaySeconds += std::stof(std::string(arg));
                }
                if (!end && (end = MatchSceneLuaStringCall(text, at, "WaitForTrigger", true, arg)) != 0)
                    waitFor = arg;
                if (!end)
                    nextWait = text.find(waitName, at + 1);
            }
            else
            {
                std::size_t const at = nextTrigger;
                if ((end = MatchSceneLuaStringCall(text, at, triggerName, false, arg)) != 0)
                {
                    BotMgr::SceneTriggerEvent& event = list.emplace_back();
                    event.Name = arg;
                    // capped in float: a delay beyond uint32's range has no integer value
                    float const delayMs = delaySeconds * 1000.0f;
                    event.DelayMs = delayMs >= float(maxDelayMs) ? maxDelayMs : delayMs > 0.0f ? uint32(delayMs) : 0;
                    event.WaitFor = waitFor;
                    waitFor.clear();
                }
                else
                    nextTrigger = text.find(triggerName, at + 1);
            }
            if (end)
            {
                pos = end;
                if (nextWait != std::string_view::npos && nextWait < pos)
                    nextWait = text.find(waitName, pos);
                if (nextTrigger != std::string_view::npos && nextTrigger < pos)
                    nextTrigger = text.find(triggerName, pos);
            }
        }
        return list;
    }
    /// How far above the floor under it a bot still counts as standing on it, in yards. A bot's
    /// position is where its own movement put it - the navmesh path it walks, whose polygons lie up
    /// to about a yard off the collision floor `GetMapHeight` reads (a bot standing on the Sentinel
    /// Hill tower reads 0.78 yd above it) - while `MotionMaster::MoveFall` already starts a fall at
    /// 0.1 yd. Within this height the fall is over; above it a client would still be falling.
    constexpr float BOT_LANDED_HEIGHT_YD = 2.0f;

    /// How far from a landing bot (above or below it) a navmesh polygon may lie and still be its floor.
    constexpr float BOT_NAV_LANDING_YD = 8.0f;

    /// The navmesh surface a landing bot stands on where the collision has no floor: a polygon within
    /// BOT_NAV_LANDING_YD of the bot that lies more than BOT_LANDED_HEIGHT_YD over the collision floor, with nothing
    /// solid between it and the bot. The mmaps generator lays such polygons on a liquid surface the server reads no
    /// liquid for (the venom pool of The Twin Fangs: polygons at z 467 over a collision floor at z 444.8, the creatures
    /// standing in it at z 464.6). A polygon above the bot counts only when `allowAbove` (a charge that ends inside the
    /// pool, under its surface). NaN when there is none.
    float NavLandingZ(Player* bot, float x, float y, float z, float collisionFloor, bool hasCollisionFloor, bool allowAbove)
    {
        Map* const map = bot->GetMap();
        BotSteer::PolyHit const hit = BotSteer::NearestPoly(BotSteer::NavQuery(map, bot->GetPhaseShift(), x, y), x, y, z, { 1.0f },
            BOT_NAV_LANDING_YD);
        if (!hit.Found || std::fabs(hit.Z - z) > BOT_NAV_LANDING_YD || (!allowAbove && hit.Z > z + 0.5f))
            return std::numeric_limits<float>::quiet_NaN();
        if (hasCollisionFloor && hit.Z <= collisionFloor + BOT_LANDED_HEIGHT_YD)
            return std::numeric_limits<float>::quiet_NaN();
        if (!map->isInLineOfSight(bot->GetPhaseShift(), x, y, z + 0.5f, x, y, hit.Z + 0.5f, LINEOFSIGHT_CHECK_VMAP,
                VMAP::ModelIgnoreFlags::Nothing))
            return std::numeric_limits<float>::quiet_NaN();
        return hit.Z;
    }
}


namespace
{
    /// How far round a far teleport's end the ground files are read before the bot arrives: past what it sees there.
    constexpr float ARRIVAL_GROUND_YD = 150.0f;
    /// Longer than one world update can take.
    constexpr uint32 LEFT_MAP_STAYS_MS = 10 * IN_MILLISECONDS;
    /// The longest teleport a player makes with a movement spell on the way (Blink, Shimmer: 20 yd), with room for slopes.
    constexpr float MOVE_SPELL_TELEPORT_YD = 30.0f;
}

void BotMgr::AcknowledgeTeleport(Player* bot, WorldSession* session, bool waitForGround)
{
    if (bot->GetTeleportState() == TeleportState::WaitingForTeleportAck)
    {
        // Movement planned from the old position is stale once the ack lands the bot. Player::TeleportTo interrupts the
        // spline but only deactivates the top movement generator, which resumes after the teleport toward its old
        // point (a bot GM-ported off its walk heads back for it, through the air where the old path has no floor),
        // and the bot's own update runs between TeleportTo and this ack and can start a new walk from the old
        // position: the ack only relocates the bot, and that spline carries it back along the old path on the next
        // map update and undoes the teleport (the bot is back at its old spot seconds later). A client resets its movement on a teleport; the stand-in drops both before the ack, and
        // the bot's next update plans from the landing. A taxi flight keeps its path.
        MovementGeneratorType const motion = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        bool const liveSpline = bot->IsSplineEnabled();
        if (!bot->IsInFlight() && (liveSpline || motion != MAX_MOTION_TYPE))
        {
            G3D::Vector3 const fin = liveSpline ? bot->movespline->FinalDestination() : G3D::Vector3::zero();
            BotEvent("Travel", "teleport", "movement_dropped").Bot(bot).By("framework").UInt("motion", uint32(motion))
                .Bool("live_spline", liveSpline).Real("spline_x", fin.x).Real("spline_y", fin.y).Real("spline_z", fin.z)
                .Real("to_x", bot->GetTeleportDest().Location.GetPositionX()).Real("to_y", bot->GetTeleportDest().Location.GetPositionY())
                .Real("to_z", bot->GetTeleportDest().Location.GetPositionZ()).Emit();
            if (liveSpline)
            {
                bot->SetUnitMovementFlags(bot->GetUnitMovementFlags() & MOVEMENTFLAG_MASK_HAS_PLAYER_STATUS_OPCODE);
                bot->movespline->_Interrupt();
            }
            bot->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
            bot->ClearUnitState(UNIT_STATE_MOVING);
        }
        bool const shortHop = bot->GetExactDist(bot->GetTeleportDest().Location) <= MOVE_SPELL_TELEPORT_YD;
        WorldPackets::Movement::MoveTeleportAck ack((WorldPacket(CMSG_MOVE_TELEPORT_ACK)));
        ack.MoverGUID = bot->GetGUID();
        session->HandleMoveTeleportAck(ack);
        sBotQuestMgr->NoteTeleport(bot->GetGUID(), shortHop);
        return;
    }

    // A *far* (cross-map) teleport goes through two more client responses a
    // socket-less session never sends - the suspend-token response and the world
    // port response - and nothing on the server completes it on its own: the
    // player has already been removed from the old map and would wait in
    // `WaitingForSuspendTokenResponse` forever (the only automatic completion is
    // `WorldSession::LogoutPlayer`). `WorldSession::HandleMoveWorldportAck` is the
    // public entry point the core declares for server-side callers and has no
    // state precondition, so a bot's transfer is finished with it directly. This
    // is what makes a cross-map flight, an instant-taxi hop or a `.bots teleport`
    // between continents land instead of stranding the bot between maps.
    TeleportState const state = bot->GetTeleportState();
    if (state == TeleportState::WaitingForSuspendTokenResponse || state == TeleportState::WaitingForWorldPortAck)
    {
        // The bot stays between the maps, as a player does behind the loading screen, until the ground files of its
        // destination are read: the arrival loads that grid on this thread.
        // Until then the bot still points at the map it left, which therefore stays; one already gone ends the wait.
        WorldLocation const& to = bot->GetTeleportDest().Location;
        if (Map* const left = waitForGround ? sMapMgr->FindMap(bot->GetMapId(), bot->GetInstanceId()) : nullptr)
            if (!sTerrainMgr.ReadAhead(to.GetMapId(), to.GetPositionX(), to.GetPositionY(), ARRIVAL_GROUND_YD))
            {
                left->PutOffUnload(LEFT_MAP_STAYS_MS);
                BotMapTick::AskSettle();
                return;
            }
        session->HandleMoveWorldportAck();
        sBotQuestMgr->NoteTeleport(bot->GetGUID(), false);
    }
}

void BotMgr::BuildAreaTriggerIndex()
{
    _areaTriggerIndex.clear();
    uint32 count = 0;
    for (AreaTriggerEntry const* at : sAreaTriggerStore)
    {
        IndexedAreaTrigger indexed;
        indexed.Entry = at;
        float reach = 0.0f;
        switch (at->GetShapeType())
        {
            case AreaTriggerShapeType::Sphere:
            case AreaTriggerShapeType::Cylinder:
                reach = at->Radius;
                break;
            case AreaTriggerShapeType::Box:
                reach = std::sqrt(at->BoxLength * at->BoxLength + at->BoxWidth * at->BoxWidth) / 2.0f;
                break;
            default:    // polygon (vertices in ObjectMgr) or unknown: no box, IsInAreaTrigger decides
                reach = -1.0f;
                break;
        }
        if (reach >= 0.0f)
        {
            reach += 1.0f;
            indexed.MinX = at->Pos.X - reach; indexed.MaxX = at->Pos.X + reach;
            indexed.MinY = at->Pos.Y - reach; indexed.MaxY = at->Pos.Y + reach;
        }
        else
        {
            indexed.MinX = indexed.MinY = -std::numeric_limits<float>::max();
            indexed.MaxX = indexed.MaxY = std::numeric_limits<float>::max();
        }
        _areaTriggerIndex[at->ContinentID].push_back(indexed);
        ++count;
    }
    TC_LOG_INFO("server.loading", ">> Bot area-trigger stand-in: indexed {} AreaTrigger.db2 entries on {} maps", count, _areaTriggerIndex.size());
}

void BotMgr::FindAreaTriggersAt(Player const* bot, uint32 mapId, float x, float y, float z, std::vector<AreaTriggerEntry const*>& out) const
{
    auto const itr = _areaTriggerIndex.find(mapId);
    if (itr == _areaTriggerIndex.end())
        return;
    Position const point(x, y, z);
    for (IndexedAreaTrigger const& indexed : itr->second)
    {
        if (x < indexed.MinX || x > indexed.MaxX || y < indexed.MinY || y > indexed.MaxY)
            continue;
        AreaTriggerEntry const* at = indexed.Entry;
        // Player::IsInAreaTrigger's tests, made for a unit at \a point instead of the player's own position.
        if (bot && (at->PhaseID || at->PhaseGroupID || at->PhaseUseFlags)
            && !PhasingHandler::InDbPhaseShift(bot, at->PhaseUseFlags, at->PhaseID, at->PhaseGroupID))
            continue;
        Position const atPos(at->Pos.X, at->Pos.Y, at->Pos.Z, at->BoxYaw);
        bool inside = false;
        switch (at->GetShapeType())
        {
            case AreaTriggerShapeType::Sphere:
                inside = point.IsInDist(&atPos, at->Radius);
                break;
            case AreaTriggerShapeType::Box:
                inside = point.IsWithinBox(atPos, at->BoxLength / 2.f, at->BoxWidth / 2.f, at->BoxHeight / 2.f);
                break;
            case AreaTriggerShapeType::Polygon:
            {
                AreaTriggerPolygon const* polygon = sObjectMgr->GetAreaTriggerPolygon(at->ID);
                inside = polygon && !(polygon->Height && z > at->Pos.Z + *polygon->Height) && point.IsInPolygon2D(atPos, polygon->Vertices);
                break;
            }
            case AreaTriggerShapeType::Cylinder:
                inside = point.IsWithinVerticalCylinder(atPos, at->Radius, at->BoxHeight);
                break;
            default:
                break;
        }
        if (inside)
            out.push_back(at);
    }
}

void BotMgr::BuildSceneTriggerIndex()
{
    uint32 const startMs = getMSTime();
    _sceneTriggerIndex.clear();

    std::unordered_map<uint32, std::vector<SceneScriptPackageMemberEntry const*>> members;
    for (SceneScriptPackageMemberEntry const* member : sSceneScriptPackageMemberStore)
        if (member->SceneScriptPackageID)
            members[member->SceneScriptPackageID].push_back(member);
    for (auto& [packageId, list] : members)
        std::stable_sort(list.begin(), list.end(), [](SceneScriptPackageMemberEntry const* a, SceneScriptPackageMemberEntry const* b)
        {
            return a->OrderIndex < b->OrderIndex;
        });

    uint32 events = 0;
    for (SceneScriptPackageEntry const* package : sSceneScriptPackageStore)
    {
        std::string lua;
        AppendScenePackage(members, package->ID, lua, 0);
        if (lua.find("TriggerServerEvent") == std::string::npos)
            continue;

        // Source order of the three calls that matter to the server: `Wait(<s>)` (time), `WaitForTrigger("<x>")`
        // (a block on a trigger) and `TriggerServerEvent("<NAME>")` (the CMSG_SCENE_TRIGGER_EVENT a client sends).
        std::vector<SceneTriggerEvent> list = ScanSceneLuaTriggers(lua, SCENE_TRIGGER_MAX_DELAY_MS);
        if (list.empty())
            continue;
        events += list.size();
        _sceneTriggerIndex.emplace(package->ID, std::move(list));
    }

    TC_LOG_INFO("server.loading", ">> Bot scene triggers: {} TriggerServerEvent calls in {} scene packages ({} package members) in {} ms",
        events, _sceneTriggerIndex.size(), sSceneScriptPackageMemberStore.GetNumRows(), GetMSTimeDiffToNow(startMs));
}

std::vector<BotMgr::SceneTriggerEvent> const* BotMgr::GetSceneTriggerEvents(uint32 sceneScriptPackageId) const
{
    auto itr = _sceneTriggerIndex.find(sceneScriptPackageId);
    return itr == _sceneTriggerIndex.end() ? nullptr : &itr->second;
}

bool BotMgr::PlayBotSceneTriggers(Player* bot, uint32 sceneInstanceId, SceneTemplate const* sceneTemplate, uint32 elapsedMs, uint32& nextEvent) const
{
    if (!bot || !sceneTemplate)
        return true;

    std::vector<SceneTriggerEvent> const* events = GetSceneTriggerEvents(sceneTemplate->ScenePackageId);
    if (!events)
        return true;

    while (nextEvent < events->size())
    {
        SceneTriggerEvent const& event = (*events)[nextEvent];
        if (elapsedMs < event.DelayMs)
            return false;

        ++nextEvent;
        BotEvent("Guide", "interact", "scene").Bot(bot).Str("result", "trigger").UInt("scene", sceneTemplate->SceneId).Str("trigger", event.Name)
            .UInt("package", sceneTemplate->ScenePackageId).UInt("instance", sceneInstanceId).UInt("ms", elapsedMs).Str("wait_for", event.WaitFor).Emit();

        WorldPackets::Scenes::SceneTriggerEvent packet((WorldPacket(CMSG_SCENE_TRIGGER_EVENT)));
        packet.SceneInstanceID = sceneInstanceId;
        packet.Event = event.Name;
        bot->GetSession()->HandleSceneTriggerEvent(packet);

        // A trigger can end the scene (or move the bot off the map): the rest is the scene's no longer.
        if (!bot->IsInWorld() || !bot->GetSceneMgr().HasScene(sceneInstanceId))
            return true;
    }
    return true;
}

void BotMgr::CompleteBotMovie(Player* bot, WorldSession* session)
{
    // Movie.db2 carries no length; a client plays the file and then reports. A fixed hold stands in for it.
    static constexpr uint32 BOT_MOVIE_HOLD_MS = 10000;

    uint32 const movie = bot->GetMovie();
    // The marks are written on the world thread alone (here and in `StopBot`), so it reads them without the lock.
    if (!movie && _botMovieStart.empty())
        return;
    ObjectGuid::LowType const key = bot->GetGUID().GetCounter();
    uint32 const nowMs = getMSTime();
    {
        std::lock_guard<std::mutex> lock(_botMovieMutex);
        auto itr = _botMovieStart.find(key);
        if (!movie)
        {
            if (itr != _botMovieStart.end())
                _botMovieStart.erase(itr);
            return;
        }
        if (itr == _botMovieStart.end() || itr->second.first != movie)
        {
            _botMovieStart[key] = { movie, nowMs };
            BotEvent("Guide", "interact", "scene").Bot(bot).Str("result", "movie_started").UInt("movie", movie).Emit();
            return;
        }
        if (getMSTimeDiff(itr->second.second, nowMs) < BOT_MOVIE_HOLD_MS)
            return;
        _botMovieStart.erase(itr);
    }

    if (!bot->IsInWorld())
        return;

    BotEvent("Guide", "interact", "scene").Bot(bot).Str("result", "movie_complete").UInt("movie", movie).Emit();
    WorldPackets::Misc::CompleteMovie packet((WorldPacket(CMSG_COMPLETE_MOVIE)));
    session->HandleCompleteMovie(packet);
}

void BotMgr::AnswerPlayerChoice(Player* bot, WorldSession* session)
{
    static constexpr uint32 EXIT_EXILES_REACH_CHOICE = 986;
    static constexpr uint32 GO_TO_HOUSING_RESPONSE = 5403;

    if (!bot->IsInWorld())
        return;

    InteractionData& interaction = bot->PlayerTalkClass->GetInteractionData();
    if (interaction.Type != PlayerInteractionType::PlayerChoice)
        return;
    PlayerChoiceData* choice = interaction.GetPlayerChoice();
    if (!choice)
        return;

    uint32 const choiceId = choice->GetChoiceId();
    uint32 specId = 0;
    uint32 responseId = sBotSpecMgr->ChooseSpecChoiceResponse(bot, choiceId, specId);
    // Exile's Reach's exit choice: the bot goes to the neighborhood at level 10, as the guides' housing skip does.
    bool const leavesGuide = !responseId && choiceId == EXIT_EXILES_REACH_CHOICE;
    if (leavesGuide)
        responseId = GO_TO_HOUSING_RESPONSE;
    if (!responseId)
        return;

    Optional<uint16> const identifier = choice->FindClientIdentifierById(responseId);
    if (!identifier)
    {
        BotEvent("Guide", "interact", "scene").Bot(bot).Str("result", "choice_not_offered").UInt("choice", choiceId)
            .UInt("response", responseId).UInt("spec", specId).Emit();
        interaction.Reset();
        return;
    }

    BotEvent("Guide", "interact", "scene").Bot(bot).Str("result", "choice_picked").UInt("choice", choiceId).UInt("response", responseId)
        .UInt("spec", specId).Str("spec_name", BotRotationMgr::GetSpecName(specId)).Emit();

    WorldPackets::Quest::ChoiceResponse packet((WorldPacket(CMSG_CHOICE_RESPONSE)));
    packet.ChoiceID = int32(choiceId);
    packet.ResponseIdentifier = *identifier;
    session->HandlePlayerChoiceResponse(packet);

    if (leavesGuide)
        sBotQuestMgr->LeaveGuide(bot, "housing_skip", sBotGuideMgr->HousingSkipSuccessor(bot));

    // The client closes the choice frame once it answered.
    if (bot->PlayerTalkClass->GetInteractionData().Type == PlayerInteractionType::PlayerChoice)
        bot->PlayerTalkClass->GetInteractionData().Reset();
}

void BotMgr::ReportAreaTriggers(Player* bot, WorldSession* session)
{
    if (!bot->IsInWorld() || bot->IsInFlight() || bot->GetTeleportState() != TeleportState::NotTeleporting)
        return;

    uint32 const now = getMSTime();
    AreaTriggerPresence& presence = _areaTriggerPresence[bot->GetGUID()];
    if (presence.MapId != bot->GetMapId())
    {
        // A new map: what the bot stood in on the old one is gone, and the first scan reports what it lands in.
        presence.MapId = bot->GetMapId();
        presence.Inside.clear();
        presence.NextScanMs = now;
    }
    if (int32(now - presence.NextScanMs) < 0)
        return;
    // Counted from when this scan was due, so that the wait for the maps' next update does not add up.
    presence.NextScanMs += AREA_TRIGGER_SCAN_MS;
    if (int32(now - presence.NextScanMs) >= 0)
        presence.NextScanMs = now + AREA_TRIGGER_SCAN_MS;

    BotPerf::Scope const perfScope(BotPerf::Id::AreaTriggerScan);

    float const x = bot->GetPositionX();
    float const y = bot->GetPositionY();
    std::vector<uint32> inside;
    auto scanMap = [&](uint32 mapId)
    {
        auto itr = _areaTriggerIndex.find(mapId);
        if (itr == _areaTriggerIndex.end())
            return;
        for (IndexedAreaTrigger const& indexed : itr->second)
        {
            if (x < indexed.MinX || x > indexed.MaxX || y < indexed.MinY || y > indexed.MaxY)
                continue;
            if (bot->IsInAreaTrigger(indexed.Entry))
                inside.push_back(indexed.Entry->ID);
        }
    };
    scanMap(bot->GetMapId());
    for (auto const& [visibleMapId, _] : bot->GetPhaseShift().GetVisibleMapIds())
        if (visibleMapId != bot->GetMapId())
            scanMap(visibleMapId);
    std::sort(inside.begin(), inside.end());
    inside.erase(std::unique(inside.begin(), inside.end()), inside.end());

    uint32 const mapId = bot->GetMapId();

    // The packet the client sends (CMSG_AREA_TRIGGER), through the core's own handler: it re-tests containment and
    // runs the quest credit, scripts, rested state and teleports as for a player. The framework's only sender.
    auto sendAreaTrigger = [&](uint32 id, bool enteredTrigger)
    {
        WorldPackets::AreaTrigger::AreaTrigger packet((WorldPacket(CMSG_AREA_TRIGGER)));
        packet.AreaTriggerID = int32(id);
        packet.Entered = enteredTrigger;
        session->HandleAreaTriggerOpcode(packet);
    };
    // The port a teleport trigger's enter started; the pending entry is confirmed by the bot being found outside it.
    auto notePort = [&](uint32 id)
    {
        if (bot->IsBeingTeleported() || bot->GetMapId() != mapId)
        {
            presence.LastTeleportTrigger = id;
            presence.LastTeleportMs = now;
        }
        presence.PortPendingTrigger = id;
        presence.PortRetryMs = now + AREA_TRIGGER_PORT_RETRY_MS;
    };

    // A teleport trigger's enter whose port did not happen: the handler refused it (a transfer abort, a condition), or
    // the bot was moved back into the trigger before a scan saw it outside. A client in that spot has sent its packet
    // and the server dropped it; the stand-in re-sends the enter while the bot stays inside, every
    // AREA_TRIGGER_PORT_RETRY_MS and at most AREA_TRIGGER_PORT_RETRIES times (a trigger that always refuses the bot
    // is not re-sent per scan). Leaving the trigger confirms the port and ends the retries.
    if (presence.PortPendingTrigger)
    {
        uint32 const pending = presence.PortPendingTrigger;
        bool const stillInside = std::binary_search(inside.begin(), inside.end(), pending)
            && std::binary_search(presence.Inside.begin(), presence.Inside.end(), pending);
        if (!stillInside)
        {
            presence.PortPendingTrigger = 0;
            presence.PortRetries = 0;
        }
        else if (int32(now - presence.PortRetryMs) >= 0)
        {
            if (presence.PortRetries >= AREA_TRIGGER_PORT_RETRIES)
            {
                BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "stays").UInt("trigger", pending).UInt("map", mapId)
                    .UInt("retries", presence.PortRetries).Emit();
                presence.PortPendingTrigger = 0;
                presence.PortRetries = 0;
            }
            else
            {
                ++presence.PortRetries;
                BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "resend").UInt("trigger", pending).UInt("map", mapId)
                    .UInt("retry", presence.PortRetries).UInt("retries_max", AREA_TRIGGER_PORT_RETRIES).Real("x", x).Real("y", y)
                    .Real("z", bot->GetPositionZ()).Emit();
                sendAreaTrigger(pending, true);
                notePort(pending);
                if (!bot->IsInWorld() || bot->GetTeleportState() != TeleportState::NotTeleporting || bot->GetMapId() != mapId)
                    return;
            }
        }
    }

    if (inside == presence.Inside)
        return;

    std::vector<uint32> left;
    std::set_difference(presence.Inside.begin(), presence.Inside.end(), inside.begin(), inside.end(), std::back_inserter(left));
    std::vector<uint32> entered;
    std::set_difference(inside.begin(), inside.end(), presence.Inside.begin(), presence.Inside.end(), std::back_inserter(entered));
    presence.Inside = inside;

    for (uint32 id : left)
    {
        BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "leave").UInt("trigger", id).UInt("map", mapId).Emit();
        sendAreaTrigger(id, false);
    }

    for (auto itr = entered.begin(); itr != entered.end(); ++itr)
    {
        uint32 const id = *itr;
        // The handler may teleport the bot (areatrigger_teleport, a script): the rest of this scan's entries
        // belong to a position the bot no longer holds - they were never reported, so they leave the set and
        // the next scan after the transfer re-reads them.
        if (!bot->IsInWorld() || bot->GetTeleportState() != TeleportState::NotTeleporting || bot->GetMapId() != mapId)
        {
            for (auto unsent = itr; unsent != entered.end(); ++unsent)
                presence.Inside.erase(std::remove(presence.Inside.begin(), presence.Inside.end(), *unsent), presence.Inside.end());
            break;
        }
        AreaTriggerTeleport const* const teleport = sObjectMgr->GetAreaTrigger(id);
        bool const teleportTrigger = teleport != nullptr;
        // A bot of a live dungeon run leaves the run only through the run's own
        // departure (`BotLfgMgr::QueueLeaveDungeonRun`); the instance's exit trigger would put it
        // on its LFG return point mid-run and split the party. The enter is not sent and the
        // trigger stays in `Inside`, so the refusal is said once per entry.
        if (teleportTrigger && teleport->Loc.GetMapId() != mapId && BotInstanceController::HoldsRunOnMap(bot))
        {
            BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "refused_run").UInt("trigger", id).UInt("map", mapId)
                .UInt("to_map", teleport->Loc.GetMapId()).Real("to_x", teleport->Loc.GetPositionX()).Real("to_y", teleport->Loc.GetPositionY())
                .Real("to_z", teleport->Loc.GetPositionZ()).Real("x", x).Real("y", y).Real("z", bot->GetPositionZ()).Emit();
            continue;
        }
        BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "enter").UInt("trigger", id).UInt("map", mapId)
            .Bool("teleport_trigger", teleportTrigger).Emit();
        if (teleportTrigger && presence.LastTeleportTrigger == id && getMSTimeDiff(presence.LastTeleportMs, now) < AREA_TRIGGER_TELEPORT_LOOP_MS)
            BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "reenter").UInt("trigger", id).UInt("map", mapId).Emit();
        sendAreaTrigger(id, true);
        if (teleportTrigger)
        {
            presence.PortRetries = 0;
            notePort(id);
        }
    }
}

void BotMgr::AcceptResurrectRequest(Player* bot, WorldSession* session)
{
    // The answers are written on the world thread alone (here and in `StopBot`), so it reads them without the lock.
    if (_resurrectAnswered.empty() && (bot->IsAlive() || !bot->IsResurrectRequested()))
        return;

    // The stand-up of a request answered on an earlier tick: `ResurrectUsingRequestData`
    // starts the port (or the near teleport) first and revives when it completes, so
    // "the answer landed" is this transition - and it is the line that says *where*.
    if (bot->IsAlive())
    {
        // The stand-up is the `Combat.death.revived` row (how=resurrected_by_player, the position on the row); the
        // resurrecter is on the `Combat.death.resurrection_answer` row written at the answer.
        {
            std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
            _resurrectAnswered.erase(bot->GetGUID());
        }
        return;
    }

    // Nothing to answer: no request at all, or a guid left over from an answer
    // that never landed (the request went away - a decline, or the player died
    // again - and a stale entry must never mask a *new* request).
    if (!bot->IsResurrectRequested())
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        _resurrectAnswered.erase(bot->GetGUID());
        return;
    }

    // An accepted request whose teleport is still waiting for its acknowledgement: `ResurrectUsingRequestData`
    // scheduled DELAYED_RESURRECT_PLAYER, which reads the request data when the teleport lands. A self-bot's
    // client acknowledges a few ticks later, so the request is still pending here; answering it again would
    // spend a second charge or, with the charge just spent, clear the data that delayed resurrection reads.
    if (bot->IsBeingTeleported())
        return;

    ObjectGuid const casterGuid = bot->GetResurrectRequestCasterGUID();
    if (casterGuid.IsEmpty())
        return;

    Player* const caster = ObjectAccessor::GetPlayer(*bot, casterGuid);
    std::string const casterName = caster ? caster->GetName() : casterGuid.ToString();

    // The game's own one-battle-res-per-encounter allowance is the encounter's
    // combat-resurrection charge, spent by the handler below while the encounter
    // is in progress. A request that charge cannot pay for is *declined* (the
    // state a client reaches when its request timer expires) rather than held:
    // the corpse rules must not wait behind a request that cannot be answered.
    //
    // Keep this test identical to the handler's own refusal
    // (`WorldSession::HandleResurrectResponse`: an encounter in progress, or a
    // keystone run's pool and a combat resurrection, with no charge left) and do NOT narrow it - not to
    // `caster->IsInCombat()`, not to "the caster is in the encounter". The
    // handler bare-returns on that path *without* clearing the request, so a
    // request it refuses would sit pending for ever with nothing able to answer
    // it; the `ClearResurrectRequestData()` below is what closes that hole and
    // is therefore load-bearing, not defensive. And it now has a second
    // consequence: `BotAI::HandleCorpseRecovery` holds any corpse whose bot has
    // a pending request, so a request that can never be answered strands that
    // bot in the instance for good. Change either half only together.
    if (caster)
        if (InstanceScript* instance = caster->GetInstanceScript())
            if ((instance->IsEncounterInProgress()
                    || (instance->IsKeystoneCombatResurrection() && bot->IsResurrectRequestCombatResurrection()))
                && !instance->GetCombatResurrectionCharges())
            {
                BotEvent("Combat", "death", "resurrection_answer").Bot(bot).Str("what", "declined").Str("resurrecter", casterName)
                    .Str("resurrecter_guid", casterGuid.ToString()).Str("reason", "combat_resurrection_charge_spent").Emit();
                bot->ClearResurrectRequestData();
                sBotRotationMgr->NoteBattleResOutcome(casterGuid, bot, false);
                return;
            }

    if (sBotRotationMgr->HoldsResurrection(bot))
        return;

    // Whether this was a battle res is the *resurrecter's* state: a dead player
    // leaves combat on death, so the bot's own flag cannot tell the two apart.
    bool const battleRes = caster && caster->IsInCombat();
    BotEvent("Combat", "death", "resurrection_answer").Bot(bot).Str("what", "accepted").Str("resurrecter", casterName)
        .Str("resurrecter_guid", casterGuid.ToString()).Bool("battle_res", battleRes).Emit();
    if (battleRes)
        sBotRotationMgr->NoteBattleResOutcome(casterGuid, bot, true);

    // The core's own answer path, on the bot's own session: it re-checks the
    // guards (the player must be dead, the request must be by *this* resurrecter),
    // spends the encounter's charge, and ends in `Player::ResurrectUsingRequestData`.
    WorldPackets::Misc::ResurrectResponse response((WorldPacket(CMSG_RESURRECT_RESPONSE)));
    response.Resurrecter = casterGuid;
    response.Response = 0;                             // Accept = 0, Decline = 1, Timeout = 2
    session->HandleResurrectResponse(response);

    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    _resurrectAnswered.insert(bot->GetGUID());
}

void BotMgr::LandFromFall(Player* bot)
{
    if (!bot || !bot->IsInWorld() || bot->GetTeleportState() != TeleportState::NotTeleporting)
        return;

    // A finished fall spline keeps its Falling flag (`MoveSpline::_Finalize` sets Done only), and
    // `Unit::IsFalling` reads it: such a bot is still falling to the dungeon finder until this lands it.
    bool const finishedFall = bot->movespline->Finalized() && bot->movespline->isFalling();
    if (!finishedFall && !bot->HasUnitMovementFlag(MovementFlags(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR)))
        return;

    // A fall or a jump still under way lands by itself: its spline ends at the floor.
    bool const liveSpline = !bot->movespline->Finalized();
    if (bot->HasUnitState(UNIT_STATE_JUMPING) || (liveSpline && bot->movespline->isFalling())
        || bot->IsInFlight() || bot->GetVehicle())
        return;

    float const x = bot->GetPositionX(), y = bot->GetPositionY(), z = bot->GetPositionZ();
    float floor = bot->GetMapHeight(x, y, z, true, MAX_FALL_DISTANCE);
    // A navmesh surface over the collision floor (NavLandingZ) ends the fall there.
    {
        float const nav = NavLandingZ(bot, x, y, z, floor, floor > INVALID_HEIGHT, false);
        if (std::isfinite(nav))
            floor = nav;
    }
    bool const hasFloor = floor > INVALID_HEIGHT;
    float const height = hasFloor ? z - (floor + bot->GetHoverOffset()) : 0.0f;
    uint32 const flags = uint32(bot->GetUnitMovementFlags());
    // A fall over water ends on its surface (the steer fall lands there, as a player floats): a bot on the surface
    // reads liquid status WATER_WALK, which IsInWater() does not count, and the floor under it is the bed.
    LiquidData liquid;
    bool const onSurface = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), x, y, z, {}, &liquid) != LIQUID_MAP_NO_WATER
        && (!hasFloor || liquid.level > floor) && z - liquid.level <= BOT_LANDED_HEIGHT_YD;

    // Where a client's fall would end: on the floor, in water, on the deck of the transport it rides.
    // With no floor under it at all there is nothing to fall to, and the flag is not left to refuse
    // the bot's every teleport.
    char const* landedOn = nullptr;
    if (bot->GetTransport())
        landedOn = "transport";
    else if (bot->IsInWater() || onSurface)
        landedOn = "water";
    else if (!hasFloor)
        landedOn = "no_floor";
    else if (height <= BOT_LANDED_HEIGHT_YD)
        landedOn = "floor";
    else if (liveSpline)
        return;                     // its own walk or flight leg, above the floor: wait for it to end
    else
    {
        // Hanging in the air with nothing moving it: fall to the floor as the client would.
        float const toZ = floor + bot->GetHoverOffset();
        bot->GetMotionMaster()->LaunchMoveSpline([x, y, toZ](Movement::MoveSplineInit& init)
        {
            init.MoveTo(x, y, toZ, false);
            init.SetFall();
        }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
        bool const falling = !bot->movespline->Finalized() && bot->movespline->isFalling();
        BotEvent("Travel", "fall", "started").Bot(bot).By("framework").Real("z", z).Real("floor_z", floor)
            .Real("height", height).UInt("flags", flags).Bool("spline", falling).Emit();
        if (falling)
            return;
        landedOn = "no_fall_spline";    // the spline was refused: land where it stands rather than stay flagged
    }

    bot->SetFall(false);
    bot->SetFallInformation(0, z);
    bool const clearedSpline = bot->movespline->ClearFinishedFall();
    BotEvent("Travel", "fall", "landed").Bot(bot).By("framework").Str("on", landedOn).Real("z", z)
        .Real("floor_z", hasFloor ? floor : 0.0f).Real("height", height).UInt("flags", flags)
        .Str("spline", liveSpline ? "live" : (clearedSpline ? "finished_fall" : "none")).Emit();
}

void BotMgr::LandFromStoppedLeap(Player* bot)
{
    if (!bot || !bot->IsInWorld() || bot->GetTeleportState() != TeleportState::NotTeleporting)
        return;

    // The marks are written on the world thread alone (here and in `StopBot`), so it reads them without the lock.
    if (_leapMarks.empty() && !bot->HasUnitState(UNIT_STATE_JUMPING | UNIT_STATE_CHARGING))
        return;

    std::lock_guard<std::recursive_mutex> lock(_tablesMutex);
    auto it = _leapMarks.find(bot->GetGUID());

    if (bot->HasUnitState(UNIT_STATE_JUMPING | UNIT_STATE_CHARGING))
    {
        char const* cause = bot->HasUnitState(UNIT_STATE_JUMPING) ? "stopped_jump" : "stopped_charge";
        if (it == _leapMarks.end())
            _leapMarks[bot->GetGUID()] = { cause, false, 0, 0 };
        else if (!it->second.falling)
            it->second.cause = cause;
        return;
    }
    if (it == _leapMarks.end())
        return;

    if (!bot->movespline->Finalized())
        return;                         // the leap's own spline, or the fall launched below, is still moving it

    LeapMark& mark = it->second;
    if (bot->IsInFlight() || bot->GetVehicle() || bot->GetTransport() || bot->IsFlying())
    {
        _leapMarks.erase(it);
        return;
    }

    float const x = bot->GetPositionX(), y = bot->GetPositionY(), z = bot->GetPositionZ();
    Map* map = bot->GetMap();
    float floor = map->GetHeight(bot->GetPhaseShift(), x, y, z + 2.0f, true, MAX_FALL_DISTANCE);
    bool const hasFloor = floor > INVALID_HEIGHT;
    LiquidData liquid;
    bool const wet = map->GetLiquidStatus(bot->GetPhaseShift(), x, y, z, {}, &liquid) != LIQUID_MAP_NO_WATER;
    if (wet && (!hasFloor || liquid.level > floor))
        floor = liquid.level;
    // A navmesh surface over the collision floor (NavLandingZ) is the floor; a charge that ended under it (into the pool
    // after a creature standing in it) is lifted onto it.
    float const nav = wet ? std::numeric_limits<float>::quiet_NaN() : NavLandingZ(bot, x, y, z, floor, hasFloor, true);
    if (std::isfinite(nav))
        floor = nav;
    float const toZ = floor + bot->GetHoverOffset();
    float const height = (hasFloor || wet || std::isfinite(nav)) ? z - toZ : 0.0f;
    if (std::isfinite(nav) && height < -0.5f)
    {
        Movement::MoveSplineInit rise(bot);
        rise.MoveTo(x, y, toZ, false);
        bool const launched = rise.Launch() > 0;
        BotEvent("Travel", "fall", "landed").Bot(bot).By("framework").Str("cause", mark.cause).Str("on", launched ? "nav_surface_rise" : "nav_surface_refused")
            .Real("z", z).Real("floor_z", floor).Real("height", height).Emit();
        _leapMarks.erase(it);
        return;
    }

    if (!(hasFloor || wet) || height <= BOT_LANDED_HEIGHT_YD || bot->IsInWater())
    {
        if (mark.falling)
            BotEvent("Travel", "fall", "landed").Bot(bot).By("framework").Str("cause", mark.cause)
                .Real("z", z).Real("floor_z", floor).Real("height", height)
                .UInt("elapsed_ms", getMSTime() - mark.startMs).UInt("launches", mark.launches).Emit();
        _leapMarks.erase(it);
        return;
    }

    // Hanging in the air after the leap/charge was cut short: the same fall spline LandFromFall launches,
    // started directly: a generator added through LaunchMoveSpline initializes on the next MotionMaster
    // update, and a stunned or rooted unit's spline would not be there to read back. A root only strips
    // the moving flags in MoveSplineInit::Launch; the spline still runs.
    Movement::MoveSplineInit init(bot);
    init.MoveTo(x, y, toZ, false);
    init.SetFall();
    ++mark.launches;
    bool const launched = init.Launch() > 0 && !bot->movespline->Finalized() && bot->movespline->isFalling();
    if (!mark.falling)
    {
        mark.falling = true;
        mark.startMs = getMSTime();
        BotEvent("Travel", "fall", "started").Bot(bot).By("framework").Str("cause", mark.cause)
            .Real("z", z).Real("x", x).Real("y", y).Real("floor_z", floor).Real("height", height)
            .Bool("spline", launched).Bool("stunned", bot->HasUnitState(UNIT_STATE_STUNNED))
            .Bool("dead", !bot->IsAlive()).Emit();
    }
    if (!launched)
    {
        // Refused: land where it stands rather than hold the mark forever.
        BotEvent("Travel", "fall", "landed").Bot(bot).By("framework").Str("cause", mark.cause).Str("on", "no_fall_spline")
            .Real("z", z).Real("floor_z", floor).Real("height", height).Emit();
        _leapMarks.erase(it);
    }
}

void BotMgr::ContinueTaxiAtMapBoundary(Player* bot)
{
    // Nothing to continue unless the bot is in the world, mid-flight, and not
    // already being teleported (the boundary step of the *previous* tick starts a
    // far teleport, and firing again while that is pending would step the flight
    // on twice).
    if (!bot || !bot->IsInWorld() || !bot->IsInFlight()
        || bot->GetTeleportState() != TeleportState::NotTeleporting)
        return;

    // The flight's destination node; the core clears it as the flight lands.
    uint32 const taxiDest = bot->m_taxi.GetTaxiDestination();
    if (!taxiDest)
        return;

    // The boundary is reached when the leg's spline is over and the generator
    // still has nodes beyond this map's end. (A flight that stays on one map has
    // `GetPathAtMapEnd() == path.size()`, so this is a no-op for it.)
    if (!bot->movespline || !bot->movespline->Finalized())
        return;

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != FLIGHT_MOTION_TYPE)
        return;

    FlightPathMovementGenerator* flight = dynamic_cast<FlightPathMovementGenerator*>(
        bot->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
    if (!flight)
        return;

    std::vector<TaxiPathNodeEntry const*> const& path = flight->GetPath();
    uint32 const mapEnd = flight->GetPathAtMapEnd();
    if (mapEnd >= path.size() || flight->GetCurrentNode() + 1 < mapEnd)
        return;                     // this map's leg still has nodes to fly

    // Exactly the decision `HandleMoveSplineDoneOpcode` makes before it teleports.
    TaxiNodesEntry const* dest = sTaxiNodesStore.LookupEntry(taxiDest);
    if (!dest)
        return;

    bool shouldTeleport = dest->ContinentID != bot->GetMapId();
    if (!shouldTeleport)
        shouldTeleport = (path[flight->GetCurrentNode()]->Flags & TAXI_PATH_NODE_FLAG_TELEPORT) != 0;
    if (!shouldTeleport)
        return;

    // And exactly what it does: read the boundary node, step over it and teleport
    // onto the next map. The far teleport this starts is completed by
    // AcknowledgeTeleport (the core leaves the player out of the world in
    // `WaitingForSuspendTokenResponse`), and the worldport handler re-initializes
    // the flight generator on the new map - its own "flight fast teleport case" -
    // so the flight carries on from the node after the boundary.
    flight->SetCurrentNodeAfterTeleport();
    TaxiPathNodeEntry const* node = path[flight->GetCurrentNode()];
    flight->SkipCurrentNode();

    // The hand-off over the map boundary (the spline-done a client would send).
    BotEvent("Travel", "flight", "leg").Bot(bot).Str("how", "taxi").Str("result", "continued")
        .UInt("to_map", dest->ContinentID).UInt("node", node->NodeIndex).UInt("path", node->PathID).Emit();
    bot->TeleportTo(dest->ContinentID, node->Loc.X, node->Loc.Y, node->Loc.Z, bot->GetOrientation());
}
