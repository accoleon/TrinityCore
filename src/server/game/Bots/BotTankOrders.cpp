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

#include "BotTankOrders.h"
#include "BotAI.h"
#include "BotAIInternal.h"
#include "BotBurstOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotFloor.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotSoakStandIn.h"
#include "BotTakenDamage.h"
#include "BotWakeGate.h"
#include "Creature.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include <algorithm>
#include <limits>
#include <set>
#include <tuple>

namespace
{
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotOrder::TankRole;

    // An issued taunt not acknowledged within this is refused{unknown}; a taunt is cast by its deadline.
    constexpr uint32 TAUNT_ACK_TIMEOUT_MS = 1000;
    constexpr uint32 TAUNT_DEADLINE_MS = 6000;
    // A boss is not given a new taunt order within this of its last one.
    constexpr uint32 TAUNT_GAP_MS = 1500;
    // A boss's opening taunt is issued within this of the first plan that sees it engaged.
    constexpr uint32 OPENING_TAUNT_MS = 3000;
    // A home spot stands this share of the tank's melee reach from the boss's home.
    constexpr float HOME_REACH_SHARE = 0.6f;
    // A closed record stays this long.
    constexpr uint32 KEEP_MS = 60000;

    /// The share of \a hit the member's own defensive \a wall takes away: all of it when it makes immune to the hit's school.
    float WallShare(uint32 wall, SpellInfo const* hit)
    {
        float share = BotRotationDetail::DefensiveShare(wall);
        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(wall, DIFFICULTY_NONE); info && !hit->HasAttribute(SPELL_ATTR0_NO_IMMUNITIES))
            for (SpellEffectInfo const& effect : info->GetEffects())
                if ((effect.IsAura(SPELL_AURA_SCHOOL_IMMUNITY) || effect.IsAura(SPELL_AURA_DAMAGE_IMMUNITY))
                    && (uint32(effect.MiscValue) & hit->GetSchoolMask()) == uint32(hit->GetSchoolMask()))
                    share = 1.0f;
        return share;
    }

    /// The member of \a members that takes \a impact while no tank lives.
    std::optional<BotSoakStandIn::Choice> StandInFor(std::vector<Player*> const& members, Creature* caster,
        BotHazard::PendingImpactInfo const& impact, float share)
    {
        SpellInfo const* const hit = sSpellMgr->GetSpellInfo(impact.SpellId, caster->GetMap()->GetDifficultyID());
        if (!hit || impact.InMs <= 0)
            return std::nullopt;
        uint32 const gameNow = GameTime::GetGameTimeMS();
        std::vector<BotSoakStandIn::Candidate> candidates;
        for (Player* const member : members)
        {
            if (!member->IsAlive() || !sBotMgr->IsBotLoggedIn(member->GetGUID())
                || member->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
                continue;
            BotSoakStandIn::Candidate candidate;
            candidate.Guid = member->GetGUID();
            candidate.Healer = sBotRotationMgr->IsPartyHealer(member);
            candidate.HealthPct = member->GetHealthPct();
            candidate.HitPct = sBotRotationMgr->HitHealthPct(caster, impact.SpellId, member)
                * float(BotTakenDamage::ShareNow(member, caster, BotTakenDamage::KindOf(hit, SPELL_DIRECT_DAMAGE)));
            candidate.WalkSec = std::max(member->GetExactDist2d(impact.X, impact.Y) - impact.Radius * share, 0.0f)
                / std::max(member->GetSpeed(MOVE_RUN), 0.1f);
            if (BotRotationDsl::Program const* const program = BotRotationDetail::RotationProgramOf(member))
                for (BotDefensivePlan::Defensive const& own : BotRotationDetail::OwnDefensivesOf(member, BotRotationDetail::SelfDeadlySpellsOf(*program), gameNow))
                    if (!own.StandsUntilMs)
                        candidate.Walls.push_back({ own.Spell, WallShare(own.Spell, hit), own.ReadyInMs, own.DurationMs });
            candidates.push_back(std::move(candidate));
        }
        return BotSoakStandIn::Choose(candidates, uint32(impact.InMs));
    }

    bool IsTank(Order const& order, TankRole role)
    {
        return order.Kind == OrderKind::Tank && order.Tank.Role == role;
    }

    /// The stacks of the swap aura \a tank carries that count for \a boss.
    uint32 StacksFor(BotEncounter::Policy const& policy, Player const* tank, Creature const* boss, std::vector<Creature*> const& engaged)
    {
        if (!tank || !policy.TankSwap.Aura)
            return 0;
        if (!policy.TankSwap.PerBoss)
            return tank->GetAuraCount(policy.TankSwap.Aura);
        bool fromBoss = false;
        for (Creature const* source : engaged)
            if (tank->GetAura(policy.TankSwap.Aura, source->GetGUID()))
                fromBoss = true;
        // An aura no engaged boss applied counts for every boss.
        if (!fromBoss)
            return tank->GetAuraCount(policy.TankSwap.Aura);
        Aura const* const aura = tank->GetAura(policy.TankSwap.Aura, boss->GetGUID());
        return aura ? aura->GetStackAmount() : 0;
    }

    /// A hold cast of the swap is in progress: a boss casts it, or a member carries its aura.
    bool HoldCastActive(BotEncounter::Policy const& policy, std::vector<Creature*> const& engaged, std::vector<Player*> const& members)
    {
        for (uint32 holdCast : policy.TankSwap.HoldCasts)
        {
            for (Creature* boss : engaged)
                for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
                    if (Spell const* const spell = boss->GetCurrentSpell(slot); spell && spell->GetSpellInfo()->Id == holdCast)
                        return true;
            for (Player* member : members)
                if (member->HasAura(holdCast))
                    return true;
        }
        return false;
    }
}

std::vector<BotTankAt::CastDue> BotTankOrders::CastsDue(Creature* boss)
{
    std::vector<BotTankAt::CastDue> due;
    for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        if (Spell const* const spell = boss->GetCurrentSpell(slot))
            due.push_back({ spell->GetSpellInfo()->Id, 0, BotHazard::LandsAtPlayerSpots(spell->GetSpellInfo()->Id) });
    if (BossAI const* const ai = dynamic_cast<BossAI const*>(boss->AI()))
    {
        EventMap const& events = ai->GetBossEvents();
        std::string const script = boss->GetScriptName();
        for (EventMap::PendingEvent const& pending : events.GetPendingEvents())
            if (events.IsPhaseActive(pending.Phase))
                if (auto const* const casts = sBotHealPredict->BossEventCasts(script, pending.Id))
                    for (BotHealPredict::BossCast const& cast : *casts)
                        due.push_back({ cast.SpellId, uint32(std::max<int64>(pending.Due.count(), 0)) });
    }
    if (ScriptedCastTimeline const* const timeline = dynamic_cast<ScriptedCastTimeline const*>(boss->AI()))
    {
        std::vector<ScriptedCastTimeline::UpcomingCast> casts;
        timeline->GetUpcomingCasts(casts);
        for (ScriptedCastTimeline::UpcomingCast const& cast : casts)
            due.push_back({ cast.SpellId, uint32(std::max<int64>(cast.Due.count(), 0)) });
    }
    return due;
}

float BotTankOrders::CoverDueSec(Creature* boss, BotEncounter::Policy const& policy)
{
    float dueSec = std::numeric_limits<float>::max();
    for (BotTankAt::CastDue const& due : CastsDue(boss))
        if (std::any_of(policy.Covers.begin(), policy.Covers.end(), [&](BotEncounter::CoverRule const& rule)
            { return rule.CasterEntry == boss->GetEntry() && rule.CastSpell == due.Spell; }))
            dueSec = std::min(dueSec, float(due.InMs) / 1000.0f);
    return dueSec;
}

namespace
{
    /// A ground area this close to the tank counts toward the pile.
    constexpr float GROUND_PILE_YD = 8.0f;
    /// The pile: this many ground areas within `GROUND_PILE_YD`, one of them over the tank.
    constexpr uint32 GROUND_PILE_COUNT = 3;
    /// The step's rings round the tank and its bearings.
    constexpr float GROUND_STEP_RINGS_YD[] = { 9.0f, 12.0f, 15.0f };
    constexpr uint32 GROUND_STEP_BEARINGS = 16;
    /// A step ends on arrival (within this) or after `GROUND_STEP_MAX_MS`; the next waits `GROUND_STEP_GAP_MS` from its start.
    constexpr float GROUND_STEP_ARRIVE_YD = 1.5f;
    constexpr uint32 GROUND_STEP_MAX_MS = 4000;
    constexpr uint32 GROUND_STEP_GAP_MS = 6000;
}

namespace
{
    /// Under a cover rule the tank's spot also says where the boss stands and which side its tank holds it from. The boss is led there
    /// between two covered casts; for the cast itself the tank holds it where it is.
    void PlanCoverWalk(BotOrder::TankFields& tankAt, BotEncounter::Policy const& policy, Player const* tank, Creature* boss)
    {
        float const pullYd = tank->GetMeleeRange(boss);
        float const standYd = BotEncounter::CoverTankYd(pullYd, BotEncounter::CoverLeapRoomYd);
        tankAt.HasPlace = true;
        tankAt.Side = BotEncounter::CoverSide(boss->GetPositionX(), boss->GetPositionY(), policy.Arena.X, policy.Arena.Y, tank->GetPositionX(),
            tank->GetPositionY(), BotEncounter::CoverWalk(policy.TankAts, boss->GetEntry()));
        std::tie(tankAt.PlaceX, tankAt.PlaceY) = BotEncounter::CoverPlace(tankAt.X, tankAt.Y, tankAt.Side, standYd);

        BotEncounter::CoverLead lead;
        lead.BossYd = boss->GetExactDist2d(tankAt.PlaceX, tankAt.PlaceY);
        auto const [pullX, pullY] = BotEncounter::CoverPullSpot(tankAt.PlaceX, tankAt.PlaceY, boss->GetPositionX(), boss->GetPositionY(), pullYd);
        lead.TankYd = tank->GetExactDist2d(pullX, pullY);
        lead.StepInYd = pullYd - standYd;
        lead.TankSpeed = tank->GetSpeed(MOVE_RUN);
        lead.BossSpeed = boss->GetSpeed(MOVE_RUN);
        if (Spell const* const cast = boss->GetCurrentSpell(CURRENT_GENERIC_SPELL); cast && cast->getState() == SPELL_STATE_PREPARING)
            lead.BossWaitSec = float(std::max(cast->GetTimer(), 0)) / 1000.0f;
        // Where it holds the boss at the walk's end: from the place when the walk is still to begin, else from where the boss is now.
        float const holdX = (tankAt.Walks ? boss->GetPositionX() : tankAt.PlaceX) + std::cos(tankAt.Side) * standYd;
        float const holdY = (tankAt.Walks ? boss->GetPositionY() : tankAt.PlaceY) + std::sin(tankAt.Side) * standYd;
        lead.TurnYd = tankAt.Walks ? tank->GetExactDist2d(holdX, holdY) : std::hypot(pullX - holdX, pullY - holdY);
        tankAt.Walks = BotEncounter::CoverWalks(tankAt.Walks, boss->HasUnitState(UNIT_STATE_ROOT), lead, BotTankOrders::CoverDueSec(boss, policy));
    }

    /// A spot of a `tank_at` order.
    struct AtSpot
    {
        float X = 0.0f;
        float Y = 0.0f;
        ObjectGuid Beside;
    };

    /// The spot that brings \a boss beside a priority add which fights from where it stands: the party strikes both at once, its melee
    /// reach the add's casts, and what the add leaves as it dies lies near the boss. \a held: the tank's open order of this kind. Its spot stays
    /// while its add lives, and once no add does until the guide names a spot for a cast. None with no such add, or no spot to stand at.
    std::optional<AtSpot> BesideStillAdd(BotEncounter::Policy const& policy, std::vector<Player*> const& members, Player* tank, Creature* boss,
        Order const* held, uint32 now)
    {
        constexpr float SearchYd = 45.0f;
        // A boss that came to stand farther from the add than this is brought again, not sooner than this after the last order.
        constexpr float AgainYd = BotTankAt::BesideYd + 3.0f;
        constexpr uint32 AgainMs = 2000;
        // The spot is this clear of the creatures nobody can stand by.
        constexpr float ClearYd = 7.0f;
        constexpr float TankSpotYd = 2.0f;
        std::vector<Creature*> adds;
        std::vector<BotTankAt::StillAdd> stills;
        for (uint32 const entry : policy.PriorityAdds)
        {
            std::vector<Creature*> found;
            boss->GetCreatureListWithEntryInGrid(found, entry, SearchYd);
            for (Creature* const add : found)
            {
                if (!BotEncounter::IsPriorityAddInCombat(add) || !BotAI::BossHoldsItsGround(add))
                    continue;
                // The add the tank already goes to counts one fighter more, so an even party does not send it back and forth.
                uint32 fighters = held && held->Tank.Beside == add->GetGUID() ? 1 : 0;
                for (Player const* const member : members)
                    if (member != tank && member->IsAlive() && member->GetVictim() == add)
                        ++fighters;
                adds.push_back(add);
                stills.push_back({ add->GetPositionX(), add->GetPositionY(), fighters });
            }
        }
        std::optional<AtSpot> const kept = held ? std::optional<AtSpot>({ held->Tank.X, held->Tank.Y, held->Tank.Beside }) : std::nullopt;
        int32 const pick = BotTankAt::PickStillAdd(stills, tank->GetPositionX(), tank->GetPositionY());
        if (pick < 0)
            return kept;
        Creature* const add = adds[pick];
        if (kept && kept->Beside == add->GetGUID() && (held->State != OrderState::Fired || boss->isMoving() || boss->HasUnitState(UNIT_STATE_ROOT)
            || boss->GetExactDist2d(add) <= AgainYd || BotOrder::Diff(now, held->IssuedMs) < int64(AgainMs)))
            return kept;
        std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE);
        std::optional<std::pair<float, float>> const spot = BotTankAt::BesideSpot({ boss->GetPositionX(), boss->GetPositionY() },
            { tank->GetPositionX(), tank->GetPositionY() }, { add->GetPositionX(), add->GetPositionY() }, tank->GetMeleeRange(boss), [&](float x, float y)
            {
                bool const floor = policy.Arena.Radius <= 0.0f || std::hypot(x - policy.Arena.X, y - policy.Arena.Y) <= policy.Arena.Radius
                    || BotTankAt::SpotNear(policy.TankAts, x, y, TankSpotYd);
                return floor && BotHazard::WandererYards(boss, x, y, ClearYd) >= ClearYd && !BotAIDetail::EncounterSpotInHazard(tank, hazards, &policy, x, y);
            });
        if (!spot)
            return kept;
        return AtSpot{ spot->first, spot->second, add->GetGUID() };
    }
}

namespace BotTankOrders
{
    std::optional<Order> OpenOf(BotInstanceController& controller, ObjectGuid bot, TankRole role)
    {
        Order const* found = nullptr;
        for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Tank))
        {
            if (order.Bot != bot || order.Tank.Role != role || !BotOrder::IsOpen(order.State))
                continue;
            if (!found || (role == TankRole::Soak ? BotOrder::After(found->Tank.LandMs, order.Tank.LandMs) : true))
                found = &order;
        }
        if (!found)
            return std::nullopt;
        return *found;
    }

    std::vector<Order> HoldsOf(BotInstanceController& controller, ObjectGuid bot)
    {
        std::vector<Order> out;
        for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Tank))
            if (order.Bot == bot && order.Tank.Role == TankRole::Hold && BotOrder::IsOpen(order.State))
                out.push_back(order);
        return out;
    }

    bool InSoakSet(BotInstanceController& controller, ObjectGuid bot)
    {
        if (OpenOf(controller, bot, TankRole::Soak))
            return true;
        auto const it = controller.TankState().SoakSetEndMs.find(bot);
        return it != controller.TankState().SoakSetEndMs.end() && BotOrder::After(it->second, getMSTime());
    }

    void Ack(BotInstanceController& controller, uint64 id, Reason refusal, Map const* map)
    {
        if (controller.OrderBoard().Ack(id, refusal, getMSTime()))
            BotOrder::EmitChanges(controller.OrderBoard(), map);
    }

    void Fire(BotInstanceController& controller, uint64 id, Map const* map)
    {
        Order* const order = controller.OrderBoard().Find(id);
        if (!order || order->State != OrderState::Accepted)
            return;
        controller.OrderBoard().SetState(*order, OrderState::Fired, Reason::None, getMSTime());
        BotOrder::EmitChanges(controller.OrderBoard(), map);
    }

    void Plan(BotInstanceController& controller, Map* map)
    {
        BotOrder::Board& board = controller.OrderBoard();
        State& state = controller.TankState();
        uint32 const now = getMSTime();
        std::set<ObjectGuid> planned;

        auto issue = [&](Order order)
        {
            order.Kind = OrderKind::Tank;
            board.Issue(std::move(order), now);
        };
        auto cancelIf = [&](auto pred, Reason why)
        {
            std::vector<uint64> ids;
            for (Order const& order : board.Of(OrderKind::Tank))
                if (BotOrder::IsOpen(order.State) && pred(order))
                    ids.push_back(order.Id);
            for (uint64 id : ids)
                if (Order* const order = board.Find(id))
                    board.SetState(*order, OrderState::Cancelled, why, now);
        };

        for (ObjectGuid const& groupGuid : controller.RunGroups())
        {
            Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
            if (!group)
                continue;
            std::vector<Player*> members;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMap() == map)
                        members.push_back(member);

            BotEncounter::Policy const* policy = nullptr;
            Player* anchor = nullptr;
            for (Player* const member : members)
                if (member->IsAlive() && member->IsInCombat())
                    if (BotEncounter::Policy const* const found = BotEncounter::ActivePolicy(member))
                    {
                        policy = found;
                        anchor = member;
                        break;
                    }
            if (!policy || !policy->TankEachBoss)
                continue;
            planned.insert(groupGuid);

            std::vector<Player*> tanks;
            for (Player* const member : members)
                if (member->IsAlive() && sBotMgr->IsBotLoggedIn(member->GetGUID()) && sBotLfgMgr->IsPartyTank(member))
                    tanks.push_back(member);
            std::sort(tanks.begin(), tanks.end(), [](Player const* a, Player const* b) { return a->GetGUID() < b->GetGUID(); });
            auto isTank = [&tanks](Unit const* unit)
            {
                return unit && std::find(tanks.begin(), tanks.end(), unit) != tanks.end();
            };
            auto findTank = [&tanks](ObjectGuid guid) -> Player*
            {
                for (Player* tank : tanks)
                    if (tank->GetGUID() == guid)
                        return tank;
                return nullptr;
            };

            std::vector<Creature*> engaged = BotEncounter::EngagedBosses(anchor, *policy);
            std::erase_if(engaged, [policy](Creature const* boss)
            {
                return !boss->IsAlive() || (policy->BossShieldAura && boss->HasAura(policy->BossShieldAura));
            });
            std::map<ObjectGuid, uint32>& pullMs = state.PullMs[groupGuid];
            for (Creature const* boss : engaged)
                pullMs.emplace(boss->GetGUID(), now);

            // ---- tank soaks: the impacts announced for the party's tanks ----
            std::set<uint32> liveKeys;
            for (BotEncounter::TankSoakRule const& rule : policy->TankSoaks)
                for (BotHazard::PendingImpactInfo const& impact : BotHazard::PendingImpactsOf(map->GetId(), map->GetInstanceId(), rule.CastSpell))
                {
                    Creature* const caster = map->GetCreature(impact.Caster);
                    if (!caster || caster->GetEntry() != rule.CasterEntry)
                        continue;
                    Player* tank = findTank(impact.Exempt);
                    if (!tank && !tanks.empty())
                        if (Unit* const victim = BotAI::ThreatVictimOf(caster); isTank(victim))
                            tank = victim->ToPlayer();
                    // The order of a member that died before the impact is another's to take.
                    cancelIf([&](Order const& order)
                    {
                        Player const* const bot = ObjectAccessor::GetPlayer(map, order.Bot);
                        return order.Tank.Role == TankRole::Soak && order.Tank.Key == impact.Spot && (!bot || !bot->IsAlive());
                    }, Reason::Dead);
                    bool known = false;
                    for (Order const& order : board.Of(OrderKind::Tank))
                        if (order.Tank.Role == TankRole::Soak && order.Tank.Key == impact.Spot && order.Why != Reason::Dead)
                        {
                            known = true;
                            // A stand-in keeps the impact it was given.
                            if (!tank)
                                for (Player* const member : members)
                                    if (member->GetGUID() == order.Bot)
                                        tank = member;
                        }
                    std::optional<BotSoakStandIn::Choice> standIn;
                    if (!tank && !known && tanks.empty())
                        if (standIn = StandInFor(members, caster, impact, rule.Share); standIn)
                            for (Player* const member : members)
                                if (member->GetGUID() == standIn->Guid)
                                    tank = member;
                    if (!tank)
                        continue;
                    liveKeys.insert(impact.Spot);
                    uint32 const landMs = now + uint32(std::max<int64>(impact.InMs, 0));
                    // Only a tank holds its place between two impacts of a set.
                    uint32 const endMs = landMs + (isTank(tank) ? rule.GapMs : 0);
                    uint32& setEnd = state.SoakSetEndMs[tank->GetGUID()];
                    if (!setEnd || BotOrder::After(endMs, setEnd))
                        setEnd = endMs;
                    if (known)
                        continue;
                    if (standIn)
                    {
                        BotHazard::SetImpactExempt(impact.Spot, tank->GetGUID());
                        BotEvent("Combat", "encounter", "soak_stand_in").Bot(tank).UInt("spell", impact.SpellId).UInt("wall", standIn->Spell)
                            .Real("hp_pct", tank->GetHealthPct()).Real("after_pct", standIn->AfterPct).Int("lands_in_ms", impact.InMs).Emit();
                    }
                    Order order;
                    order.Bot = tank->GetGUID();
                    order.BotName = tank->GetName();
                    order.Party = groupGuid;
                    order.Target = caster->GetGUID();
                    order.TargetEntry = caster->GetEntry();
                    order.Spell = rule.CastSpell;
                    order.Tank.Role = TankRole::Soak;
                    order.Tank.BossName = caster->GetName();
                    order.Tank.X = impact.X;
                    order.Tank.Y = impact.Y;
                    order.Tank.Radius = impact.Radius;
                    order.Tank.Share = rule.Share;
                    order.Tank.Wall = standIn ? standIn->Spell : 0;
                    order.Tank.Key = impact.Spot;
                    order.Tank.LandMs = landMs;
                    order.Tank.DeadlineMs = endMs;
                    issue(std::move(order));
                }
            // The outcome of each soak whose impact landed: where its tank stood then.
            {
                std::vector<uint64> due;
                for (Order const& order : board.Of(OrderKind::Tank))
                    if (order.Party == groupGuid && order.Tank.Role == TankRole::Soak && BotOrder::IsOpen(order.State)
                        && (!BotOrder::After(order.Tank.LandMs, now) || !liveKeys.count(order.Tank.Key)))
                        due.push_back(order.Id);
                for (uint64 id : due)
                {
                    Order* const order = board.Find(id);
                    Player* const tank = ObjectAccessor::GetPlayer(map, order->Bot);
                    if (!tank || !tank->IsAlive())
                    {
                        board.SetState(*order, BotOrder::IsUnfired(order->State) ? OrderState::Refused : OrderState::Missed, Reason::Dead, now);
                        continue;
                    }
                    order->Tank.LandYd = tank->GetExactDist2d(order->Tank.X, order->Tank.Y);
                    bool const struck = order->Tank.LandYd <= order->Tank.Radius;
                    board.SetState(*order, struck ? OrderState::Landed : OrderState::Missed, struck ? Reason::None : Reason::Range, now);
                }
            }
            auto soakSet = [&](Player const* tank)
            {
                auto const it = state.SoakSetEndMs.find(tank->GetGUID());
                return it != state.SoakSetEndMs.end() && BotOrder::After(it->second, now);
            };

            // ---- the tank each boss is held on ----
            std::map<ObjectGuid, ObjectGuid>& owner = state.Owner[groupGuid];
            std::map<ObjectGuid, ObjectGuid> next;
            std::map<ObjectGuid, std::string> why;
            auto held = [&next](ObjectGuid tank)
            {
                uint32 count = 0;
                for (auto const& [boss, holder] : next)
                    count += holder == tank ? 1 : 0;
                return count;
            };
            for (Creature* boss : engaged)
            {
                ObjectGuid holder;
                if (auto const it = owner.find(boss->GetGUID()); it != owner.end() && findTank(it->second))
                    holder = it->second;
                else if (Unit* const victim = BotAI::ThreatVictimOf(boss); isTank(victim))
                    holder = victim->GetGUID();
                next[boss->GetGUID()] = holder;
            }
            // A boss no party tank holds goes to the tank holding the fewest, then the nearest.
            for (Creature* boss : engaged)
            {
                if (!next[boss->GetGUID()].IsEmpty())
                    continue;
                Player* best = nullptr;
                for (Player* tank : tanks)
                    if (!best || held(tank->GetGUID()) < held(best->GetGUID())
                        || (held(tank->GetGUID()) == held(best->GetGUID()) && tank->GetExactDist2d(boss) < best->GetExactDist2d(boss)))
                        best = tank;
                if (best)
                {
                    next[boss->GetGUID()] = best->GetGUID();
                    why[boss->GetGUID()] = "held";
                }
            }

            // The swap: a boss whose tank carries the rule's stacks goes to a tank carrying fewer than half of them.
            if (policy->TankSwap.Aura && policy->TankSwap.Stacks && !HoldCastActive(*policy, engaged, members))
                for (Creature* boss : engaged)
                {
                    Player* const holder = findTank(next[boss->GetGUID()]);
                    if (!holder || StacksFor(*policy, holder, boss, engaged) < policy->TankSwap.Stacks || soakSet(holder))
                        continue;
                    Player* best = nullptr;
                    for (Player* tank : tanks)
                    {
                        if (tank == holder || StacksFor(*policy, tank, boss, engaged) * 2 >= policy->TankSwap.Stacks || soakSet(tank))
                            continue;
                        if (!best || StacksFor(*policy, tank, boss, engaged) < StacksFor(*policy, best, boss, engaged))
                            best = tank;
                    }
                    if (best)
                    {
                        next[boss->GetGUID()] = best->GetGUID();
                        why[boss->GetGUID()] = "stacks";
                    }
                }

            // Each tank one boss: a tank that holds none takes, off a tank holding two or more, the boss it carries the
            // fewest swap stacks of (never one it carries half the swap's stacks of, nor the boss that was just swapped).
            for (Player* tank : tanks)
            {
                if (held(tank->GetGUID()) || soakSet(tank))
                    continue;
                Creature* give = nullptr;
                for (Creature* boss : engaged)
                {
                    ObjectGuid const holder = next[boss->GetGUID()];
                    if (holder.IsEmpty() || held(holder) < 2 || why[boss->GetGUID()] == "stacks")
                        continue;
                    if (Player* const holderTank = findTank(holder); holderTank && soakSet(holderTank) && BotAI::ThreatVictimOf(boss) == holderTank)
                        continue;
                    uint32 const stacks = StacksFor(*policy, tank, boss, engaged);
                    if (policy->TankSwap.Stacks && stacks * 2 >= policy->TankSwap.Stacks)
                        continue;
                    if (!give || stacks < StacksFor(*policy, tank, give, engaged))
                        give = boss;
                }
                if (give)
                {
                    next[give->GetGUID()] = tank->GetGUID();
                    why[give->GetGUID()] = "one_boss_each";
                }
            }
            owner = next;

            // ---- hold orders: one open per (tank, boss) the lane holds ----
            cancelIf([&](Order const& order)
            {
                if (order.Party != groupGuid || order.Tank.Role != TankRole::Hold)
                    return false;
                auto const it = next.find(order.Target);
                return it == next.end() || it->second != order.Bot;
            }, Reason::OtherOrder);
            for (Creature* boss : engaged)
            {
                Player* const tank = findTank(next[boss->GetGUID()]);
                if (!tank)
                    continue;
                bool has = false;
                for (Order& order : board.Of(OrderKind::Tank))
                    if (BotOrder::IsOpen(order.State) && IsTank(order, TankRole::Hold) && order.Bot == tank->GetGUID() && order.Target == boss->GetGUID())
                    {
                        has = true;
                        if (order.State == OrderState::Accepted && BotAI::ThreatVictimOf(boss) == tank)
                            board.SetState(order, OrderState::Fired, Reason::None, now);
                    }
                if (has)
                    continue;
                Order order;
                order.Bot = tank->GetGUID();
                order.BotName = tank->GetName();
                order.Party = groupGuid;
                order.Target = boss->GetGUID();
                order.TargetEntry = boss->GetEntry();
                order.Tank.Role = TankRole::Hold;
                order.Tank.BossName = boss->GetName();
                issue(std::move(order));
            }

            // ---- taunt orders: a boss whose victim is not its lane tank ----
            {
                std::vector<uint64> ids;
                for (Order const& order : board.Of(OrderKind::Tank))
                    if (order.Party == groupGuid && order.Tank.Role == TankRole::Taunt && BotOrder::IsOpen(order.State))
                        ids.push_back(order.Id);
                for (uint64 id : ids)
                {
                    Order* const order = board.Find(id);
                    Creature* const boss = map->GetCreature(order->Target);
                    if (!boss || !boss->IsAlive())
                        board.SetState(*order, OrderState::Cancelled, Reason::TargetGone, now);
                    // An opening taunt finds its tank already the boss's victim: it lands once it is cast.
                    else if (BotAI::ThreatVictimOf(boss) && BotAI::ThreatVictimOf(boss)->GetGUID() == order->Bot
                        && (order->Tank.Why != "opening" || order->State == OrderState::Fired))
                        board.SetState(*order, OrderState::Landed, Reason::None, now);
                    else if (next[order->Target] != order->Bot)
                        board.SetState(*order, OrderState::Cancelled, Reason::OtherOrder, now);
                    else if (order->State == OrderState::Issued && BotOrder::Diff(now, order->IssuedMs) > int64(TAUNT_ACK_TIMEOUT_MS))
                        board.SetState(*order, OrderState::Refused, Reason::Unknown, now);
                    else if (!BotOrder::After(order->Tank.DeadlineMs, now))
                        board.SetState(*order, OrderState::Expired, Reason::Deadline, now);
                }
            }
            std::set<ObjectGuid>& opened = state.Opened[groupGuid];
            for (Creature* boss : engaged)
            {
                Player* const tank = findTank(next[boss->GetGUID()]);
                Unit* const victim = BotAI::ThreatVictimOf(boss);
                // The pull: each boss is taunted once by its lane tank, the damage dealers' opening casts are no lead
                // over a tank still walking in.
                bool const opening = tank && !opened.count(boss->GetGUID())
                    && BotOrder::Diff(now, pullMs[boss->GetGUID()]) < int64(OPENING_TAUNT_MS);
                if (!tank || (victim == tank && !opening))
                    continue;
                bool open = false;
                for (Order const& order : board.Of(OrderKind::Tank))
                    open = open || (BotOrder::IsOpen(order.State) && IsTank(order, TankRole::Taunt) && order.Target == boss->GetGUID());
                if (open)
                    continue;
                if (auto const last = state.LastTauntMs.find(boss->GetGUID());
                    last != state.LastTauntMs.end() && BotOrder::Diff(now, last->second) < int64(TAUNT_GAP_MS))
                    continue;
                state.LastTauntMs[boss->GetGUID()] = now;
                opened.insert(boss->GetGUID());
                Order order;
                order.Bot = tank->GetGUID();
                order.BotName = tank->GetName();
                order.Party = groupGuid;
                order.Target = boss->GetGUID();
                order.TargetEntry = boss->GetEntry();
                order.Tank.Role = TankRole::Taunt;
                order.Tank.BossName = boss->GetName();
                if (Player const* const from = victim ? victim->ToPlayer() : nullptr)
                {
                    order.Tank.From = from->GetGUID();
                    order.Tank.FromName = from->GetName();
                    order.Tank.FromStacks = uint8(std::min<uint32>(StacksFor(*policy, from, boss, engaged), 255));
                }
                auto const reason = why.find(boss->GetGUID());
                order.Tank.Why = victim == tank ? "opening"
                    : reason != why.end() ? reason->second : (isTank(victim) ? "one_boss_each" : "held");
                order.Tank.CloseYd = policy->TankSwap.CloseYd;
                order.Tank.DeadlineMs = now + TAUNT_DEADLINE_MS;
                issue(std::move(order));
            }

            // ---- home orders: a still-home boss its script holds away from its home ----
            for (uint32 entry : policy->StillHomes)
                for (Creature* boss : engaged)
                {
                    if (boss->GetEntry() != entry)
                        continue;
                    Player* const tank = findTank(next[boss->GetGUID()]);
                    Position const& home = boss->GetHomePosition();
                    float const away = boss->GetExactDist2d(home.GetPositionX(), home.GetPositionY());
                    bool const needed = tank && away > tank->GetMeleeRange(boss);
                    cancelIf([&](Order const& order)
                    {
                        return order.Party == groupGuid && order.Tank.Role == TankRole::Home && order.Target == boss->GetGUID()
                            && (!needed || order.Bot != tank->GetGUID());
                    }, Reason::NeedGone);
                    if (!needed)
                        continue;
                    bool open = false;
                    for (Order const& order : board.Of(OrderKind::Tank))
                        open = open || (BotOrder::IsOpen(order.State) && IsTank(order, TankRole::Home) && order.Target == boss->GetGUID());
                    if (open)
                        continue;
                    float const angle = home.GetAbsoluteAngle(boss->GetPositionX(), boss->GetPositionY());
                    float const reach = tank->GetMeleeRange(boss) * HOME_REACH_SHARE;
                    Order order;
                    order.Bot = tank->GetGUID();
                    order.BotName = tank->GetName();
                    order.Party = groupGuid;
                    order.Target = boss->GetGUID();
                    order.TargetEntry = boss->GetEntry();
                    order.Tank.Role = TankRole::Home;
                    order.Tank.BossName = boss->GetName();
                    order.Tank.X = home.GetPositionX() + std::cos(angle) * reach;
                    order.Tank.Y = home.GetPositionY() + std::sin(angle) * reach;
                    order.Tank.Radius = away;
                    issue(std::move(order));
                }

            // ---- tank_at orders: the boss's tank stands at the spot of the guide's rule that holds now ----
            if (!policy->TankAts.empty())
            {
                cancelIf([&](Order const& order)
                {
                    return order.Party == groupGuid && order.Tank.Role == TankRole::At
                        && std::none_of(engaged.begin(), engaged.end(), [&](Creature const* boss) { return boss->GetGUID() == order.Target; });
                }, Reason::TargetGone);
                for (Creature* boss : engaged)
                {
                    bool const casts = BotTankAt::ReadsCasts(policy->TankAts, boss->GetEntry());
                    float heldX = 0.0f;
                    float heldY = 0.0f;
                    for (Order const& order : board.Of(OrderKind::Tank))
                        if (BotOrder::IsOpen(order.State) && IsTank(order, TankRole::At) && order.Target == boss->GetGUID())
                        {
                            heldX = order.Tank.X;
                            heldY = order.Tank.Y;
                        }
                    // The boss and the melee round it stand up to this far from its tank.
                    constexpr float SpotClearYd = 15.0f;
                    Player const* const holder = findTank(next[boss->GetGUID()]);
                    bool const keeps = state.Openings[groupGuid][boss->GetGUID()].Keeps(getMSTimeDiff(pullMs[boss->GetGUID()], now),
                        BotBurstOrders::CarriedPack(controller, groupGuid), holder && holder->IsWithinMeleeRange(boss));
                    BotTankAt::Rule const* const rule = keeps ? nullptr : BotTankAt::PickClear(policy->TankAts, boss->GetEntry(), boss->GetHealthPct(),
                        casts ? BotTankOrders::CastsDue(boss) : std::vector<BotTankAt::CastDue>(),
                        [boss](float x, float y) { return BotHazard::WandererYards(boss, x, y, SpotClearYd); }, SpotClearYd, heldX, heldY);
                    Player* const tank = rule ? findTank(next[boss->GetGUID()]) : nullptr;
                    AtSpot spot;
                    if (tank)
                    {
                        spot = { rule->X, rule->Y, ObjectGuid::Empty };
                        if (!policy->PriorityAdds.empty())
                        {
                            Order const* held = nullptr;
                            for (Order const& order : board.Of(OrderKind::Tank))
                                if (BotOrder::IsOpen(order.State) && IsTank(order, TankRole::At) && order.Target == boss->GetGUID()
                                    && order.Bot == tank->GetGUID() && !order.Tank.Beside.IsEmpty())
                                    held = &order;
                            if (std::optional<AtSpot> const beside = BesideStillAdd(*policy, members, tank, boss, held, now))
                            {
                                Creature* const add = map->GetCreature(beside->Beside);
                                if (BotTankAt::StaysBeside(rule->CastSpell != 0, add && BotEncounter::IsPriorityAddInCombat(add)))
                                    spot = *beside;
                            }
                        }
                    }
                    cancelIf([&](Order const& order)
                    {
                        return order.Party == groupGuid && order.Tank.Role == TankRole::At && order.Target == boss->GetGUID()
                            && (!tank || order.Bot != tank->GetGUID() || order.Tank.X != spot.X || order.Tank.Y != spot.Y || order.Tank.Beside != spot.Beside);
                    }, Reason::NeedGone);
                    if (!tank)
                        continue;
                    bool open = false;
                    for (Order const& order : board.Of(OrderKind::Tank))
                        open = open || (BotOrder::IsOpen(order.State) && IsTank(order, TankRole::At) && order.Target == boss->GetGUID());
                    if (!open)
                    {
                        Order order;
                        order.Bot = tank->GetGUID();
                        order.BotName = tank->GetName();
                        order.Party = groupGuid;
                        order.Target = boss->GetGUID();
                        order.TargetEntry = boss->GetEntry();
                        order.Spell = spot.Beside.IsEmpty() ? rule->CastSpell : 0;
                        order.Tank.Role = TankRole::At;
                        order.Tank.BossName = boss->GetName();
                        order.Tank.X = spot.X;
                        order.Tank.Y = spot.Y;
                        order.Tank.Beside = spot.Beside;
                        issue(std::move(order));
                    }
                    if (!policy->Covers.empty() && policy->Arena.Radius > 0.0f)
                        for (Order& order : board.Of(OrderKind::Tank))
                            if (BotOrder::IsOpen(order.State) && IsTank(order, TankRole::At) && order.Target == boss->GetGUID())
                                PlanCoverWalk(order.Tank, *policy, tank, boss);
                }
            }

            // A dead tank's open orders end.
            cancelIf([&](Order const& order)
            {
                Player* const bot = ObjectAccessor::GetPlayer(map, order.Bot);
                return order.Party == groupGuid && (!bot || !bot->IsAlive()) && order.Tank.Role != TankRole::Soak;
            }, Reason::Dead);
        }

        // The parties no longer planned: their open orders close, and their holders are forgotten.
        cancelIf([&](Order const& order) { return !planned.count(order.Party); }, Reason::WindowClosed);
        for (auto it = state.Owner.begin(); it != state.Owner.end();)
            it = planned.count(it->first) ? std::next(it) : state.Owner.erase(it);
        for (auto it = state.PullMs.begin(); it != state.PullMs.end();)
            it = planned.count(it->first) ? std::next(it) : state.PullMs.erase(it);
        for (auto it = state.Openings.begin(); it != state.Openings.end();)
            it = planned.count(it->first) ? std::next(it) : state.Openings.erase(it);
        for (auto it = state.Opened.begin(); it != state.Opened.end();)
            it = planned.count(it->first) ? std::next(it) : state.Opened.erase(it);
        for (auto it = state.SoakSetEndMs.begin(); it != state.SoakSetEndMs.end();)
            it = BotOrder::After(it->second, now) ? std::next(it) : state.SoakSetEndMs.erase(it);
        board.EraseIf([now](Order const& order)
        {
            return order.Kind == OrderKind::Tank && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
        });
        BotOrder::EmitChanges(board, map);
    }
}

bool BotTankOrders::GroundStepper::Step(BotInstanceController& controller, Player* tank, BotInstanceController::Run& run)
{
    uint32 const now = getMSTime();
    GroundStepState& step = controller.TankState().GroundStep[tank->GetGUID()];
    if (step.ChainId != run.Chain.ChainId)
        step = GroundStepState{ run.Chain.ChainId, {}, false, 0 };
    MotionMaster* const motion = tank->GetMotionMaster();
    if (step.Stepping)
    {
        Position const& spot = step.Spot;
        if (tank->GetExactDist2d(spot) > GROUND_STEP_ARRIVE_YD && getMSTimeDiff(step.StartMs, now) < GROUND_STEP_MAX_MS)
        {
            if ((motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE || !tank->isMoving())
                && BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_ground_step"))
                motion->MovePoint(0, spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ(), true);
            return true;
        }
        step.Stepping = false;
        RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "ground_step_done").UInt("chain", run.Chain.ChainId)
            .Real("spot_yd", tank->GetExactDist2d(spot)).UInt("step_ms", getMSTimeDiff(step.StartMs, now))
            .Real("tank_hp_pct", tank->GetHealthPct()).Emit();
        return false;
    }
    if (step.StartMs && getMSTimeDiff(step.StartMs, now) < GROUND_STEP_GAP_MS)
        return false;
    if (tank->IsNonMeleeSpellCast(false))
        return false;

    std::vector<std::pair<float, float>> centres;
    std::vector<float> radii;
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE))
    {
        if (!hazard.Source || hazard.Frontal || (!hazard.HasPoint && hazard.Source->ToUnit()))
            continue;
        float cx = 0.0f;
        float cy = 0.0f;
        BotHazard::GetCentre(hazard, cx, cy);
        centres.push_back({ cx, cy });
        radii.push_back(hazard.Radius + tank->GetCombatReach() + 0.5f);
    }
    uint32 near = 0;
    bool under = false;
    for (std::size_t i = 0; i < centres.size(); ++i)
    {
        float const yd = tank->GetExactDist2d(centres[i].first, centres[i].second);
        near += yd <= GROUND_PILE_YD + radii[i] ? 1 : 0;
        under = under || yd <= radii[i];
    }
    if (!under || near < GROUND_PILE_COUNT)
        return false;

    // The spot: out of every ground area, the fewest of them near it, the shortest step; clear of creatures not fighting the
    // party, in sight and on the ground the tank walks.
    float bestScore = std::numeric_limits<float>::max();
    float bx = 0.0f, by = 0.0f, bz = 0.0f, bestYd = 0.0f;
    uint32 bestNear = 0;
    for (float const ringYd : GROUND_STEP_RINGS_YD)
        for (uint32 k = 0; k < GROUND_STEP_BEARINGS; ++k)
        {
            float const angle = float(k) * 2.0f * float(M_PI) / float(GROUND_STEP_BEARINGS);
            float x = tank->GetPositionX() + ringYd * std::cos(angle);
            float y = tank->GetPositionY() + ringYd * std::sin(angle);
            float z = tank->GetPositionZ();
            tank->UpdateAllowedPositionZ(x, y, z);
            if (std::fabs(z - tank->GetPositionZ()) > 3.0f)
                continue;
            bool inside = false;
            uint32 around = 0;
            for (std::size_t i = 0; i < centres.size(); ++i)
            {
                float const yd = std::hypot(x - centres[i].first, y - centres[i].second);
                inside = inside || yd <= radii[i] + 1.0f;
                around += yd <= GROUND_PILE_YD + radii[i] ? 1 : 0;
            }
            if (inside)
                continue;
            float const score = float(around) * 10.0f + ringYd;
            if (score >= bestScore)
                continue;
            if (!tank->IsWithinLOS(x, y, z + 1.0f))
                continue;
            Creature* nearest = nullptr;
            float margin = 0.0f;
            if (!BotWakeGate::ClearOfUnengaged(tank, run, x, y, z, nearest, margin, BOT_DUNGEON_PARTY_SPREAD_YD))
                continue;
            if (BotFloor::StepRefused(tank, x, y, z))
                continue;
            bestScore = score;
            bx = x, by = y, bz = z;
            bestYd = ringYd;
            bestNear = around;
        }
    if (bestScore == std::numeric_limits<float>::max())
        return false;
    if (!BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_ground_step"))
        return false;
    step.Spot.Relocate(bx, by, bz);
    step.Stepping = true;
    step.StartMs = now ? now : 1;
    motion->MovePoint(0, bx, by, bz, true);
    RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "ground_step").UInt("chain", run.Chain.ChainId)
        .UInt("grounds", uint32(centres.size())).UInt("near", near).UInt("spot_near", bestNear).Real("step_yd", bestYd)
        .Real("x", bx).Real("y", by).Real("tank_hp_pct", tank->GetHealthPct())
        .Real("seconds", run.Chain.StandAtMs ? getMSTimeDiff(run.Chain.StandAtMs, now) / 1000.0 : 0.0).Emit();
    return true;
}

