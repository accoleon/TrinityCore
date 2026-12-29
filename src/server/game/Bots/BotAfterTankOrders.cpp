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

#include "BotAfterTankOrders.h"
#include "BotAI.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotPullChainOrders.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include <algorithm>
#include <array>

namespace Rules = BotAfterTankRules;

namespace
{
    /// Written once at boot, read by every map thread.
    std::vector<uint32> g_dropSpells;
    std::vector<uint32> g_pushSpells;

    // The way out is looked for this often, over at most this many of the cleared route's points back.
    constexpr uint32 STEP_MS = 400;
    constexpr std::size_t STEP_POINTS = 8;
    // The member stays this near the fight: the healer's reach.
    constexpr float STEP_MAX_YD = 38.0f;
    // The armor's part of a hit is read with a hit of this size.
    constexpr uint32 ARMOR_PROBE = 10000;

    /// The living creatures that fight \a member's group.
    std::vector<Creature*> FightOf(Player* member)
    {
        std::vector<Creature*> out;
        for (Unit* const unit : BotAI::PartyFightEnemies(member))
            if (Creature* const creature = unit->ToCreature(); creature && !creature->IsControlledByPlayer())
                out.push_back(creature);
        return out;
    }

    bool Ready(Player const* member, uint32 spell)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!info || !member->HasSpell(spell) || !member->GetSpellHistory()->IsReady(info))
            return false;
        for (SpellPowerCost const& price : info->CalcPowerCost(member, info->GetSchoolMask()))
            if (price.Amount > 0 && member->GetPower(price.Power) < price.Amount)
                return false;
        return true;
    }

    uint32 ReadyDrop(Player const* member)
    {
        for (uint32 const spell : g_dropSpells)
            if (Ready(member, spell))
                return spell;
        return 0;
    }

    std::vector<BotDefensivePlan::Defensive> DefensivesOf(Player* member)
    {
        BotRotationDsl::Program const* const program = BotRotationDetail::RotationProgramOf(member);
        if (!program)
            return {};
        return BotRotationDetail::OwnDefensivesOf(member, BotRotationDetail::SelfDeadlySpellsOf(*program), GameTime::GetGameTimeMS());
    }
}

void BotAfterTankOrders::LoadSpells()
{
    g_dropSpells.clear();
    g_pushSpells.clear();
    if (QueryResult result = CharacterDatabase.Query("SELECT spell_id, kind FROM bot_peel_spell ORDER BY spell_id"))
        do
        {
            Field* const fields = result->Fetch();
            uint32 const spell = fields[0].GetUInt32();
            if (!sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE))
            {
                TC_LOG_ERROR("bots", "bot_peel_spell: spell {} does not exist, row skipped", spell);
                continue;
            }
            (fields[1].GetStringView() == "drop" ? g_dropSpells : g_pushSpells).push_back(spell);
        } while (result->NextRow());
    TC_LOG_INFO("server.loading", ">> Loaded {} bot peel spells", g_dropSpells.size() + g_pushSpells.size());
}

std::vector<uint32> const& BotAfterTankOrders::DropSpells() { return g_dropSpells; }
std::vector<uint32> const& BotAfterTankOrders::PushSpells() { return g_pushSpells; }

float BotAfterTankOrders::FightLeftSec(BotInstanceController& controller, ObjectGuid group)
{
    auto const found = controller.AfterTankState().Parties.find(group);
    return found == controller.AfterTankState().Parties.end() ? -1.0f : found->second.LeftSec;
}

bool BotAfterTankOrders::LetsGo(Player const* bot)
{
    Group const* const group = bot->GetGroup();
    if (!group || !bot->IsInCombat())
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    auto const found = controller->AfterTankState().Parties.find(group->GetGUID());
    return found != controller->AfterTankState().Parties.end() && found->second.LetsGo;
}

void BotAfterTankOrders::Plan(BotInstanceController& controller, Map* map)
{
    uint32 const now = getMSTime();
    State& state = controller.AfterTankState();
    std::vector<ObjectGuid> const groups = controller.RunGroups();
    std::erase_if(state.Parties, [&](auto const& entry) { return std::find(groups.begin(), groups.end(), entry.first) == groups.end(); });
    InstanceScript* const script = map->ToInstanceMap() ? map->ToInstanceMap()->GetInstanceScript() : nullptr;
    for (ObjectGuid const& groupGuid : groups)
    {
        Run* const run = controller.FindRun(groupGuid);
        Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
        if (!run || !group)
            continue;
        Party& party = state.Parties[groupGuid];

        std::vector<Player*> members;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map)
                members.push_back(member);
        uint32 living = 0;
        bool tankLives = false, tankDead = false, healerLives = false;
        for (Player* const member : members)
        {
            bool const tank = sBotLfgMgr->IsPartyTank(member);
            if (!member->IsAlive())
            {
                tankDead = tankDead || tank;
                party.Dead.insert(member->GetGUID());
                party.RaisedMs.erase(member->GetGUID());
                continue;
            }
            ++living;
            tankLives = tankLives || tank;
            healerLives = healerLives || sBotRotationMgr->IsPartyHealer(member);
            if (party.Dead.erase(member->GetGUID()))
                party.RaisedMs[member->GetGUID()] = now ? now : 1;
        }

        // The fight's pace: what its creatures lost since the last look.
        std::vector<Creature*> const fight = members.empty() ? std::vector<Creature*>() : FightOf(members.front());
        float health = 0.0f, lost = 0.0f;
        std::map<ObjectGuid, uint64> seen;
        for (Creature const* const creature : fight)
        {
            seen[creature->GetGUID()] = creature->GetHealth();
            health += float(creature->GetHealth());
        }
        // Nobody of the party is on the map: what its creatures lost cannot be read.
        if (members.empty())
            party.Health.clear();
        for (auto const& [guid, was] : party.Health)
        {
            auto const found = seen.find(guid);
            if (found != seen.end() ? found->second < was : !ObjectAccessor::GetCreature(*members.front(), guid)
                || !ObjectAccessor::GetCreature(*members.front(), guid)->IsAlive())
                lost += float(was - (found != seen.end() ? found->second : 0));
        }
        if (fight.empty())
            party.Pace = {};
        else if (party.HealthMs && !party.Health.empty())
            party.Pace.Note(lost, getMSTimeDiff(party.HealthMs, now) / 1000.0f);
        party.Health = std::move(seen);
        party.HealthMs = now;
        party.LeftSec = fight.empty() ? -1.0f : party.Pace.LeftSec(health);

        if (living != 1 || fight.empty())
        {
            party.AloneMs = 0;
            party.LetsGo = false;
        }
        else
        {
            if (!party.AloneMs)
                party.AloneMs = now ? now : 1;
            Rules::Hope last;
            last.Members = uint32(members.size());
            last.Living = living;
            last.FightLeftSec = party.LeftSec;
            for (Player* const member : members)
                if (!member->IsAlive())
                    last.Raise = last.Raise || member->IsResurrectRequested() || controller.BattleResLane().OpenOrderOn(member->GetGUID());
                else if (uint32 const battleRes = sBotRotationMgr->BattleResSpellOf(member))
                    last.Raise = last.Raise || (Ready(member, battleRes) && script && script->GetCombatResurrectionCharges() > 0);
            if (party.LetsGo)
                party.LetsGo = Rules::LastStillLetsGo(last, script && script->IsEncounterInProgress());
            else if (Rules::LastLetsGo(last, script && script->IsEncounterInProgress(), getMSTimeDiff(party.AloneMs, now)))
            {
                party.LetsGo = true;
                BotEvent("Group", "controller", "last_lets_go").By("framework").UInt("alone_ms", getMSTimeDiff(party.AloneMs, now))
                    .Real("fight_left_s", party.LeftSec).UInt("instance_id", map->GetInstanceId()).Emit();
            }
        }

        if (tankLives || !tankDead || !living || fight.empty() || run->Wipe || run->Ending)
        {
            if (party.SinceMs)
                BotEvent("Group", "controller", "after_tank_end").By("framework").Str("why", tankLives ? "tank_stands" : !living ? "nobody_lives"
                    : fight.empty() ? "fight_over" : run->Wipe ? "wipe" : "ended").UInt("after_ms", getMSTimeDiff(party.SinceMs, now))
                    .UInt("living", living).UInt("creatures", uint32(fight.size())).UInt("instance_id", map->GetInstanceId()).Emit();
            party.SinceMs = 0;
            party.Holder.Clear();
            party.Orders.clear();
            continue;
        }
        if (!party.SinceMs)
            party.SinceMs = now ? now : 1;

        BotBattleResPlan::Lane lane = controller.BattleResLane();
        bool raiseOpen = false, carrier = false;
        std::vector<Rules::Member> facts;
        int32 current = -1;
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            Player* const member = members[i];
            Rules::Member m;
            m.Alive = member->IsAlive() && sBotMgr->IsBotLoggedIn(member->GetGUID());
            raiseOpen = raiseOpen || (!member->IsAlive() && (member->IsResurrectRequested() || lane.OpenOrderOn(member->GetGUID())));
            if (m.Alive)
            {
                m.Healer = sBotRotationMgr->IsPartyHealer(member);
                m.Melee = BotAI::ResolveCombatPosture(member) == BotAI::CombatPosture::Melee;
                for (BotOrder::Order const& order : lane.Orders())
                    m.Raiser = m.Raiser || (order.Bot == member->GetGUID() && BotOrder::IsOpen(order.State)
                        && (BotOrder::IsUnfired(order.State) || member->IsNonMeleeSpellCast(false)));
                if (uint32 const battleRes = sBotRotationMgr->BattleResSpellOf(member))
                    carrier = carrier || Ready(member, battleRes);
                for (BotDefensivePlan::Defensive const& own : DefensivesOf(member))
                    m.Defensive = m.Defensive || !own.ReadyInMs || own.StandsUntilMs;
                m.Drops = ReadyDrop(member) != 0;
                Creature* hitter = nullptr;
                for (Creature* const creature : fight)
                {
                    if (creature->IsSessile())
                        continue;
                    m.NearestYd = std::min(m.NearestYd, creature->GetExactDist2d(member));
                    m.OnIt += creature->GetVictim() == member ? 1 : 0;
                    hitter = creature;
                }
                uint32 const taken = hitter ? Unit::CalcArmorReducedDamage(hitter, member, ARMOR_PROBE, nullptr, BASE_ATTACK) : ARMOR_PROBE;
                m.Toughness = float(member->GetHealth()) * float(ARMOR_PROBE) / float(std::max<uint32>(1, taken));
                if (auto const order = party.Orders.find(member->GetGUID()); order != party.Orders.end())
                    m.Out = order->second.Out;
                if (member->GetGUID() == party.Holder)
                    current = int32(i);
            }
            facts.push_back(m);
        }

        Rules::Hope hope;
        hope.Members = uint32(members.size());
        hope.Living = living;
        hope.HealerLives = healerLives;
        hope.Raise = raiseOpen || (carrier && script && script->GetCombatResurrectionCharges() > 0);
        hope.FightLeftSec = party.LeftSec;
        if (Rules::CallsWipe(hope) && !run->WipeWatch.Called)
        {
            run->WipeWatch.Called = true;
            BotEvent("Group", "controller", "after_tank_wipe").By("framework").UInt("after_ms", getMSTimeDiff(party.SinceMs, now)).UInt("living", living)
                .UInt("creatures", uint32(fight.size())).Real("fight_left_s", party.LeftSec).UInt("instance_id", map->GetInstanceId()).Emit();
        }

        int32 const holder = Rules::HolderOf(facts, current);
        party.Holder = holder >= 0 ? members[holder]->GetGUID() : ObjectGuid::Empty;
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            Rules::Task const task = Rules::TaskOf(facts[i], int32(i) == holder, holder >= 0 && int32(i) != holder);
            Order& order = party.Orders[members[i]->GetGUID()];
            order.OnIt = facts[i].OnIt;
            order.Out = task == Rules::Task::Away;
            if (order.Task == task)
                continue;
            order.Task = task;
            order.SinceMs = now;
            if (task != Rules::Task::None)
                BotEvent("Group", "controller", "after_tank").Bot(members[i]).By("framework").Str("task", Rules::TaskName(task))
                    .UInt("after_ms", getMSTimeDiff(party.SinceMs, now)).UInt("on_it", facts[i].OnIt).Real("nearest_yd", facts[i].NearestYd)
                    .Bool("defensive", facts[i].Defensive).Bool("drops", facts[i].Drops).Real("hp_pct", members[i]->GetHealthPct())
                    .UInt("living", living).UInt("creatures", uint32(fight.size())).Real("fight_left_s", party.LeftSec)
                    .UInt("charges", script ? script->GetCombatResurrectionCharges() : 0).UInt("instance_id", map->GetInstanceId()).Emit();
        }
    }
}

void BotAfterTankOrders::Act(Player* bot)
{
    if (!bot->IsAlive())
        return;
    uint32 const now = getMSTime();
    Rules::Task task = Rules::Task::None;
    uint32 onIt = 0, raisedMs = 0;
    {
        Group const* const group = bot->GetGroup();
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!group || !controller)
            return;
        auto const party = controller->AfterTankState().Parties.find(group->GetGUID());
        if (party == controller->AfterTankState().Parties.end())
            return;
        if (auto const order = party->second.Orders.find(bot->GetGUID()); order != party->second.Orders.end())
        {
            task = order->second.Task;
            onIt = order->second.OnIt;
        }
        if (auto const raised = party->second.RaisedMs.find(bot->GetGUID()); raised != party->second.RaisedMs.end())
        {
            raisedMs = raised->second;
            if (getMSTimeDiff(raisedMs, now) > Rules::RAISED_MS)
            {
                party->second.RaisedMs.erase(raised);
                raisedMs = 0;
            }
        }
    }
    if (task == Rules::Task::None && !raisedMs)
        return;
    if (bot->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
        return;

    if (raisedMs && task == Rules::Task::None)
    {
        float nearest = 100.0f;
        for (Creature const* const creature : FightOf(bot))
            if (!creature->IsSessile())
            {
                nearest = std::min(nearest, creature->GetExactDist2d(bot));
                onIt += creature->GetVictim() == bot ? 1 : 0;
            }
        if (!Rules::RaisedShields(getMSTimeDiff(raisedMs, now), sBotLfgMgr->IsPartyTank(bot), onIt, nearest, bot->GetHealthPct()))
            return;
        onIt = std::max<uint32>(onIt, 1);
    }

    auto const cast = [&](uint32 spell, char const* what)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!info || BotAI::GlobalCooldownBars(bot, info))
            return;
        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            result = sBotRotationMgr->CastOrdered(bot, bot, info, "after_tank");
        }
        if (result == SPELL_CAST_OK)
            BotEvent("Combat", "rotation", "after_tank_cast").Bot(bot).Str("what", what).Str("task", Rules::TaskName(task)).UInt("spell", spell)
                .UInt("on_it", onIt).Bool("raised", raisedMs != 0).Real("hp_pct", bot->GetHealthPct()).Emit();
    };

    if (task == Rules::Task::Drop)
    {
        if (uint32 const spell = ReadyDrop(bot); spell && !bot->IsNonMeleeSpellCast(false))
            cast(spell, "drop");
        return;
    }
    BotDefensivePlan::Defensive const* pick = nullptr;
    std::vector<BotDefensivePlan::Defensive> const own = DefensivesOf(bot);
    bool stands = false;
    for (BotDefensivePlan::Defensive const& defensive : own)
    {
        stands = stands || defensive.StandsUntilMs;
        if (!defensive.ReadyInMs && (!pick || defensive.RecoveryMs < pick->RecoveryMs))
            pick = &defensive;
    }
    if (pick && Rules::Shields(onIt, stands))
        cast(pick->Spell, "defensive");
}

bool BotAfterTankOrders::Step(BotInstanceController& controller, Player* bot, Run& run)
{
    auto const party = controller.AfterTankState().Parties.find(run.Group);
    if (party == controller.AfterTankState().Parties.end() || !party->second.SinceMs)
        return false;
    auto const found = party->second.Orders.find(bot->GetGUID());
    if (found == party->second.Orders.end() || found->second.Task != Rules::Task::Away)
        return false;
    // A boss encounter's own orders place its members.
    if (InstanceScript const* const script = bot->GetInstanceScript(); script && script->IsEncounterInProgress())
        return false;
    Order& order = found->second;
    uint32 const now = getMSTime();
    if (order.StepMs && getMSTimeDiff(order.StepMs, now) < STEP_MS)
        return order.Steps;
    order.StepMs = now ? now : 1;
    order.Steps = false;

    std::vector<std::array<float, 3>> const& route = run.Recovery.Route;
    if (route.empty())
        return false;
    std::vector<Creature*> const fight = FightOf(bot);
    auto const nearestTo = [&](float x, float y)
    {
        float yd = 100.0f;
        for (Creature const* const creature : fight)
            if (!creature->IsSessile())
                yd = std::min(yd, creature->GetExactDist2d(x, y));
        return yd;
    };
    float const hereYd = nearestTo(bot->GetPositionX(), bot->GetPositionY());
    if (hereYd >= Rules::AWAY_CLEAR_YD)
        return order.Steps = true;

    std::size_t at = 0;
    for (std::size_t i = 1; i < route.size(); ++i)
        if (bot->GetExactDistSq(route[i][0], route[i][1], route[i][2]) < bot->GetExactDistSq(route[at][0], route[at][1], route[at][2]))
            at = i;
    Player const* const holder = ObjectAccessor::GetPlayer(*bot, party->second.Holder);
    std::size_t best = route.size();
    float bestYd = hereYd;
    for (std::size_t back = 0; back <= std::min(at, STEP_POINTS); ++back)
    {
        std::array<float, 3> const& point = route[at - back];
        if (holder && holder != bot && holder->GetExactDist2d(point[0], point[1]) > STEP_MAX_YD)
            continue;
        float const yd = nearestTo(point[0], point[1]);
        if (yd <= bestYd || !BotPullChainOrders::PointClear(bot, run, point[0], point[1], point[2]))
            continue;
        best = at - back;
        bestYd = yd;
        if (yd >= Rules::AWAY_CLEAR_YD)
            break;
    }
    if (best == route.size() || !BotAI::MayMoveBot(bot, MoveOwner::Run, "after_tank_away"))
        return false;
    bot->GetMotionMaster()->MovePoint(0, route[best][0], route[best][1], route[best][2], true);
    return order.Steps = true;
}

bool BotAfterTankOrders::KeepsRaise(Player* bot, SpellInfo const* cast)
{
    Group const* const group = bot->GetGroup();
    if (!group || !bot->IsInCombat() || bot->GetHealthPct() < BotBattleResRules::KEY_LOW_PCT)
        return false;
    bool dead = false;
    for (GroupReference const& reference : group->GetMembers())
        dead = dead || (reference.GetSource() && !reference.GetSource()->IsAlive() && reference.GetSource()->IsInMap(bot));
    if (!dead)
        return false;
    uint32 const raise = sBotRotationMgr->BattleResSpellOf(bot);
    SpellInfo const* const info = raise && raise != cast->Id ? sSpellMgr->GetSpellInfo(raise, DIFFICULTY_NONE) : nullptr;
    if (!info)
        return false;
    std::vector<SpellPowerCost> const spends = cast->CalcPowerCost(bot, cast->GetSchoolMask());
    bool shared = false;
    for (SpellPowerCost const& cost : info->CalcPowerCost(bot, info->GetSchoolMask()))
        for (SpellPowerCost const& spend : spends)
            shared = shared || (spend.Power == cost.Power && cost.Amount > 0 && spend.Amount > 0
                && int32(bot->GetPower(cost.Power)) - spend.Amount < cost.Amount);
    if (!shared)
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    return controller && controller->BattleResLane().AcceptedOrderOf(bot->GetGUID());
}

bool BotAfterTankOrders::StepToCorpse(BotInstanceController& controller, Player* bot, Run const& run)
{
    std::map<ObjectGuid, BotBattleResPlan::Approach> const& approaches = controller.BattleResLane().Own().Approaches;
    auto const own = approaches.find(bot->GetGUID());
    if (own == approaches.end() || !own->second.Walks || !BotPullChainOrders::PointClear(bot, run, own->second.X, own->second.Y, own->second.Z))
        return false;
    if (bot->IsNonMeleeSpellCast(false))
        return true;
    BotBattleResPlan::Approach const& to = own->second;
    if (bot->GetExactDist2d(to.X, to.Y) <= 1.0f || (bot->isMoving() && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE
        && bot->movespline->FinalDestination().x == to.X && bot->movespline->FinalDestination().y == to.Y))
        return true;
    if (!BotAI::MayMoveBot(bot, MoveOwner::Run, "raise_walk"))
        return false;
    bot->GetMotionMaster()->MovePoint(0, to.X, to.Y, to.Z, true);
    return true;
}
