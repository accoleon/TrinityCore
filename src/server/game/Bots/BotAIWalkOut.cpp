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
#include "BotAI.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotOrderEmit.h"
#include "BotPerf.h"
#include "BotPositionOrders.h"
#include "BotPositionPlanner.h"
#include "BotRotationMgr.h"


Optional<bool> BotAI::ExecuteWalkOutOrder(BotEncounter::WalkOutRule const& rule, Unit* caster, bool landed)
{
    Group const* const group = me->GetGroup();
    if (!group || !caster)
        return {};
    Spell const* const spell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    if (!spell || spell->GetSpellInfo()->Id != rule.CastSpell || !BotPositionOrders::PlansWalkOut(rule.Yards, ThreatVictimOf(caster) == me))
        return {};
    Optional<BotOrder::Order> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return {};
        BotPositionPlan::Lane lane = controller->PositionLane();
        if (!lane.Planned(group->GetGUID()))
            return {};
        if (BotOrder::Order const* const order = lane.WalkOutOf(me->GetGUID(), caster->GetGUID(), spell->m_castId))
            mine = *order;
    }
    // The controller plans this walk-out: the bot picks no spot of its own for the cast.
    _encounterWalkOutOrdered = true;
    if (!mine || mine->State == BotOrder::OrderState::Refused || mine->State == BotOrder::OrderState::Cancelled
        || mine->State == BotOrder::OrderState::Expired)
        return false;

    // The executor's check, on every tick until the bot stands at the spot: held in place, or the spot out of the run's
    // reach in the time the order leaves.
    uint32 const now = getMSTime();
    float const spotYd = me->GetExactDist2d(mine->Position.X, mine->Position.Y);
    bool const arrived = spotYd <= 1.5f;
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
            return {};
        BotOrder::Board& board = controller->OrderBoard();
        if (mine->State == BotOrder::OrderState::Issued || refusal != BotOrder::Reason::None)
            board.Ack(mine->Id, refusal, now);
        if (refusal == BotOrder::Reason::None && arrived && BotOrder::IsUnfired(mine->State))
            controller->PositionLane().Fire(mine->Id, now);
        BotOrder::EmitChanges(board, me->GetMap());
    }
    if (refusal != BotOrder::Reason::None)
    {
        // The bot gives the spot up; the controller orders another one, or none.
        _encounterWalkOut = false;
        return false;
    }

    if (!_encounterWalkOut || _encounterWalkOutSpell != rule.CastSpell
        || std::hypot(_encounterWalkOutX - mine->Position.X, _encounterWalkOutY - mine->Position.Y) > 0.5f)
    {
        _encounterWalkOut = true;
        _encounterWalkOutSpell = rule.CastSpell;
        _encounterWalkOutX = mine->Position.X;
        _encounterWalkOutY = mine->Position.Y;
        _encounterWalkOutZ = EncounterSpotFloor(me, mine->Position.X, mine->Position.Y);
        _encounterWalkOutEdge = mine->Position.Edge;
        _encounterWalkOutLanded = landed;
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
        BotEvent("Combat", "encounter", "walk_out").Bot(me).UInt("encounter", policy ? policy->DungeonEncounterId : 0)
            .UInt("spell", rule.CastSpell).Str("result", mine->Position.Edge ? "order_edge" : "order").Str("caster", caster->GetName())
            .Bool("casting", true).Real("spot_boss_yd", caster->GetExactDist2d(_encounterWalkOutX, _encounterWalkOutY))
            .Bool("boss_on_me", ThreatVictimOf(caster) == me).Real("spot_x", _encounterWalkOutX).Real("spot_y", _encounterWalkOutY)
            .Real("travel_yd", spotYd).Real("nearest_member_yd", mine->Position.ClearYd).UInt("order_id", mine->Id)
            .UInt("attempt", mine->Attempt).Emit();
    }
    return true;
}

bool BotAI::UpdateEncounterWalkOut()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterWalkOut);
    auto release = [this](char const* why)
    {
        if (_encounterWalkOut)
        {
            float nearest = -1.0f;
            if (Group* const group = me->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player* const member = reference.GetSource(); member && member != me && member->IsAlive() && member->IsInMap(me))
                        if (float const yd = me->GetExactDist2d(member); nearest < 0.0f || yd < nearest)
                            nearest = yd;
            BotEvent("Combat", "encounter", "walk_out_end").Bot(me).UInt("spell", _encounterWalkOutSpell).Str("why", why)
                .Real("nearest_member_yd", nearest).Real("spot_yd", std::hypot(me->GetPositionX() - _encounterWalkOutX, me->GetPositionY() - _encounterWalkOutY))
                .Bool("landed", _encounterWalkOutLanded).Emit();
        }
        _encounterWalkOut = false;
        _encounterWalkOutSpell = 0;
        _encounterWalkOutLanded = false;
        _encounterWalkOutRefusedLogged = false;
        _encounterWalkOutHoldUntilMs = 0;
        _encounterWalkOutRepickMs = 0;
        _encounterWalkOutOrdered = false;
        return false;
    };

    // The fight can end (the boss dies) with echoes of an edge walk's cast still in flight: the bot keeps its spot until
    // they have landed.
    auto holdForEchoes = [this]()
    {
        int64 next = 0;
        int64 last = 0;
        if (!me->IsAlive() || !_encounterWalkOut || !_encounterWalkOutEdge || !BotHazard::PendingImpactWindow(me->GetGUID(), next, last))
            return false;
        if (me->GetExactDist2d(_encounterWalkOutX, _encounterWalkOutY) > 1.5f)
            EncounterMoveTo(_encounterWalkOutX, _encounterWalkOutY, _encounterWalkOutZ, "walk_out", /*hazards=*/false);
        else if (me->isMoving())
            me->StopMoving();
        return true;
    };

    if (!me->IsAlive() || !me->IsInCombat() || !me->GetGroup())
        return holdForEchoes() ? true : release("not_fighting");
    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || policy->WalkOuts.empty())
        return holdForEchoes() ? true : release("no_rule");

    BotEncounter::WalkOutRule const* rule = nullptr;
    Unit* caster = nullptr;
    bool casting = false;
    for (BotEncounter::WalkOutRule const& candidate : policy->WalkOuts)
    {
        std::list<Creature*> found;
        BotPerf::Timed(BotPerf::Id::EncounterCasterScan, [&] { me->GetCreatureListWithEntryInGrid(found, candidate.CasterEntry, EncounterSearchYards); });
        for (Creature* creature : found)
        {
            if (!creature->IsAlive())
                continue;
            Spell const* const spell = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            if (spell && spell->GetSpellInfo()->Id == candidate.CastSpell && spell->m_targets.GetUnitTarget() == me)
            {
                rule = &candidate;
                caster = creature;
                casting = true;
                break;
            }
        }
        // An aura whose area the controller places (a spread or stack order) is walked by that order
        // (`ExecuteCarriedOrder`, under the carried-area layer), not by this rule.
        if (!rule && me->HasAura(candidate.CastSpell) && !CarriedPlacedByController(candidate.CastSpell))
        {
            rule = &candidate;
            caster = boss;
        }
        if (rule)
            break;
    }
    // An edge walk keeps its spot until the cast's last echo has landed: the echoes are still in flight when the aura
    // ends, and they land at the target's position at landing time. The hold runs to the last echo announced for this
    // bot (`BotHazard::PendingImpactWindow`) plus a margin.
    constexpr uint32 EchoHoldMarginMs = 500;
    int64 impactNextMs = 0;
    int64 impactLastMs = 0;
    bool const impactsPending = _encounterWalkOut && _encounterWalkOutEdge
        && BotHazard::PendingImpactWindow(me->GetGUID(), impactNextMs, impactLastMs);
    uint32 const holdNow = getMSTime();
    if (impactsPending)
    {
        uint32 const until = holdNow + uint32(impactLastMs) + EchoHoldMarginMs;
        if (!_encounterWalkOutHoldUntilMs || int32(until - _encounterWalkOutHoldUntilMs) > 0)
            _encounterWalkOutHoldUntilMs = until ? until : 1;
    }
    bool holding = false;
    if (!rule && _encounterWalkOut && _encounterWalkOutEdge && _encounterWalkOutHoldUntilMs
        && int32(_encounterWalkOutHoldUntilMs - holdNow) > 0)
    {
        for (BotEncounter::WalkOutRule const& candidate : policy->WalkOuts)
            if (candidate.CastSpell == _encounterWalkOutSpell)
                rule = &candidate;
        if (rule)
        {
            holding = true;
            caster = boss;
        }
    }
    if (!rule)
        return release(_encounterWalkOutHoldUntilMs ? "echoes_landed" : "resolved");

    bool const landed = me->HasAura(rule->CastSpell);
    // The other members' centre, and the nearest of them.
    auto nearestMember = [this](float x, float y)
    {
        float nearest = -1.0f;
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member != me && member->IsAlive() && member->IsInMap(me))
                    if (float const yd = member->GetExactDist2d(x, y); nearest < 0.0f || yd < nearest)
                        nearest = yd;
        return nearest;
    };
    if (landed && !_encounterWalkOutLanded && _encounterWalkOut)
    {
        _encounterWalkOutLanded = true;
        BotEvent("Combat", "encounter", "walk_out_landed").Bot(me).UInt("spell", rule->CastSpell)
            .Real("nearest_member_yd", nearestMember(me->GetPositionX(), me->GetPositionY()))
            .Real("boss_yd", caster ? me->GetExactDist2d(caster) : -1.0f)
            .Real("spot_yd", std::hypot(me->GetPositionX() - _encounterWalkOutX, me->GetPositionY() - _encounterWalkOutY)).Emit();
    }

    // On an instance whose controller plans the walk-out, the spot is its order's.
    if (casting && caster && !holding)
        if (Optional<bool> const ordered = ExecuteWalkOutOrder(*rule, caster, landed); ordered && !*ordered)
            return false;

    // The target that holds the casting boss walks out for the cast, and the other tank taunts the boss when the cast
    // lands (UpdateEncounterTankSwap), so the boss stays at its stand. Without another tank whose taunt is ready by then,
    // it steps only a few yards out on the side away from the disk: the boss, which follows it when the cast ends, stays
    // near its stand.
    // A rule of 30 yd or more is a cast whose damage falls with the distance from the caster (Possession Barrage): its
    // target walks out in full even when the boss follows it.
    constexpr float FullWalkOutYards = 30.0f;
    bool shortStep = false;
    if (casting && !_encounterWalkOut && caster && ThreatVictimOf(caster) == me && rule->Yards < FullWalkOutYards)
        if (Spell const* const spell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            shortStep = !OtherTankCanTaunt(caster->ToCreature(), uint32(std::max(spell->GetTimer(), 0)));

    BotEncounter::NoGo noGo;
    bool const hasNoGo = BotEncounter::ActiveNoGo(me, noGo);
    if (shortStep && hasNoGo)
    {
        constexpr float ShortStepYards = 6.0f;
        float const out = std::atan2(caster->GetPositionY() - noGo.Y, caster->GetPositionX() - noGo.X);
        float const x = me->GetPositionX() + std::cos(out) * ShortStepYards;
        float const y = me->GetPositionY() + std::sin(out) * ShortStepYards;
        float z = 0.0f;
        VictimHold const noHold;
        bool const usable = EscapeSpotUsable(me, noHold, x, y, z);
        if (usable)
        {
            _encounterWalkOutX = x;
            _encounterWalkOutY = y;
            _encounterWalkOutZ = z;
        }
        else
        {
            _encounterWalkOutX = me->GetPositionX();
            _encounterWalkOutY = me->GetPositionY();
            _encounterWalkOutZ = me->GetPositionZ();
        }
        _encounterWalkOut = true;
        _encounterWalkOutSpell = rule->CastSpell;
        _encounterWalkOutLanded = landed;
        BotEvent("Combat", "encounter", "walk_out").Bot(me).UInt("encounter", policy->DungeonEncounterId).UInt("spell", rule->CastSpell)
            .Str("result", usable ? "short_step" : "short_step_in_place").Str("caster", caster->GetName()).Bool("casting", casting)
            .Bool("boss_on_me", true).Real("spot_x", _encounterWalkOutX).Real("spot_y", _encounterWalkOutY)
            .Real("travel_yd", std::hypot(_encounterWalkOutX - me->GetPositionX(), _encounterWalkOutY - me->GetPositionY()))
            .Real("spot_no_go_yd", std::hypot(_encounterWalkOutX - noGo.X, _encounterWalkOutY - noGo.Y))
            .Real("nearest_member_yd", nearestMember(_encounterWalkOutX, _encounterWalkOutY)).Emit();
    }
    // An edge spot another member has come within KeepClearYards of, while echoes are in flight, is picked again.
    constexpr float KeepClearYards = 12.0f;
    constexpr uint32 RepickGapMs = 500;
    bool repick = false;
    float repickBaseYd = -1.0f;
    if (_encounterWalkOut && _encounterWalkOutEdge && _encounterWalkOutSpell == rule->CastSpell && (holding || landed) && impactsPending
        && getMSTimeDiff(_encounterWalkOutRepickMs, holdNow) >= RepickGapMs)
    {
        float const spotClear = nearestMember(_encounterWalkOutX, _encounterWalkOutY);
        if (spotClear >= 0.0f && spotClear < KeepClearYards)
        {
            repick = true;
            repickBaseYd = spotClear;
            _encounterWalkOutRepickMs = holdNow ? holdNow : 1;
        }
    }
    // A walk-out the controller ordered keeps the order's spot; only the re-pick while echoes are in flight is the bot's.
    if (_encounterWalkOutOrdered && !_encounterWalkOut)
        return false;
    if ((!_encounterWalkOutOrdered && (!_encounterWalkOut || _encounterWalkOutSpell != rule->CastSpell)) || repick)
    {
        float sumX = 0.0f;
        float sumY = 0.0f;
        uint32 members = 0;
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member != me && member->IsAlive() && member->IsInMap(me)
                    && me->GetExactDist2d(member) < 80.0f)
                {
                    sumX += member->GetPositionX();
                    sumY += member->GetPositionY();
                    ++members;
                }
        if (!members)
            return release("alone");
        float const centreX = sumX / float(members);
        float const centreY = sumY / float(members);
        float away = std::atan2(me->GetPositionY() - centreY, me->GetPositionX() - centreX);
        if (me->GetExactDist2d(centreX, centreY) < 2.0f)
            away = policy->Stand.Bearing;
        std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
        VictimHold const noHold;
        // The candidates: rings round the bot and round the members' centre. A spot the rule's yards from every member
        // wins, then the shortest walk (a walk round the no-go disk counts its detour); a walk longer than the cast leaves
        // time for is no candidate.
        struct Candidate
        {
            float X;
            float Y;
            float Score;
            float Clear;
            float Travel;
        };
        std::vector<Candidate> candidates;
        uint32 tried = 0;
        float const speed = me->GetSpeed(MOVE_RUN);
        float maxTravel = std::max(15.0f, speed * 5.0f);
        // A cast whose damage falls with the distance (rule of 30 yd or more) in an encounter with an arena: its target
        // runs to the arena's edge on the far side from the raid, as far as the rest of the cast lets it.
        bool const edgeWalk = rule->Yards >= FullWalkOutYards && policy->Arena.Radius > 0.0f;
        constexpr float EdgeMarginYards = 5.0f;
        if (edgeWalk && casting && caster)
            if (Spell const* const spell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                maxTravel = std::max(maxTravel, speed * (float(std::max(spell->GetTimer(), 0)) / 1000.0f + 1.0f));
        // A re-pick walks only as far as the time before the next echo lands allows.
        if (repick)
            maxTravel = speed * (float(std::max<int64>(impactNextMs, 0)) / 1000.0f);
        bool edgeCandidate = false;
        auto consider = [&](float x, float y)
        {
            ++tried;
            if (hasNoGo && BotEncounter::InsideNoGo(noGo, x, y, me->GetCombatReach() + 1.0f))
                return;
            // With a stand, the spot is on the stand's side of the disk: the boss that follows its tank out and back
            // never crosses the disk.
            if (hasNoGo && policy->Stand.BossYd > 0.0f
                && (x - noGo.X) * std::cos(policy->Stand.Bearing) + (y - noGo.Y) * std::sin(policy->Stand.Bearing) < noGo.Radius)
                return;
            if (EncounterSpotInHazard(me, hazards, policy, x, y))
                return;
            float travel = me->GetExactDist2d(x, y);
            float wx = 0.0f;
            float wy = 0.0f;
            if (hasNoGo && BotEncounter::NoGoDetour(noGo, me->GetCombatReach() + 1.0f, me->GetPositionX(), me->GetPositionY(), x, y, wx, wy))
                travel = me->GetExactDist2d(wx, wy) + std::hypot(x - wx, y - wy) + noGo.Radius;
            if (travel > maxTravel)
                return;
            if (edgeCandidate)
            {
                // An edge spot farther from every member wins; the walk breaks a tie. Every edge spot ranks before the
                // rings round the bot, which stay as the fallback.
                float const clear = nearestMember(x, y);
                if (repick && clear <= repickBaseYd + 1.0f)
                    return;
                candidates.push_back({ x, y, -1000.0f - clear + 0.1f * travel, clear, travel });
                return;
            }
            if (repick)
                return;
            float const clear = std::min(nearestMember(x, y), rule->Yards);
            candidates.push_back({ x, y, travel + 3.0f * (rule->Yards - clear), clear, travel });
        };
        if (edgeWalk)
        {
            edgeCandidate = true;
            float const edge = policy->Arena.Radius - EdgeMarginYards;
            for (uint32 i = 0; i < 72; ++i)
            {
                float const angle = float(2.0 * M_PI) * float(i) / 72.0f;
                consider(policy->Arena.X + std::cos(angle) * edge, policy->Arena.Y + std::sin(angle) * edge);
            }
            edgeCandidate = false;
        }
        for (float const distance : { rule->Yards * 0.6f, rule->Yards, rule->Yards * 1.3f })
            for (uint32 i = 0; i < 24; ++i)
            {
                float const angle = away + float(2.0 * M_PI) * float(i) / 24.0f;
                consider(me->GetPositionX() + std::cos(angle) * distance, me->GetPositionY() + std::sin(angle) * distance);
                consider(centreX + std::cos(angle) * (distance + 2.0f), centreY + std::sin(angle) * (distance + 2.0f));
            }
        std::sort(candidates.begin(), candidates.end(), [](Candidate const& a, Candidate const& b) { return a.Score < b.Score; });
        bool found = false;
        uint32 queries = 0;
        for (Candidate const& candidate : candidates)
        {
            if (queries++ >= 8)
                break;
            float z = 0.0f;
            if (!EscapeSpotUsable(me, noHold, candidate.X, candidate.Y, z))
                continue;
            _encounterWalkOutX = candidate.X;
            _encounterWalkOutY = candidate.Y;
            _encounterWalkOutZ = z;
            _encounterWalkOutEdge = candidate.Score < -500.0f;
            found = true;
            break;
        }
        if (!found && repick)
        {
            // No edge spot is clearer and reachable in time: the bot keeps the spot it has.
        }
        else if (!found)
        {
            if (!_encounterWalkOutRefusedLogged)
            {
                _encounterWalkOutRefusedLogged = true;
                BotEvent("Combat", "encounter", "walk_out").Bot(me).UInt("spell", rule->CastSpell).Str("result", "no_spot").UInt("tried", tried)
                    .Real("centre_yd", me->GetExactDist2d(centreX, centreY)).Emit();
            }
            return false;
        }
        if (found)
        {
        _encounterWalkOut = true;
        _encounterWalkOutSpell = rule->CastSpell;
        if (!repick)
            _encounterWalkOutLanded = landed;
        BotEvent("Combat", "encounter", "walk_out").Bot(me).UInt("encounter", policy->DungeonEncounterId).UInt("spell", rule->CastSpell)
            .Str("result", repick ? "edge_repick" : edgeWalk && _encounterWalkOutEdge ? "edge" : "spot").Str("caster", caster ? caster->GetName() : std::string()).Bool("casting", casting)
            .Real("spot_boss_yd", caster ? caster->GetExactDist2d(_encounterWalkOutX, _encounterWalkOutY) : -1.0f)
            .Bool("boss_on_me", caster && ThreatVictimOf(caster) == me)
            .Real("spot_x", _encounterWalkOutX).Real("spot_y", _encounterWalkOutY)
            .Real("travel_yd", std::hypot(_encounterWalkOutX - me->GetPositionX(), _encounterWalkOutY - me->GetPositionY()))
            .Real("centre_yd", std::hypot(_encounterWalkOutX - centreX, _encounterWalkOutY - centreY))
            .Real("nearest_member_yd", nearestMember(_encounterWalkOutX, _encounterWalkOutY))
            .Real("nearest_member_now_yd", nearestMember(me->GetPositionX(), me->GetPositionY())).UInt("tried", tried)
            .Bool("holding", holding).Real("was_clear_yd", repickBaseYd).Emit();
        }
    }

    float const z = _encounterWalkOutZ;
    if (me->GetExactDist2d(_encounterWalkOutX, _encounterWalkOutY) > 1.5f)
        // The spot itself is clear of the fight's ground hazards; the walk to it goes round the no-go disk only, as a
        // detour round each moving hazard turns the walk back and forth until the cast ends.
        EncounterMoveTo(_encounterWalkOutX, _encounterWalkOutY, z, "walk_out", /*hazards=*/false);
    else
    {
        if (me->isMoving())
            me->StopMoving();
        if (caster)
            FaceForAction(me, caster);
    }
    return true;
}

bool BotAI::UpdateEncounterTankStand(Unit* target)
{
    if (!target || !sBotLfgMgr->IsPartyTank(me))
        return false;
    BotEncounter::NoGo noGo;
    if (!BotEncounter::ActiveNoGo(me, noGo) || noGo.Rule->Stand.BossYd <= 0.0f)
        return false;
    Creature* const boss = target->ToCreature();
    // An add near the disk: the tank takes it from a spot outside the disk, as a melee member does.
    if (!boss || std::find(noGo.Rule->BossEntries.begin(), noGo.Rule->BossEntries.end(), boss->GetEntry()) == noGo.Rule->BossEntries.end())
        return UpdateEncounterMeleeRim(target);

    Unit* const victim = boss->GetVictim();
    if (victim != me)
    {
        // The boss is on the other tank: this one stands with the melee.
        Player* const holder = victim ? victim->ToPlayer() : nullptr;
        if (holder && IsPartyMate(holder) && sBotLfgMgr->IsPartyTank(holder))
            return UpdateEncounterMeleeRim(target);
        // The boss outside the disk on nobody's tank (walking back to its home, or on a member): the tank fights it from
        // a spot outside the disk, never following it in.
        // The boss inside the disk on nobody's tank (the pull, or a member it turned on): the tank takes it from its
        // stand with a taunt instead of walking in.
        if (!BotEncounter::InsideNoGo(noGo, boss->GetPositionX(), boss->GetPositionY(), 0.0f))
            return UpdateEncounterMeleeRim(target);
        uint32 const tauntNow = getMSTime();
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(me, BotRotationDsl::DerivedSpell::Taunt);
        SpellInfo const* const tauntInfo = taunt ? sSpellMgr->GetSpellInfo(taunt, me->GetMap()->GetDifficultyID()) : nullptr;
        if (tauntInfo && me->GetSpellHistory()->IsReady(tauntInfo) && me->IsWithinDistInMap(boss, 30.0f) && me->IsWithinLOSInMap(boss)
            && (!_encounterSwapMs || getMSTimeDiff(_encounterSwapMs, tauntNow) >= 1500))
        {
            _encounterSwapMs = tauntNow ? tauntNow : 1;
            if (me->IsNonMeleeSpellCast(false))
                me->InterruptNonMeleeSpells(false);
            FaceForAction(me, boss);
            SpellCastResult const result = me->CastSpell(boss, taunt, CastSpellExtraArgs());
            BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank_taunt").UInt("encounter", noGo.Rule->DungeonEncounterId)
                .Str("victim", victim ? victim->GetName() : std::string("none")).UInt("taunt", taunt)
                .Str("result", result == SPELL_CAST_OK ? "taunted" : "failed").UInt("cast_result", uint32(result)).Emit();
        }
    }

    // The stand works only on a boss that walks to its tank. One that is not on this tank (no victim during a channelled
    // phase at her home, or a member until the taunt lands), or one rooted or casting out of the tank's reach, stays
    // where it is: the tank fights it from the melee spot beside it instead of waiting at the stand out of reach.
    if (boss->GetVictim() != me || (boss->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_CASTING) && !me->IsWithinMeleeRange(boss)))
    {
        uint32 const heldNow = getMSTime();
        if (!_encounterTankHeldLogMs || getMSTimeDiff(_encounterTankHeldLogMs, heldNow) >= 5000)
        {
            _encounterTankHeldLogMs = heldNow ? heldNow : 1;
            BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank_held_boss").UInt("encounter", noGo.Rule->DungeonEncounterId)
                .Str("victim", boss->GetVictim() ? boss->GetVictim()->GetName() : std::string("none"))
                .Bool("rooted", boss->HasUnitState(UNIT_STATE_ROOT)).Bool("casting", boss->HasUnitState(UNIT_STATE_CASTING))
                .Real("boss_no_go_yd", std::hypot(boss->GetPositionX() - noGo.X, boss->GetPositionY() - noGo.Y))
                .Bool("in_reach", me->IsWithinMeleeRange(boss)).Emit();
        }
        return UpdateEncounterMeleeRim(target);
    }

    // The boss is on this tank: the tank stands BossYd plus its melee reach from the centre on the stand's bearing, so the
    // boss, which comes to melee reach of it, stops about BossYd from the centre.
    float const reach = me->GetMeleeRange(boss);
    float standYd = noGo.Rule->Stand.BossYd + std::max(reach - 1.0f, 2.0f);
    float bearing = noGo.Rule->Stand.Bearing;
    // On an instance whose controller plans the stand, the place is the tank's stand order's.
    Optional<BotOrder::Order> const order = StandOrder(BotOrder::PositionRole::Tank);
    bool const ordered = order && order->Target == boss->GetGUID();
    if (ordered)
    {
        standYd = order->Position.RadiusYd;
        bearing = order->Position.Bearing;
    }
    // A boss left farther out than its stand (it followed a member out) comes back in only when its tank stands nearer
    // the centre by as much: it walks no closer than melee reach of the tank.
    float const bossOut = std::hypot(boss->GetPositionX() - noGo.X, boss->GetPositionY() - noGo.Y) - noGo.Rule->Stand.BossYd;
    if (victim == me && bossOut > 3.0f)
        standYd = std::max(standYd - bossOut, noGo.Radius + me->GetCombatReach() + 1.5f);
    float const x = noGo.X + std::cos(bearing) * standYd;
    float const y = noGo.Y + std::sin(bearing) * standYd;
    float const z = EncounterSpotFloor(me, x, y);

    uint32 const now = getMSTime();
    float const away = me->GetExactDist2d(x, y);
    if (ordered && order->State == BotOrder::OrderState::Accepted && away <= 1.5f)
        FireStandOrder(order->Id);
    if (_encounterStandKind != 1 || getMSTimeDiff(_encounterStandLogMs, now) >= 5000)
    {
        _encounterStandKind = 1;
        _encounterStandLogMs = now;
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank").UInt("encounter", noGo.Rule->DungeonEncounterId)
            .Real("spot_x", x).Real("spot_y", y).Real("spot_yd", away).Real("reach", reach)
            .Real("no_go_yd", std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y))
            .Real("boss_no_go_yd", std::hypot(boss->GetPositionX() - noGo.X, boss->GetPositionY() - noGo.Y))
            .Bool("in_reach", me->IsWithinMeleeRange(boss)).Emit();
    }
    MotionMaster* const motion = me->GetMotionMaster();
    if (away > 1.5f)
    {
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        EncounterMoveTo(x, y, z, "tank_stand");
        return true;
    }
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    FaceForAction(me, boss);
    return true;
}
