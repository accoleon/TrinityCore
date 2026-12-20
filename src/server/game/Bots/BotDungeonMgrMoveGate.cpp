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
#include "ConditionMgr.h"
#include "SpellAuras.h"

namespace
{
    /// How long after the run's tank used a use link its followers on the near side walk to that link.
    constexpr uint32 BOT_DUNGEON_USE_FOLLOW_MS = 120000;
    constexpr uint32 BOT_DUNGEON_MOVE_REFUSED_RELOG_MS = 3000;
    /// The yards an area spell's radius is widened by when a non-tank's area spell is tested against the
    /// creatures that are not fighting the party (the caster or its pet moves between two tests).
    constexpr float BOT_DUNGEON_AREA_OPEN_MARGIN = 5.0f;
    // How far from a chained pull's stop point a creature fighting the party may be for a waiting member to damage it
    // (a 40 yd spell from a member up to 6 yd off), and for its pet to run to it.
    constexpr float BOT_DUNGEON_CHAIN_ASSIST_YD = 34.0f;
    constexpr float BOT_DUNGEON_CHAIN_PET_YD = 10.0f;
    /// Whether \a creature is the boss \a prePullBoss of a run's pre-pull phase while its openers are being cast: from the
    /// countdown's start \a startMs to two seconds past the openers' moment \a landMs.
    bool PrePullOpenerWindow(ObjectGuid prePullBoss, uint32 startMs, uint32 landMs, ObjectGuid creature, uint32 now)
    {
        return !prePullBoss.IsEmpty() && prePullBoss == creature && startMs && landMs && int32(now - startMs) >= 0
            && int32(now - landMs) <= 2000;
    }
    // The dungeon gate: how close the puller stands to a spawn before a member uses it, how long a gate may
    // hold its step, and the failed uses after which a spawn is given up.
    constexpr float BOT_DUNGEON_GATE_ARRIVE_YARDS = 8.0f;
    constexpr uint32 BOT_DUNGEON_GATE_MAX_MS = 900000;
    constexpr uint32 BOT_DUNGEON_GATE_SETTLE_MS = 3500;   // a click's cast (Den of Nalorakk's Placing Offering, 2 s) ends before the next use
    // A spawn the puller gets no nearer than a yard to in this long (the approach to a use link ended without a crossing,
    // or the walk cannot reach it) is given up, so the march never walks at an unreachable target for ever.
    constexpr uint32 BOT_DUNGEON_GATE_STALL_MS = 120000;
    constexpr uint32 BOT_DUNGEON_GATE_MAX_FAILS = 5;
    // A held use: a member sent walking to the spawn holds its feet for the walk and is not asked again for this long, so
    // the members already in reach start their channels meanwhile.
    constexpr uint32 BOT_DUNGEON_GATE_HELD_WALK_MS = 3000;

// The channelled click spell of a gate's creature use, 0 for none. A channelled use is held: every member that
// does not heal keeps a channel up at the same spawn until the world state is reached (a ritual many players feed at
// once), where any other use is spent by one member.
static uint32 GateHeldClickSpell(BotDungeonMgr::GateUse const& use)
{
    if (use.UseType != 2)
        return 0;
    for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(use.Entry))
        if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE))
            if (spell->IsChanneled())
                return info.spellId;
    return 0;
}
// A spell that is never prepared: it loads the spell's scripts and runs their area target filter on a candidate list.
class BotAreaSelectProbe : public Spell
{
public:
    BotAreaSelectProbe(Unit* caster, SpellInfo const* info, Unit* explicitTarget) : Spell(caster, info, TRIGGERED_FULL_MASK)
    {
        SpellCastTargets targets;
        if (explicitTarget)
            targets.SetUnitTarget(explicitTarget);
        InitExplicitTargets(targets);
        LoadScripts();
    }

    bool Keeps(Unit* candidate, SpellEffIndex effIndex, SpellImplicitTargetInfo const& target)
    {
        std::list<WorldObject*> list{ candidate };
        CallScriptObjectAreaTargetSelectHandlers(list, effIndex, target);
        return !list.empty();
    }
};
}


bool BotDungeonMgr::GateEval(Player* bot, Run& run, BotGuideStep const& step, uint32 now, GateTarget& out)
{
    if (step.Action != BotGuideAction::Kill || !run.Guided)
        return false;
    std::vector<DungeonGate> const gates = CopyDungeonGates(run.MapId);
    if (gates.empty())
        return false;

    std::vector<uint32> const entries = step.NpcEntries();
    DungeonGate const* gate = nullptr;
    for (DungeonGate const& g : gates)
        if (g.BossEntry == step.NpcId || std::find(entries.begin(), entries.end(), g.BossEntry) != entries.end())
        {
            gate = &g;
            break;
        }
    if (!gate || run.Gates.GateGaveUp.count(gate->BossEntry))
        return false;

    Map* const map = bot->GetMap();
    if (!map)
        return false;
    int32 const have = WorldStateMgr::GetValue(int32(gate->WsId), map);
    if (have >= gate->WsValue)
    {
        if (run.Gates.GateDoneLogged.insert(gate->BossEntry).second)
            RunRow("gate", "done", bot, run.Group, run.InstanceId).UInt("boss", gate->BossEntry).UInt("world_state", gate->WsId)
                .Int("value", have).Int("needed", gate->WsValue).UInt("uses", run.Gates.GateUses)
                .Real("s", run.Gates.GateStartMs ? getMSTimeDiff(run.Gates.GateStartMs, now) / 1000.0 : 0.0).Emit();
        return false;
    }

    auto giveUp = [&](char const* why)
    {
        run.Gates.GateGaveUp.insert(gate->BossEntry);
        RunRow("gate", "failed", bot, run.Group, run.InstanceId).UInt("boss", gate->BossEntry).UInt("world_state", gate->WsId)
            .Int("value", have).Int("needed", gate->WsValue).UInt("uses", run.Gates.GateUses).Str("reason", why).Emit();
        return false;
    };

    if (!run.Gates.GateStartMs)
        run.Gates.GateStartMs = now ? now : 1;
    if (getMSTimeDiff(run.Gates.GateStartMs, now) > BOT_DUNGEON_GATE_MAX_MS)
        return giveUp("timeout");

    if (run.Gates.GateBuiltBoss != gate->BossEntry)
    {
        run.Gates.GateBuiltBoss = gate->BossEntry;
        run.Gates.GateLastWs = have;
        run.Gates.GateSpawns.clear();
        for (uint32 i = 0; i < gate->Uses.size(); ++i)
        {
            GateUse const& use = gate->Uses[i];
            if (use.UseType == 2)
            {
                for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
                    if (data.id == use.Entry && data.mapId == run.MapId)
                        run.Gates.GateSpawns.push_back({ (uint64(2) << 56) | spawnId, 2, use.Entry, i, data.spawnPoint.GetPositionX(), data.spawnPoint.GetPositionY(), data.spawnPoint.GetPositionZ() });
            }
            else
            {
                for (auto const& [spawnId, data] : sObjectMgr->GetAllGameObjectData())
                    if (data.id == use.Entry && data.mapId == run.MapId)
                        run.Gates.GateSpawns.push_back({ (uint64(1) << 56) | spawnId, 1, use.Entry, i, data.spawnPoint.GetPositionX(), data.spawnPoint.GetPositionY(), data.spawnPoint.GetPositionZ() });
            }
        }
        RunRow("gate", "open", bot, run.Group, run.InstanceId).UInt("boss", gate->BossEntry).UInt("world_state", gate->WsId)
            .Int("value", have).Int("needed", gate->WsValue).UInt("spawns", run.Gates.GateSpawns.size()).Emit();
    }

    Run::GateState::GateSpawn const* pick = nullptr;
    std::vector<Run::GateState::GateSpawn const*> open;
    for (Run::GateState::GateSpawn const& sp : run.Gates.GateSpawns)
    {
        if (run.Gates.GateUsed.count(sp.Key))
            continue;
        if (sp.Type == 2)
        {
            if (Creature* live = map->GetCreatureBySpawnId(sp.Key & 0xFFFFFFFFFFFFFFull))
            {
                if (!live->IsAlive())
                    continue;
                // A spellclick use that has lost its spellclick flag is spent (Den of Nalorakk's Salmon Pool gives its
                // offering once): a held use would otherwise keep the gate on it until the stall clock gives it up.
                if (gate->Uses[sp.UseIdx].UseType == 2 && !gate->Uses[sp.UseIdx].HasGossip && !live->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
                    continue;
            }
            // A use in a manual spawn group the instance script has not spawned yet (Den of Nalorakk's Food Offering urns
            // appear at Offerings Acquired 6/6) is not a candidate: the gathering uses come first.
            if (SpawnGroupTemplateData const* group = sObjectMgr->GetSpawnGroupData(SPAWN_TYPE_CREATURE, sp.Key & 0xFFFFFFFFFFFFFFull))
                if ((group->flags & SPAWNGROUP_FLAG_MANUAL_SPAWN) && !(group->flags & SPAWNGROUP_FLAG_SYSTEM) && !map->IsSpawnGroupActive(group->groupId))
                    continue;
        }
        if (sp.Key == run.Gates.GateCur) { pick = &sp; break; }
        open.push_back(&sp);
    }
    if (!pick && !open.empty())
    {
        // A new use is chosen by its approach: the one whose straight walk from the puller wakes the fewest creatures
        // not fighting the party (one off the run's pull route counts twice), the nearest among equals.
        BotDungeonRoute::Route const* const route = RunRoute(bot, run);
        std::vector<BotDungeonRoute::Threat> threats;
        for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
        {
            if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || creature->IsCritter()
                || !IsFightableHostile(bot, creature))
                continue;
            threats.push_back({ creature->GetPositionX(), creature->GetPositionY(),
                AggroRadius(creature, bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN, route && !route->Holds(spawnId) ? 2u : 1u });
        }
        std::vector<std::pair<float, float>> targets;
        std::size_t nearest = 0;
        for (std::size_t i = 0; i < open.size(); ++i)
        {
            targets.emplace_back(open[i]->X, open[i]->Y);
            if (std::hypot(open[i]->X - bot->GetPositionX(), open[i]->Y - bot->GetPositionY())
                < std::hypot(open[nearest]->X - bot->GetPositionX(), open[nearest]->Y - bot->GetPositionY()))
                nearest = i;
        }
        uint32 cost = 0;
        std::size_t const chosen = BotDungeonRoute::PickApproach(bot->GetPositionX(), bot->GetPositionY(), targets, threats, &cost);
        pick = open[chosen];
        RunRow("gate", "pick", bot, run.Group, run.InstanceId).UInt("boss", gate->BossEntry).UInt("use_entry", pick->Entry)
            .UInt("spawn", pick->Key & 0xFFFFFFFFFFFFFFull).UInt("cost", cost)
            .Real("yd", std::hypot(pick->X - bot->GetPositionX(), pick->Y - bot->GetPositionY()))
            .UInt("nearest_spawn", open[nearest]->Key & 0xFFFFFFFFFFFFFFull)
            .UInt("nearest_cost", BotDungeonRoute::ApproachCost(bot->GetPositionX(), bot->GetPositionY(), open[nearest]->X,
                open[nearest]->Y, threats))
            .UInt("candidates", open.size()).UInt("threats", threats.size()).Emit();
    }
    if (!pick)
        return giveUp("no_spawn_left");

    float const toPick = std::hypot(pick->X - bot->GetPositionX(), pick->Y - bot->GetPositionY());
    // A puller crossing a pyre (or walking to its mouth) makes no yard toward a spawn on the far side: the stall clock
    // is refreshed, not spent, while a use link is being approached or crossed.
    bool pyreWork = IsCrossing(bot);
    if (!pyreWork)
    {
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        pyreWork = _navApproach.find(bot->GetGUID()) != _navApproach.end();
    }
    if (pyreWork && run.Gates.GateCur == pick->Key && run.Gates.GateBestMs)
        run.Gates.GateBestMs = now ? now : 1;
    // A held use stands still at its spawn: the world state's rise is its progress.
    if (have > run.Gates.GateLastWs)
    {
        run.Gates.GateLastWs = have;
        if (run.Gates.GateCur == pick->Key && run.Gates.GateBestMs)
            run.Gates.GateBestMs = now ? now : 1;
    }
    if (run.Gates.GateCur != pick->Key || !run.Gates.GateBestMs || toPick < run.Gates.GateBest - 1.0f)
    {
        run.Gates.GateBest = toPick;
        run.Gates.GateBestMs = now ? now : 1;
    }
    else if (getMSTimeDiff(run.Gates.GateBestMs, now) >= BOT_DUNGEON_GATE_STALL_MS)
    {
        run.Gates.GateUsed.insert(pick->Key);
        run.Gates.GateCur = 0;
        run.Gates.GateBestMs = 0;
        RunRow("gate", "use", bot, run.Group, run.InstanceId).Str("result", "gave_up").Str("reason", "stalled")
            .UInt("boss", gate->BossEntry).UInt("use_entry", pick->Entry).UInt("spawn", pick->Key & 0xFFFFFFFFFFFFFFull)
            .Real("best_yd", run.Gates.GateBest).Emit();
        return GateEval(bot, run, step, now, out);
    }
    run.Gates.GateCur = pick->Key;
    // The gate holds the guide step: its give-up clocks do not run while the gate works.
    run.Walk.GuideProgressMs = now;
    run.Walk.GuideStepMs = now;
    out.Gate = *gate;
    out.Spawn = *pick;
    out.Arrived = std::hypot(pick->X - bot->GetPositionX(), pick->Y - bot->GetPositionY()) <= BOT_DUNGEON_GATE_ARRIVE_YARDS;
    return true;
}

bool BotDungeonMgr::GateAct(Player* bot, Run& run, GateTarget const& gate, uint32 now, bool movementOverridden)
{
    if (IsCrossing(bot))
        return true;
    if (now < run.Gates.GateSettleMs)
    {
        // The click's cast (Placing Offering) breaks on movement: the user stands until it ends.
        if (!movementOverridden && !bot->IsInCombat() && bot->HasUnitState(UNIT_STATE_CASTING))
        {
            bot->GetMotionMaster()->MoveIdle();
            bot->StopMoving();
        }
        return true;
    }

    Run::GateState::GateSpawn const& sp = gate.Spawn;
    if (!gate.Arrived)
    {
        if (movementOverridden)
            return true;
        if (TryNavLinkCross(bot, sp.X, sp.Y, sp.Z, "gate"))
            return true;
        if (TryNavLinkApproach(bot, sp.X, sp.Y, sp.Z, "gate"))
            return true;
        if (DungeonMoveNeedsIssue(bot)
            || !run.Gates.GateMoveMs || getMSTimeDiff(run.Gates.GateMoveMs, now) >= 2000)
        {
            run.Gates.GateMoveMs = now ? now : 1;
            if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_gate"))
                BotSteer::MoveTo(bot, sp.X, sp.Y, sp.Z, "dungeon_gate");
        }
        return true;
    }

    // Arrived: the puller stands, the member nearest the spawn uses it.
    HoldAnchor(bot, movementOverridden);
    if (run.Gates.GateTryMs && getMSTimeDiff(run.Gates.GateTryMs, now) < 250)
        return true;
    run.Gates.GateTryMs = now ? now : 1;

    Group* const group = bot->GetGroup();
    if (!group)
        return true;
    GateUse const& use = gate.Gate.Uses[sp.UseIdx];
    uint32 const heldSpell = GateHeldClickSpell(use);
    Player* user = nullptr;
    float best = 0.0f;
    // A held use roots its user for the channel: the puller leaves it to another member and goes on to the next spawn
    // (a party gathers in parallel: one member fishes while the rest move on), and takes it only when nobody else can.
    Player* pullerUser = nullptr;
    bool otherWalking = false;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != bot->GetMapId() || !member->IsAlive() || IsCrossing(member))
            continue;
        if (!BotRunRef::OfBot(member->GetGUID()).Member())
            continue;
        // A held use: the healers heal the channellers, and a member already channelling holds its channel.
        if (heldSpell && (sBotRotationMgr->IsPartyHealer(member) || member->IsInCombat() || member->HasAura(heldSpell)
            || member->GetCurrentSpell(CURRENT_CHANNELED_SPELL)))
            continue;
        if (heldSpell)
        {
            auto const walked = run.Gates.GateHeldWalkMs.find(member->GetGUID());
            if (walked != run.Gates.GateHeldWalkMs.end() && getMSTimeDiff(walked->second, now) < BOT_DUNGEON_GATE_HELD_WALK_MS)
            {
                if (member->GetGUID() != run.Tank)
                    otherWalking = true;
                continue;
            }
        }
        if (heldSpell && member->GetGUID() == run.Tank)
        {
            pullerUser = member;
            continue;
        }
        float const d = std::hypot(sp.X - member->GetPositionX(), sp.Y - member->GetPositionY());
        if (!user || d < best)
        {
            user = member;
            best = d;
        }
    }
    // A member already walking to the spawn takes it on arrival: the puller does not take it meanwhile.
    if (!user && !otherWalking)
        user = pullerUser;
    if (!user)
        return true;

    BotTravelMgr::PlanHop plan;
    plan.Kind = use.HasGossip ? 4 : (use.UseType == 1 ? 1 : 2);
    plan.HasSrc = true;
    plan.Src = WorldLocation(run.MapId, sp.X, sp.Y, sp.Z, 0.0f);
    plan.RefType = use.UseType == 1 ? 2 : 1;
    plan.RefId = use.Entry;
    plan.HasGossip = use.HasGossip;
    plan.GossipMenuId = use.GossipMenu;
    plan.GossipOptionId = use.GossipOption;
    plan.Title = "dungeon gate use";
    WorldLocation walkTo;
    float walkArrive = 0.0f;
    std::string summary;
    BotTravelMgr::HopFailReason reason = BotTravelMgr::HopFailReason::None;
    Map* const gateMap = user->GetMap();
    int32 const wsBefore = gateMap ? WorldStateMgr::GetValue(int32(gate.Gate.WsId), gateMap) : 0;
    BotTravelMgr::HopOutcome outcome = sBotTravelMgr->ExecutePlanHop(user, plan, walkTo, walkArrive, summary, reason);
    // A use is judged by its effect: the world state rose, or the creature lost its spellclick flag. A refused
    // spellclick whose script still gathered (Barrel of Apples) is a use.
    if (outcome == BotTravelMgr::HopOutcome::Wait)
        return true;
    if (outcome != BotTravelMgr::HopOutcome::Walk && outcome != BotTravelMgr::HopOutcome::Executed && gateMap)
    {
        bool effect = WorldStateMgr::GetValue(int32(gate.Gate.WsId), gateMap) > wsBefore;
        if (!effect && sp.Type == 2)
            if (Creature* live = gateMap->GetCreatureBySpawnId(sp.Key & 0xFFFFFFFFFFFFFFull))
                effect = !live->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        if (effect)
            outcome = BotTravelMgr::HopOutcome::Executed;
    }
    auto row = [&](char const* result)
    {
        BotEvent ev = RunRow("gate", "use", user, run.Group, run.InstanceId);
        ev.Str("result", result).UInt("boss", gate.Gate.BossEntry).Str("use_type", use.UseType == 1 ? "gameobject" : "creature")
            .UInt("use_entry", use.Entry).UInt("spawn", sp.Key & 0xFFFFFFFFFFFFFFull).Real("x", sp.X).Real("y", sp.Y).Real("z", sp.Z)
            .Str("summary", summary);
        return ev;
    };
    if (outcome == BotTravelMgr::HopOutcome::Walk)
    {
        if (heldSpell && !user->IsInCombat())
        {
            // The member's follow would take it back to its place in the formation: the walk holds its feet.
            run.Gates.GateHeldWalkMs[user->GetGUID()] = now ? now : 1;
            if (BotAI* const ai = dynamic_cast<BotAI*>(user->GetAI()))
                ai->ClaimMove(MoveOwner::Run, "dungeon_gate_held_use", getMSTime() + BOT_DUNGEON_GATE_HELD_WALK_MS);
            BotSteer::MoveTo(user, walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ(), "dungeon_gate_use");
        }
        else if (!user->IsInCombat() && (DungeonMoveNeedsIssue(user)))
            BotSteer::MoveTo(user, walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ(), "dungeon_gate_use");
    }
    else if (outcome == BotTravelMgr::HopOutcome::Executed)
    {
        ++run.Gates.GateUses;
        if (heldSpell)
            run.Gates.GateHeldUsers[user->GetGUID()] = heldSpell;
        // A held use stays the gate's spawn: the next member starts its own channel on the next try.
        if (!heldSpell)
        {
            run.Gates.GateUsed.insert(sp.Key);
            run.Gates.GateCur = 0;
            run.Gates.GateSettleMs = now + BOT_DUNGEON_GATE_SETTLE_MS;
        }
        row("used").UInt("held_spell", heldSpell).Emit();
    }
    else
    {
        bool const fatal = BotTravelMgr::IsDeterministic(reason);
        uint32 const fails = reason == BotTravelMgr::HopFailReason::Combat ? run.Gates.GateFails[sp.Key] : ++run.Gates.GateFails[sp.Key];
        if (fatal || fails >= BOT_DUNGEON_GATE_MAX_FAILS)
        {
            run.Gates.GateUsed.insert(sp.Key);
            run.Gates.GateCur = 0;
            row("gave_up").Str("reason", BotTravelMgr::HopFailReasonName(reason)).UInt("fails", fails).Emit();
        }
        else if (fails == 1)
            row("refused").Str("reason", BotTravelMgr::HopFailReasonName(reason)).Emit();
    }
    return true;
}

bool BotDungeonMgr::TankMoveAllowed(Player* tank, float x, float y, float z, char const* what)
{
    if (!tank)
        return true;

    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->Tank != tank->GetGUID() || entry->MapId != tank->GetMapId())
        return true;

    return MemberMoveAllowed(tank, x, y, z, what);
}

bool BotDungeonMgr::InRunOnMap(Player const* bot) const
{
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    return entry && entry->MapId == bot->GetMapId();
}

Creature* BotDungeonMgr::FollowNextTarget(Player* member) const
{
    if (!member || !member->GetMap() || !member->GetMap()->IsDungeon())
        return nullptr;
    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    if (!entry.Member())
        return nullptr;
    if (!entry || entry->MapId != member->GetMapId() || entry->Pack.empty())
        return nullptr;
    Creature* const head = ObjectAccessor::GetCreature(*member, entry->Pack.front());
    return head && head->IsAlive() && !head->IsInCombat() ? head : nullptr;
}

bool BotDungeonMgr::ReleaseChaseApproach(Player* bot, char const* why)
{
    if (!_navApproachCount.load(std::memory_order_relaxed))
        return false;
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    auto const held = bot ? _navApproach.find(bot->GetGUID()) : _navApproach.end();
    if (held == _navApproach.end() || held->second.TargetGuid.IsEmpty())
        return false;
    BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", held->second.LinkId)
        .Str("result", "released").Str("why", why).Str("reason", "chase")
        .Real("to_mouth", bot->GetExactDist(held->second.Nx, held->second.Ny, held->second.Nz))
        .UInt("target_guid", held->second.TargetGuid.GetCounter()).Emit();
    _navApproach.erase(held);
    _navApproachCount.store(_navApproach.size(), std::memory_order_relaxed);
    return true;
}

bool BotDungeonMgr::DropNavApproach(Player* bot, char const* why)
{
    if (!_navApproachCount.load(std::memory_order_relaxed))
        return false;
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    auto const held = bot ? _navApproach.find(bot->GetGUID()) : _navApproach.end();
    if (held == _navApproach.end())
        return false;
    BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", held->second.LinkId)
        .Str("result", "released").Str("why", why).Real("to_mouth", bot->GetExactDist(held->second.Nx, held->second.Ny, held->second.Nz))
        .Real("start_z", held->second.StartZ).Emit();
    _navApproach.erase(held);
    _navApproachCount.store(_navApproach.size(), std::memory_order_relaxed);
    return true;
}

BotDungeonMgr::UseLinkHint BotDungeonMgr::FollowUseLink(Player* member, Player* anchor) const
{
    UseLinkHint hint;
    if (!member || !anchor || !member->GetMap() || !member->GetMap()->IsDungeon())
        return hint;
    // Lock order controller -> nav.
    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (!entry.Member())
        return hint;
    if (!entry || entry->MapId != member->GetMapId())
        return hint;
    Run const& run = *entry;
    if (auto const held = _navApproach.find(member->GetGUID()); held != _navApproach.end())
    {
        hint.What = UseLinkHint::Approach;
        hint.LinkId = held->second.LinkId;
        hint.Nx = held->second.Nx;
        hint.Ny = held->second.Ny;
        hint.Nz = held->second.Nz;
        hint.Radius = held->second.Radius;
        return hint;
    }
    std::map<uint32, std::vector<NavLink>>::const_iterator const links = _navLinks.find(member->GetMapId());
    if (links == _navLinks.end())
        return hint;
    uint32 const now = getMSTime();
    for (NavLink const& link : links->second)
    {
        if (!link.UseType)
            continue;
        float const toNear = std::hypot(member->GetPositionX() - link.Ax, member->GetPositionY() - link.Ay);
        float const toFar = std::hypot(member->GetPositionX() - link.Bx, member->GetPositionY() - link.By);
        if (anchor->GetExactDist(link.Ax, link.Ay, link.Az) <= link.Radius)
            hint.What = UseLinkHint::InMouth;
        else if (run.Nav.TankUseLinkId == link.Id && run.Nav.TankUseLinkMs && getMSTimeDiff(run.Nav.TankUseLinkMs, now) < BOT_DUNGEON_USE_FOLLOW_MS
            && toNear < toFar && member->GetExactDist2d(anchor) > 15.0f)
            hint.What = UseLinkHint::Crossed;
        else
            continue;
        hint.LinkId = link.Id;
        hint.Nx = link.Ax;
        hint.Ny = link.Ay;
        hint.Nz = link.Az;
        hint.Radius = link.Radius;
        return hint;
    }
    return hint;
}

bool BotDungeonMgr::MemberMoveAllowed(Player* bot, float x, float y, float z, char const* kind, float extraYd, bool log)
{
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;

    Run& run = *entry;
    Creature* nearest = nullptr;
    float margin = 0.0f;
    if (ClearOfUnengaged(bot, run, x, y, z, nearest, margin, extraYd))
        return true;
    if (!log)
        return false;

    uint32 const now = getMSTime();
    std::pair<uint32, uint32>& throttle = run.Gates.MoveRefusedBy[bot->GetGUID()];
    ++throttle.second;
    // The tank's own rows keep the run-wide clock they always had; every other member has its own.
    bool const isTank = run.Tank == bot->GetGUID();
    uint32& lastMs = isTank ? run.Gates.MoveRefusedLogMs : throttle.first;
    if (lastMs && getMSTimeDiff(lastMs, now) < BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
        return false;
    lastMs = now ? now : 1;

    BotEvent row = RunRow("pull", "move_refused", bot, run.Group, run.InstanceId);
    row.Str("what", kind).Str("kind", kind).Str("role", MemberRole(bot)).UInt("refused", throttle.second)
        .UInt("pull_n", run.Pulls).Real("dest_x", x).Real("dest_y", y).Real("dest_z", z).Real("extra_yd", extraYd)
        .Real("from_yd", bot->GetExactDist(x, y, z));
    throttle.second = 0;
    if (nearest)
        row.UInt("nearest_entry", nearest->GetEntry()).Str("nearest_name", nearest->GetName())
            .UInt("nearest_spawn", uint32(nearest->GetSpawnId())).Real("nearest_yd", nearest->GetExactDist2d(x, y))
            .Real("nearest_aggro_yd", nearest->GetAttackDistance(bot)).Real("margin_yd", margin);
    row.Emit();
    return false;
}

bool BotDungeonMgr::MemberSpotClear(Player* bot, float x, float y, float z, Creature*& outNearest, float& outMargin)
{
    outNearest = nullptr;
    outMargin = std::numeric_limits<float>::max();
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;
    return ClearOfUnengaged(bot, *entry, x, y, z, outNearest, outMargin);
}

Creature* BotDungeonMgr::PathEntersUnengagedBoss(Player* bot, std::vector<G3D::Vector3> const& points, float& outX, float& outY,
    float& outZ, float& outMargin, Unit const* target)
{
    if (!bot || !InRunOnMap(bot))
    {
        outMargin = std::numeric_limits<float>::max();
        return nullptr;
    }
    return WalkEntersUnengagedBoss(bot, points, outX, outY, outZ, outMargin, target);
}

Creature* BotDungeonMgr::WalkEntersUnengagedBoss(Unit* mover, std::vector<G3D::Vector3> const& points, float& outX, float& outY,
    float& outZ, float& outMargin, Unit const* target) const
{
    outMargin = std::numeric_limits<float>::max();
    if (!mover || !mover->GetMap() || !mover->GetMap()->IsDungeon())
        return nullptr;
    Player* const owner = mover->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!owner)
        return nullptr;

    struct BossCheck
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && !creature->IsInCombat() && IsEncounterBoss(creature)
                && Bot->IsValidAttackTarget(creature);
        }
    } check{ owner };
    std::vector<Unit*> bosses;
    Trinity::UnitListSearcher searcher(mover->GetPhaseShift(), bosses, check);
    Cell::VisitAllObjects(mover->GetPositionX(), mover->GetPositionY(), mover->GetMap(), searcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
    if (bosses.empty())
        return nullptr;

    // The walk is sampled every 2 yd from the mover's own position to the walk's end.
    G3D::Vector3 a(mover->GetPositionX(), mover->GetPositionY(), mover->GetPositionZ());
    std::vector<G3D::Vector3> walk{ a };
    walk.insert(walk.end(), points.begin(), points.end());
    for (size_t i = 0; i < walk.size(); ++i)
    {
        G3D::Vector3 const from = i ? walk[i - 1] : walk[0];
        G3D::Vector3 const& to = walk[i];
        uint32 const steps = i ? std::max<uint32>(1u, uint32((to - from).length() / 2.0f)) : 1u;
        for (uint32 k = 1; k <= steps; ++k)
        {
            G3D::Vector3 const p = from + (to - from) * (float(k) / float(steps));
            for (Unit* unit : bosses)
            {
                Creature* const boss = unit->ToCreature();
                if (boss == target || std::fabs(boss->GetPositionZ() - p.z) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT)
                    continue;
                float const margin = boss->GetExactDist2d(p.x, p.y) - (AggroRadius(boss, mover) + BOT_DUNGEON_CLEAR_SPOT_MARGIN);
                if (margin < 0.0f)
                {
                    outX = p.x;
                    outY = p.y;
                    outZ = p.z;
                    outMargin = margin;
                    return boss;
                }
            }
        }
    }
    return nullptr;
}

bool BotDungeonMgr::PetMoveAllowed(Unit* pet, Unit* target)
{
    if (!pet || !target || !pet->IsInWorld() || !pet->GetMap() || !pet->GetMap()->IsDungeon())
        return true;
    Player* const owner = pet->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!owner || owner == pet || !owner->GetSession() || !owner->GetSession()->IsBotSession() || !InRunOnMap(owner))
        return true;
    BotRunRef const entry = BotRunRef::OfBot(owner->GetGUID());
    if (!entry.Member() || !entry)
        return true;
    Run& run = *entry;

    char const* why = nullptr;
    Creature* boss = nullptr;
    float x = target->GetPositionX(), y = target->GetPositionY(), z = target->GetPositionZ(), margin = 0.0f;
    Creature* const creature = target->ToCreature();
    // An encounter boss not fighting the party is the tank's to open: a pet or guardian does not attack it.
    if (creature && creature->IsAlive() && !creature->IsInCombat() && IsEncounterBoss(creature))
    {
        why = "boss_target";
        boss = creature;
    }
    else
    {
        // The pet's walk to its target (its spline, else the straight line) does not enter an un-engaged boss's aggro radius.
        std::vector<G3D::Vector3> points;
        if (pet->movespline->Initialized() && !pet->movespline->Finalized())
            points.assign(pet->movespline->GetPathPoints().begin(), pet->movespline->GetPathPoints().end());
        points.emplace_back(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        if ((boss = WalkEntersUnengagedBoss(pet, points, x, y, z, margin, target)))
            why = "boss_radius";
        else
        {
            // The pet fights from melee reach round the target, on any side: the target's point counts with that ring.
            float const ring = target->GetCombatReach() + pet->GetCombatReach();
            struct BossCheck
            {
                Player* Bot;
                bool operator()(Unit* unit) const
                {
                    Creature* const c = unit ? unit->ToCreature() : nullptr;
                    return c && c->IsAlive() && !c->IsInCombat() && IsEncounterBoss(c) && Bot->IsValidAttackTarget(c);
                }
            } check{ owner };
            std::vector<Unit*> bosses;
            Trinity::UnitListSearcher searcher(pet->GetPhaseShift(), bosses, check);
            Cell::VisitAllObjects(target->GetPositionX(), target->GetPositionY(), pet->GetMap(), searcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
            for (Unit* unit : bosses)
            {
                Creature* const b = unit->ToCreature();
                if (b == target || std::fabs(b->GetPositionZ() - target->GetPositionZ()) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT)
                    continue;
                float const m = b->GetExactDist2d(target) - (AggroRadius(b, pet) + BOT_DUNGEON_CLEAR_SPOT_MARGIN + ring);
                if (m < 0.0f)
                {
                    boss = b;
                    margin = m;
                    why = "boss_radius_melee";
                    break;
                }
            }
        }
    }
    if (!why)
        return true;

    uint32 const now = getMSTime();
    std::pair<uint32, uint32>& throttle = run.Gates.PetRefusedBy[pet->GetGUID()];
    ++throttle.second;
    if (!throttle.first || getMSTimeDiff(throttle.first, now) >= BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
    {
        throttle.first = now ? now : 1;
        RunRow("pull", "pet_refused", owner, run.Group, run.InstanceId).Str("why", why).Str("pet", pet->GetName())
            .UInt("pet_entry", pet->GetEntry()).Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Str("boss", boss->GetName()).UInt("boss_entry", boss->GetEntry()).Real("margin_yd", margin)
            .Real("x", x).Real("y", y).Real("z", z).Real("boss_yd", boss->GetExactDist2d(pet)).UInt("refused", throttle.second).Emit();
        throttle.second = 0;
    }
    return false;
}

bool BotDungeonMgr::FightsParty(Unit const* target, Group const* group)
{
    if (!target || !group)
        return false;

    auto const partyUnit = [group](Unit const* unit)
    {
        Player const* const player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && player->GetGroup() == group;
    };

    // The direct tests, shared by the target and (one level) its summoner.
    auto const direct = [&](Unit const* unit)
    {
        if (partyUnit(unit->GetVictim()))
            return true;

        if (ThreatManager::CanHaveThreatList(unit))
            for (ThreatReference const* ref : unit->GetThreatManager().GetUnsortedThreatList())
                if (ref->GetThreat() > 0.0f && partyUnit(ref->GetVictim()))
                    return true;

        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMap() != unit->GetMap())
                continue;
            if (member->getAttackers().count(const_cast<Unit*>(unit)))
                return true;
            if (unit->GetCombatManager().IsInCombatWith(member))
                return true;
            if (Pet const* const pet = member->GetPet())
            {
                if (pet->getAttackers().count(const_cast<Unit*>(unit)))
                    return true;
                if (unit->GetCombatManager().IsInCombatWith(pet))
                    return true;
            }
        }
        return false;
    };

    if (direct(target))
        return true;

    // A summon of a creature that fights the party (a passive add with a combat reference but no victim or threat), and
    // a hostile summon whose summoner is a party member (a prison such as an ice tomb around the member, which the
    // fight already includes).
    if (target->IsSummon())
        if (TempSummon const* const summon = target->ToTempSummon())
            if (Unit const* const summoner = summon->GetSummonerUnit())
                if (summoner != target && (partyUnit(summoner) || (summoner->GetTypeId() == TYPEID_UNIT && direct(summoner))))
                    return true;
    return false;
}

float BotDungeonMgr::EnemyAreaRadius(SpellInfo const* spell, WorldObject* caster, bool& casterCentered)
{
    casterCentered = false;
    if (!spell)
        return 0.0f;
    float radius = 0.0f;
    // A self aura that triggers an area spell on every tick (the Felguard's Felstorm 89751 -> 89753, a
    // periodic trigger on the caster) reaches what its triggered spell reaches: one level of trigger is followed.
    auto const scan = [&](SpellInfo const* info, auto const& self, bool followTriggers) -> void
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (followTriggers && effect.TriggerSpell && effect.TriggerSpell != info->Id
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)
                    || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, info->Difficulty))
                    self(triggered, self, false);
            // An areatrigger the spell puts round the caster (Halo 120644: a ring created where the priest stands, or
            // attached to the priest with Divine Halo) reaches what its shape reaches, the largest the shape grows to.
            bool const atCaster = ((effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER) || effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER_2))
                    && effect.TargetA.GetTarget() == TARGET_DEST_CASTER)
                || (effect.IsAura(SPELL_AURA_AREA_TRIGGER) && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER);
            if (atCaster && effect.MiscValue > 0)
                if (AreaTriggerCreateProperties const* const at = sAreaTriggerDataStore->GetAreaTriggerCreateProperties({ uint32(effect.MiscValue), false }))
                    if (float const r = at->Shape.GetMaxSearchRadius(); r > radius)
                    {
                        radius = r;
                        casterCentered = true;
                    }
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                // A cone (Rushing Wind Kick 468179, a 25 yd cone from the caster) reaches what stands in front of the
                // caster within its radius; it is counted as the full circle round the caster.
                bool const cone = target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_CONE;
                if ((target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_AREA && !cone) || target.GetCheckType() != TARGET_CHECK_ENEMY)
                    continue;
                float const r = effect.CalcRadius(caster, index).Max;
                if (r > radius)
                {
                    radius = r;
                    casterCentered = cone || effect.TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER
                        || effect.TargetA.GetTarget() == TARGET_DEST_CASTER;
                }
            }
        }
    };
    scan(spell, scan, true);
    return radius;
}

bool BotDungeonMgr::AreaSelects(Unit* caster, SpellInfo const* spell, Unit* explicitTarget, Unit* candidate)
{
    if (!caster || !spell || !candidate || !caster->IsInWorld())
        return true;
    bool anyArea = false;
    bool selected = false;
    auto const scan = [&](SpellInfo const* info, auto const& self, bool followTriggers) -> void
    {
        std::unique_ptr<BotAreaSelectProbe> probe;
        bool const scripted = [&] { SpellScriptsBounds const b = sObjectMgr->GetSpellScriptsBounds(info->Id); return b.first != b.second; }();
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (selected || !effect.IsEffect())
                continue;
            if (followTriggers && effect.TriggerSpell && effect.TriggerSpell != info->Id
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)
                    || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, info->Difficulty))
                    self(triggered, self, false);
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (selected || target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_AREA || target.GetCheckType() != TARGET_CHECK_ENEMY)
                    continue;
                anyArea = true;
                if (!scripted)
                {
                    selected = true;
                    continue;
                }
                if (!probe)
                    probe = std::make_unique<BotAreaSelectProbe>(caster, info, explicitTarget);
                selected = probe->Keeps(candidate, effect.EffectIndex, target);
            }
        }
    };
    scan(spell, scan, true);
    return selected || !anyArea;
}

bool BotDungeonMgr::PetAreaAllowed(Unit* pet, SpellInfo const* spell, Unit const* target)
{
    if (!pet || !spell || !pet->IsInWorld() || !pet->GetMap() || !pet->GetMap()->IsDungeon())
        return true;
    Player* const owner = pet->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!owner || owner == pet || !owner->GetSession() || !owner->GetSession()->IsBotSession())
        return true;
    bool centred = false;
    float const radius = EnemyAreaRadius(spell, pet, centred);
    if (radius <= 0.0f)
        return true;
    Unit const* const centre = centred || !target ? pet : target;
    return AreaOpenAllowed(owner, centre->GetPositionX(), centre->GetPositionY(), centre->GetPositionZ(), radius, "pet_area", spell->Id, true,
        pet, const_cast<Unit*>(target));
}

void BotDungeonMgr::NoteOpenHit(WorldObject* caster, Unit* victim, SpellInfo const* spell, uint32 missCondition)
{
    if (!caster || !victim || !spell || victim->GetTypeId() != TYPEID_UNIT || !victim->GetMap() || !victim->GetMap()->IsDungeon())
        return;
    Unit* const casterUnit = caster->ToUnit();
    Player* const owner = casterUnit ? casterUnit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    if (!owner || !owner->GetSession() || !owner->GetSession()->IsBotSession() || owner->GetMap() != victim->GetMap())
        return;
    Creature* const creature = victim->ToCreature();
    // A dead creature is no opener: a projectile or a splash that lands after the killing blow puts nothing in combat.
    if (!creature->IsAlive() || creature->IsCritter() || creature->IsPet() || creature->IsControlledByPlayer())
        return;
    Group* const group = owner->GetGroup();
    if (!group)
        return;

    BotRunRef const entry = BotRunRef::OfBot(owner->GetGUID());
    if (!entry.Member())
        return;
    if (!entry || entry->MapId != owner->GetMapId())
        return;
    Run& run = *entry;
    if (std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end() || FightsParty(creature, group))
        return;
    // One row per creature per run: the hit that opens it (it fights the party from this hit on).
    if (!run.Gates.OpenHitSeen.insert(creature->GetGUID()).second)
        return;

    bool centred = false;
    float const radius = EnemyAreaRadius(spell, casterUnit, centred);
    Player* const tank = run.Tank.IsEmpty() ? nullptr : ObjectAccessor::GetPlayer(*owner, run.Tank);
    RunRow("pull", "area_hit", owner, run.Group, run.InstanceId).Str("role", MemberRole(owner))
        .UInt("spell", spell->Id).Bool("area", radius > 0.0f).Real("radius", radius)
        .Str("caster", casterUnit->GetName()).UInt("caster_entry", casterUnit->GetEntry()).Bool("pet", casterUnit != owner)
        .Str("target", creature->GetName()).UInt("entry", creature->GetEntry()).UInt("spawn_id", uint32(creature->GetSpawnId()))
        .Str("target_guid", creature->GetGUID().ToString()).Bool("in_combat", creature->IsInCombat()).UInt("miss", missCondition)
        .Real("caster_yd", casterUnit->GetExactDist(creature)).Real("tank_yd", tank ? tank->GetExactDist(creature) : -1.0f)
        .UInt("pull_n", run.Pulls).UInt("pack", uint32(run.Pack.size())).Emit();
}

bool BotDungeonMgr::AreaOpenAllowed(Player* bot, float x, float y, float z, float radius, char const* kind, uint32 spellId, bool log,
    Unit* caster, Unit* explicitTarget)
{
    if (!bot || radius <= 0.0f || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;
    Run& run = *entry;
    // The tank's own area spell is tested too, on the same terms: the pull's committed pack (`run.Pack`,
    // set in `Pull` before the tank engages) and whatever already fights the party are allowed - its opening Thunder
    // Clap on the pack goes - and a creature beside them that neither is refuses.
    if (run.Tank.IsEmpty())
        return true;
    Player* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    Group* const group = bot->GetGroup();
    if (!tank || !tank->IsAlive() || !tank->IsInWorld() || tank->GetMap() != bot->GetMap() || !group)
        return true;

    struct Check
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && IsFightableHostile(Bot, creature) && !creature->IsCritter();
        }
    } check{ bot };
    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    // The search covers the largest combat reach a creature is checked with below (Nek'zali's is 11 yd).
    Cell::VisitAllObjects(x, y, bot->GetMap(), searcher, radius + BOT_DUNGEON_AREA_OPEN_MARGIN + 30.0f);

    Creature* hit = nullptr;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        if (creature->GetExactDist(x, y, z) > radius + creature->GetCombatReach() + BOT_DUNGEON_AREA_OPEN_MARGIN)
            continue;
        // During a chained pull's gather a member's area spell takes only what fights the party: the chain's creatures
        // the tank has not reached are in the pack but would come for the member.
        bool const packCounts = !run.Chain.ChainGathering || bot->GetGUID() == run.Tank;
        if ((packCounts && std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end()) || FightsParty(creature, group))
            continue;
        if (PrePullOpenerWindow(run.Prep.PrePullBoss, run.Prep.PrePullStartMs, run.Prep.PrePullLandMs, creature->GetGUID(), getMSTime()))
            continue;
        if (caster && !AreaSelects(caster, sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID()), explicitTarget, creature))
            continue;
        hit = creature;
        break;
    }
    if (!hit)
        return true;
    if (!log)
        return false;

    uint32 const now = getMSTime();
    std::pair<uint32, uint32>& throttle = run.Gates.OpenRefusedBy[bot->GetGUID()];
    ++throttle.second;
    if (throttle.first && getMSTimeDiff(throttle.first, now) < BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
        return false;
    throttle.first = now ? now : 1;
    RunRow("pull", "open_refused", bot, run.Group, run.InstanceId).Str("kind", kind).Str("role", MemberRole(bot))
        .UInt("refused", throttle.second).UInt("pull_n", run.Pulls).UInt("spell", spellId).Real("radius", radius)
        .Str("target", hit->GetName()).UInt("entry", hit->GetEntry()).UInt("spawn_id", uint32(hit->GetSpawnId()))
        .Str("target_guid", hit->GetGUID().ToString()).Real("target_yd", hit->GetExactDist(x, y, z))
        .Real("tank_yd", tank->GetExactDist(hit)).Bool("in_pack", false).Bool("in_combat", hit->IsInCombat()).Emit();
    throttle.second = 0;
    return false;
}

bool BotDungeonMgr::OpenAllowed(Player* bot, Unit* target, char const* kind)
{
    if (!bot || !target || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;
    Creature* const creature = target->ToCreature();
    if (!creature || creature->IsPet() || creature->IsControlledByPlayer() || !creature->IsAlive() || !bot->IsValidAttackTarget(creature))
        return true;
    if (sBotLfgMgr->IsPartyTank(bot))
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;

    Run& run = *entry;
    if (run.Tank.IsEmpty() || run.Tank == bot->GetGUID())
        return true;
    Player* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    if (!tank || !tank->IsAlive() || !tank->IsInWorld() || tank->GetMap() != bot->GetMap())
        return true;

    // While the tank gathers a chained pull the members wait at its stop point and fight only what already fights the
    // party near it: a member's damage on a creature farther off draws nothing new, but its pet would run there.
    if (run.Chain.ChainGathering && !run.Pack.empty())
    {
        Group* const party = bot->GetGroup();
        float const reach = std::strcmp(kind, "pet") == 0 ? BOT_DUNGEON_CHAIN_PET_YD : BOT_DUNGEON_CHAIN_ASSIST_YD;
        return party && FightsParty(creature, party) && creature->GetExactDist2d(run.Chain.ChainWait) <= reach;
    }

    Group* const group = bot->GetGroup();
    if (!group || FightsParty(creature, group))
        return true;

    uint32 const now = getMSTime();
    // The pre-pull phase's openers are cast at its boss before the puller's pull lands.
    if (PrePullOpenerWindow(run.Prep.PrePullBoss, run.Prep.PrePullStartMs, run.Prep.PrePullLandMs, creature->GetGUID(), now))
        return true;

    std::pair<uint32, uint32>& throttle = run.Gates.OpenRefusedBy[bot->GetGUID()];
    ++throttle.second;
    if (throttle.first && getMSTimeDiff(throttle.first, now) < BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
        return false;
    throttle.first = now ? now : 1;

    RunRow("pull", "open_refused", bot, run.Group, run.InstanceId).Str("kind", kind).Str("role", MemberRole(bot))
        .UInt("refused", throttle.second).UInt("pull_n", run.Pulls).Str("target", creature->GetName())
        .UInt("entry", creature->GetEntry()).UInt("spawn_id", uint32(creature->GetSpawnId()))
        .Str("target_guid", creature->GetGUID().ToString()).Real("target_yd", bot->GetExactDist(creature))
        .Real("tank_yd", tank->GetExactDist(creature)).Bool("in_pack", std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
        .Bool("in_combat", creature->IsInCombat()).Emit();
    throttle.second = 0;
    return false;
}

void BotDungeonMgr::OpenOn(Player* bot, Unit* target, bool movementOverridden)
{
    if (!target || !target->IsAlive())
        return;

    // A mounted player cannot start an attack at all (`Unit::Attack` refuses:
    // "player cannot attack in mount state"), and the travel layer keeps a bot
    // mounted out of combat - the same dismount the assist makes.
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    if (bot->GetVictim() != target && !bot->Attack(target, !BotAI::StealthHoldsMelee(bot, target)))
        return;

    // As in the assist: `Attack` alone does not put the attacker *in combat*
    // with its victim, and the rotation's steps are gated on combat - a
    // puller that only auto-attacked would close in silently and cast
    // nothing on the way. Only within the pull range: a pack re-opened from
    // the entrance after a wipe would otherwise be pulled from across the
    // instance, and a boss puts the whole party in its fight at once.
    float const pullRange = std::max(0.0f, sBotConfig->Dungeon.PullRange);
    if (!bot->IsInCombatWith(target) && bot->IsWithinDistInMap(target, pullRange))
        bot->SetInCombatWith(target);

    BotAI::FaceForAction(bot, target);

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

    // Once the pack is fighting, the tank holds the fight at its hold spot instead of chasing into the
    // room.
    if (TankHoldsSpot(bot, target))
        return;

    // The approach spends a ready gap closer or leap (Wild Charge, Charge, Infernal Strike) on the way in.
    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "OpenOn") && BotAI::UsePullWalkAbility(bot, target))
        return;

    if (chase && chase->GetTarget() == target)
        return;

    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "OpenOn") && !BotSteer::SteerBeyondHorizon(bot, target, "dungeon_chase"))
        motion->MoveChase(target);
}

namespace
{
    // A boon: how close the user stands before it casts the form spell, the settle of the user's click cast (Den of
    // Nalorakk's Burn Incense, 4 s), the tries and the stall after which a spawn is given up.
    constexpr float BOT_DUNGEON_BOON_FORM_YARDS = 6.0f;
    constexpr uint32 BOT_DUNGEON_BOON_SETTLE_MS = 5000;
    constexpr uint32 BOT_DUNGEON_BOON_MAX_TRIES = 5;
    constexpr uint32 BOT_DUNGEON_BOON_STALL_MS = 90000;
    constexpr uint32 BOT_DUNGEON_BOON_WALK_MS = 3000;
    constexpr uint32 BOT_DUNGEON_BOON_RETRY_MS = 1500;
    // The use spell's reach (Burn Incense: Three Yards): the user stands this close to the creature before it clicks.
    constexpr float BOT_DUNGEON_BOON_USE_YARDS = 2.0f;

    /// Whether \a member meets the use of \a boon now: a gameobject has no conditions; a creature's spellclick row fits it
    /// (requirements against the live creature, when it is loaded, and the spellclick conditions).
    bool BoonMeets(BotDungeonMgr::DungeonBoon const& boon, Player* member, Creature* live)
    {
        if (boon.UseType != 2)
            return true;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(boon.Entry))
        {
            if (live && !info.IsFitToRequirements(member, live))
                continue;
            if (sConditionMgr->IsObjectMeetingSpellClickConditions(boon.Entry, info.spellId, member, live))
                return true;
        }
        return false;
    }

    /// Whether \a member can use \a boon: it meets the use now, or it knows the boon's form spell.
    bool BoonCanUse(BotDungeonMgr::DungeonBoon const& boon, Player* member, Creature* live)
    {
        return BoonMeets(boon, member, live) || (boon.FormSpell && member->HasSpell(boon.FormSpell));
    }

    /// The members of the run on \a bot's map that are alive, in the world and not crossing a link.
    template <typename Fn>
    void ForBoonMembers(Player* bot, Fn&& fn)
    {
        Group* const group = bot->GetGroup();
        if (!group)
            return;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMapId() != bot->GetMapId() || !member->IsAlive())
                continue;
            fn(member);
        }
    }
}

bool BotDungeonMgr::BoonEval(Player* bot, Run& run, BotGuideStep const& step, uint32 now, BoonTarget& out)
{
    if (step.Action != BotGuideAction::Kill || !run.Guided || bot->IsInCombat())
        return false;
    std::vector<DungeonBoon> const boons = CopyDungeonBoons(run.MapId);
    if (boons.empty())
        return false;
    Map* const map = bot->GetMap();
    if (!map)
        return false;

    std::vector<uint32> const entries = step.NpcEntries();
    for (DungeonBoon const& boon : boons)
    {
        if (boon.BossEntry != step.NpcId && std::find(entries.begin(), entries.end(), boon.BossEntry) == entries.end())
            continue;

        // Needed while a living member lacks the aura, or holds it under the refresh time.
        bool need = false;
        uint32 lacking = 0;
        ForBoonMembers(bot, [&](Player* member)
        {
            Aura const* const aura = member->GetAura(boon.Aura);
            if (!aura || (boon.RefreshS && aura->GetDuration() >= 0 && uint32(aura->GetDuration()) < boon.RefreshS * 1000))
            {
                need = true;
                ++lacking;
            }
        });
        if (!need)
            continue;

        uint64 const entryKey = (uint64(boon.UseType) << 56) | boon.Entry;
        auto built = run.Gates.BoonSpawns.find(entryKey);
        if (built == run.Gates.BoonSpawns.end())
        {
            std::vector<Run::GateState::GateSpawn> spawns;
            if (boon.UseType == 2)
            {
                for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
                    if (data.id == boon.Entry && data.mapId == run.MapId)
                        spawns.push_back({ (uint64(2) << 56) | spawnId, 2, boon.Entry, 0, data.spawnPoint.GetPositionX(), data.spawnPoint.GetPositionY(), data.spawnPoint.GetPositionZ() });
            }
            else
            {
                for (auto const& [spawnId, data] : sObjectMgr->GetAllGameObjectData())
                    if (data.id == boon.Entry && data.mapId == run.MapId)
                        spawns.push_back({ (uint64(1) << 56) | spawnId, 1, boon.Entry, 0, data.spawnPoint.GetPositionX(), data.spawnPoint.GetPositionY(), data.spawnPoint.GetPositionZ() });
            }
            built = run.Gates.BoonSpawns.emplace(entryKey, std::move(spawns)).first;
        }

        Run::GateState::GateSpawn const* pick = nullptr;
        Run::GateState::GateSpawn const* nearest = nullptr;
        float nearestYd = 0.0f;
        uint32 usable = 0;
        for (Run::GateState::GateSpawn const& sp : built->second)
        {
            if (run.Gates.BoonGaveUp.count(sp.Key))
                continue;
            uint64 const spawnId = sp.Key & 0xFFFFFFFFFFFFFFull;
            if (sp.Type == 2)
            {
                if (Creature* live = map->GetCreatureBySpawnId(spawnId))
                    if (!live->IsAlive() || !live->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
                        continue;
            }
            else if (GameObject* live = map->GetGameObjectBySpawnId(spawnId))
                if (!live->isSpawned() || live->HasFlag(GO_FLAG_NOT_SELECTABLE))
                    continue;
            ++usable;
            if (sp.Key == run.Gates.BoonCur)
                pick = &sp;
            float const yd = std::hypot(sp.X - bot->GetPositionX(), sp.Y - bot->GetPositionY());
            if (!nearest || yd < nearestYd)
            {
                nearest = &sp;
                nearestYd = yd;
            }
        }
        if (!pick)
            pick = nearest;
        if (!pick)
            continue;

        // A member able to use it: else the party is not walked to it.
        Creature* const live = pick->Type == 2 ? map->GetCreatureBySpawnId(pick->Key & 0xFFFFFFFFFFFFFFull) : nullptr;
        bool able = false;
        ForBoonMembers(bot, [&](Player* member)
        {
            if (BotRunRef::OfBot(member->GetGUID()).Member() && BoonCanUse(boon, member, live))
                able = true;
        });
        if (!able)
        {
            if (run.Gates.BoonLogged.insert(entryKey).second)
                RunRow("boon", "skip", bot, run.Group, run.InstanceId).UInt("boss", boon.BossEntry).UInt("use_entry", boon.Entry)
                    .UInt("aura", boon.Aura).Str("reason", "none_can_use").Emit();
            continue;
        }

        if (run.Gates.BoonCur != pick->Key)
        {
            run.Gates.BoonCur = pick->Key;
            run.Gates.BoonBest = std::hypot(pick->X - bot->GetPositionX(), pick->Y - bot->GetPositionY());
            run.Gates.BoonBestMs = now ? now : 1;
            RunRow("boon", "pick", bot, run.Group, run.InstanceId).UInt("boss", boon.BossEntry).UInt("use_entry", boon.Entry)
                .UInt("spawn", pick->Key & 0xFFFFFFFFFFFFFFull).UInt("aura", boon.Aura).UInt("refresh_s", boon.RefreshS)
                .UInt("lacking", lacking).UInt("usable", usable).Real("yd", run.Gates.BoonBest).Emit();
        }
        else
        {
            float const yd = std::hypot(pick->X - bot->GetPositionX(), pick->Y - bot->GetPositionY());
            // The clock runs only over consecutive ticks the boon acts in: the route's pulls and fights in between
            // do not spend it.
            bool const crossing = IsCrossing(bot) || now < run.Gates.BoonSettleMs || !run.Gates.BoonActMs
                || getMSTimeDiff(run.Gates.BoonActMs, now) > 2000;
            if (yd < run.Gates.BoonBest - 1.0f || crossing)
            {
                run.Gates.BoonBest = std::min(yd, run.Gates.BoonBest);
                run.Gates.BoonBestMs = now ? now : 1;
            }
            else if (yd > BOT_DUNGEON_GATE_ARRIVE_YARDS && getMSTimeDiff(run.Gates.BoonBestMs, now) >= BOT_DUNGEON_BOON_STALL_MS)
            {
                run.Gates.BoonGaveUp.insert(pick->Key);
                run.Gates.BoonCur = 0;
                RunRow("boon", "use", bot, run.Group, run.InstanceId).Str("result", "gave_up").Str("reason", "stalled")
                    .UInt("boss", boon.BossEntry).UInt("use_entry", boon.Entry).UInt("spawn", pick->Key & 0xFFFFFFFFFFFFFFull)
                    .Real("best_yd", run.Gates.BoonBest).Emit();
                return BoonEval(bot, run, step, now, out);
            }
        }

        run.Walk.GuideProgressMs = now;
        run.Walk.GuideStepMs = now;
        out.Boon = boon;
        out.Spawn = *pick;
        out.Arrived = std::hypot(pick->X - bot->GetPositionX(), pick->Y - bot->GetPositionY()) <= BOT_DUNGEON_GATE_ARRIVE_YARDS;
        return true;
    }
    return false;
}

bool BotDungeonMgr::BoonAct(Player* bot, Run& run, BoonTarget const& boon, uint32 now, bool movementOverridden)
{
    run.Gates.BoonActMs = now ? now : 1;
    if (IsCrossing(bot))
        return true;
    Run::GateState::GateSpawn const& sp = boon.Spawn;
    uint64 const spawnId = sp.Key & 0xFFFFFFFFFFFFFFull;

    if (now < run.Gates.BoonSettleMs)
    {
        // The click's cast breaks on movement: its user stands until the cast ends.
        HoldAnchor(bot, movementOverridden);
        if (Player* const user = ObjectAccessor::GetPlayer(*bot, run.Gates.BoonUser))
            if (!user->IsInCombat() && user->HasUnitState(UNIT_STATE_CASTING))
            {
                if (BotAI* const ai = dynamic_cast<BotAI*>(user->GetAI()))
                    ai->ClaimMove(MoveOwner::Run, "dungeon_boon_cast", getMSTime() + 1000);
                user->GetMotionMaster()->MoveIdle();
                user->StopMoving();
            }
        return true;
    }

    if (!boon.Arrived)
    {
        if (movementOverridden)
            return true;
        if (TryNavLinkCross(bot, sp.X, sp.Y, sp.Z, "boon"))
            return true;
        if (TryNavLinkApproach(bot, sp.X, sp.Y, sp.Z, "boon"))
            return true;
        if (DungeonMoveNeedsIssue(bot) || !run.Gates.BoonMoveMs || getMSTimeDiff(run.Gates.BoonMoveMs, now) >= 2000)
        {
            run.Gates.BoonMoveMs = now ? now : 1;
            if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_boon"))
                BotSteer::MoveTo(bot, sp.X, sp.Y, sp.Z, "dungeon_boon");
        }
        return true;
    }

    HoldAnchor(bot, movementOverridden);
    if (run.Gates.BoonTryMs && getMSTimeDiff(run.Gates.BoonTryMs, now) < 250)
        return true;
    run.Gates.BoonTryMs = now ? now : 1;

    Map* const map = bot->GetMap();
    Creature* const live = sp.Type == 2 && map ? map->GetCreatureBySpawnId(spawnId) : nullptr;

    // The user: the member nearest the spawn that meets the use now, else the nearest that knows the form spell.
    Player* user = nullptr;
    bool userMeets = false;
    float best = 0.0f;
    ForBoonMembers(bot, [&](Player* member)
    {
        if (IsCrossing(member) || member->IsInCombat() || !BotRunRef::OfBot(member->GetGUID()).Member())
            return;
        bool const meets = BoonMeets(boon.Boon, member, live);
        if (!meets && !(boon.Boon.FormSpell && member->HasSpell(boon.Boon.FormSpell)))
            return;
        float const d = std::hypot(sp.X - member->GetPositionX(), sp.Y - member->GetPositionY());
        if (!user || (meets && !userMeets) || (meets == userMeets && d < best))
        {
            user = member;
            userMeets = meets;
            best = d;
        }
    });
    if (!user)
        return true;

    auto row = [&](char const* result)
    {
        BotEvent ev = RunRow("boon", "use", user, run.Group, run.InstanceId);
        ev.Str("result", result).UInt("boss", boon.Boon.BossEntry).Str("use_type", sp.Type == 1 ? "gameobject" : "creature")
            .UInt("use_entry", boon.Boon.Entry).UInt("spawn", spawnId).UInt("aura", boon.Boon.Aura);
        return ev;
    };
    auto walkUser = [&](float x, float y, float z)
    {
        if (BotAI* const ai = dynamic_cast<BotAI*>(user->GetAI()))
            ai->ClaimMove(MoveOwner::Run, "dungeon_boon_use", getMSTime() + BOT_DUNGEON_BOON_WALK_MS);
        BotSteer::MoveTo(user, x, y, z, "dungeon_boon_use");
    };

    if (!userMeets)
    {
        // The user takes the boon's form at the spawn (its own rotation may leave the form on the walk there).
        float const yd = std::hypot(sp.X - user->GetPositionX(), sp.Y - user->GetPositionY());
        if (yd > BOT_DUNGEON_BOON_FORM_YARDS)
        {
            walkUser(sp.X, sp.Y, sp.Z);
            return true;
        }
        if (user->HasUnitState(UNIT_STATE_CASTING))
            return true;
        SpellCastResult const r = user->CastSpell(user, boon.Boon.FormSpell, CastSpellExtraArgs(TRIGGERED_NONE));
        row("form").UInt("form_spell", boon.Boon.FormSpell).UInt("cast_result", uint32(r)).Emit();
        return true;
    }

    // The use spell reaches a few yards: the user walks up to the creature first.
    if (live && user->GetExactDist2d(live) > BOT_DUNGEON_BOON_USE_YARDS)
    {
        walkUser(live->GetPositionX(), live->GetPositionY(), live->GetPositionZ());
        return true;
    }
    if (user->isMoving())
    {
        user->StopMoving();
        return true;
    }

    BotTravelMgr::PlanHop plan;
    plan.Kind = sp.Type == 1 ? 1 : 2;
    plan.HasSrc = true;
    plan.Src = WorldLocation(run.MapId, sp.X, sp.Y, sp.Z, 0.0f);
    plan.RefType = sp.Type == 1 ? 2 : 1;
    plan.RefId = boon.Boon.Entry;
    plan.Title = "dungeon boon use";
    WorldLocation walkTo;
    float walkArrive = 0.0f;
    std::string summary;
    BotTravelMgr::HopFailReason reason = BotTravelMgr::HopFailReason::None;
    BotTravelMgr::HopOutcome const outcome = sBotTravelMgr->ExecutePlanHop(user, plan, walkTo, walkArrive, summary, reason);
    if (outcome == BotTravelMgr::HopOutcome::Wait)
        return true;
    if (outcome == BotTravelMgr::HopOutcome::Walk)
    {
        walkUser(walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ());
        return true;
    }
    uint32 const tries = ++run.Gates.BoonTries[sp.Key];
    if (outcome == BotTravelMgr::HopOutcome::Executed)
    {
        run.Gates.BoonUser = user->GetGUID();
        run.Gates.BoonSettleMs = now + BOT_DUNGEON_BOON_SETTLE_MS;
        row("used").UInt("tries", tries).Str("summary", summary).Emit();
    }
    else
    {
        run.Gates.BoonSettleMs = now + BOT_DUNGEON_BOON_RETRY_MS;
        row("refused").Str("reason", BotTravelMgr::HopFailReasonName(reason)).UInt("tries", tries).Str("summary", summary)
            .Real("yd", live ? user->GetExactDist2d(live) : -1.0f).Emit();
    }
    if (tries >= BOT_DUNGEON_BOON_MAX_TRIES)
    {
        run.Gates.BoonGaveUp.insert(sp.Key);
        run.Gates.BoonCur = 0;
        row("gave_up").UInt("tries", tries).Emit();
    }
    return true;
}
