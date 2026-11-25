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

#ifndef TRINITY_BOTARCHAEOLOGYMGR_H
#define TRINITY_BOTARCHAEOLOGYMGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include <mutex>
#include <unordered_map>

class Player;

/// Roadmap item 363: the `BotGoal::Archaeology` controller. A bot with the Archaeology skill owns
/// the whole dig loop: it walks to the nearest of its own active dig sites (the ones
/// `character_research_site` seeds), casts Survey through the normal spell path, walks toward the
/// find (re-surveying until the find GameObject spawns), loots it (the fragment currency arrives
/// through the normal chest loot) and solves the branch's current project once the 45-fragment plan
/// (no keystones) is affordable - keystones are saved for that plan. Fragments are consumed inside
/// the goal; no shared economy.
class TC_GAME_API BotArchaeologyMgr
{
public:
    static BotArchaeologyMgr* instance();

    BotArchaeologyMgr(BotArchaeologyMgr const&) = delete;
    BotArchaeologyMgr& operator=(BotArchaeologyMgr const&) = delete;

    /// One goal tick for \a bot (throttled internally to once a second).
    void UpdateBot(Player* bot, uint32 diff);

    void StopBot(ObjectGuid guid);
    /// Item 1209: how many teardown-tagged members still hold \a guid (`_states`); \a kept receives the
    /// kept-tagged ones (none). Under `_stateMutex`.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// Item 443: the corpse recovery stood \a bot back up - one death at its current dig site.
    void OnBotResurrected(Player* bot);

    /// True while \a guid has a State entry (debug/evidence for the StopBot race guard).
    bool HasState(ObjectGuid guid);

private:
    BotArchaeologyMgr() = default;

    struct State
    {
        uint32 NextTickMs = 0;
        uint32 CastWaitUntilMs = 0;
        uint32 LogSiteId = 0;
        uint32 Surveys = 0;
        uint32 Finds = 0;
        uint32 Solves = 0;
        uint32 NoSiteLogMs = 0;
        uint32 GateLogMs = 0;     // throttle of the silent-gate line
        float LastX = 0.0f;       // stuck detector: position at the previous tick
        float LastY = 0.0f;
        uint32 StaticTicks = 0;   // consecutive ticks that ended without the bot moving
        // Item 441(a): cross-map trip to a site on another map (TravelMap 0 = none).
        uint32 TravelMap = 0;
        uint32 TravelSite = 0;
        float TravelX = 0.0f;
        float TravelY = 0.0f;
        uint32 TravelFailMs = 0;  // when the last trip failed; no new trip for TRAVEL_RETRY_MS
        // Item 443: a hostile site (a mob-dense graveyard that kills the bot) is left after
        // Bot.Archaeology.SiteLeaveDeaths deaths or Bot.Archaeology.SiteLeaveCombatMinutes in combat
        // there, and skipped for Bot.Archaeology.SiteBlacklistMinutes. Counted for LogSiteId.
        uint32 SiteDeaths = 0;
        uint32 SiteCombatMs = 0;
        // Item 443 run 3: dig-site walk progress. WalkBestDist is the closest 2D distance reached to the
        // site, WalkProgressMs when it last shrank by WALK_PROGRESS_YD; no progress for
        // Bot.Archaeology.SiteUnreachableSeconds blacklists the site (unreachable).
        float WalkBestDist = 0.0f;
        uint32 WalkProgressMs = 0;
        uint32 WalkLogMs = 0;
        std::unordered_map<uint32, uint32> SiteBlacklistUntilMs;  // site id -> getMSTime() it is free again
    };

    void UpdateBotImpl(Player* bot, uint32 diff, State& state);
    bool TrySolve(Player* bot);
    bool ChooseCrossMapSite(Player* bot, State& state);
    static bool IsSiteBlacklisted(State const& state, uint32 siteId, uint32 now);
    bool LeaveHostileSite(Player* bot, State& state, uint32 now);

    mutable std::mutex _stateMutex;
    // bot-state: teardown BotArchaeologyMgr::StopBot
    std::unordered_map<ObjectGuid, State> _states; // guarded by _stateMutex
};

#define sBotArchaeologyMgr BotArchaeologyMgr::instance()

#endif
