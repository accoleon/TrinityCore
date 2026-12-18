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

#include "BotDungeonMgrInternal.h"

namespace
{
    // --- the wipe cascade ----------------------------------
    //
    // The reference's own tuning, ported as defaults (its wipe pair is hardcoded):
    // `dead on this map >= max(3, members / 2)` above five members and `>= 3` at
    // or below (Voidspark, State_Idle.cpp: "3 dead in a 5-man = 60% gone (wipe),
    // but 3 dead in a 25-man raid = 12%"), a 10 yd arrival radius, and its
    // `kGroupRezWaitMs` of 90 s as the bound on waiting for a party to re-form -
    // which is raised to 600 s (a Stockade wipe takes 135 s to
    // re-form) and amended with the windowed death rate below.
    constexpr int32 BOT_DUNGEON_WIPE_DEATHS = 3;
    constexpr float BOT_DUNGEON_WIPE_REGROUP_RADIUS = 10.0f;
    constexpr int32 BOT_DUNGEON_WIPE_RECOVERY_SECONDS = 600;
    constexpr int32 BOT_DUNGEON_WIPE_MAX_RECOVERIES = 2;

    /// R7 (the reference's `kStrandStuckMs`): how long a member
    /// of a wipe may stand without a path back to the entrance before it is
    /// relocated there rather than left in the camp for the rest of the recovery.
    constexpr uint32 BOT_DUNGEON_WIPE_STRAND_STUCK_MS = 8000;
    /// ... and the reference's `kStrandHardStuckMs`: the bound for a member that
    /// *has* a path but is making no progress along it (a wall, a movement layer
    /// holding it, a mob that keeps re-rooting it).
    constexpr uint32 BOT_DUNGEON_WIPE_STRAND_HARD_STUCK_MS = 18000;
    /// How often the pathfinder is asked about one member's walk to the entrance.
    /// The verdict changes slowly and a path is not free, so once a second is
    /// plenty - the R7 clocks are measured in seconds too.
    constexpr uint32 BOT_DUNGEON_WIPE_STRAND_PROBE_MS = 1000;
}


bool BotDungeonMgr::EncounterInProgress(Player* bot) const
{
    Map* const map = bot->GetMap();
    InstanceMap* const instance = map ? map->ToInstanceMap() : nullptr;
    if (!instance)
        return false;

    InstanceScript* const script = instance->GetInstanceScript();
    return script && script->IsEncounterInProgress();
}

bool BotDungeonMgr::WipeReformed(Player* bot, Run const& run) const
{
    float const radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.WipeRegroupRadius", BOT_DUNGEON_WIPE_REGROUP_RADIUS));

    Group* const group = bot->GetGroup();
    if (!group)
        return true;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;

        // At the entrance = within the radius and on its floor (the entrance is where a member stood).
        if (!BotTravelMgr::InReach(member, run.EntranceX, run.EntranceY, run.EntranceZ, radius))
            return false;
    }

    return true;
}

bool BotDungeonMgr::UpdateWipe(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    // The ending phase owns the run's last ticks, and R8's stand-down reuses the
    // same departure: a wipe on the way out is not something to recover from.
    if (run.Ending)
        return false;

    int32 const wipeDeaths = sConfigMgr->GetIntDefault("Bot.Dungeon.WipeDeaths", BOT_DUNGEON_WIPE_DEATHS);

    // 0 = the policy is off and today's behaviour stands: the party fights on
    // whatever the count is (the A/B's control arm). A `.reload config` that turns
    // it off under a live wipe opens the latch rather than leaving the party
    // disengaged for ever.
    if (wipeDeaths <= 0)
    {
        run.Wipe = false;
        run.WipeShape = -1;
        run.WipeStrand.clear();
        run.DeathTimes.clear();
        return false;
    }

    // Decision w1's second half: the deaths inside a rolling window, kept on
    // `run.DeathTimes` by the death transition. Pruned here as well as there, so
    // a window narrowed by a `.reload config` takes effect on the next tick. 0
    // measures no window at all: `windowDeaths` stays 0 and the trigger is the
    // live count alone (the pre-w1 behaviour).
    int32 const wipeWindowSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.WipeWindowSeconds", BOT_DUNGEON_WIPE_WINDOW_SECONDS);
    uint32 windowDeaths = 0;
    if (wipeWindowSeconds > 0)
    {
        uint32 const windowMs = uint32(wipeWindowSeconds) * 1000u;
        while (!run.DeathTimes.empty() && getMSTimeDiff(run.DeathTimes.front(), now ? now : 1) > windowMs)
            run.DeathTimes.pop_front();
        windowDeaths = uint32(run.DeathTimes.size());
    }

    uint32 const members = run.MembersOnMap;

    // The reference's own test and its own scaling: the *live* count of members
    // dead on the run's map, against `max(3, members / 2)` above five members and
    // the key's value at or below. A party of fewer than three cannot wipe in any
    // useful sense - there is nobody left to re-form with.
    uint32 const threshold = members > 5
        ? std::max<uint32>(uint32(wipeDeaths), members / 2)
        : uint32(wipeDeaths);

    if (!run.Wipe)
    {
        if (members < 3 || (run.DeadOnMap < threshold && windowDeaths < threshold))
            return false;

        bool const encounter = EncounterInProgress(bot);

        run.Wipe = true;
        run.WipeSinceMs = now ? now : 1;
        run.WipeShape = -1;
        run.WipeLogMs = 0;
        run.WipeStrand.clear();
        ++run.WipeRecoveries;

        RunRow("wipe", "wipe", bot, run.Group, run.InstanceId).Str("result", "detected").UInt("dead", run.DeadOnMap)
            .UInt("members", members).UInt("window_deaths", windowDeaths).Int("window_s", wipeWindowSeconds)
            .Bool("encounter", encounter).UInt("wipe_n", run.WipeRecoveries).Emit();
    }

    // The guide's give-up clocks are wall-clock and know nothing about a retreat:
    // left running, the walk back to the entrance would time a boss step out
    // (`Bot.Dungeon.GuideWalkTimeoutSeconds`) and the run would skip it. The
    // arrival hold is reset for the same reason - the entrance is not the step's
    // point, and holding there must not finish the step.
    run.GuideStepMs = now;
    run.GuideProgressMs = now;
    run.GuideBestDistance = 0.0f;
    run.GuideInPlaceMs = 0;

    // The latch opens when the wipe is over. A bot's corpse recovery stands it up
    // in four seconds, so a zero count alone is not enough in either shape. After a
    // *regroup* the party would pull again from inside the camp it is walking out
    // of, so the survivors have to have re-formed at the entrance first. A
    // *disengage* is over only when the encounter has ended (the boss reset or
    // died) and every living member stands at the entrance: closing it while the
    // fight runs hands the revived members back to the follow, which walks them
    // to the sealed arena door. Once the encounter has reset, a member away from
    // the entrance goes through `WipeRegroup`, which walks it back, and R8's
    // bound still ends a wipe that never resolves.
    bool const wipeOver = run.WipeShape == 1 ? WipeReformed(bot, run)
        : run.WipeShape == 0 ? (!EncounterInProgress(bot) && WipeReformed(bot, run))
        : true;

    if (run.DeadOnMap == 0 && wipeOver)
    {
        float const radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.WipeRegroupRadius", BOT_DUNGEON_WIPE_REGROUP_RADIUS));

        RunRow("wipe", "recover", bot, run.Group, run.InstanceId).Str("result", "regrouped")
            .Real("seconds", run.WipeSinceMs ? getMSTimeDiff(run.WipeSinceMs, now) / 1000.0 : 0.0).Real("radius", radius)
            .UInt("wipe_n", run.WipeRecoveries).Emit();

        run.Wipe = false;
        run.WipeShape = -1;
        run.WipeLogMs = 0;
        run.WipeStrand.clear();
        // The regroup is a new between-fights moment: the healers' hold runs again (a hold spent before the pull
        // that wiped does not carry over), on the next pick or, with the wiped pack still committed, on its re-open.
        run.HealerHoldSinceMs = 0;
        run.HealerHoldSpentPull = std::numeric_limits<uint32>::max();
        run.HealerHoldReopen = !run.Pack.empty();
        // The deaths that opened this latch are consumed by it. Left on the book,
        // the window that triggered the wipe still holds them the tick the latch
        // closes - and since the close fires the moment nobody is down, the same
        // batch would re-open the latch every tick, racking `WipeRecoveries` up to
        // R8's bound within seconds (the shipped revive-on config disperses the
        // corpses far faster than the window drains). A closed wipe is over: the
        // next one needs fresh deaths inside the window.
        run.DeathTimes.clear();
        return false;
    }

    // R8, the bound: a wipe may not hold the run for ever. Past
    // `Bot.Dungeon.WipeRecoverySeconds` in the wipe, or after
    // `Bot.Dungeon.WipeMaxRecoveries` wipes, the run *ends* - the reference's own
    // intent ("the run ends instead of dying forever"), in the one form an instance
    // allows, because its death-spiral escape is excluded from instances by its own
    // design. The departure is the ending phase's own path.
    uint32 const recoverySeconds = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.WipeRecoverySeconds", BOT_DUNGEON_WIPE_RECOVERY_SECONDS)));
    int32 const maxRecoveries = sConfigMgr->GetIntDefault("Bot.Dungeon.WipeMaxRecoveries", BOT_DUNGEON_WIPE_MAX_RECOVERIES);

    bool const outOfTime = recoverySeconds && run.WipeSinceMs
        && getMSTimeDiff(run.WipeSinceMs, now) >= recoverySeconds * 1000u;
    bool const outOfWipes = maxRecoveries > 0 && run.WipeRecoveries > uint32(maxRecoveries);

    if (outOfTime || outOfWipes)
    {
        Group* const group = bot->GetGroup();
        if (!group)
            return false;

        ObjectGuid const groupGuid = run.Group;
        uint32 const mapId = run.MapId;

        std::vector<ObjectGuid> present;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (member && member->IsInWorld() && member->GetMapId() == mapId)
                present.push_back(member->GetGUID());
        }

        if (present.empty())
            return false;

        std::string const how = outOfWipes
            ? Trinity::StringFormat("{} wipe(s) of the run, over Bot.Dungeon.WipeMaxRecoveries = {}",
                run.WipeRecoveries, uint32(std::max(0, maxRecoveries)))
            : Trinity::StringFormat("{:.0f} s in the wipe, past Bot.Dungeon.WipeRecoverySeconds = {}",
                getMSTimeDiff(run.WipeSinceMs, now) / 1000.0f, recoverySeconds);

        std::string const why = Trinity::StringFormat(
            "the run stood down on its wipe policy: {} of {} member(s) are dead on map {} and {} - the run ends instead of regrouping again",
            run.DeadOnMap, run.MembersOnMap, run.MapId, how);

        // Every member's tick reaches this until the queued leave drains; the stand-down is written once.
        if (!run.EndWritten)
        {
            run.EndedBy = "wipe_policy";
            RunRow("wipe", "recover", bot, run.Group, run.InstanceId).Str("result", "stood_down").Str("why", why)
                .UInt("members", present.size()).UInt("wipe_n", run.WipeRecoveries).Bool("out_of_wipes", outOfWipes).Emit();
            WriteRunEnd(run, why, bot);
        }

        // `run` must not be touched after this: a member's next tick may close it.
        sBotLfgMgr->QueueLeaveDungeonRun(groupGuid, present, why);
        return true;
    }

    // A downed member's tick owns the policy above and nothing below it (a wiped
    // party's last member). The latch and the recovery bound are exactly what must keep
    // running when the whole party is down - a wiped party has no living tick
    // left - but the two *shapes* need what only a living member has: the assist
    // to stop feeding the fight, and the movement to walk back to the entrance.
    // `movementOverridden` is true on this path, so the retreat must not be
    // issued either.
    if (!bot->IsAlive())
        return false;

    // The reference's two shapes of a wipe, split on the encounter state. While an
    // encounter is in progress the answer is *disengage* - a bot that keeps swinging
    // at a boss which has already killed three of five is only feeding it; with no
    // encounter in progress it is *re-form at the entrance*, so the corpses come
    // back to a party rather than trickling into the camp one at a time.
    if (EncounterInProgress(bot))
    {
        if (run.WipeShape != 0 || !run.WipeLogMs || getMSTimeDiff(run.WipeLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS)
        {
            // A row on the shape's change only (the relog clock still paces the shape itself).
            if (run.WipeShape != 0)
                RunRow("wipe", "wipe", bot, run.Group, run.InstanceId).Str("result", "disengage").UInt("dead", run.DeadOnMap)
                    .UInt("members", members).Real("seconds", run.WipeSinceMs ? getMSTimeDiff(run.WipeSinceMs, now) / 1000.0 : 0.0)
                    .UInt("wipe_n", run.WipeRecoveries).Emit();
            run.WipeShape = 0;
            run.WipeLogMs = now;
        }

        return false;
    }

    return WipeRegroup(bot, run, now, movementOverridden);
}

void BotDungeonMgr::UpdateWipeDowned(Player* bot, Run& run, uint32 now)
{
    // The wipe's own book first: the latch (in and out) and R8's bound, which is
    // the whole reason this tick exists - a run whose last member just died must
    // still be able to reach its summary. `UpdateWipe` stops before the shapes for
    // a downed caller, so nothing here moves the corpse.
    if (UpdateWipe(bot, run, now, /*movementOverridden=*/true))
        return;

    // The ending phase is the other book that a living member's tick would otherwise own. `UpdateEnding` holds while the run's last pack is still being
    // credited, so this is a no-op for a party that died mid-ending with the pack
    // still standing - but once that pack is paid (or the run ended without one)
    // every member must still be taken out, however they are.
    if (run.Ending)
    {
        FinishLinkedGuideSteps(bot, run, now);
        UpdateEnding(bot, run, now);
    }
}

void BotDungeonMgr::FinishLinkedGuideSteps(Player* bot, Run& run, uint32 now)
{
    // The final boss's death enters the ending phase in the same tick, before the guide loop runs again,
    // so the order linked to that boss would never get its `done` row. The run's tank says it here.
    if (!run.Guided || !run.Guide || run.Tank != bot->GetGUID())
        return;

    for (uint32 guard = 0; guard < 8; ++guard)
    {
        BotGuideStep const* step = CurrentGuideStep(run);
        DungeonEncounterEntry const* encounter = nullptr;
        if (!step || !GuideStepDone(bot, run, *step, now, encounter) || !encounter)
            return;

        auto doneRow = DungeonGuideRow("done", bot, run.Guide->Key, *step, run.Group, run.InstanceId);
        doneRow.UInt("ms", run.GuideStepMs ? getMSTimeDiff(run.GuideStepMs, now) : 0);
        doneRow.UInt("encounter", encounter->ID).Str("encounter_name", encounter->Name[LOCALE_enUS]).Str("by", "encounter");
        doneRow.Emit();
        AdvanceGuide(bot, run);
    }
}

bool BotDungeonMgr::WipeRegroup(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    // The point to re-form at is the run's own entrance. Without one (a map that
    // changed under the run, or a party the run has not seen on its own map yet)
    // there is nowhere to retreat to, and the wipe is only the pull hold and the
    // count.
    if (!run.EntranceMap || run.EntranceMap != run.MapId)
        return false;

    // A member still trading blows with the pack is not walked out from under its
    // fight: the disengage stopped the assist, but a mob can pull a bot back in,
    // and this member is the one thing the retreat must not break. It is not
    // stranded either - R7's clocks only run for a member that is trying to walk.
    if (Unit* const victim = bot->GetVictim())
        if (std::find(run.Pack.begin(), run.Pack.end(), victim->GetGUID()) != run.Pack.end())
            return false;

    float const radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.WipeRegroupRadius", BOT_DUNGEON_WIPE_REGROUP_RADIUS));

    float const dx = bot->GetPositionX() - run.EntranceX;
    float const dy = bot->GetPositionY() - run.EntranceY;
    float const distance = std::sqrt(dx * dx + dy * dy);

    // Back = within the radius and on the entrance's floor (BotTravelMgr::InReach).
    if (BotTravelMgr::InReach(bot, run.EntranceX, run.EntranceY, run.EntranceZ, radius))
    {
        // Back at the entrance: this member's walk (and R7's clock on it) is done.
        run.WipeStrand.erase(bot->GetGUID());
        return false;
    }

    // The line, on the shape's transition and then periodically: it names the point
    // the party is re-forming at and how far there is to go.
    if (run.WipeShape != 1 || !run.WipeLogMs || getMSTimeDiff(run.WipeLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS)
    {
        // A row on the shape's change only.
        if (run.WipeShape != 1)
            RunRow("wipe", "wipe", bot, run.Group, run.InstanceId).Str("result", "regroup").UInt("dead", run.DeadOnMap)
                .UInt("members", run.MembersOnMap).Real("distance", distance).Real("radius", radius)
                .UInt("wipe_n", run.WipeRecoveries).Emit();
        run.WipeShape = 1;
        run.WipeLogMs = now;
    }

    // A member that cannot get to the entrance is relocated
    // there, on the reference's own two clocks - `kStrandStuckMs` for a path the
    // pathfinder refuses, `kStrandHardStuckMs` for a path it makes no progress
    // along. The wipe's own recovery bound stays the outer limit: past it the run
    // ends instead of chasing a straggler for ever.
    Run::StrandClock& strand = run.WipeStrand[bot->GetGUID()];
    if (!strand.ProgressMs)
        strand.ProgressMs = now ? now : 1;

    if (strand.BestYards <= 0.0f || distance < strand.BestYards - 0.5f)
    {
        strand.BestYards = distance;
        strand.ProgressMs = now ? now : 1;
    }

    if (!strand.ProbeMs || getMSTimeDiff(strand.ProbeMs, now) >= BOT_DUNGEON_WIPE_STRAND_PROBE_MS)
    {
        strand.ProbeMs = now ? now : 1;

        PathGenerator path(bot);
        bool reachable = path.CalculatePath(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
            run.EntranceX, run.EntranceY, run.EntranceZ);

        if (reachable)
        {
            PathType const type = path.GetPathType();
            reachable = !(type & (PATHFIND_NOPATH | PATHFIND_BLANK));
        }

        uint32 const stuckMs = getMSTimeDiff(strand.ProgressMs, now);

        if ((!reachable && stuckMs >= BOT_DUNGEON_WIPE_STRAND_STUCK_MS)
            || stuckMs >= BOT_DUNGEON_WIPE_STRAND_HARD_STUCK_MS)
        {
            // A corpse is the only thing a teleport cannot move; an alive member can
            // walk, so this is the reference's own `near_teleport_to` used on the one
            // member that cannot.
            // The entrance's own floor (where a member stood), not the terrain's top over it.
            float const z = run.EntranceZ;

            RunRow("wipe", "recover", bot, run.Group, run.InstanceId, "framework").Str("result", "relocated")
                .Real("stuck_s", stuckMs / 1000.0).Bool("reachable", reachable).Emit();

            bot->NearTeleportTo(run.EntranceX, run.EntranceY, z, bot->GetOrientation());
            run.WipeStrand.erase(bot->GetGUID());
            return true;
        }
    }

    if (movementOverridden)
        return true;

    // The same walk `WalkToGuideStep` uses: a point move, so no attack is opened
    // (this is a retreat, not a pull), and only when the bot is not already walking
    // one - a retreat re-issued every tick would restart its own path.
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
    {
        // The entrance's own floor (where a member stood), not the terrain's top over it.
        float const z = run.EntranceZ;
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_retreat"))
            BotSteer::MoveTo(bot, run.EntranceX, run.EntranceY, z, "dungeon_retreat");
    }

    return true;
}
