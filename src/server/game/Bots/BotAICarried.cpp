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

#include "BotAIInternal.h"
#include "AreaTriggerDataStore.h"
#include "AreaTriggerTemplate.h"
#include "BotAI.h"
#include "BotChargePlan.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotOrderEmit.h"
#include "BotPerf.h"
#include "BotPlaceOrders.h"
#include "BotEncounterCover.h"
#include "BotPositionOrders.h"
#include "BotPositionPlanner.h"
#include "BotRotationMgr.h"
#include "BotTravelMgr.h"
#include "BotTurn.h"

namespace
{
    /// One party's charge plan (`BotChargePlan::PlanCharges`), made by the first member to ask and read by the others until it is
    /// CHARGE_PLAN_TTL_MS old, so every member works from the same orders.
    struct ChargePlan
    {
        int64 MadeMs = 0;
        BotChargePlan::Plan Plan;
        std::vector<BotChargePlan::Runner> Runners;
        std::vector<BotChargePlan::Member> Members;
        GuidSet Ran;                    // the creatures that have run since the summoner's aura went up: each runs once
        std::unordered_map<ObjectGuid, BotHazard::EscapeShape> Homes;   // the reach round where each stood before it ran: it may go back
        int64 LastStartMs = 0;          // the last one's start, and the time between the last two
        float GapSec = CHARGE_GAP_SEC;
        std::unordered_map<ObjectGuid, int64> HitMs;    // when each member last took one
        uint32 LoggedSignature = 0;     // the block_plan line's inputs last logged

        static constexpr float CHARGE_GAP_SEC = 1.0f;
    };

    /// Why the creatures of a charge row are or are not runners (the block_plan line).
    struct ChargeScan
    {
        uint32 Listed = 0;
        uint32 Moving = 0;
        uint32 Prepared = 0;            // still, the summoner's power at the row's mark, its aura not up
        uint32 Waiting = 0;             // still while the summoner has the aura, and it has not run yet
        bool AuraUp = false;            // a summoner carries the row's aura
        ObjectGuid Summoner;
        std::vector<BotChargePlan::Runner> Runners;
        std::vector<BotHazard::EscapeShape> KeepOut;    // the still creatures' reach
    };

    constexpr int64 CHARGE_PLAN_TTL_MS = 250;
    constexpr float CHARGE_SCAN_RANGE = 100.0f;
    constexpr float CHARGE_TARGET_RANGE = 150.0f;
    constexpr float CHARGE_MEMBER_RANGE = 80.0f;
    constexpr float CHARGE_HEAL_RANGE_MARGIN = 3.0f;
    constexpr float CHARGE_FOE_RANGE_MARGIN = 1.0f;

    std::mutex g_chargePlanLock;
    std::unordered_map<ObjectGuid, ChargePlan> g_chargePlans;   // by group

    /// The radius of the area trigger \a areaSpell leaves on the ground; 0 when it leaves none.
    float LeftGroundYd(uint32 areaSpell)
    {
        float yd = 0.0f;
        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(areaSpell, DIFFICULTY_NONE))
            for (SpellEffectInfo const& effect : info->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER) || effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER_2))
                    if (AreaTriggerCreateProperties const* const area = sAreaTriggerDataStore->GetAreaTriggerCreateProperties({ uint32(effect.MiscValue), false }))
                        yd = std::max(yd, area->Shape.GetMaxSearchRadius());
        return yd;
    }

    /// The places the creatures \a bot fights summon creatures killed first at: the first summon group of each (`creature_summon_groups`).
    std::vector<Position> KillFirstPlaces(Player const* bot)
    {
        std::vector<Position> places;
        for (auto const& [guid, combat] : bot->GetCombatManager().GetPvECombatRefs())
            if (Creature const* const creature = combat->GetOther(bot)->ToCreature(); creature && creature->IsAlive())
                if (std::vector<TempSummonData> const* const group = sObjectMgr->GetSummonGroup(creature->GetEntry(), SUMMONER_TYPE_CREATURE, 0))
                    for (TempSummonData const& summon : *group)
                        if (BotInstanceController::IsKillFirst(bot->GetMapId(), summon.entry))
                            places.push_back(summon.pos);
        return places;
    }

    Unit* SummonerOf(Creature* creature)
    {
        TempSummon* const summon = creature ? creature->ToTempSummon() : nullptr;
        return summon ? summon->GetSummonerUnit() : nullptr;
    }

    /// Whether the party's tank can leave what it holds to block a charge \a summoner sends: that one swings at nobody (a boss that stands
    /// still through its charge phase). What else swings at the tank follows it to the target and does not hold it.
    bool TankFreeToBlock(Unit const* summoner)
    {
        Creature const* const sender = summoner ? summoner->ToCreature() : nullptr;
        return !sender || !sender->CanMelee();
    }

    /// The charge row's creatures around \a bot: those that run while their summoner carries the row's aura, and the still ones
    /// whose turn comes, the oldest first.
    ChargeScan CollectChargeRunners(Player* bot, GuidSet const& ran, std::unordered_map<ObjectGuid, BotHazard::EscapeShape>& homes)
    {
        ChargeScan scan;
        std::list<Creature*> creatures;
        for (uint32 const entry : BotHazard::GetCreatureChargeEntries())
            bot->GetCreatureListWithEntryInGrid(creatures, entry, CHARGE_SCAN_RANGE);
        creatures.sort([](Creature const* a, Creature const* b) { return a->GetGUID().GetCounter() < b->GetGUID().GetCounter(); });
        for (Creature* creature : creatures)
        {
            BotHazard::CreatureChargeRow const* const row = BotHazard::GetCreatureCharge(creature->GetEntry());
            if (!row || !creature->IsAlive())
                continue;
            ++scan.Listed;
            TempSummon const* const summon = creature->ToTempSummon();
            Unit const* const summoner = summon ? summon->GetSummonerUnit() : nullptr;
            bool const moving = !creature->movespline->Finalized();
            bool const auraUp = summoner && row->SummonerAuraId && summoner->HasAura(row->SummonerAuraId);
            scan.AuraUp = scan.AuraUp || auraUp;
            if (moving)
            {
                ++scan.Moving;
                if (auto const home = homes.find(creature->GetGUID()); home != homes.end())
                    scan.KeepOut.push_back(home->second);
                if (row->SummonerAuraId && !auraUp)
                    continue;
            }
            else
            {
                if (BotHazard::CreatureReachRow const* const reach = BotHazard::GetCreatureReach(creature->GetEntry()))
                {
                    BotHazard::EscapeShape shape;
                    shape.X = creature->GetPositionX();
                    shape.Y = creature->GetPositionY();
                    shape.Radius = reach->CentreYd(creature, bot) + BotHazard::COMBAT_SPOT_CLEARANCE;
                    scan.KeepOut.push_back(shape);
                    homes[creature->GetGUID()] = shape;
                }
                if (!summoner || !summoner->IsAlive() || !summoner->IsInCombat() || ran.contains(creature->GetGUID()))
                    continue;
                if (auraUp)
                    ++scan.Waiting;
                else if (row->PreparePowerPct && summoner->GetPowerPct(summoner->GetPowerType()) >= float(row->PreparePowerPct))
                    ++scan.Prepared;
                else
                    continue;
            }
            Creature const* const target = creature->FindNearestCreature(row->TargetEntry, CHARGE_TARGET_RANGE, true);
            if (!target)
                continue;
            if (summoner)
                scan.Summoner = summoner->GetGUID();
            BotChargePlan::Runner runner;
            runner.Guid = creature->GetGUID();
            runner.Row = row;
            runner.X = creature->GetPositionX();
            runner.Y = creature->GetPositionY();
            runner.TargetX = target->GetPositionX();
            runner.TargetY = target->GetPositionY();
            runner.Speed = creature->GetSpeed(MOVE_RUN);
            runner.Reach = creature->GetCombatReach() + bot->GetCombatReach();
            runner.Running = moving;
            scan.Runners.push_back(runner);
        }
        return scan;
    }
}

BotChargePlan::Member BotAI::ChargeMember(Player* member, Player* tank, uint32 hitSpell, Creature* runner)
{
    BotChargePlan::Member view;
    view.Guid = member->GetGUID();
    view.X = member->GetPositionX();
    view.Y = member->GetPositionY();
    if (!member->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
        view.Speed = member->GetSpeed(MOVE_RUN);
    view.First = member == tank;
    view.Free = member != tank || TankFreeToBlock(SummonerOf(runner));
    view.Health = member->GetHealthPct() / 100.0f;
    if (hitSpell && runner)
        view.HitLoss = sBotRotationMgr->HitHealthPct(runner, hitSpell, member) / 100.0f;
    if (view.First)
        return view;
    // The healer keeps the tank inside its own reach; the others keep what they attack.
    if (sBotRotationMgr->IsPartyHealer(member))
    {
        if (tank)
        {
            view.HasAnchor = true;
            view.AnchorX = tank->GetPositionX();
            view.AnchorY = tank->GetPositionY();
            view.AnchorYd = std::max(sBotRotationMgr->HealRange(member) - CHARGE_HEAL_RANGE_MARGIN, 5.0f);
        }
    }
    else if (Unit const* const foe = member->GetVictim())
    {
        view.Relieves = true;
        CombatPosture const posture = ResolveCombatPosture(member);
        view.HasFoe = true;
        view.FoeX = foe->GetPositionX();
        view.FoeY = foe->GetPositionY();
        view.FoeYd = std::max((posture == CombatPosture::Melee ? member->GetMeleeRange(foe)
            : PostureReach(member, posture) + member->GetCombatReach() + foe->GetCombatReach()) - CHARGE_FOE_RANGE_MARGIN, 3.0f);
    }
    float x = 0.0f, y = 0.0f, radius = 0.0f;
    if (ResolveBossArena(member, member->GetVictim(), x, y, radius))
    {
        view.HasArena = true;
        view.ArenaX = x;
        view.ArenaY = y;
        view.ArenaYd = radius;
    }
    return view;
}

bool BotAI::UpdateChargeBlock()
{
    constexpr float BLOCK_SPOT_ARRIVED_YD = 1.0f;
    constexpr int64 BLOCK_IMPACT_HORIZON_MS = 6000;   // a spot inside an announced impact landing this soon is not taken
    constexpr float BLOCK_IMPACT_MARGIN_YD = 1.5f;
    constexpr float BLOCK_SPOT_MOVED_YD = 1.5f;
    constexpr int32 BLOCK_CAST_GRACE_MS = 300;
    constexpr float BLOCK_HIT_NEAR_YD = 12.0f;        // the member a creature stopped on is no farther from where it was last seen

    _blockHolds = false;
    auto endBlock = [this](char const* why)
    {
        if (!_blockActive)
            return;
        float chargerYd = -1.0f;
        bool chargerMoving = false;
        if (Creature const* const charger = ObjectAccessor::GetCreature(*me, _blockRunner))
        {
            chargerYd = me->GetExactDist2d(charger);
            chargerMoving = !charger->movespline->Finalized();
        }
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "block_end").Str("why", why).UInt("entry", _blockEntry)
            .UInt("target_entry", _blockTargetEntry).UInt("aura_id", _blockAuraId).Real("charger_yd", chargerYd)
            .Bool("charger_moving", chargerMoving).UInt("assignments", _blockAssignments).Emit();
        _blockActive = false;
        _blockMoving = false;
        _blockRunner.Clear();
        _blockAssignments = 0;
    };

    Group const* const group = me->GetGroup();
    if (!BotHazard::HasCreatureChargeRows() || !group || !me->IsInCombat())
    {
        endBlock("none");
        _blockWaiting = false;
        return false;
    }

    int64 const now = GameTime::GetGameTimeMS();
    BotChargePlan::Order mine;
    bool found = false;
    uint32 runnerCount = 0;
    uint32 memberCount = 0;
    BotHazard::CreatureChargeRow const* row = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_chargePlanLock);
        std::erase_if(g_chargePlans, [now](auto const& entry) { return now - entry.second.MadeMs > 5000; });
        ChargePlan& plan = g_chargePlans[group->GetGUID()];
        if (now - plan.MadeMs >= CHARGE_PLAN_TTL_MS)
        {
            plan.MadeMs = now;
            std::vector<BotChargePlan::Runner> const before = std::move(plan.Runners);
            std::vector<BotChargePlan::Share> const shares = std::move(plan.Plan.Shares);
            std::vector<BotChargePlan::Order> const orders = std::move(plan.Plan.Orders);
            plan.Plan = {};
            ChargeScan scan = CollectChargeRunners(me, plan.Ran, plan.Homes);
            for (BotChargePlan::Runner const& old : before)
            {
                // One that no longer runs has stopped on the member nearest to it.
                if (!old.Running || std::any_of(scan.Runners.begin(), scan.Runners.end(),
                        [&old](BotChargePlan::Runner const& runner) { return runner.Guid == old.Guid && runner.Running; }))
                    continue;
                BotChargePlan::Member const* nearest = nullptr;
                float nearestYd = BLOCK_HIT_NEAR_YD;
                for (BotChargePlan::Member const& member : plan.Members)
                    if (float const yd = std::hypot(member.X - old.X, member.Y - old.Y); yd < nearestYd)
                    {
                        nearest = &member;
                        nearestYd = yd;
                    }
                if (nearest)
                    plan.HitMs[nearest->Guid] = now;
            }
            if (!scan.Moving && !scan.AuraUp)
            {
                plan.Ran.clear();
                plan.Homes.clear();
                plan.LastStartMs = 0;
                plan.GapSec = ChargePlan::CHARGE_GAP_SEC;
            }
            // The summoner sends them one at a time: the still ones follow the last start by the time between two starts each.
            for (BotChargePlan::Runner const& runner : scan.Runners)
                if (runner.Running && plan.Ran.insert(runner.Guid).second)
                {
                    if (plan.LastStartMs && now > plan.LastStartMs)
                        plan.GapSec = std::clamp(float(now - plan.LastStartMs) / 1000.0f, 0.3f, 3.0f);
                    plan.LastStartMs = now;
                }
            float startsIn = plan.LastStartMs ? std::max(plan.GapSec - float(now - plan.LastStartMs) / 1000.0f, 0.0f) : 0.0f;
            for (BotChargePlan::Runner& runner : scan.Runners)
            {
                if (!runner.Running)
                {
                    runner.StartsInSec = startsIn;
                    startsIn += plan.GapSec;
                }
                for (BotChargePlan::Share const& share : shares)
                    if (share.Runner == runner.Guid)
                        runner.Taker = share.Member;
            }
            plan.Runners = std::move(scan.Runners);
            plan.Members.clear();
            std::vector<BotHazard::ChargeHit> hits;
            if (!plan.Runners.empty())
            {
                Player* tank = nullptr;
                for (GroupReference const& reference : group->GetMembers())
                    if (Player* const member = reference.GetSource())
                        if (member->IsAlive() && member->IsInMap(me) && sBotLfgMgr->IsPartyTank(member))
                            tank = member;
                uint32 const hitSpell = plan.Runners.front().Row->HitSpellId;
                Creature* const runner = ObjectAccessor::GetCreature(*me, plan.Runners.front().Guid);
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || !member->IsAlive() || !member->IsInMap(me) || me->GetExactDist2d(member) > CHARGE_MEMBER_RANGE
                        || !dynamic_cast<BotAI*>(member->GetAI()))
                        continue;
                    // A member taking a carried area away (a mark) is busy with it (UpdateCarriedAreaAvoidance runs first).
                    if (BotHazard::CarriedArea carried; BotHazard::GetCarriedArea(member, carried))
                        continue;
                    BotChargePlan::Member view = ChargeMember(member, tank, hitSpell, runner);
                    if (auto const hit = plan.HitMs.find(view.Guid); hit != plan.HitMs.end())
                        view.SinceHitSec = float(now - hit->second) / 1000.0f;
                    if (auto const order = std::find_if(orders.begin(), orders.end(), [&view](BotChargePlan::Order const& o) { return o.Member == view.Guid; });
                        order != orders.end())
                    {
                        view.HasSpot = true;
                        view.SpotX = order->X;
                        view.SpotY = order->Y;
                        view.Waits = order->What == BotChargePlan::Duty::Wait;
                    }
                    plan.Members.push_back(view);
                }
                plan.Plan = BotChargePlan::PlanCharges(plan.Runners, plan.Members, scan.KeepOut);
                // Their summoner declares the hits still to come (the projections and defensives read them) once they run.
                if (hitSpell && !scan.Prepared)
                    for (BotChargePlan::Share const& share : plan.Plan.Shares)
                        hits.push_back({ share.Member, share.Runner, scan.Summoner, hitSpell, now + int64(share.InSec * 1000.0f) });
            }
            BotHazard::SetChargeHits(group->GetGUID(), std::move(hits));
            // One line each time the plan's inputs change shape (a charge starting, one stopping).
            uint32 const running = uint32(std::count_if(plan.Runners.begin(), plan.Runners.end(), [](BotChargePlan::Runner const& runner) { return runner.Running; }));
            uint32 const signature = (std::min<uint32>(scan.Prepared, 255) << 24) | (std::min<uint32>(scan.Waiting, 255) << 16)
                | (std::min<uint32>(running, 255) << 8) | std::min<uint32>(uint32(plan.Members.size()), 255);
            if (!plan.Runners.empty() && signature != plan.LoggedSignature)
            {
                std::string takers;
                for (BotChargePlan::Share const& share : plan.Plan.Shares)
                {
                    auto const member = std::find_if(plan.Members.begin(), plan.Members.end(), [&share](BotChargePlan::Member const& m) { return m.Guid == share.Member; });
                    takers += Trinity::StringFormat("{}{}{} {:.1f}s {:.0f}%", takers.empty() ? "" : ", ", plan.Runners[share.RunnerIndex].Running ? ">" : "",
                        share.Member.GetCounter(), share.InSec, member != plan.Members.end() ? share.HealthAfter * 100.0f : 0.0f);
                }
                std::string health;
                for (BotChargePlan::Member const& member : plan.Members)
                    health += Trinity::StringFormat("{}{}{} {:.0f}% hit {:.0f}%", health.empty() ? "" : ", ", member.Guid.GetCounter(),
                        member.First ? (member.Free ? " first" : " first held") : "", member.Health * 100.0f, member.HitLoss * 100.0f);
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "block_plan").UInt("listed", scan.Listed)
                    .UInt("moving", scan.Moving).UInt("prepared", scan.Prepared).UInt("waiting", scan.Waiting).UInt("runners", running)
                    .UInt("blockers", uint32(plan.Members.size())).Str("takers", takers).Str("members", health).Emit();
            }
            plan.LoggedSignature = signature;
        }
        runnerCount = uint32(plan.Runners.size());
        memberCount = uint32(plan.Members.size());
        bool const coming = std::any_of(plan.Runners.begin(), plan.Runners.end(), [](BotChargePlan::Runner const& runner) { return !runner.Running; })
            && std::none_of(plan.Runners.begin(), plan.Runners.end(), [](BotChargePlan::Runner const& runner) { return runner.Running; });
        for (BotChargePlan::Order const& order : plan.Plan.Orders)
            if (order.Member == me->GetGUID() && !plan.Runners.empty())
            {
                mine = order;
                row = plan.Runners[mine.RunnerIndex].Row;
                // Before the summoner's aura only the First member takes its place: the summoner's cast before it may still land on the others' way.
                Unit const* const summoner = coming ? SummonerOf(ObjectAccessor::GetCreature(*me, plan.Runners.front().Guid)) : nullptr;
                found = !summoner || !row->SummonerAuraId || summoner->HasAura(row->SummonerAuraId)
                    || (mine.What != BotChargePlan::Duty::Clear && std::any_of(plan.Members.begin(), plan.Members.end(),
                        [this](BotChargePlan::Member const& member) { return member.First && member.Guid == me->GetGUID(); }));
                break;
            }
    }

    if (!found || !row)
    {
        endBlock(runnerCount ? "unassigned" : "no_charger");
        _blockWaiting = false;
        return false;
    }

    // A spot inside an announced impact (`BotHazard::NotePendingImpact`) that is not this member's to soak is not stood on:
    // the hazard escape keeps the member out of the impact instead.
    if (Map const* const map = me->GetMap())
        for (BotHazard::PendingImpactInfo const& impact : BotHazard::PendingImpactsOf(map->GetId(), map->GetInstanceId(), 0))
        {
            if (impact.Exempt == me->GetGUID() || impact.Radius <= 0.0f || impact.InMs > BLOCK_IMPACT_HORIZON_MS)
                continue;
            if (std::hypot(mine.X - impact.X, mine.Y - impact.Y) <= impact.Radius + BLOCK_IMPACT_MARGIN_YD)
            {
                endBlock("impact");
                _blockWaiting = false;
                return false;
            }
        }

    // A wait spot (its own runs later) or one out of the paths the others take.
    bool const waiting = mine.What != BotChargePlan::Duty::Take;
    if (waiting)
    {
        if (_blockActive)
            endBlock("wait");
        if (!_blockWaiting || std::hypot(_blockWaitX - mine.X, _blockWaitY - mine.Y) > 2.5f)
        {
            _blockWaiting = true;
            _blockWaitX = mine.X;
            _blockWaitY = mine.Y;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", mine.What == BotChargePlan::Duty::Wait ? "block_wait" : "block_clear").UInt("entry", row->Entry)
                .UInt("target_entry", row->TargetEntry).Real("spot_x", mine.X).Real("spot_y", mine.Y).Real("travel_yd", me->GetExactDist2d(mine.X, mine.Y))
                .Real("target_yd", mine.TargetYd).UInt("shares", mine.Shares).Bool("in_way", mine.InWay).UInt("blockers", memberCount).Emit();
        }
    }
    else
        _blockWaiting = false;

    float z = me->GetPositionZ();
    me->UpdateAllowedPositionZ(mine.X, mine.Y, z);

    if (!waiting && (!_blockActive || _blockRunner != mine.Runner))
    {
        endBlock("next");
        _blockActive = true;
        _blockRunner = mine.Runner;
        _blockEntry = row->Entry;
        _blockTargetEntry = row->TargetEntry;
        _blockAuraId = row->SummonerAuraId;
        _blockHasMove = false;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "block").UInt("entry", row->Entry).UInt("target_entry", row->TargetEntry)
            .UInt("aura_id", row->SummonerAuraId).Real("spot_x", mine.X).Real("spot_y", mine.Y).Real("travel_yd", me->GetExactDist2d(mine.X, mine.Y))
            .Real("bot_sec", mine.WalkSec).Real("charger_sec", mine.RunnerSec).Real("target_yd", mine.TargetYd).Bool("late", mine.Late).UInt("shares", mine.Shares)
            .Real("hp_pct", me->GetHealthPct()).UInt("chargers", runnerCount).UInt("blockers", memberCount).Emit();
    }
    if (!waiting)
        ++_blockAssignments;

    bool const arrived = me->GetExactDist2d(mine.X, mine.Y) <= BLOCK_SPOT_ARRIVED_YD;
    _blockMoving = !arrived;
    _blockHolds = arrived;
    if (arrived)
        return true;

    // A cast ends early only for a creature that runs: its own, or one it stands in the way of.
    if (me->IsMovementPreventedByCasting() && waiting && !mine.InWay)
        return true;
    if (me->IsMovementPreventedByCasting() && !me->HasUnitState(UNIT_STATE_ROOT))
        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = me->GetCurrentSpell(slot);
            if (!spell || me->CanCastSpellWhileMoving(spell->GetSpellInfo()) || spell->GetTimer() <= BLOCK_CAST_GRACE_MS)
                continue;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cancel_cast").UInt("spell", spell->GetSpellInfo()->Id)
                .UInt("left_ms", uint32(std::max(spell->GetTimer(), 0))).Str("source", "block").Emit();
            me->InterruptSpell(slot, slot == CURRENT_CHANNELED_SPELL);
        }

    // The plan moves the spot along the path as the charger runs: a new order only once it has moved.
    if (!_blockHasMove || std::hypot(_blockMoveX - mine.X, _blockMoveY - mine.Y) > BLOCK_SPOT_MOVED_YD
        || me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
    {
        _blockHasMove = true;
        _blockMoveX = mine.X;
        _blockMoveY = mine.Y;
        BotSteer::MoveTo(me, mine.X, mine.Y, z, "charge_block");
    }
    return true;
}

bool BotAI::UpdateCarriedAreaAvoidance(BotHazard::CarriedArea const& carried, BotHazard::EscapeQuery const& hazardQuery)
{
    // A tank the encounter's boss is on waits for the other tank's taunt (UpdateEncounterTankSwap) before it walks the
    // encounter's carried aura out, so the boss does not follow it; it walks anyway once 1.5 s of the aura are gone, or
    // at once when no other tank can taunt.
    if (sBotLfgMgr->IsPartyTank(me))
    {
        Creature* boss = nullptr;
        if (BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss); policy && boss
            && policy->Carried.Aura == carried.Row->TriggerSpellId && ThreatVictimOf(boss) == me && OtherTankCanTaunt(boss, 0))
            if (Aura const* const aura = me->GetAura(policy->Carried.Aura); aura && aura->GetMaxDuration() - aura->GetDuration() < 1500)
                return false;
    }

    // Past the area's radius plus a member's combat reach, this much more: members move while the aura runs.
    constexpr float CARRIED_CLEARANCE = 3.0f;
    // The same for the areas of the creatures the earlier drops left: they stand still, so the drops can lie side by side.
    constexpr float CARRIED_DROP_CLEARANCE = 1.0f;
    // A drop this far from the target its creature later charges leaves room to block it: past that the shorter walk wins.
    constexpr float CARRIED_CHARGE_AWAY_YD = 22.0f;
    // Inside the healer's reach by this much.
    constexpr float CARRIED_HEAL_RANGE_MARGIN = 3.0f;
    constexpr float CARRIED_MEMBER_RANGE = 60.0f;
    // The ground from a boss with a cover past its tank: the cover's leap and the throw end about this far out.
    constexpr float CARRIED_LANE_YD = 24.0f;
    constexpr float CARRIED_LANE_HALF_YD = 7.0f;
    constexpr float CARRIED_BOSS_STAND_YD = 6.0f;       // from a tank at the guide's spot to its boss
    constexpr float CARRIED_GATHER_RANGE = 40.0f;
    constexpr float CARRIED_AWAY_RANGE = 150.0f;
    // Moves a shape out of every spot's reach.
    constexpr float BearerAsideYd = 10000.0f;

    if (!_carriedActive || _carriedAuraCast != carried.AuraCastId)
    {
        _carriedActive = true;
        _carriedAuraCast = carried.AuraCastId;
        _carriedSpellId = carried.Row->TriggerSpellId;
        _carriedAreaSpellId = carried.Row->AreaSpellId;
        _carriedHasSpot = false;
        _carriedMoving = false;
        _carriedRefusedLogged = false;
        _carriedWaits = false;
        _carriedDue = false;
        _carriedNarrow = false;
        _carriedLeastBad = false;
        _carriedOrderId = 0;
    }

    // Where the controller places this area, the spot is its order's; the bearer picks none of its own.
    if (Optional<bool> const ordered = ExecuteCarriedOrder(carried))
    {
        if (!*ordered)
        {
            _carriedHasSpot = false;
            _carriedMoving = false;
            return false;
        }
        if (FightsOnWithCarried(carried))
        {
            _carriedMoving = false;
            return false;
        }
        return MoveToCarriedSpot();
    }

    char const* ownWhy = "";
    if (Optional<bool> const placed = ExecuteCarriedPlace(carried, hazardQuery, ownWhy))
        return *placed;

    BotHazard::CarriedQuery query;
    query.Base = hazardQuery;
    query.Base.HasPrimary = false;
    query.Base.PreferMin = 0.0f;
    query.Base.HasPreferArc = false;
    query.Base.Clearance = CARRIED_CLEARANCE;
    query.Base.BotX = me->GetPositionX();
    query.Base.BotY = me->GetPositionY();

    // A ranged bot keeps its victim within its own casting reach; a melee bot (the healer's melee posture included)
    // leaves melee for the drop and keeps only the anchor below.
    VictimHold hold = GetVictimHold(me);
    CombatPosture const posture = ResolveCombatPosture(me);
    // The tank of a boss that holds its ground and swings at it keeps the boss's melee reach for the drop: the boss
    // does not follow it out and swings its ranged attack at it there.
    Creature* const heldBoss = hold.Has && hold.Victim ? hold.Victim->ToCreature() : nullptr;
    bool const keepsStillBoss = heldBoss && posture == CombatPosture::Melee && heldBoss->GetVictim() == me
        && sBotLfgMgr->IsPartyTank(me) && HoldsItsGround(heldBoss);
    if (hold.Has && posture == CombatPosture::Ranged)
    {
        query.Base.HasVictim = true;
        query.Base.VictimX = hold.Victim->GetPositionX();
        query.Base.VictimY = hold.Victim->GetPositionY();
        query.Base.HoldLimit = std::max(hold.Limit, PostureReach(me, CombatPosture::Ranged)
            + me->GetCombatReach() + hold.Victim->GetCombatReach());
        hold.InMelee = false;
    }
    else if (keepsStillBoss)
    {
        query.Base.HasVictim = true;
        query.Base.VictimX = hold.Victim->GetPositionX();
        query.Base.VictimY = hold.Victim->GetPositionY();
        query.Base.HoldLimit = hold.Limit;
    }
    else
    {
        query.Base.HasVictim = false;
        hold.Has = false;
    }

    // The creature the drop leaves behind (the row's gather_entry): when a reach row names it, the members are kept
    // out of its reach as well as out of the area (a drop that clears only the area moves them all once it lands),
    // earlier drops are kept out of the bot's own spot, and when a charge row names it the spot farthest from the
    // target it later charges ranks first (the room edge away from it). A member spacing that finds no spot falls
    // back to the area's radius alone.
    BotHazard::CreatureReachRow const* const gatherReach = carried.Row->GatherEntry ? BotHazard::GetCreatureReach(carried.Row->GatherEntry) : nullptr;
    BotHazard::CreatureChargeRow const* const gatherCharge = carried.Row->GatherEntry ? BotHazard::GetCreatureCharge(carried.Row->GatherEntry) : nullptr;
    float const memberRadius = gatherReach ? std::max(carried.Radius, gatherReach->Reach) : carried.Radius;
    size_t const baseShapes = query.Base.Shapes.size();

    Player* healer = nullptr;
    Player* tank = nullptr;
    float sumX = 0.0f;
    float sumY = 0.0f;
    uint32 members = 0;
    // The shapes of the members that have a place for their own area, and whether the bot keeps its place against theirs.
    std::map<size_t, bool> bearers;
    if (Group const* const group = me->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member == me || !member->IsAlive() || !member->IsInMap(me) || me->GetExactDist2d(member) > CARRIED_MEMBER_RANGE)
                continue;

            // Another bearer is kept clear of where it is taking its own area, not of where it stands now.
            float mx = member->GetPositionX();
            float my = member->GetPositionY();
            if (BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI()))
            {
                float sx = 0.0f;
                float sy = 0.0f;
                if (ai->GetCarriedSpot(sx, sy))
                {
                    mx = sx;
                    my = sy;
                    bearers.emplace(query.Base.Shapes.size(), BotHazard::KeepsDrop(_carriedHasSpot, true, me->GetGUID() < member->GetGUID()));
                }
            }

            BotHazard::EscapeShape shape;
            shape.X = mx;
            shape.Y = my;
            shape.Radius = memberRadius + member->GetCombatReach() + (gatherReach ? me->GetCombatReach() : 0.0f);
            query.Base.Shapes.push_back(shape);
            sumX += member->GetPositionX();
            sumY += member->GetPositionY();
            ++members;
            if (!healer && sBotRotationMgr->IsPartyHealer(member))
                healer = member;
            if (!tank && sBotLfgMgr->IsPartyTank(member))
                tank = member;
        }
    if (members)
    {
        query.HasCentroid = true;
        query.CentroidX = sumX / float(members);
        query.CentroidY = sumY / float(members);
    }

    // The drop stays inside the healer's reach; the healer itself keeps the tank in its own.
    Player* const anchor = sBotRotationMgr->IsPartyHealer(me) ? tank : healer;
    if (anchor)
    {
        query.HasAnchor = true;
        query.AnchorX = anchor->GetPositionX();
        query.AnchorY = anchor->GetPositionY();
        query.AnchorRange = std::max(sBotRotationMgr->HealRange(sBotRotationMgr->IsPartyHealer(me) ? me : anchor) - CARRIED_HEAL_RANGE_MARGIN, 5.0f);
    }

    float const speed = me->GetSpeed(MOVE_RUN);
    query.MaxTravel = std::max(1.0f, speed * float(std::max(carried.RemainingMs - int32(BotTurn::LengthMs()), 0)) / 1000.0f);

    // An encounter's carried aura drops far from its no-go disk (the well whose raid stands round it), on the raid's side
    // of it and clear of the ranged stand's centre, inside a healer's reach so the dispel can land there.
    {
        BotEncounter::NoGo noGo;
        if (BotEncounter::ActiveNoGo(me, noGo) && noGo.Rule->Carried.Aura == carried.Row->TriggerSpellId && noGo.Rule->Carried.MinYd > 0.0f)
        {
            query.HasMinFrom = true;
            query.MinFromX = noGo.X;
            query.MinFromY = noGo.Y;
            query.MinFromYd = noGo.Rule->Carried.MinYd;
            if (noGo.Rule->Stand.RangedYd > 0.0f)
            {
                query.HasAway = true;
                query.AwayX = noGo.X + std::cos(noGo.Rule->Stand.Bearing) * noGo.Rule->Stand.RangedYd;
                query.AwayY = noGo.Y + std::sin(noGo.Rule->Stand.Bearing) * noGo.Rule->Stand.RangedYd;
                // Half the ranged stand's yards from its centre is clear enough: past it the shorter walk wins, so the
                // drop is at the flank or the back of the ranged arc.
                query.AwayCapYd = noGo.Rule->Stand.RangedYd * 0.5f;
                // A ranged bearer does not keep its victim in reach for the walk.
                query.Base.HasVictim = false;
                hold.Has = false;
            }
        }
    }

    std::vector<BotHazard::EscapeShape> memberShapes(query.Base.Shapes.begin() + baseShapes, query.Base.Shapes.end());
    // The grounds alone, for the walk to the drop.
    bool const atEnd = carried.Row->Centre == BotHazard::SpellAreaCentre::PlayersAtEnd;
    BotHazard::EscapeQuery grounds = query.Base;
    grounds.Shapes.resize(baseShapes);
    // The melee ground round the creature that casts a cast_members area stays free for those that fight there.
    if (atEnd)
        BotHazard::NoteTicks(me, grounds);
    if (atEnd)
        if (Unit const* const caster = ObjectAccessor::GetUnit(*me, carried.Caster))
        {
            BotHazard::EscapeShape shape;
            shape.X = caster->GetPositionX();
            shape.Y = caster->GetPositionY();
            shape.Radius = carried.Radius + caster->GetCombatReach();
            query.Base.Shapes.push_back(shape);
        }
    if (carried.Row->GatherEntry)
    {
        std::list<Creature*> gather;
        me->GetCreatureListWithEntryInGrid(gather, carried.Row->GatherEntry, gatherReach ? CARRIED_MEMBER_RANGE : CARRIED_GATHER_RANGE);
        for (Creature const* creature : gather)
        {
            if (!creature->IsAlive())
                continue;
            if (gatherReach)
            {
                if (!creature->isMoving())
                    for (size_t i = 0; i < baseShapes; ++i)
                        if (BotHazard::EscapeShape& area = query.Base.Shapes[i]; !area.Frontal && creature->GetExactDist2d(area.X, area.Y) < 0.5f)
                            area.Clearance = CARRIED_DROP_CLEARANCE;
                BotHazard::EscapeShape shape;
                shape.X = creature->GetPositionX();
                shape.Y = creature->GetPositionY();
                shape.Radius = gatherReach->CentreYd(creature, me);
                query.Base.Shapes.push_back(shape);
                // The drop goes on the side of the room the earlier ones are on (out of their reach), so
                // the charges come from one direction.
                query.SideX += creature->GetPositionX();
                query.SideY += creature->GetPositionY();
                ++query.SideCount;
            }
            else
                query.Gather.emplace_back(creature->GetPositionX(), creature->GetPositionY());
        }
    }
    if (query.SideCount)
    {
        query.HasSide = true;
        query.SideX /= float(query.SideCount);
        query.SideY /= float(query.SideCount);
    }
    if (gatherCharge)
        if (Creature const* const target = me->FindNearestCreature(gatherCharge->TargetEntry, CARRIED_AWAY_RANGE, true))
        {
            query.HasAway = true;
            query.AwayX = target->GetPositionX();
            query.AwayY = target->GetPositionY();
            query.AwayCapYd = CARRIED_CHARGE_AWAY_YD;
        }

    // An encounter with a cover: the drop lies on the boss's far side from its tank, so the cover, the members on it and the ground they
    // are thrown over stay free of the creatures the drops leave.
    BotHazard::EscapeShape lane;
    if (Creature* covered = nullptr; gatherReach && tank && !query.HasMinFrom)
        if (BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &covered); policy && covered && !policy->Covers.empty()
            && policy->Arena.Radius > 0.0f)
        {
            // The side its tank has chosen is the one kept free; before the first choice, the guide's way over the floor.
            BotAI const* const tankAI = dynamic_cast<BotAI const*>(tank->GetAI());
            BotEncounter::CoverStand const* const stand = tankAI ? tankAI->CoverStandOf(covered->GetGUID()) : nullptr;
            float const side = stand ? stand->Bearing : BotEncounter::CoverSide(covered->GetPositionX(), covered->GetPositionY(), policy->Arena.X, policy->Arena.Y,
                tank->GetPositionX(), tank->GetPositionY(), BotEncounter::CoverWalk(policy->TankAts, covered->GetEntry()));
            query.HasBeyond = true;
            query.BeyondX = covered->GetPositionX();
            query.BeyondY = covered->GetPositionY();
            query.BeyondDirX = -std::cos(side);
            query.BeyondDirY = -std::sin(side);
            query.BeyondYd = stand ? 0.0f : BotEncounter::DropBeyondYd(query.BeyondX, query.BeyondY, side,
                BotTankAt::Pick(policy->TankAts, covered->GetEntry(), covered->GetHealthPct(), {}), CARRIED_BOSS_STAND_YD);
            lane.X = query.BeyondX;
            lane.Y = query.BeyondY;
            lane.Frontal = true;
            lane.Facing = side;
            lane.Radius = CARRIED_LANE_YD;
            lane.HalfWidth = CARRIED_LANE_HALF_YD;
            lane.Clearance = 1.0f;
        }

    auto nearestMemberYd = [&memberShapes](float x, float y)
    {
        float nearest = -1.0f;
        for (BotHazard::EscapeShape const& shape : memberShapes)
        {
            float const yd = std::hypot(x - shape.X, y - shape.Y);
            if (nearest < 0.0f || yd < nearest)
                nearest = yd;
        }
        return nearest;
    };

    // The spot already ordered stays while it still clears everybody.
    auto narrowMembers = [&](BotHazard::CarriedQuery& narrowed)
    {
        for (size_t i = 0; i < memberShapes.size(); ++i)
            narrowed.Base.Shapes[baseShapes + i].Radius = memberShapes[i].Radius - (memberRadius - carried.Radius) - me->GetCombatReach();
    };
    // The boss walks on while the mark runs: a spot chosen beyond it stays.
    bool const beyond = query.HasBeyond;
    query.HasBeyond = false;
    // Two bearers that both step aside for the other never settle: one keeps its place.
    BotHazard::CarriedQuery settled = query;
    if (atEnd)
        for (auto const& [index, keeps] : bearers)
            if (keeps)
                settled.Base.Shapes[index].X += BearerAsideYd;
    bool keep = _carriedHasSpot && BotHazard::IsCarriedSpotSafe(settled, _carriedX, _carriedY);
    if (!keep && _carriedHasSpot && _carriedLeastBad)
    {
        // A least-bad drop is kept while no member stands inside the area at it.
        keep = true;
        for (size_t i = 0; i < memberShapes.size(); ++i)
        {
            auto const bearer = bearers.find(baseShapes + i);
            if (atEnd && bearer != bearers.end() && bearer->second)
                continue;
            if (std::hypot(_carriedX - memberShapes[i].X, _carriedY - memberShapes[i].Y) <= carried.Radius + 0.5f)
                keep = false;
        }
    }
    if (!keep && _carriedHasSpot && _carriedNarrow && gatherReach)
    {
        BotHazard::CarriedQuery narrowed = query;
        narrowMembers(narrowed);
        keep = BotHazard::IsCarriedSpotSafe(narrowed, _carriedX, _carriedY);
    }
    if (!keep)
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = me->GetPositionZ();
        char const* chosen = nullptr;
        uint32 candidates = 0;
        uint32 safe = 0;
        query.HasBeyond = beyond;
        // A drop where a creature killed first is summoned later keeps the melee members off that creature: the places out of its reach go first.
        float const groundYd = LeftGroundYd(carried.Row->AreaSpellId);
        std::vector<Position> const summonPlaces = groundYd > 0.0f ? KillFirstPlaces(me) : std::vector<Position>();
        auto const coversPlace = [&](float dropX, float dropY)
        {
            // The farthest a melee member's place beside such a creature lies from its centre (`DryStrikePlace`).
            constexpr float StrikePlaceYd = NOMINAL_MELEE_RANGE - 0.75f;
            float const coveredYd = groundYd + me->GetCombatReach() + BotHazard::CLOSE_RELEASE_MARGIN - StrikePlaceYd;
            return std::ranges::any_of(summonPlaces, [&](Position const& place) { return place.GetExactDist2d(dropX, dropY) <= coveredYd; });
        };
        if (BotHazard::IsCarriedSpotSafe(query, query.Base.BotX, query.Base.BotY) && !coversPlace(query.Base.BotX, query.Base.BotY))
        {
            x = query.Base.BotX;
            y = query.Base.BotY;
            chosen = "in_place";
        }
        else
            for (uint32 pass = beyond ? 0 : 4; pass < 6; ++pass)
        {
            // Beyond the boss first, then beside it off the lane behind its tank, then anywhere; the second pass of each: the members
            // kept out of the area's radius only.
            bool const narrow = pass % 2 == 1;
            if (narrow && !gatherReach)
                continue;
            query.HasBeyond = pass < 2;
            if (pass == 2)
                query.Base.Shapes.push_back(lane);
            else if (pass == 4 && beyond)
                query.Base.Shapes.pop_back();
            if (narrow)
                narrowMembers(query);
            else
                for (size_t i = 0; i < memberShapes.size(); ++i)
                    query.Base.Shapes[baseShapes + i].Radius = memberShapes[i].Radius;
            BotHazard::EscapeChoice choice = BotHazard::ChooseCarriedSpot(query);
            if (!summonPlaces.empty())
                std::ranges::stable_partition(choice.Safe, [&](BotHazard::EscapeSpot const& spot) { return !coversPlace(spot.X, spot.Y); });
            if (atEnd)
                BotHazard::PreferCleanWalks(grounds, choice.Safe);
            candidates = choice.Candidates;
            safe = uint32(choice.Safe.size());
            uint32 queries = 0;
            for (BotHazard::EscapeSpot const& spot : choice.Safe)
            {
                // The away ranking puts the room's far edge first, past which no spot is walkable; an encounter's drop far
                // from its no-go disk tries more of them.
                if (queries++ >= BOT_HAZARD_SPOT_QUERIES * (query.HasMinFrom || atEnd ? 8 : 4))
                    break;
                float spotZ = 0.0f;
                if (!EscapeSpotUsable(me, hold, spot.X, spot.Y, spotZ))
                    continue;
                if (anchor && !anchor->IsWithinLOS(spot.X, spot.Y, spotZ + 2.0f))
                    continue;
                x = spot.X;
                y = spot.Y;
                z = spotZ;
                chosen = spot.Kind == BotHazard::EscapeKind::Straight ? "gather" : (narrow ? "ring_area_only" : "ring");
                _carriedNarrow = narrow;
                _carriedLeastBad = false;
                break;
            }
            if (chosen)
                break;
        }

        // In a boss encounter, and before a cast_members cast lands, a drop with no fully safe spot still goes to the
        // spot with the most clearance: the fewest members inside the area (`LeastBadCost`: for an aura each member counts more than every
        // other shape together), then the fewest other shapes (the earlier drops' reach, the effects), then the shallowest
        // depth, the earlier drops' side as the tie-break; only a spot clearly better than where the bearer stands.
        if (!chosen && (atEnd || InBossEncounter(me, me->GetVictim())))
        {
            size_t const memberEnd = baseShapes + memberShapes.size();
            auto score = [&](float px, float py)
            {
                float total = 0.0f;
                for (size_t i = 0; i < query.Base.Shapes.size(); ++i)
                {
                    BotHazard::EscapeShape const& shape = query.Base.Shapes[i];
                    if (!shape.Frontal)
                        total += BotHazard::LeastBadShapeCost(i >= baseShapes && i < memberEnd, atEnd, std::hypot(px - shape.X, py - shape.Y),
                            shape.Radius, BotHazard::ClearanceOf(query.Base, shape)) * (atEnd && bearers.count(i) ? BotHazard::LEAST_BAD_BEARER : 1.0f);
                }
                if (query.HasSide)
                    total += std::hypot(px - query.SideX, py - query.SideY) * 0.05f;
                return total;
            };
            float const now = score(query.Base.BotX, query.Base.BotY);
            std::vector<std::pair<float, std::pair<float, float>>> ranked;
            for (float const radius : { 3.0f, 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 24.0f })
                for (uint32 i = 0; i < BotHazard::RING_ANGLES; ++i)
                {
                    float const angle = float(2.0 * M_PI) * float(i) / float(BotHazard::RING_ANGLES);
                    float const px = query.Base.BotX + std::cos(angle) * radius;
                    float const py = query.Base.BotY + std::sin(angle) * radius;
                    ++candidates;
                    if (query.MaxTravel > 0.0f && radius > query.MaxTravel)
                        continue;
                    if (query.HasAnchor && std::hypot(px - query.AnchorX, py - query.AnchorY) > query.AnchorRange)
                        continue;
                    if (query.Base.HasArena && std::hypot(px - query.Base.ArenaX, py - query.Base.ArenaY) > query.Base.ArenaRadius)
                        continue;
                    if (query.Base.HasVictim && std::hypot(px - query.Base.VictimX, py - query.Base.VictimY) > query.Base.HoldLimit)
                        continue;
                    float value = score(px, py);
                    if (atEnd && BotHazard::WalkCrosses(grounds, px, py))
                        value += BotHazard::LEAST_BAD_CROSSING;
                    if (value < now - BotHazard::LEAST_BAD_GAIN)
                        ranked.push_back({ value + radius * 0.01f, { px, py } });
                }
            std::stable_sort(ranked.begin(), ranked.end(), [](auto const& left, auto const& right) { return left.first < right.first; });
            uint32 queries = 0;
            for (auto const& [value, spot] : ranked)
            {
                if (queries++ >= BOT_HAZARD_SPOT_QUERIES * 2)
                    break;
                float spotZ = 0.0f;
                if (!EscapeSpotUsable(me, hold, spot.first, spot.second, spotZ))
                    continue;
                if (anchor && !query.HasMinFrom && !anchor->IsWithinLOS(spot.first, spot.second, spotZ + 2.0f))
                    continue;
                x = spot.first;
                y = spot.second;
                z = spotZ;
                chosen = "least_bad";
                _carriedLeastBad = true;
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried_least_bad").UInt("spell_id", carried.Row->TriggerSpellId)
                    .Real("score_now", now).Real("score_spot", value).UInt("better", uint32(ranked.size())).Real("spot_x", x).Real("spot_y", y)
                    .Real("nearest_member_yd", nearestMemberYd(x, y)).Emit();
                break;
            }
        }

        if (!chosen)
        {
            if (!_carriedRefusedLogged)
            {
                _carriedRefusedLogged = true;
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried_no_spot").UInt("spell_id", carried.Row->TriggerSpellId)
                    .UInt("area_spell_id", carried.Row->AreaSpellId).Real("radius", carried.Radius).UInt("remaining_ms", uint32(std::max(carried.RemainingMs, 0)))
                    .UInt("candidates", candidates).UInt("safe", safe).Real("nearest_member_yd", nearestMemberYd(query.Base.BotX, query.Base.BotY))
                    .Bool("anchor", anchor != nullptr).UInt("gather", uint32(query.Gather.size())).Emit();
            }
            // Released, the bearer of a cast that is about to land would walk back among the others with it.
            constexpr int32 CARRIED_LANDS_MS = 2000;
            constexpr float CARRIED_LANDS_CLEAR_YD = 0.5f;
            float const nearestYd = nearestMemberYd(query.Base.BotX, query.Base.BotY);
            bool const landsClear = carried.RemainingMs <= CARRIED_LANDS_MS
                && (nearestYd < 0.0f || nearestYd > carried.Radius + me->GetCombatReach() + CARRIED_LANDS_CLEAR_YD);
            if (Optional<std::pair<float, float>> const held = BotHazard::HeldDrop(atEnd, _carriedHasSpot, { _carriedX, _carriedY },
                { query.Base.BotX, query.Base.BotY }, landsClear))
            {
                _carriedHasSpot = true;
                _carriedX = held->first;
                _carriedY = held->second;
                _carriedZ = me->GetPositionZ();
                return MoveToCarriedSpot();
            }
            _carriedHasSpot = false;
            _carriedMoving = false;
            return false;
        }

        _carriedHasSpot = true;
        _carriedX = x;
        _carriedY = y;
        _carriedZ = z;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried").UInt("spell_id", carried.Row->TriggerSpellId)
            .Str("spell", BotHazard::GetSpellName(carried.Row->TriggerSpellId)).UInt("area_spell_id", carried.Row->AreaSpellId)
            .Real("radius", carried.Radius).UInt("remaining_ms", uint32(std::max(carried.RemainingMs, 0))).Str("chosen", chosen).Str("own_why", ownWhy)
            .UInt("candidates", candidates).UInt("safe", safe).Real("spot_x", x).Real("spot_y", y).Real("spot_z", z)
            .Real("travel_yd", std::hypot(x - query.Base.BotX, y - query.Base.BotY)).Real("max_travel_yd", query.MaxTravel)
            .Real("nearest_member_yd", nearestMemberYd(x, y)).Real("nearest_member_now_yd", nearestMemberYd(query.Base.BotX, query.Base.BotY))
            .Bool("anchor", anchor != nullptr).UInt("gather", uint32(query.Gather.size())).Bool("away", query.HasAway)
            .Real("away_yd", query.HasAway ? std::hypot(x - query.AwayX, y - query.AwayY) : 0.0f)
            .Bool("side", query.HasSide).Real("side_yd", query.HasSide ? std::hypot(x - query.SideX, y - query.SideY) : 0.0f)
            .UInt("kept_out", uint32(query.Base.Shapes.size() - baseShapes - memberShapes.size()))
            .Real("min_from_yd", query.HasMinFrom ? std::hypot(x - query.MinFromX, y - query.MinFromY) : -1.0f).Emit();
    }

    if (!query.HasMinFrom && FightsOnWithCarried(carried))
    {
        _carriedMoving = false;
        return false;
    }

    return MoveToCarriedSpot();
}

Optional<bool> BotAI::ExecuteCarriedPlace(BotHazard::CarriedArea const& carried, BotHazard::EscapeQuery const& hazardQuery, char const*& why)
{
    // An area that leaves a creature or a pool, or lands as a cast ends, has rules of its own for its spot.
    if (carried.Row->Centre != BotHazard::SpellAreaCentre::Bearer || carried.Row->GatherEntry || carried.Row->DropEdge || !me->IsInCombat()
        || !me->GetMap()->IsDungeon())
    {
        why = "drop";
        return {};
    }
    // The pack follows its tank: the members near it step out of its circle.
    if (sBotLfgMgr->IsPartyTank(me) && !me->getAttackers().empty())
    {
        _carriedHasSpot = false;
        _carriedMoving = false;
        return false;
    }
    BotPlaceOrders::Answer const place = BotPlaceOrders::Ask(me, hazardQuery, BotPlacePlan::Need::Carried);
    why = place.Why;
    if (!place.Order)
        return {};
    _carriedHasSpot = true;
    _carriedLeastBad = false;
    _carriedX = place.X;
    _carriedY = place.Y;
    _carriedZ = me->GetPositionZ();
    if (_placeOrderId != place.Order)
    {
        _placeOrderId = place.Order;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried").UInt("spell_id", carried.Row->TriggerSpellId)
            .Str("spell", BotHazard::GetSpellName(carried.Row->TriggerSpellId)).UInt("area_spell_id", carried.Row->AreaSpellId)
            .Real("radius", carried.Radius).UInt("remaining_ms", uint32(std::max(carried.RemainingMs, 0)))
            .Str("chosen", BotHazard::GetEscapeKindName(BotHazard::EscapeKind::Ordered)).UInt("order_id", uint32(place.Order))
            .Real("spot_x", place.X).Real("spot_y", place.Y).Real("travel_yd", place.PathYd).Emit();
    }
    return MoveToCarriedSpot();
}

bool BotAI::FightsOnWithCarried(BotHazard::CarriedArea const& carried)
{
    // Only when the area lands as the aura ends (the row names the creature it leaves) and nothing takes the aura off before: the others
    // keep clear of the spot it has announced.
    float const travel = std::hypot(_carriedX - me->GetPositionX(), _carriedY - me->GetPositionY());
    // Each step of the walk leaves more time than it needs: once due it goes on, or the bearer turns back to its target after every step.
    if (!BotHazard::CarriedMayWait(travel, me->GetSpeed(MOVE_RUN), carried.RemainingMs))
        _carriedDue = true;
    Unit const* const victim = me->GetVictim();
    bool const waits = !_carriedDue && carried.Row->Centre != BotHazard::SpellAreaCentre::PlayersAtEnd && !carried.Row->DropEdge
        && carried.Row->GatherEntry && BotHazard::GetCreatureReach(carried.Row->GatherEntry) && ResolveCombatPosture(me) == CombatPosture::Melee
        && !sBotLfgMgr->IsPartyTank(me) && !sBotRotationMgr->IsPartyHealer(me) && victim && me->IsWithinMeleeRange(victim);
    if (waits != _carriedWaits)
    {
        _carriedWaits = waits;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", waits ? "carried_hold" : "carried_leave").UInt("spell_id", carried.Row->TriggerSpellId)
            .Real("travel_yd", travel).UInt("remaining_ms", uint32(std::max(carried.RemainingMs, 0))).Emit();
    }
    return waits;
}

namespace
{
    /// A ground hazard at (x, y) for \a bot that is not a boss's own area, one of \a gatherEntry's creatures or a member's carried area.
    bool DropSpotInHazard(Player* bot, uint32 gatherEntry, float x, float y)
    {
        std::vector<BotHazard::Hazard> hazards = BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE);
        std::erase_if(hazards, [gatherEntry](BotHazard::Hazard const& hazard)
        {
            return hazard.ReachEntry == gatherEntry || !hazard.Source || hazard.Source->IsPlayer()
                || (hazard.Source->IsCreature() && hazard.Source->GetEntry() == gatherEntry);
        });
        return EncounterSpotInHazard(bot, hazards, BotEncounter::ActivePolicy(bot), x, y);
    }
}

bool BotAI::DropSpotUsable(Player* bot, Player const* anchor, uint32 gatherEntry, float x, float y)
{
    if (!bot || !bot->IsInWorld() || DropSpotInHazard(bot, gatherEntry, x, y))
        return false;
    VictimHold const noHold;
    float z = 0.0f;
    return EscapeSpotUsable(bot, noHold, x, y, z) && (!anchor || anchor->IsWithinLOS(x, y, z + 2.0f));
}

bool BotAI::MoveToCarriedSpot()
{
    constexpr float CARRIED_SPOT_ARRIVED_YD = 0.5f;   // under the chooser's shortest step
    constexpr int32 CARRIED_CAST_GRACE_MS = 500;
    constexpr int32 CARRIED_HEAL_GRACE_MS = 1000;

    // From below the spot the search for its floor ends under the room, and the walk leads away from it.
    float z = std::max(me->GetPositionZ(), _carriedZ);
    me->UpdateAllowedPositionZ(_carriedX, _carriedY, z);
    bool const arrived = BotTravelMgr::InReach(me, _carriedX, _carriedY, z, CARRIED_SPOT_ARRIVED_YD);
    _carriedMoving = !arrived;
    if (arrived)
    {
        // A movement begun before (the melee chase) would carry the bearer on past its spot.
        if (me->isMoving())
        {
            me->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
            me->StopMoving();
        }
        return true;
    }

    // A drop_edge bearer lets a cast in progress finish and moves when it ends (the rotation starts no new cast that holds
    // in place while _carriedMoving); any other carried area cancels a cast that is not about to land (as the hazard
    // escape does).
    BotHazard::CarriedArea area;
    bool const finishCast = BotHazard::GetCarriedArea(me, area) && area.Row->DropEdge;
    if (finishCast && me->IsMovementPreventedByCasting())
    {
        if (_carriedWaitOrderId != _carriedOrderId)
        {
            _carriedWaitOrderId = _carriedOrderId;
            Spell const* const cast = me->GetCurrentSpell(CURRENT_GENERIC_SPELL) ? me->GetCurrentSpell(CURRENT_GENERIC_SPELL)
                : me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried_wait_cast").UInt("order_id", uint32(_carriedOrderId))
                .UInt("spell", cast ? cast->GetSpellInfo()->Id : 0).UInt("left_ms", cast ? uint32(std::max(cast->GetTimer(), 0)) : 0).Emit();
        }
        return true;
    }
    if (finishCast && _carriedMoveOrderId != _carriedOrderId)
    {
        _carriedMoveOrderId = _carriedOrderId;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried_move").UInt("order_id", uint32(_carriedOrderId)).Emit();
    }
    // A rooted bearer casts on until the root ends: the walk sets out then.
    if (me->IsMovementPreventedByCasting() && !me->HasUnitState(UNIT_STATE_ROOT))
        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = me->GetCurrentSpell(slot);
            // The healer finishes a heal that is nearly done: the walk begins with it in.
            bool const heals = spell && slot == CURRENT_GENERIC_SPELL && spell->GetSpellInfo()->IsPositive() && sBotRotationMgr->IsPartyHealer(me);
            if (heals && spell->GetTimer() <= CARRIED_HEAL_GRACE_MS)
                return true;
            if (!spell || me->CanCastSpellWhileMoving(spell->GetSpellInfo()) || spell->GetTimer() <= CARRIED_CAST_GRACE_MS)
                continue;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cancel_cast").UInt("spell", spell->GetSpellInfo()->Id)
                .UInt("left_ms", uint32(std::max(spell->GetTimer(), 0))).Str("source", "carried").Emit();
            me->InterruptSpell(slot, slot == CURRENT_CHANNELED_SPELL);
        }

    BotSteer::MoveTo(me, _carriedX, _carriedY, z, "carried_area");
    return true;
}

bool BotAI::CarriedPlacedByController(uint32 auraSpellId)
{
    BotHazard::CarriedArea carried;
    if (!BotHazard::GetCarriedArea(me, carried) || carried.Row->TriggerSpellId != auraSpellId)
        return false;
    Group const* const group = me->GetGroup();
    if (!group || !BotPositionOrders::PlansCarriedRow(*carried.Row, BotEncounter::ActivePolicy(me)))
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    return controller && controller->PositionLane().Planned(group->GetGUID());
}

Optional<bool> BotAI::ExecuteCarriedOrder(BotHazard::CarriedArea const& carried)
{
    // An area the controller has not ordered this long after the aura landed is taken away by the bearer's own choice.
    constexpr int32 CARRIED_ORDER_WAIT_MS = 1000;
    constexpr int32 DROP_ORDER_WAIT_MS = 500;

    Group const* const group = me->GetGroup();
    if (!group)
        return {};
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    if (!BotPositionOrders::PlansCarriedRow(*carried.Row, policy))
        return {};
    bool const together = BotPositionOrders::PlacesTogether(*carried.Row, policy);
    Optional<BotOrder::Order> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return {};
        BotPositionPlan::Lane lane = controller->PositionLane();
        if (!lane.Planned(group->GetGUID()))
            return {};
        if (BotOrder::Order const* const order = lane.AreaOrderOf(me->GetGUID(), me->GetGUID(), carried.AuraCastId))
            mine = *order;
    }
    if (!mine)
    {
        Aura const* const aura = me->GetAura(carried.Row->TriggerSpellId);
        if (aura && aura->GetMaxDuration() - aura->GetDuration() > (together ? DROP_ORDER_WAIT_MS : CARRIED_ORDER_WAIT_MS))
            return {};
        return false;
    }
    // Drops placed together are ordered once: a bearer whose order failed chooses for itself.
    Optional<bool> const failed = together ? Optional<bool>() : Optional<bool>(false);
    if (!BotOrder::IsOpen(mine->State))
        return failed;

    // The executor's check while the order is unfired: held in place, or the spot out of the run's reach before the area
    // lands. A stack's bearer holds its own place.
    uint32 const now = getMSTime();
    float const spotYd = me->GetExactDist2d(mine->Position.X, mine->Position.Y);
    bool const arrived = spotYd <= std::min(1.5f, mine->Position.ToleranceYd);
    BotOrder::Reason refusal = BotOrder::Reason::None;
    if (BotOrder::IsUnfired(mine->State) && !arrived)
    {
        float const runSeconds = float(std::max<int64>(BotOrder::Diff(mine->Position.DeadlineMs, now), 0)) / 1000.0f;
        if (!me->IsAlive())
            refusal = BotOrder::Reason::Dead;
        else if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT))
            refusal = BotOrder::Reason::Stunned;
        else if (spotYd > mine->Position.ToleranceYd + me->GetSpeed(MOVE_RUN) * runSeconds)
            refusal = BotOrder::Reason::Range;
        else if (together && DropSpotInHazard(me, carried.Row->GatherEntry, mine->Position.X, mine->Position.Y))
            refusal = BotOrder::Reason::Hazard;
    }
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return {};
        BotOrder::Board& board = controller->OrderBoard();
        if (mine->State == BotOrder::OrderState::Issued || refusal != BotOrder::Reason::None)
            board.Ack(mine->Id, refusal, now);
        if (refusal == BotOrder::Reason::None && arrived && BotOrder::IsUnfired(mine->State))
            controller->PositionLane().Fire(mine->Id, now);
        BotOrder::EmitChanges(board, me->GetMap());
    }
    if (refusal != BotOrder::Reason::None)
        return failed;

    _carriedHasSpot = true;
    _carriedX = mine->Position.X;
    _carriedY = mine->Position.Y;
    _carriedZ = me->GetPositionZ();
    if (_carriedOrderId != mine->Id)
    {
        _carriedOrderId = mine->Id;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried").UInt("spell_id", carried.Row->TriggerSpellId)
            .Str("spell", BotHazard::GetSpellName(carried.Row->TriggerSpellId)).UInt("area_spell_id", carried.Row->AreaSpellId)
            .Real("radius", carried.Radius).UInt("remaining_ms", uint32(std::max(carried.RemainingMs, 0)))
            .Str("chosen", mine->Kind == BotOrder::OrderKind::Stack ? "order_stack" : together ? "order_drop" : "order_spread").Real("spot_x", _carriedX)
            .Real("spot_y", _carriedY).Real("travel_yd", spotYd).Real("nearest_member_yd", mine->Position.ClearYd)
            .UInt("order_id", mine->Id).UInt("attempt", mine->Attempt).Emit();
    }
    return true;
}

bool BotAI::UpdateEncounterStack()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterSoakStack);
    // A walk order to the stack's point is not re-issued sooner than this.
    constexpr uint32 STACK_MOVE_REPEAT_MS = 500;

    Group const* const group = me->GetGroup();
    if (!group)
        return false;
    Optional<BotOrder::Order> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return false;
        BotPositionPlan::Lane lane = controller->PositionLane();
        if (!lane.Planned(group->GetGUID()))
            return false;
        if (BotOrder::Order const* const order = lane.OpenStackOf(me->GetGUID()))
            mine = *order;
    }
    if (!mine)
        return false;

    uint32 const now = getMSTime();
    float const spotYd = me->GetExactDist2d(mine->Position.X, mine->Position.Y);
    // Inside the area with a yard to spare.
    bool const arrived = spotYd <= std::max(mine->Position.ToleranceYd - 1.0f, 1.0f);
    BotOrder::Reason refusal = BotOrder::Reason::None;
    if (BotOrder::IsUnfired(mine->State) && !arrived)
    {
        float const runSeconds = float(std::max<int64>(BotOrder::Diff(mine->Position.DeadlineMs, now), 0)) / 1000.0f;
        if (!me->IsAlive())
            refusal = BotOrder::Reason::Dead;
        else if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT))
            refusal = BotOrder::Reason::Stunned;
        else if (spotYd > mine->Position.ToleranceYd + me->GetSpeed(MOVE_RUN) * runSeconds)
            refusal = BotOrder::Reason::Range;
    }
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return false;
        BotOrder::Board& board = controller->OrderBoard();
        if (mine->State == BotOrder::OrderState::Issued || refusal != BotOrder::Reason::None)
            board.Ack(mine->Id, refusal, now);
        if (refusal == BotOrder::Reason::None && arrived && BotOrder::IsUnfired(mine->State))
            controller->PositionLane().Fire(mine->Id, now);
        BotOrder::EmitChanges(board, me->GetMap());
    }
    if (refusal != BotOrder::Reason::None || BotOrder::After(now, mine->Position.DeadlineMs))
        return false;
    if (arrived)
    {
        if (me->isMoving())
            me->StopMoving();
        return true;
    }
    if (_stackMoveMs && getMSTimeDiff(_stackMoveMs, now) < STACK_MOVE_REPEAT_MS)
        return true;
    _stackMoveMs = now ? now : 1;
    float x = mine->Position.X;
    float y = mine->Position.Y;
    float z = me->GetPositionZ();
    me->UpdateAllowedPositionZ(x, y, z);
    BotEncounter::DetourFor(me, x, y, z);
    if (UseWalkAbility(x, y, z, "stack") != 2)
        me->GetMotionMaster()->MovePoint(0, x, y, z);
    return true;
}
