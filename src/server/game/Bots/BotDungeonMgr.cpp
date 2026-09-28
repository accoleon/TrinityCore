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

#include "BotDungeonMgr.h"
#include "AbstractFollower.h"
#include "BotLfgMgr.h"
#include "BotLootMgr.h"
#include "CellImpl.h"
#include "Config.h"
#include "Creature.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "GroupMgr.h"
#include "LFG.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>

namespace
{
    /// How far from the run's search point the puller looks for the next pack.
    constexpr float BOT_DUNGEON_PULL_RANGE = 60.0f;
    /// How close other living creatures have to stand to count as *one* pack
    /// with the candidate - the cluster the pull drags in (social aggro and the
    /// party's own AoE spread over about this much).
    constexpr float BOT_DUNGEON_PACK_RADIUS = 12.0f;
    /// The engagement gate's rule, applied to a dungeon pack: the candidate plus
    /// how many of its neighbours the party takes on at once. Above this the
    /// cluster is left alone and the next-nearest eligible one is picked, which
    /// is what stops the puller from opening on a whole room.
    /// How close the party has to be to the puller before it opens on the next
    /// pack: the pull waits for the party rather than leaving it behind (the
    /// same shape as the quest layer's `Bot.Assist.Leash`, but this one holds the
    /// puller *before* the fight instead of dropping a target after it).
    constexpr float BOT_DUNGEON_GATHER_RADIUS = 30.0f;
    /// How long the party loots a cleared pack before the puller moves on.
    constexpr uint32 BOT_DUNGEON_LOOT_SECONDS = 4;
    /// How many of the nearest candidates of a pack pick are probed with the
    /// core's own pathfinder before the pull commits. The nearest creature is not
    /// always one the party can walk to: in an instance the floor above the
    /// entrance is a dozen yards away and twenty-three up, and a pack on a ledge
    /// no path reaches is a pull the puller would walk into a wall for. The probe
    /// is one A* per candidate, so only the nearest few are tested.
    constexpr int32 BOT_DUNGEON_PACK_PROBES = 8;
    /// How long a pull may stay open without the puller closing on the pack
    /// before the pack is given up on (`Bot.Dungeon.PullTimeoutSeconds`). The
    /// path probe above is the decision; this is the watchdog for everything it
    /// cannot see (a mob that moved behind a wall, a navigation grid that changed
    /// under a running pull) - a pull nobody can close is abandoned and logged
    /// instead of held for ever.
    constexpr int32 BOT_DUNGEON_PULL_TIMEOUT_SECONDS = 25;
    /// How often a *held* run re-states why it is held (waiting for the party,
    /// no pack in range). The transition is logged at once; this is the
    /// re-statement, so a long pause is never silent.
    constexpr uint32 BOT_DUNGEON_HOLD_RELOG_MS = 15000;
    /// How often a strung-out party re-states its distances while it is strung
    /// out (the transition and the "gathered" line are logged at once).
    constexpr uint32 BOT_DUNGEON_COHESION_RELOG_MS = 20000;
    /// How often the runs are checked for a party that is gone (`Update`). A run
    /// ends when no member is still in it; the check is a map lookup per run, so
    /// it does not need to run more often than this.
    constexpr uint32 BOT_DUNGEON_PRUNE_INTERVAL_MS = 2000;

    /// Whether a player is a *real* player rather than another bot - the same
    /// predicate `BotAI.cpp` keeps (`BotAI::IsRealPlayer` is file-local there):
    /// bot sessions are flagged at login, so a session that is not flagged is a
    /// person's. The run's search point and its march anchor both have to know,
    /// because a human in the party stays the centre (the party never pulls away
    /// from her).
    bool IsRealPlayer(Player* player)
    {
        return player && player->GetSession() && !player->GetSession()->IsBotSession();
    }

    /// The creature is a shape the party can actually fight: alive, and not a
    /// critter, a totem or a non-combat pet (never a real fight's participant -
    /// the same exclusion `BotQuestMgr::CountNearbyHostiles` makes).
    bool IsFightableHostile(Player* bot, Creature* creature)
    {
        if (!creature || !creature->IsAlive() || !bot->IsValidAttackTarget(creature))
            return false;

        if (CreatureTemplate const* const info = creature->GetCreatureTemplate())
            if (info->type == CREATURE_TYPE_CRITTER || info->type == CREATURE_TYPE_TOTEM
                || info->type == CREATURE_TYPE_NON_COMBAT_PET)
                return false;

        return true;
    }
}

BotDungeonMgr* BotDungeonMgr::instance()
{
    static BotDungeonMgr instance;
    return &instance;
}

bool BotDungeonMgr::IsDrivingRun(Player* bot) const
{
    if (!bot || !bot->IsInWorld())
        return false;

    if (!sConfigMgr->GetBoolDefault("Bot.Dungeon.Goal.Enabled", true))
        return false;

    // The parent's own trigger (roadmap item 49): the bot's LFG state is
        return false;

    Map const* const map = bot->GetMap();
}

Player* BotDungeonMgr::ResolvePuller(Player* bot)
{
    if (!IsDrivingRun(bot))
        return nullptr;

    Group* const group = bot->GetGroup();
    if (!group)
        return nullptr;

    // The party's tank: the role the finder holds for this run, else - for a
    // party the finder knows no role for - the specialization's own
    // (`BotLfgMgr::IsPartyTank` is the one definition of "the party's tank",
    // which the threat discipline and the healer's target picker already read).
    // Resolved from the group every time and never cached across ticks, so it is
    // the same answer the first tick of a run as the hundredth.
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != bot->GetMapId() || !member->IsAlive())
            continue;

        if (sBotLfgMgr->IsPartyTank(member))
            return member;
    }

    return nullptr;
}

Player* BotDungeonMgr::GetMarchAnchor(Player* bot)
{
    if (!bot)
        return nullptr;

    Player* const puller = ResolvePuller(bot);
    return (puller && puller != bot) ? puller : nullptr;
}

bool BotDungeonMgr::IsMarchAnchor(Player* bot)
{
    return bot && ResolvePuller(bot) == bot;
}

BotDungeonMgr::Run& BotDungeonMgr::EnsureRun(Player* bot, Group* group)
{
    ObjectGuid const groupGuid = group->GetGUID();

    std::map<ObjectGuid, Run>::iterator it = _runs.find(groupGuid);
    if (it == _runs.end())
    {
        Run run;
        run.Group = groupGuid;
        run.StartedMs = getMSTime();
        it = _runs.emplace(groupGuid, std::move(run)).first;
    }

    _botRun[bot->GetGUID()] = groupGuid;
    return it->second;
}

void BotDungeonMgr::UpdateBot(Player* bot, uint32 /*diff*/, bool movementOverridden)
{
    if (!bot || !bot->IsInWorld())
        return;

    Group* const group = bot->GetGroup();

    if (!IsDrivingRun(bot) || !group)
    {
        // Not in a run any more (or the layer is off): give up the bot's place.
        // The run's summary line is written when the last member has left.
        LeaveRun(bot->GetGUID(), bot);
        return;
    }

    uint32 const now = getMSTime();
    Run& run = EnsureRun(bot, group);

    SyncRun(bot, run, now);

    if (!bot->IsAlive())
    {
        return;
    }

    UpdatePack(bot, run, now);

    if (run.Tank == bot->GetGUID())

    LogPartyCohesion(bot, run, now);
}

void BotDungeonMgr::SyncRun(Player* bot, Run& run, uint32 now)
{
    Group* const group = bot->GetGroup();
    if (!group)
        return;

    run.MapId = bot->GetMapId();
    run.DungeonId = sLFGMgr->GetDungeon(run.Group, true);

    // The puller: the party's tank (`ResolvePuller`), kept on the run for the
    // lines and for the tick's own gate - recomputed every tick, so a member
    // that leaves or logs in re-answers it.
    Player* const puller = ResolvePuller(bot);
    run.Tank = puller ? puller->GetGUID() : ObjectGuid::Empty;

    uint32 members = 0;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        ++members;

        bool& wasAlive = run.Alive[member->GetGUID()];
        {
            ++run.Deaths;
        }
        {
            // A member that just came back (or joined) is a member again: only
            // the death transition is logged, the recovery line is
            TC_LOG_DEBUG("bots", "Bot '{}' is alive again in the dungeon run of group {}",
                member->GetName(), run.Group.ToString());
        }

    }

    if (!run.StartLogged)
    {
        // One line per run, once, naming what the run is and who leads it. A run
        // with *no* tank says so - it is the reason a party stands still instead
        // of advancing, and silence there is the old bug all over again.
        run.StartLogged = true;
        run.StartedMs = now ? now : 1;

        Player* const tank = ObjectAccessor::FindConnectedPlayer(run.Tank);
        if (tank)
            TC_LOG_INFO("bots", "Bot '{}' is in a dungeon run: group {}, LFG dungeon {}, map {}, {} member(s), puller '{}' (Bot.Dungeon.Goal.Enabled = 1)",
                bot->GetName(), run.Group.ToString(), run.DungeonId, run.MapId, members, tank->GetName());
        else
            TC_LOG_INFO("bots", "Bot '{}' is in a dungeon run: group {}, LFG dungeon {}, map {}, {} member(s), but no member is a tank (the finder's role or its specialization) - the party has nobody to pull with",
                bot->GetName(), run.Group.ToString(), run.DungeonId, run.MapId, members);
    }
}

void BotDungeonMgr::UpdatePack(Player* bot, Run& run, uint32 now)
{
    if (run.Pack.empty())
        return;

    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
    }

    bool const anyAlive = std::any_of(run.PackAlive.begin(), run.PackAlive.end(),
        [](std::pair<ObjectGuid const, bool> const& entry) { return entry.second; });

    if (anyAlive)
        return;

    if (!run.PackClearedLogged)
    {
        run.PackClearedLogged = true;
        run.PackClearedMs = now;
        TC_LOG_INFO("bots", "Bot '{}' cleared the pack, moving to the next: {} creature(s) killed in the run so far ({} pull(s), {} death(s))",
            bot->GetName(), run.Kills, run.Pulls, run.Deaths);
        return;
    }

    uint32 const lootMs = uint32(std::clamp(sConfigMgr->GetIntDefault("Bot.Dungeon.LootSeconds", int32(BOT_DUNGEON_LOOT_SECONDS)), 0, 300)) * 1000u;
    if (now - run.PackClearedMs < lootMs)
        return;

    // The pack is looted (or the window is over): the next tick picks the next
    // one, so the party keeps moving deeper into the instance.
    run.Pack.clear();
    run.PackAlive.clear();
    run.PackClearedLogged = false;
    run.PackClearedMs = 0;
    run.PackStartedMs = 0;
}

{
    if (!bot->IsAlive())

    uint32 const pullRange = uint32(std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PullRange", BOT_DUNGEON_PULL_RANGE)));

    if (!run.Pack.empty())
    {
        // A pack is being fought or looted. `run.PackClearedLogged` says the
        // loot window is on: the puller holds where it is.
        if (run.PackClearedLogged)

        bool const anyAlive = std::any_of(run.PackAlive.begin(), run.PackAlive.end(),
            [](std::pair<ObjectGuid const, bool> const& entry) { return entry.second; });
        if (!anyAlive)

        // The close-in watchdog: the puller has to be *in* the fight by now. A
        // pack it never reaches (a mob behind a wall, a navmesh that changed
        // under the pull) would otherwise hold the run for ever, with the puller
        // chasing a point its pathfinder keeps refusing - the exact shape the
        // first flat-distance pick produced. The pack is given up on, named, and
        // the puller picks the next one.
        uint32 const timeoutMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.PullTimeoutSeconds", BOT_DUNGEON_PULL_TIMEOUT_SECONDS))) * 1000u;

        if (timeoutMs && run.PackStartedMs && now - run.PackStartedMs >= timeoutMs)
        {
            Creature* const nearest = NearestAlivePackMember(bot, run);
            bool const closed = nearest && bot->IsWithinMeleeRange(nearest);

            if (!closed)
            {
                TC_LOG_INFO("bots", "Bot '{}' gives up the pull after {:.0f} s: it never closed on the pack ('{}' is still {:.0f} yd away) - leaving it and picking the next one",
                    bot->GetName(), (now - run.PackStartedMs) / 1000.0f,
                    nearest ? nearest->GetName() : "<gone>", nearest ? bot->GetDistance(nearest) : 0.0f);

                run.Pack.clear();
                run.PackAlive.clear();
                run.PackClearedLogged = false;
                run.PackClearedMs = 0;
                run.PackStartedMs = 0;
            }
        }

        // Nobody is fighting the pack any more (the assist dropped it - a flee,
        // a leash, or the tank's own target died): re-open on the nearest member
        // that is still standing, so a pulled pack is never left half done.
        if (!PartyFightingPack(bot, run))
        {
            if (Creature* const target = NearestAlivePackMember(bot, run))
                OpenOn(bot, target, movementOverridden);
        }

        if (!movementOverridden)
            if (Creature* const target = NearestAlivePackMember(bot, run))
                OpenOn(bot, target, false);

    }

    // No pack: pick the next one.
    std::vector<ObjectGuid> pack;

    if (!target)
    {
        if (!run.NoPackLogMs || getMSTimeDiff(run.NoPackLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS)
        {
            run.NoPackLogMs = now;
        }

    }

    {
    }

    run.WaitLogMs = 0;
    run.NoPackLogMs = 0;

    ++run.Pulls;
    run.Pack = std::move(pack);
    run.PackAlive.clear();
    for (ObjectGuid const& guid : run.Pack)
        run.PackAlive[guid] = true;
    run.PackClearedLogged = false;
    run.PackClearedMs = 0;
    run.PackStartedMs = now;

    TC_LOG_INFO("bots", "Bot '{}' pulling '{}' (entry {}) with {} in the pack, at ({:.1f}, {:.1f}) map {} - pull {} of the run",
        bot->GetName(), target->GetName(), target->GetEntry(), uint32(run.Pack.size()),
        target->GetPositionX(), target->GetPositionY(), run.MapId, run.Pulls);

    OpenOn(bot, target, movementOverridden);
}

{
    float const range = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PullRange", BOT_DUNGEON_PULL_RANGE));
    if (range <= 0.0f)
        return nullptr;

    float const packRadius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PackRadius", BOT_DUNGEON_PACK_RADIUS));
    uint32 const maxPack = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.MaxPackSize", BOT_DUNGEON_MAX_PACK)));

    // Where the pull is searched from: a human in the party is the centre of it -
    // the puller must not drag the party away from her - and otherwise it is the
    // puller itself, which is where the party has gathered.
    float searchX = bot->GetPositionX();
    float searchY = bot->GetPositionY();

    if (Group* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (member && member != bot && member->IsInWorld() && member->GetMapId() == run.MapId && IsRealPlayer(member))
            {
                searchX = member->GetPositionX();
                searchY = member->GetPositionY();
                break;
            }
        }

    // Every fightable creature of the instance around the search point. The scan
    // is the quest layer's own (a `UnitListSearcher` over the map's cells), so
    // "what is around" means the same thing in both places.
    struct PackCandidateCheck
    {
        Player* Bot;
        float X;
        float Y;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!IsFightableHostile(Bot, creature))
                return false;

            float const dx = creature->GetPositionX() - X;
            float const dy = creature->GetPositionY() - Y;
            return dx * dx + dy * dy <= RadiusSq;
        }
    } check{ bot, searchX, searchY, range * range };

    std::vector<Unit*> candidates;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), candidates, check);
    Cell::VisitAllObjects(searchX, searchY, bot->GetMap(), searcher, range);

    // The cluster a candidate is the head of: the fightable creatures standing
    // within `Bot.Dungeon.PackRadius`. The pack is what the pull actually draws
    // step opens a fight.
    uint32 const probes = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.PackProbes", BOT_DUNGEON_PACK_PROBES)));

    // Nearest first: the pull is the closest eligible pack the puller can
    // actually walk to, so the near candidates are the ones worth probing.
    std::sort(candidates.begin(), candidates.end(), [searchX, searchY](Unit const* left, Unit const* right)
    {
        auto const distanceSq = [searchX, searchY](Unit const* unit)
        {
            float const dx = unit->GetPositionX() - searchX;
            float const dy = unit->GetPositionY() - searchY;
            return dx * dx + dy * dy;
        };
        return distanceSq(left) < distanceSq(right);
    });

    uint32 probed = 0;
    for (Unit* unit : candidates)
    {
        Creature* const creature = unit->ToCreature();
        if (!creature)
            continue;

        std::vector<ObjectGuid> pack;
        for (Unit* other : candidates)
        {
            Creature* const mate = other->ToCreature();
                continue;

        }

        {
            continue;
        }

        // The puller has to be able to *walk* to it. A flat distance does not
        // answer that (the floor above the entrance is a dozen yards away and
        // twenty-three up), so the core's own pathfinder is asked - the same
        // `PathGenerator` a movement generator walks - and a pack no path reaches
        if (probes && probed >= probes)
            break;

        ++probed;

        PathGenerator path(bot);
        bool reachable = path.CalculatePath(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
            creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ());

        if (reachable)
        {
            PathType const type = path.GetPathType();
            reachable = !(type & (PATHFIND_NOPATH | PATHFIND_BLANK));
        }

        if (!reachable)
        {
            TC_LOG_DEBUG("bots", "Bot '{}' passes over '{}' (entry {}): the pathfinder finds no walk from ({:.1f}, {:.1f}, {:.1f}) to it",
                bot->GetName(), creature->GetName(), creature->GetEntry(),
                bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
            continue;
        }

        outPack = std::move(pack);
        return creature;
    }

    return nullptr;
}

bool BotDungeonMgr::PartyFightingPack(Player* bot, Run& run) const
{
    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        for (ObjectGuid const& guid : run.Pack)
        {
            if (member->GetVictim() && member->GetVictim()->GetGUID() == guid)
                return true;
            if (member->getAttackers().count(ObjectAccessor::GetCreature(*member, guid)))
                return true;
        }
    }

    return false;
}

Creature* BotDungeonMgr::NearestAlivePackMember(Player* bot, Run& run) const
{
    Creature* best = nullptr;
    float bestDistance = 0.0f;

    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!IsFightableHostile(bot, creature))
            continue;

        float const distance = bot->GetDistance(creature);
        if (!best || distance < bestDistance)
        {
            best = creature;
            bestDistance = distance;
        }
    }

    return best;
}

bool BotDungeonMgr::PartyGathered(Player* bot, Run& run, std::string& outWorstName, float& outWorstDistance,
{
    float const radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PartyGatherRadius", BOT_DUNGEON_GATHER_RADIUS));

    Group* const group = bot->GetGroup();
    if (!group)
        return true;

    outNear = 1;               // the puller itself
    outMembers = 1;
    outWorstDistance = 0.0f;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        if (!member->IsAlive())

        float const distance = bot->GetDistance(member);
        if (distance <= radius)
            ++outNear;
        else if (distance > outWorstDistance)
        {
            outWorstDistance = distance;
            outWorstName = member->GetName();
        }
    }

}

void BotDungeonMgr::LogPartyCohesion(Player* bot, Run& run, uint32 now)
{
    if (run.Tank != bot->GetGUID())
        return;

    std::string worstName;
    float worstDistance = 0.0f;
    uint32 near = 0, members = 0;

    float const radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PartyGatherRadius", BOT_DUNGEON_GATHER_RADIUS));

    int8 const state = gathered ? 1 : 0;
    bool const transition = run.Gathered != state;

    if (!transition && (gathered || now < run.CohesionLogMs))
        return;

    run.Gathered = state;
    run.CohesionLogMs = now + BOT_DUNGEON_COHESION_RELOG_MS;

    if (gathered)
        TC_LOG_INFO("bots", "Bot '{}': the run's party is gathered - {} of {} member(s) within {:.0f} yd (map {}, pack {})",
            bot->GetName(), near, members, radius, run.MapId, run.Pack.empty() ? "none" : "engaged");
    else
}

void BotDungeonMgr::OpenOn(Player* bot, Unit* target, bool movementOverridden)
{
    if (!target || !target->IsAlive())
        return;

    // A mounted player cannot start an attack at all (`Unit::Attack` refuses:
    // "player cannot attack in mount state"), and the travel layer keeps a bot
    // mounted out of combat - the same dismount the assist makes.
    if (bot->IsMounted())
        bot->Dismount();

    if (bot->GetVictim() != target)
    {
        if (!bot->Attack(target, true))
            return;

        // As in the assist: `Attack` alone does not put the attacker *in combat*
        // with its victim, and the rotation's steps are gated on combat - a
        // puller that only auto-attacked would close in silently and cast
        // nothing on the way.
        if (!bot->IsInCombatWith(target))
            bot->SetInCombatWith(target);
    }

    bot->SetInFront(target);

    if (movementOverridden || bot->IsWithinMeleeRange(target))
        return;

    // Walk it in. `UpdateCombatPosture` takes this over the tick the assist
    // holds the target (which is the moment the pack starts hitting back or a
    // member joins); this is the approach before that, so the puller is never
    // left standing at range with a victim.
    MotionMaster* const motion = bot->GetMotionMaster();
    bool const chasing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
    AbstractFollower* const chase = chasing
        ? dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE))
        : nullptr;

    if (chase && chase->GetTarget() == target)
        return;

    motion->MoveChase(target);
}

void BotDungeonMgr::LeaveRun(ObjectGuid guid, Player* bot)
{
    std::map<ObjectGuid, ObjectGuid>::iterator it = _botRun.find(guid);
    if (it == _botRun.end())
        return;

    ObjectGuid const groupGuid = it->second;
    _botRun.erase(it);

    std::map<ObjectGuid, Run>::iterator runIt = _runs.find(groupGuid);
    if (runIt == _runs.end())
        return;

    Run& run = runIt->second;
    run.Alive.erase(guid);

    if (bot)
        TC_LOG_DEBUG("bots", "Bot '{}' left the dungeon run of group {}", bot->GetName(), groupGuid.ToString());

    // The run is over when no member of its group is still driving it - the LFG
    // manager's own teardown takes the members out of the dungeon state one by
    Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
    if (group)
        for (GroupReference const& reference : group->GetMembers())
                return;

}

void BotDungeonMgr::EndRun(Run& run, std::string const& why)
{
    uint32 const ranSeconds = run.StartedMs ? getMSTimeDiff(run.StartedMs, getMSTime()) / 1000 : 0;

    TC_LOG_INFO("bots", "instance run: {} pull(s), {} death(s) - group {} on LFG dungeon {} map {}, {} s, {} creature(s) killed ({}); the party is out of the run",
        run.Pulls, run.Deaths, run.Group.ToString(), run.DungeonId, run.MapId, ranSeconds, run.Kills, why);

    for (std::map<ObjectGuid, ObjectGuid>::iterator it = _botRun.begin(); it != _botRun.end();)
    {
        if (it->second == run.Group)
            it = _botRun.erase(it);
        else
            ++it;
    }

    _runs.erase(run.Group);
}

void BotDungeonMgr::StopBot(ObjectGuid guid)
{
    LeaveRun(guid, ObjectAccessor::FindConnectedPlayer(guid));
}

void BotDungeonMgr::Update()
{
    if (_runs.empty())
        return;

    uint32 const now = getMSTime();
    if (_nextPruneMs && now < _nextPruneMs)
        return;

    _nextPruneMs = now + BOT_DUNGEON_PRUNE_INTERVAL_MS;

    // Close the runs that no longer hold a member. `LeaveRun` catches the normal
    // exits - a bot that ticks outside the instance gives its place up - but a
    // member the core took out of the world (a far teleport that never lands, the
    // roll-out's own "Current Map X - Expected Map X" case) never ticks again, and
    // a run whose every member is like that would otherwise sit in `.bots dungeon
    // status` for ever and never write its summary. The question asked here is the
    // same one `LeaveRun` asks - is any member of the group still *in this run* -
    // just from outside the bots' own ticks.
    std::vector<ObjectGuid> finished;
    for (std::pair<ObjectGuid const, Run> const& entry : _runs)
    {
        Run const& run = entry.second;

        Group* const group = sGroupMgr->GetGroupByGUID(run.Group);
        bool anyMember = false;

        if (group)
            for (GroupReference const& reference : group->GetMembers())
                {
                    anyMember = true;
                    break;
                }

        if (!anyMember)
            finished.push_back(run.Group);
    }

    for (ObjectGuid const& groupGuid : finished)
    {
        std::map<ObjectGuid, Run>::iterator run = _runs.find(groupGuid);
        if (run == _runs.end())
            continue;

    }
}

std::vector<BotDungeonMgr::RunStatus> BotDungeonMgr::GetRuns() const
{
    std::vector<RunStatus> status;
    status.reserve(_runs.size());

    for (std::pair<ObjectGuid const, Run> const& entry : _runs)
    {
        Run const& run = entry.second;

        RunStatus line;
        line.Group = run.Group;
        line.MapId = run.MapId;
        line.DungeonId = run.DungeonId;
        line.Pulls = run.Pulls;
        line.Kills = run.Kills;
        line.Deaths = run.Deaths;
        line.Members = uint32(run.Alive.size());

        Player* const tank = ObjectAccessor::FindConnectedPlayer(run.Tank);
        if (tank)
            line.Puller = tank->GetName();

        uint32 alive = 0;
        for (std::pair<ObjectGuid const, bool> const& member : run.PackAlive)
            if (member.second)
                ++alive;

        if (!run.Pack.empty())
        {
            Creature* const head = tank ? ObjectAccessor::GetCreature(*tank, run.Pack.front()) : nullptr;
            line.Pack = Trinity::StringFormat("{} (entry {}, {} of {} alive)",
                head ? head->GetName() : std::string("<gone>"), head ? head->GetEntry() : 0,
                alive, uint32(run.Pack.size()));
        }

        status.push_back(std::move(line));
    }

    return status;
}
