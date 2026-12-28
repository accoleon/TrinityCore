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
#include "BotConeStand.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotGroundWalk.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotPerf.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotTankOrders.h"
#include "BotThrowLanding.h"
#include "BotTankRules.h"
#include "Spell.h"
#include <limits>

namespace
{
    /// The tests a pair stand spot passes for one bot and two bosses: both bosses in the bot's melee reach from its floor
    /// (the height between the floor and each boss counts), no ground hazard, no front shape and no harmful liquid.
    struct PairSpotTest
    {
        // The spot stands this share of the bot's melee range from each boss: a boss's step keeps it in reach.
        static constexpr float ReachShare = 0.8f;

        Player* Bot;
        Creature* A;
        Creature* B;
        float ReachA;
        float ReachB;
        BotEncounter::Policy const* Policy;
        std::vector<BotHazard::Hazard> Hazards;

        PairSpotTest(Player* bot, Creature* a, Creature* b) : Bot(bot), A(a), B(b),
            ReachA(bot->GetMeleeRange(a) * ReachShare), ReachB(bot->GetMeleeRange(b) * ReachShare),
            Policy(BotEncounter::ActivePolicy(bot)), Hazards(BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE)) { }

        bool ReachesBoth(float px, float py) const
        {
            float const z = Bot->GetPositionZ();
            return std::hypot(std::hypot(px - A->GetPositionX(), py - A->GetPositionY()), z - A->GetPositionZ()) <= ReachA
                && std::hypot(std::hypot(px - B->GetPositionX(), py - B->GetPositionY()), z - B->GetPositionZ()) <= ReachB;
        }

        // A front arc or line (a boss's frontal cast) covering the spot, as the hazard escape measures it: the arc's
        // radius and the line's half width grow by the bot's reach. `EncounterSpotInHazard` leaves these to the escape.
        bool InFront(float px, float py) const
        {
            constexpr float FrontMarginYd = 2.0f;
            for (BotHazard::Hazard const& hazard : Hazards)
            {
                if (!hazard.Source || !hazard.Frontal)
                    continue;
                float cx = 0.0f;
                float cy = 0.0f;
                BotHazard::GetCentre(hazard, cx, cy);
                float const dx = px - cx;
                float const dy = py - cy;
                float const radius = hazard.Radius + Bot->GetCombatReach() + FrontMarginYd;
                if (hazard.HalfWidth > 0.0f)
                {
                    float const along = dx * std::cos(hazard.Facing) + dy * std::sin(hazard.Facing);
                    float const across = -dx * std::sin(hazard.Facing) + dy * std::cos(hazard.Facing);
                    if (along >= -FrontMarginYd && along <= radius && std::fabs(across) <= hazard.HalfWidth + Bot->GetCombatReach() + FrontMarginYd)
                        return true;
                    continue;
                }
                if (std::hypot(dx, dy) > radius)
                    continue;
                if (std::fabs(Position::NormalizeOrientation(std::atan2(dy, dx) - hazard.Facing + float(M_PI)) - float(M_PI))
                    <= hazard.HalfAngle + 0.15f)
                    return true;
            }
            return false;
        }

        // A spot in a harmful liquid: the liquid step-out walks the bot off it as soon as it arrives.
        bool InLiquid(float px, float py, float pz) const
        {
            BotHazard::LiquidContact const contact = BotHazard::GetLiquidContact(Bot, px, py, pz);
            return contact.Contact && contact.Harmful && !Bot->IsImmuneToEnvironmentalDamage();
        }

        bool InHazard(float px, float py) const
        {
            return EncounterSpotInHazard(Bot, Hazards, Policy, px, py);
        }

        bool Usable(float px, float py, float pz) const
        {
            return ReachesBoth(px, py) && !InHazard(px, py) && !InFront(px, py) && !InLiquid(px, py, pz);
        }
    };
}


bool BotAI::BossHoldsItsGround(Creature* boss)
{
    return HoldsItsGround(boss);
}

void BotAI::AckTankOrders()
{
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    if (!controller)
        return;
    std::vector<uint64> ids;
    for (BotOrder::Order const& order : std::as_const(controller->OrderBoard()).Of(BotOrder::OrderKind::Tank))
        if (order.Bot == me->GetGUID() && order.State == BotOrder::OrderState::Issued && order.Tank.Role != BotOrder::TankRole::Taunt)
            ids.push_back(order.Id);
    for (uint64 const id : ids)
        BotTankOrders::Ack(*controller, id, me->IsAlive() ? BotOrder::Reason::None : BotOrder::Reason::Dead, me->GetMap());
}

bool BotAI::TankSoakHeld() const
{
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    return controller && BotTankOrders::InSoakSet(*controller, me->GetGUID());
}

bool BotAI::RunTankTaunt(BotEncounter::Policy const& policy)
{
    std::optional<BotOrder::Order> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return false;
        mine = BotTankOrders::OpenOf(*controller, me->GetGUID(), BotOrder::TankRole::Taunt);
    }
    if (!mine)
    {
        _encounterTauntClose = false;
        return false;
    }
    auto answer = [this, &mine](BotOrder::Reason why)
    {
        if (BotControllerRef const controller = BotControllerRef::OfObject(me))
            BotTankOrders::Ack(*controller, mine->Id, why, me->GetMap());
    };
    Creature* const boss = ObjectAccessor::GetCreature(*me, mine->Target);
    if (!boss || !boss->IsAlive())
        return false;
    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(me, BotRotationDsl::DerivedSpell::Taunt);
    SpellInfo const* const tauntInfo = taunt ? sSpellMgr->GetSpellInfo(taunt, me->GetMap()->GetDifficultyID()) : nullptr;
    if (!tauntInfo)
    {
        answer(BotOrder::Reason::NotKnown);
        return false;
    }
    // A taunt on charges (Torment) is ready only with a charge left: HasCooldown does not see a spent charge.
    if (mine->State == BotOrder::OrderState::Issued)
    {
        if (!me->GetSpellHistory()->IsReady(tauntInfo))
        {
            answer(BotOrder::Reason::Cooldown);
            return false;
        }
        answer(BotOrder::Reason::None);
    }
    // A boss that holds its ground swings its ranged attack at a victim out of its melee reach and never walks to it: the
    // tank walks into the boss's melee reach less the order's close first and taunts from there.
    if (mine->Tank.CloseYd > 0.0f && HoldsItsGround(boss) && !me->IsWithinMeleeRange(boss))
    {
        float const angle = boss->GetAbsoluteAngle(me);
        float const standYd = std::max(me->GetMeleeRange(boss) - mine->Tank.CloseYd, 0.0f);
        float const x = boss->GetPositionX() + std::cos(angle) * standYd;
        float const y = boss->GetPositionY() + std::sin(angle) * standYd;
        if (!_encounterTauntClose)
            BotEvent("Combat", "encounter", "taunt_close").Bot(me).UInt("encounter", policy.DungeonEncounterId)
                .Str("boss", boss->GetName()).Str("from", mine->Tank.FromName).Str("why", mine->Tank.Why).UInt("order_id", mine->Id)
                .Real("boss_yd", me->GetExactDist2d(boss)).Real("reach_yd", me->GetMeleeRange(boss)).Emit();
        _encounterTauntClose = true;
        _tankSwapWalked = true;
        EncounterMoveTo(x, y, EncounterSpotFloor(me, x, y), "taunt_close");
        return true;
    }
    _encounterTauntClose = false;
    if (!me->GetSpellHistory()->IsReady(tauntInfo))
        return false;
    if (!me->IsWithinDistInMap(boss, TauntRangeYards) || !me->IsWithinLOSInMap(boss))
    {
        float const angle = boss->GetAbsoluteAngle(me);
        float const x = boss->GetPositionX() + std::cos(angle) * (TauntReturnYards - 5.0f);
        float const y = boss->GetPositionY() + std::sin(angle) * (TauntReturnYards - 5.0f);
        _tankSwapWalked = true;
        EncounterMoveTo(x, y, boss->GetPositionZ(), "taunt_return");
        return true;
    }
    uint32 const now = getMSTime();
    if (_encounterSwapMs && getMSTimeDiff(_encounterSwapMs, now) < 1500)
        return false;
    _encounterSwapMs = now ? now : 1;
    if (me->IsNonMeleeSpellCast(false))
        me->InterruptNonMeleeSpells(false);
    FaceForAction(me, boss);
    SpellCastResult const result = me->CastSpell(boss, taunt, CastSpellExtraArgs());
    BotEvent("Combat", "encounter", "tank_swap").Bot(me).UInt("encounter", policy.DungeonEncounterId)
        .Str("boss", boss->GetName()).Str("from", mine->Tank.FromName).Str("why", mine->Tank.Why).UInt("aura", policy.TankSwap.Aura)
        .UInt("from_stacks", mine->Tank.FromStacks).UInt("own_stacks", policy.TankSwap.Aura ? me->GetAuraCount(policy.TankSwap.Aura) : 0)
        .UInt("taunt", taunt).UInt("order_id", mine->Id)
        .Str("result", result == SPELL_CAST_OK ? "taunted" : "failed").UInt("cast_result", uint32(result)).Emit();
    if (result != SPELL_CAST_OK)
        return false;
    if (BotControllerRef const controller = BotControllerRef::OfObject(me))
        BotTankOrders::Fire(*controller, mine->Id, me->GetMap());
    if (_assistTarget != boss->GetGUID())
    {
        _assistTarget = boss->GetGUID();
        _assistTargetSinceMs = now;
    }
    return true;
}

bool BotAI::UpdateTankSoakOrder(Unit* target)
{
    std::optional<BotOrder::Order> mine;
    bool inSet = false;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return false;
        mine = BotTankOrders::OpenOf(*controller, me->GetGUID(), BotOrder::TankRole::Soak);
        inSet = BotTankOrders::InSoakSet(*controller, me->GetGUID());
        if (mine && mine->State == BotOrder::OrderState::Issued)
            BotTankOrders::Ack(*controller, mine->Id, BotOrder::Reason::None, me->GetMap());
    }
    if (!mine && !inSet)
    {
        _tankSoakLogged = 0;
        return false;
    }
    // Between two impacts, out of the melee reach of a boss that holds its ground: the boss's swing at a victim out of
    // its reach is its ranged attack, so the tank steps back in; the next impact's order walks it out again.
    if (!mine)
        if (Creature* const boss = target ? target->ToCreature() : nullptr; boss && HoldsItsGround(boss) && !me->IsWithinMeleeRange(boss))
            return false;
    _cleaveSpot.Has = false;
    _meleeChaseGenerator = nullptr;
    MotionMaster* const motion = me->GetMotionMaster();
    if (mine)
    {
        float const away = me->GetExactDist2d(mine->Tank.X, mine->Tank.Y);
        if (_tankSoakLogged != mine->Id)
        {
            _tankSoakLogged = mine->Id;
            BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank_soak").UInt("order_id", mine->Id).UInt("spell", mine->Spell)
                .Real("slam_x", mine->Tank.X).Real("slam_y", mine->Tank.Y).Real("radius", mine->Tank.Radius).Real("slam_yd", away)
                .Real("lands_in_ms", float(BotOrder::Diff(mine->Tank.LandMs, getMSTime())))
                .Real("target_yd", target ? me->GetExactDist2d(target) : -1.0f).Real("reach", target ? me->GetMeleeRange(target) : 0.0f)
                .Str("target", target ? target->GetName() : std::string("none")).Emit();
        }
        // Inside the impact the tank stands in melee reach of its target where the two overlap.
        constexpr float SOAK_EDGE_YD = 0.5f;
        constexpr float SOAK_REACH_MARGIN_YD = 1.0f;
        float const holdYd = mine->Tank.Radius * mine->Tank.Share;
        std::optional<std::pair<float, float>> const inReach = target ? BotTankRules::SoakSpotInReach(mine->Tank.X, mine->Tank.Y,
            std::max(holdYd - SOAK_EDGE_YD, 0.0f), target->GetPositionX(), target->GetPositionY(), me->GetMeleeRange(target) - SOAK_REACH_MARGIN_YD)
            : std::nullopt;
        if (away <= holdYd && mine->State != BotOrder::OrderState::Fired)
            if (BotControllerRef const controller = BotControllerRef::OfObject(me))
                BotTankOrders::Fire(*controller, mine->Id, me->GetMap());
        if (away > holdYd || (inReach && !me->IsWithinMeleeRange(target)))
        {
            auto const [x, y] = inReach.value_or(std::pair(mine->Tank.X, mine->Tank.Y));
            EncounterMoveTo(x, y, EncounterSpotFloor(me, x, y), "tank_soak", /*hazards=*/false);
            return true;
        }
    }
    // In the impact, or between two impacts of the set: the tank stays where it stands.
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    if (target)
        FaceForAction(me, target);
    return true;
}

bool BotAI::UpdateTankHomeOrder()
{
    std::optional<BotOrder::Order> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return false;
        mine = BotTankOrders::OpenOf(*controller, me->GetGUID(), BotOrder::TankRole::Home);
    }
    if (!mine)
        return false;
    Creature* const boss = ObjectAccessor::GetCreature(*me, mine->Target);
    if (!boss || !boss->IsAlive())
        return false;
    float const away = me->GetExactDist2d(mine->Tank.X, mine->Tank.Y);
    uint32 const now = getMSTime();
    if (!_encounterStillHomeLogMs || getMSTimeDiff(_encounterStillHomeLogMs, now) >= 5000)
    {
        _encounterStillHomeLogMs = now ? now : 1;
        Position const& home = boss->GetHomePosition();
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "still_boss_home").UInt("order_id", mine->Id).Str("boss", boss->GetName())
            .Real("boss_home_yd", boss->GetExactDist2d(home.GetPositionX(), home.GetPositionY())).Real("spot_x", mine->Tank.X)
            .Real("spot_y", mine->Tank.Y).Real("spot_yd", away).Real("reach", me->GetMeleeRange(boss)).Emit();
    }
    _cleaveSpot.Has = false;
    MotionMaster* const motion = me->GetMotionMaster();
    if (away > 1.5f)
    {
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        EncounterMoveTo(mine->Tank.X, mine->Tank.Y, EncounterSpotFloor(me, mine->Tank.X, mine->Tank.Y), "still_boss_home");
        return true;
    }
    if (mine->State == BotOrder::OrderState::Accepted)
        if (BotControllerRef const controller = BotControllerRef::OfObject(me))
            BotTankOrders::Fire(*controller, mine->Id, me->GetMap());
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    FaceForAction(me, boss);
    return true;
}

bool BotAI::UpdateTankAtOrder()
{
    std::optional<BotOrder::Order> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return false;
        mine = BotTankOrders::OpenOf(*controller, me->GetGUID(), BotOrder::TankRole::At);
    }
    if (!mine)
        return false;
    // Only a boss that is on this tank and walks to it is placed; a shelter from an instance hazard comes first.
    Creature* const boss = ObjectAccessor::GetCreature(*me, mine->Target);
    if (!boss || !boss->IsAlive() || boss->GetVictim() != me || HoldsItsGround(boss))
        return false;
    float shelterX = 0.0f, shelterY = 0.0f, shelterZ = 0.0f;
    if (BotShelterOrders::TankSpot(me, shelterX, shelterY, shelterZ))
        return false;

    // A rooted boss comes nowhere, and a spot inside a ground effect is not walked to: the tank fights on where it stands, or
    // goes to the boss when that is out of its reach.
    bool const inReach = me->IsWithinMeleeRange(boss);
    // So does one its script holds where it stands for a while, and one in the middle of a cast (`BotTankAt::Follows`).
    bool const rooted = !BotTankAt::Follows(boss->HasUnitState(UNIT_STATE_ROOT),
        boss->GetMotionMaster()->GetCurrentMovementGeneratorType() == CHASE_MOTION_TYPE, boss->HasUnitState(UNIT_STATE_CASTING), mine->Spell != 0);
    bool const inHazard = !rooted && EncounterSpotInHazard(me, BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE),
        BotEncounter::ActivePolicy(me), mine->Tank.X, mine->Tank.Y);
    if ((rooted || inHazard) && !inReach)
        return false;

    float const away = me->GetExactDist2d(mine->Tank.X, mine->Tank.Y);
    uint32 const now = getMSTime();
    if (!_encounterStillHomeLogMs || getMSTimeDiff(_encounterStillHomeLogMs, now) >= 5000)
    {
        _encounterStillHomeLogMs = now ? now : 1;
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank_at").UInt("order_id", mine->Id).Str("boss", boss->GetName())
            .UInt("spell", mine->Spell).Real("boss_hp_pct", boss->GetHealthPct()).Real("spot_x", mine->Tank.X).Real("spot_y", mine->Tank.Y)
            .Real("spot_yd", away).Real("boss_x", boss->GetPositionX()).Real("boss_y", boss->GetPositionY())
            .Real("boss_facing", boss->GetOrientation()).Bool("rooted", rooted).Bool("hazard", inHazard).Bool("in_reach", inReach).Emit();
    }
    _cleaveSpot.Has = false;
    MotionMaster* const motion = me->GetMotionMaster();
    // Under a cover rule `UpdateTankCoverHold` places the tank; one that casts and cannot be placed stays where it is near the spot.
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    float const arrivedYd = policy && !policy->Covers.empty() && policy->Arena.Radius > 0.0f ? 8.0f : 1.5f;
    if (!rooted && !inHazard && away > arrivedYd)
    {
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        EncounterMoveTo(mine->Tank.X, mine->Tank.Y, EncounterSpotFloor(me, mine->Tank.X, mine->Tank.Y), "tank_at");
        return true;
    }
    if (away <= arrivedYd && mine->State == BotOrder::OrderState::Accepted)
        if (BotControllerRef const controller = BotControllerRef::OfObject(me))
            BotTankOrders::Fire(*controller, mine->Id, me->GetMap());
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    FaceForAction(me, boss);
    return true;
}

bool BotAI::PairSpotUsable(Player* bot, Creature* a, Creature* b, float x, float y, float z)
{
    if (!bot || !a || !b)
        return false;
    return PairSpotTest(bot, a, b).Usable(x, y, z);
}

bool BotAI::ChoosePairSpot(Player* bot, Creature* a, Creature* b, float lateral, float& x, float& y, float& z)
{
    if (!bot || !a || !b)
        return false;
    constexpr float SearchYd = 20.0f;
    constexpr float FloorStepYd = 2.0f;
    // The pair's angle from a spot CleaveFacing can face between (its cone less the margins).
    constexpr float ConeDeg = 108.0f;
    PairSpotTest const test(bot, a, b);
    // The spots on the line through the two bosses' midpoint square to the line between them, `lateral` along it: the
    // one nearest the bot that reaches both, on the bosses' floor and out of every ground hazard.
    float const mx = (a->GetPositionX() + b->GetPositionX()) * 0.5f;
    float const my = (a->GetPositionY() + b->GetPositionY()) * 0.5f;
    float const span = std::max(a->GetExactDist2d(b), 0.1f);
    float const ux = (b->GetPositionX() - a->GetPositionX()) / span;
    float const uy = (b->GetPositionY() - a->GetPositionY()) / span;
    float const nx = -uy;
    float const ny = ux;
    bool found = false;
    bool bestNarrow = false;
    float bestYd = 0.0f;
    for (float along = -SearchYd; along <= SearchYd; along += 1.0f)
    {
        float const px = mx + ux * lateral + nx * along;
        float const py = my + uy * lateral + ny * along;
        // The spot stands on the bosses' floor, or on the bot's own when the boss stands below it (a boss in a pool
        // under a platform's edge).
        if (!test.ReachesBoth(px, py) || test.InHazard(px, py) || test.InFront(px, py)
            || (SpotOffTargetFloor(bot, a, px, py, FloorStepYd) && SpotOffTargetFloor(bot, bot, px, py, FloorStepYd))
            || test.InLiquid(px, py, EncounterSpotFloor(bot, px, py)))
            continue;
        // A spot that sees the pair inside a frontal cleave's cone (CleaveFacing) is preferred over a nearer one that
        // does not.
        float const pairDeg = AngleOffDeg(std::atan2(a->GetPositionY() - py, a->GetPositionX() - px),
            std::atan2(b->GetPositionY() - py, b->GetPositionX() - px));
        bool const narrow = pairDeg <= ConeDeg;
        float const yd = bot->GetExactDist2d(px, py);
        if (!found || (narrow && !bestNarrow) || (narrow == bestNarrow && yd < bestYd))
        {
            found = true;
            bestNarrow = narrow;
            bestYd = yd;
            x = px;
            y = py;
        }
    }
    if (found)
        z = EncounterSpotFloor(bot, x, y);
    return found;
}

bool BotAI::UpdateEncounterPairStand(Unit* target)
{
    Creature* const creature = target ? target->ToCreature() : nullptr;
    Optional<BotOrder::Order> const order = creature && creature->IsAlive() && !creature->isMoving()
        ? StandOrder(BotOrder::PositionRole::Pair) : Optional<BotOrder::Order>();
    if (!order || (order->Target != creature->GetGUID() && order->Position.Other != creature->GetGUID()))
    {
        _cleaveSpot.Has = false;
        return false;
    }
    Creature* const other = ObjectAccessor::GetCreature(*me, order->Target == creature->GetGUID() ? order->Position.Other : order->Target);
    if (!other || !other->IsAlive() || other->isMoving())
    {
        _cleaveSpot.Has = false;
        return false;
    }
    PairSpotTest const test(me, creature, other);
    // A spot that no longer passes is the controller's to replace.
    if (!test.Usable(order->Position.X, order->Position.Y, order->Position.Z))
    {
        _cleaveSpot.Has = false;
        return false;
    }
    uint32 const now = getMSTime();
    _cleaveSpot.Has = true;
    _cleaveSpot.Target = creature->GetGUID();
    _cleaveSpot.Other = other->GetGUID();
    _cleaveSpot.X = order->Position.X;
    _cleaveSpot.Y = order->Position.Y;
    _cleaveSpot.Z = order->Position.Z;
    _cleaveSpot.Ms = now ? now : 1;

    float const away = me->GetExactDist2d(_cleaveSpot.X, _cleaveSpot.Y);
    bool const inPlace = test.ReachesBoth(me->GetPositionX(), me->GetPositionY()) && away <= 4.0f
        && !test.InHazard(me->GetPositionX(), me->GetPositionY()) && !test.InFront(me->GetPositionX(), me->GetPositionY());
    _cleaveSpot.InPlaceMs = inPlace ? (now ? now : 1) : 0;
    if (!_cleaveSpotLogMs || getMSTimeDiff(_cleaveSpotLogMs, now) >= 5000)
    {
        _cleaveSpotLogMs = now ? now : 1;
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "cleave").UInt("encounter", test.Policy ? test.Policy->DungeonEncounterId : 0)
            .UInt("order_id", order->Id).Str("target", creature->GetName()).Str("other", other->GetName())
            .Real("spot_x", _cleaveSpot.X).Real("spot_y", _cleaveSpot.Y).Real("spot_yd", away)
            .Real("target_yd", me->GetExactDist2d(creature)).Real("other_yd", me->GetExactDist2d(other))
            .Bool("in_place", inPlace).Emit();
    }
    if (inPlace && order->State == BotOrder::OrderState::Accepted)
        FireStandOrder(order->Id);
    MotionMaster* const motion = me->GetMotionMaster();
    if (!inPlace)
    {
        // A ground impact the straight walk to the spot runs through (the bot outside it, a point the encounter's detour
        // does not go round): the bot holds where it stands until it has landed, as the spell reaches it by its own reach.
        constexpr float GroundWalkMarginYd = 1.0f;
        float const fromX = me->GetPositionX();
        float const fromY = me->GetPositionY();
        float const walkX = _cleaveSpot.X - fromX;
        float const walkY = _cleaveSpot.Y - fromY;
        float const walkSq = walkX * walkX + walkY * walkY;
        BotHazard::Hazard const* crossed = nullptr;
        for (BotHazard::Hazard const& hazard : test.Hazards)
        {
            if (!hazard.Source || hazard.Frontal || !hazard.HasPoint)
                continue;
            float const rim = hazard.Radius + me->GetCombatReach() + GroundWalkMarginYd;
            if (std::hypot(fromX - hazard.PointX, fromY - hazard.PointY) <= rim)
                continue;
            float const t = walkSq > 0.0f
                ? std::clamp(((hazard.PointX - fromX) * walkX + (hazard.PointY - fromY) * walkY) / walkSq, 0.0f, 1.0f) : 0.0f;
            if (std::hypot(fromX + t * walkX - hazard.PointX, fromY + t * walkY - hazard.PointY) < rim)
            {
                crossed = &hazard;
                break;
            }
        }
        if (crossed)
        {
            MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
            if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
            {
                motion->MoveIdle();
                me->StopMoving();
            }
            _meleeChaseGenerator = nullptr;
            if (!_cleaveHoldLogMs || getMSTimeDiff(_cleaveHoldLogMs, now) >= 2000)
            {
                _cleaveHoldLogMs = now ? now : 1;
                BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "cleave_hold")
                    .UInt("encounter", test.Policy ? test.Policy->DungeonEncounterId : 0)
                    .UInt("spell", crossed->SpellId).Real("hazard_x", crossed->PointX).Real("hazard_y", crossed->PointY)
                    .Real("radius", crossed->Radius).Real("spot_x", _cleaveSpot.X).Real("spot_y", _cleaveSpot.Y).Emit();
            }
            FaceForAction(me, creature);
            return true;
        }
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        EncounterMoveTo(_cleaveSpot.X, _cleaveSpot.Y, _cleaveSpot.Z, "cleave_spot");
        return true;
    }
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    _meleeChaseGenerator = nullptr;
    FaceForAction(me, creature);
    return true;
}

void BotAI::UpdatePetCleaveSpot(Pet* pet)
{
    // The bodies of the two bosses (centres less both combat reaches) lie within this of one another.
    constexpr float CleaveGapYd = 10.0f;
    // The spot stands this share of the pet's melee range from each boss: a boss's step keeps it in reach.
    constexpr float CleaveReachShare = 0.8f;
    constexpr float CleaveSearchYd = 20.0f;
    constexpr float CleaveArriveYd = 1.5f;
    constexpr uint32 CleaveRepickMs = 1000;

    Unit* const victim = pet ? pet->GetVictim() : nullptr;
    // Off the spot the pet chases its victim again, as PetAI's attack does.
    auto const release = [&]()
    {
        if (!_petCleaveSpot.Has)
            return;
        _petCleaveSpot.Has = false;
        if (victim && victim->IsAlive() && pet->IsAlive()
            && pet->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != CHASE_MOTION_TYPE)
            pet->GetMotionMaster()->MoveChase(victim);
    };

    Creature* const creature = victim ? victim->ToCreature() : nullptr;
    if (!pet || pet->getPetType() != HUNTER_PET || !pet->IsAlive() || !me->IsInCombat() || !creature || !creature->IsAlive()
        || creature->isMoving() || !pet->IsInMap(creature))
    {
        release();
        return;
    }
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    if (!policy || policy->BossEntries.size() < 2
        || std::find(policy->BossEntries.begin(), policy->BossEntries.end(), creature->GetEntry()) == policy->BossEntries.end())
    {
        release();
        return;
    }
    Creature* other = nullptr;
    float otherGap = 0.0f;
    for (Creature* const boss : BotEncounter::EngagedBosses(me, *policy))
    {
        if (boss == creature || !boss->IsAlive() || boss->isMoving() || !pet->IsValidAttackTarget(boss))
            continue;
        float const gap = creature->GetExactDist2d(boss) - creature->GetCombatReach() - boss->GetCombatReach();
        if (gap <= CleaveGapYd && (!other || gap < otherGap))
        {
            other = boss;
            otherGap = gap;
        }
    }
    if (!other)
    {
        release();
        return;
    }

    float const reachTarget = pet->GetMeleeRange(creature) * CleaveReachShare;
    float const reachOther = pet->GetMeleeRange(other) * CleaveReachShare;
    auto const reachesBoth = [&](float px, float py, float pz)
    {
        return std::hypot(std::hypot(px - creature->GetPositionX(), py - creature->GetPositionY()), pz - creature->GetPositionZ()) <= reachTarget
            && std::hypot(std::hypot(px - other->GetPositionX(), py - other->GetPositionY()), pz - other->GetPositionZ()) <= reachOther;
    };
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    uint32 const now = getMSTime();
    if (!_petCleaveSpot.Has || getMSTimeDiff(_petCleaveSpot.Ms, now) >= CleaveRepickMs
        || !reachesBoth(_petCleaveSpot.X, _petCleaveSpot.Y, _petCleaveSpot.Z))
    {
        // The spots on the line through the two bosses' midpoint square to the line between them: the one nearest the
        // pet that reaches both and stands out of every ground hazard.
        float const mx = (creature->GetPositionX() + other->GetPositionX()) * 0.5f;
        float const my = (creature->GetPositionY() + other->GetPositionY()) * 0.5f;
        float const span = std::max(creature->GetExactDist2d(other), 0.1f);
        float const nx = -(other->GetPositionY() - creature->GetPositionY()) / span;
        float const ny = (other->GetPositionX() - creature->GetPositionX()) / span;
        float const pz = pet->GetPositionZ();
        bool found = false;
        float bestYd = 0.0f;
        float bx = 0.0f;
        float by = 0.0f;
        for (float along = -CleaveSearchYd; along <= CleaveSearchYd; along += 1.0f)
        {
            float const px = mx + nx * along;
            float const py = my + ny * along;
            if (!reachesBoth(px, py, pz) || EncounterSpotInHazard(me, hazards, policy, px, py))
                continue;
            float const yd = pet->GetExactDist2d(px, py);
            if (!found || yd < bestYd)
            {
                found = true;
                bestYd = yd;
                bx = px;
                by = py;
            }
        }
        if (!found)
        {
            release();
            return;
        }
        float bz = pz;
        pet->UpdateAllowedPositionZ(bx, by, bz);
        _petCleaveSpot.Has = true;
        _petCleaveSpot.X = bx;
        _petCleaveSpot.Y = by;
        _petCleaveSpot.Z = bz;
        _petCleaveSpot.Ms = now ? now : 1;
    }

    float const away = pet->GetExactDist2d(_petCleaveSpot.X, _petCleaveSpot.Y);
    if (!_petCleaveSpot.LogMs || getMSTimeDiff(_petCleaveSpot.LogMs, now) >= 5000)
    {
        _petCleaveSpot.LogMs = now ? now : 1;
        BotEvent("Combat", "pet", "cleave_spot").Bot(me).Str("pet", pet->GetName()).UInt("pet_entry", pet->GetEntry())
            .Str("target", creature->GetName()).Str("other", other->GetName()).Real("spot_yd", away)
            .Real("target_yd", pet->GetExactDist(creature)).Real("other_yd", pet->GetExactDist(other)).Emit();
    }
    MotionMaster* const motion = pet->GetMotionMaster();
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (away > CleaveArriveYd)
    {
        if (active != POINT_MOTION_TYPE)
            motion->MovePoint(0, _petCleaveSpot.X, _petCleaveSpot.Y, _petCleaveSpot.Z);
        return;
    }
    if (active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        pet->StopMoving();
    }
    if (!pet->HasInArc(float(M_PI) / 2.0f, creature))
        pet->SetFacingToObject(creature);
}

bool BotAI::UpdateEncounterMeleeRim(Unit* target)
{
    if (!target)
        return false;
    BotEncounter::NoGo noGo;
    if (!BotEncounter::ActiveNoGo(me, noGo))
        return false;

    float const clearance = me->GetCombatReach() + 1.0f;
    float const rim = noGo.Radius + clearance;
    float const targetYd = std::hypot(target->GetPositionX() - noGo.X, target->GetPositionY() - noGo.Y);
    float const reach = std::max(me->GetMeleeRange(target) - 1.0f, 1.5f);
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    // A target well clear of the disk and of every ground hazard of the fight: the ordinary chase. One beside a hazard
    // (a Latent Cultist's lasting area) is fought from a spot outside it.
    bool const nearDisk = targetYd <= rim + reach + 3.0f || BotEncounter::InsideNoGo(noGo, me->GetPositionX(), me->GetPositionY(), clearance);
    if (!nearDisk)
    {
        bool nearHazard = false;
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!hazard.Source || hazard.Frontal)
                continue;
            if (Creature const* const creature = hazard.Source->ToCreature(); creature && !hazard.HasPoint
                && std::find(noGo.Rule->BossEntries.begin(), noGo.Rule->BossEntries.end(), creature->GetEntry()) != noGo.Rule->BossEntries.end())
                continue;
            float cx = 0.0f;
            float cy = 0.0f;
            BotHazard::GetCentre(hazard, cx, cy);
            if (std::hypot(target->GetPositionX() - cx, target->GetPositionY() - cy)
                < hazard.Radius + me->GetCombatReach() + hazard.SourceReach() + reach + 2.0f)
            {
                nearHazard = true;
                break;
            }
        }
        if (!nearHazard)
            return false;
    }

    // The spot: behind the target when it fights someone else (its flank next), else on the side the bot comes from,
    // turned until it is outside the disk; each member a little apart from the others.
    Unit* const targetVictim = target->GetVictim();
    float base = (targetVictim && targetVictim != me) ? target->GetOrientation() + float(M_PI) : target->GetAbsoluteAngle(me);
    // On an instance whose controller plans the stand, the turn is the bot's melee stand order's.
    Optional<BotOrder::Order> const order = StandOrder(BotOrder::PositionRole::Melee);
    bool const ordered = order && order->Target == target->GetGUID();
    base += ordered ? order->Position.Bearing : (float(me->GetGUID().GetCounter() % 5) - 2.0f) * 0.2f;
    auto fireOrder = [&]()
    {
        if (ordered && order->State == BotOrder::OrderState::Accepted)
            FireStandOrder(order->Id);
    };
    // Close in at the target, as players stand at a large boss (its own reach puts the rim of a melee swing yards out):
    // a stand at the rim of the reach falls out of it at the target's first step.
    constexpr float MeleeRimStandYd = 5.0f;
    float const standYd = std::min(reach * 0.8f, MeleeRimStandYd);
    // A spot whose walkable surface lies more than a step above or below the target's feet is up the slope or ledge
    // beside it (an Echo of Jawae under the ledge over Nek'zali's floor): the walk to it climbs off the fight's floor and
    // the next chase routes over the ledge. Such spots are taken only when no spot round the target is on its floor.
    constexpr float SpotFloorStepYd = 2.0f;
    auto const offTargetFloor = [&](float px, float py) { return SpotOffTargetFloor(me, target, px, py, SpotFloorStepYd); };
    bool found = false;
    float x = 0.0f;
    float y = 0.0f;
    for (uint32 pass = 0; pass < 2 && !found; ++pass)
        for (uint32 step = 0; step <= 12 && !found; ++step)
            for (float const sign : { 1.0f, -1.0f })
            {
                if (step == 0 && sign < 0.0f)
                    continue;
                float const angle = base + sign * float(step) * float(M_PI) / 12.0f;
                float const px = target->GetPositionX() + std::cos(angle) * standYd;
                float const py = target->GetPositionY() + std::sin(angle) * standYd;
                if (BotEncounter::InsideNoGo(noGo, px, py, clearance) || EncounterSpotInHazard(me, hazards, noGo.Rule, px, py)
                    || (pass == 0 && offTargetFloor(px, py)))
                    continue;
                x = px;
                y = py;
                found = true;
                break;
            }
    char const* kind = "melee";
    bool reachSpot = false;
    if (!found)
    {
        // Every spot that near the target is inside the disk or a ground hazard: the nearest spot to the target still
        // within its melee reach (both combat reaches and 4/3, less a margin for the arrival and the target's own step),
        // outside the disk and every ground hazard by its own radius as the core measures it for the bot (an areatrigger
        // sphere and an area spell count the unit's combat reach) and half a yard.
        constexpr float ReachStandMargin = 1.0f;
        constexpr float HazardStandMargin = 0.5f;
        float const meleeReach = me->GetMeleeRange(target) - ReachStandMargin;
        float const dz = target->GetPositionZ() - me->GetPositionZ();
        float const reach2d = meleeReach > std::fabs(dz) ? std::sqrt(meleeReach * meleeReach - dz * dz) : 0.0f;
        float const diskClearance = me->GetCombatReach() + HazardStandMargin;
        for (uint32 pass = 0; pass < 2 && !found; ++pass)
            for (float yd = standYd; yd <= reach2d && !found; yd += 0.5f)
                for (uint32 step = 0; step <= 12 && !found; ++step)
                    for (float const sign : { 1.0f, -1.0f })
                    {
                        if ((step == 0 || step == 12) && sign < 0.0f)
                            continue;
                        float const angle = base + sign * float(step) * float(M_PI) / 12.0f;
                        float const px = target->GetPositionX() + std::cos(angle) * yd;
                        float const py = target->GetPositionY() + std::sin(angle) * yd;
                        if (BotEncounter::InsideNoGo(noGo, px, py, diskClearance)
                            || EncounterSpotInHazard(me, hazards, noGo.Rule, px, py, HazardStandMargin)
                            || (pass == 0 && offTargetFloor(px, py)))
                            continue;
                        x = px;
                        y = py;
                        found = true;
                        reachSpot = true;
                        kind = "reach";
                        break;
                    }
    }
    if (!found && nearDisk)
    {
        // No spot within the target's melee reach is outside the disk and the hazards (the stand line logs kind rim): the
        // rim nearest the target, turned along the rim until it is outside every ground hazard (a landing Anguished Echo
        // at her side).
        float const rimBase = targetYd > 0.5f ? std::atan2(target->GetPositionY() - noGo.Y, target->GetPositionX() - noGo.X)
            : std::atan2(me->GetPositionY() - noGo.Y, me->GetPositionX() - noGo.X);
        for (uint32 step = 0; step <= 6 && !found; ++step)
            for (float const sign : { 1.0f, -1.0f })
            {
                if (step == 0 && sign < 0.0f)
                    continue;
                float const angle = rimBase + sign * float(step) * float(M_PI) / 12.0f;
                float const px = noGo.X + std::cos(angle) * (rim + 0.5f);
                float const py = noGo.Y + std::sin(angle) * (rim + 0.5f);
                if (EncounterSpotInHazard(me, hazards, noGo.Rule, px, py))
                    continue;
                x = px;
                y = py;
                found = true;
                kind = "rim";
                break;
            }
    }
    if (!found)
    {
        // Every melee spot and every rim spot near the target is in a ground hazard: the bot stays out of it.
        uint32 const holdNow = getMSTime();
        if (_encounterStandKind != 6 || getMSTimeDiff(_encounterStandLogMs, holdNow) >= 5000)
        {
            _encounterStandKind = 6;
            _encounterStandLogMs = holdNow;
            BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "hazard_hold").UInt("encounter", noGo.Rule->DungeonEncounterId)
                .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Real("target_no_go_yd", targetYd)
                .Real("victim_yd", me->GetExactDist2d(target)).Emit();
        }
        MotionMaster* const holdMotion = me->GetMotionMaster();
        MovementGeneratorType const holdActive = holdMotion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (holdActive == CHASE_MOTION_TYPE || holdActive == FOLLOW_MOTION_TYPE)
        {
            holdMotion->MoveIdle();
            me->StopMoving();
        }
        _meleeChaseGenerator = nullptr;
        return true;
    }
    float const z = EncounterSpotFloor(me, x, y);

    uint32 const now = getMSTime();
    uint8 const kindKey = std::string_view(kind) == "melee" ? 2 : reachSpot ? 7 : 3;
    if (_encounterStandKind != kindKey || getMSTimeDiff(_encounterStandLogMs, now) >= 5000)
    {
        _encounterStandKind = kindKey;
        _encounterStandLogMs = now;
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", kind).UInt("encounter", noGo.Rule->DungeonEncounterId)
            .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Real("spot_x", x).Real("spot_y", y)
            .Real("spot_yd", me->GetExactDist2d(x, y)).Real("spot_no_go_yd", std::hypot(x - noGo.X, y - noGo.Y))
            .Real("no_go_yd", std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y)).Real("target_no_go_yd", targetYd)
            .Real("spot_target_yd", std::hypot(x - target->GetPositionX(), y - target->GetPositionY()))
            .Real("melee_range", me->GetMeleeRange(target)).Bool("in_reach", me->IsWithinMeleeRange(target)).Emit();
    }

    MotionMaster* const motion = me->GetMotionMaster();
    // A cast that holds the bot in place is not broken for a new spot while the bot's own place is still a stand: within
    // the target's melee reach, outside the disk and every ground hazard (the spot turns with the target).
    if (me->GetExactDist2d(x, y) > 1.0f && me->IsMovementPreventedByCasting() && me->IsWithinMeleeRange(target)
        && !BotEncounter::InsideNoGo(noGo, me->GetPositionX(), me->GetPositionY(), clearance)
        && !EncounterSpotInHazard(me, hazards, noGo.Rule, me->GetPositionX(), me->GetPositionY()))
        return true;
    // A bot already well within the target's melee reach, outside the disk and every ground hazard, whose walk to the spot
    // goes round the disk holds where it stands: the detour's rim waypoints, re-planned from each new place, walked it back
    // and forth beside Nek'zali with the target in reach the whole time.
    constexpr float ReachHoldMarginYd = 1.5f;
    if (me->GetExactDist2d(x, y) > 1.0f && me->GetExactDist(target) <= me->GetMeleeRange(target) - ReachHoldMarginYd
        && !BotEncounter::InsideNoGo(noGo, me->GetPositionX(), me->GetPositionY(), clearance)
        && !EncounterSpotInHazard(me, hazards, noGo.Rule, me->GetPositionX(), me->GetPositionY()))
    {
        float dx = x;
        float dy = y;
        float dz = z;
        if (BotEncounter::DetourFor(me, dx, dy, dz))
        {
            if (getMSTimeDiff(_encounterReachHoldLogMs, now) >= 5000)
            {
                _encounterReachHoldLogMs = now;
                BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "reach_hold").UInt("encounter", noGo.Rule->DungeonEncounterId)
                    .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Real("spot_x", x).Real("spot_y", y)
                    .Real("detour_x", dx).Real("detour_y", dy).Real("spot_yd", me->GetExactDist2d(x, y))
                    .Real("victim_yd", me->GetExactDist(target)).Real("melee_range", me->GetMeleeRange(target))
                    .Real("no_go_yd", std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y)).Emit();
            }
            MovementGeneratorType const holdActive = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
            if (holdActive == CHASE_MOTION_TYPE || holdActive == POINT_MOTION_TYPE || holdActive == FOLLOW_MOTION_TYPE)
            {
                motion->MoveIdle();
                me->StopMoving();
            }
            _meleeChaseGenerator = nullptr;
            FaceForAction(me, target);
            fireOrder();
            return true;
        }
    }
    if (me->GetExactDist2d(x, y) > 1.0f)
    {
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        EncounterMoveTo(x, y, z, kind);
        return true;
    }
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    FaceForAction(me, target);
    fireOrder();
    return true;
}

bool BotAI::UpdateConeBossStand(CombatPosture posture)
{
    if (posture == CombatPosture::Melee || sBotLfgMgr->IsPartyTank(me) || !me->IsInCombat())
        return false;
    // The ring is as wide as a party's healer and ranged dealers need; a raid's would stack in it.
    constexpr uint32 RaidMembers = 10;
    if (Group const* const group = me->GetGroup(); group && group->GetMembersCount() >= RaidMembers)
        return false;
    Creature* boss = nullptr;
    BotEncounter::NoGo noGo;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || !boss || !boss->IsAlive() || BotEncounter::ActiveNoGo(me, noGo))
        return false;
    uint32 const now = getMSTime();
    ConeBossStand& stand = _coneStand;
    if (stand.Boss != boss->GetGUID())
    {
        stand = ConeBossStand();
        stand.Boss = boss->GetGUID();
    }
    if (now >= stand.TestMs && dynamic_cast<ScriptedCastTimeline const*>(boss->GetAI()))
    {
        constexpr float WideConeYd = 20.0f;
        stand.TestMs = now + (stand.HasCone ? 400 : 2000);
        // The cone that runs counts as due until it has struck.
        uint32 inMs = std::numeric_limits<uint32>::max();
        std::vector<BotTankAt::CastDue> const casts = BotTankOrders::CastsDue(boss);
        for (BotTankAt::CastDue const& cast : casts)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(cast.Spell, me->GetMap()->GetDifficultyID()))
                if (RadialKnock const knock = RadialKnockOf(info); knock.SpeedXY > stand.KnockXY)
                {
                    stand.KnockXY = knock.SpeedXY;
                    stand.KnockZ = knock.SpeedZ;
                }
        for (BotTankAt::CastDue const& cast : casts)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(cast.Spell, me->GetMap()->GetDifficultyID()); info && info->ConeAngle > 0.0f)
                for (SpellEffectInfo const& effect : info->GetEffects())
                    if (effect.TargetA.GetSelectionCategory() == TARGET_SELECT_CATEGORY_CONE && effect.CalcRadius(boss).Max >= WideConeYd)
                    {
                        stand.HasCone = true;
                        stand.HalfRad = std::max(stand.HalfRad, DegToRad(info->ConeAngle) / 2.0f);
                        inMs = std::min(inMs, cast.InMs);
                    }
        stand.DueAtMs = now + std::min<uint32>(inMs, 60000);
    }
    if (!stand.HasCone)
        return false;
    // Thrown, it flies to the end: a walk begun or stopped now leaves it in the air.
    if (Thrown())
        return true;

    // A leaping boss is where it lands.
    float bossX = boss->GetPositionX(), bossY = boss->GetPositionY();
    if (!boss->movespline->Finalized())
    {
        G3D::Vector3 const& end = boss->movespline->FinalDestination();
        bossX = end.x;
        bossY = end.y;
    }
    // The arc goes at the boss's victim, which stands in front of it; one that is cast goes where the boss faces, wherever its victim walks,
    // and strikes a moment after the cast has ended.
    if (Spell const* const cast = boss->GetCurrentSpell(CURRENT_GENERIC_SPELL); cast && cast->GetSpellInfo()->ConeAngle > 0.0f)
    {
        stand.Front = boss->GetOrientation();
        stand.StrikesMs = std::max<uint32>(now + BotConeStand::STRIKE_MS, 1);
    }
    else if (stand.StrikesMs && !BotOrder::After(stand.StrikesMs, now))
        stand.StrikesMs = 0;
    Unit const* const victim = boss->GetVictim();
    float const front = stand.StrikesMs ? stand.Front : victim && victim != me && victim->GetExactDist2d(bossX, bossY) > 0.5f
        ? std::atan2(victim->GetPositionY() - bossY, victim->GetPositionX() - bossX) : boss->GetOrientation();
    auto const offFront = [&](float x, float y) { return std::fabs(std::remainder(std::atan2(y - bossY, x - bossX) - front, float(2.0 * M_PI))); };
    float const nearYd = me->GetMeleeRange(boss) + 1.0f;
    bool const due = stand.StrikesMs || BotConeStand::Due(BotOrder::After(stand.DueAtMs, now) ? stand.DueAtMs - now : 0);
    constexpr float HereYd = 1.5f;              // the slack of a bot that already stands
    constexpr uint32 PickEveryMs = 1500;

    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    Player* const tank = victim && victim->IsPlayer() ? const_cast<Player*>(victim->ToPlayer()) : nullptr;
    auto const clear = [&](float x, float y) { return !EncounterSpotHazardAhead(me, hazards, policy, x, y, 3000); };
    auto const fits = [&](float x, float y, float slack)
    {
        return BotConeStand::Keeps(std::hypot(x - bossX, y - bossY), offFront(x, y), nearYd, stand.HalfRad, due, slack) && clear(x, y);
    };
    // A boss that throws the party: a member stands where the throw does not carry it to a creature nobody fights yet.
    RadialKnock const knock{ stand.KnockXY, stand.KnockZ };
    constexpr uint32 ThrownEveryMs = 2000;
    if (knock.SpeedXY > 0.0f && !me->isMoving() && getMSTimeDiff(stand.ThrownMs, now) >= ThrownEveryMs)
    {
        stand.ThrownMs = now;
        stand.Thrown = ThrownToResting(me, RestingReaches(me, BotThrowLanding::RingYd(me)), knock, bossX, bossY, me->GetPositionX(), me->GetPositionY());
        if (stand.Thrown)
            stand.Has = false;
    }
    MotionMaster* const motion = me->GetMotionMaster();
    if (!stand.Thrown && fits(me->GetPositionX(), me->GetPositionY(), HereYd))
    {
        if (stand.Has && me->GetExactDist2d(stand.X, stand.Y) > 1.0f && me->isMoving() && fits(stand.X, stand.Y, HereYd))
            return true;
        stand.Has = false;
        MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (active == CHASE_MOTION_TYPE)
        {
            motion->Remove(CHASE_MOTION_TYPE);
            me->StopMoving();
        }
        StopFollow();
        return true;
    }
    if (!MayMove(MoveOwner::Stand, "cone_stand"))
        return true;
    // Until the cone is due a healer keeps its place while a member would die without its heals: a walk stops them.
    if (!due && (sBotRotationMgr->HealsForLife(me) || (clear(me->GetPositionX(), me->GetPositionY()) && sBotRotationMgr->IsPartyHealer(me) && sBotRotationMgr->HealsFromPlace(me))))
    {
        if (stand.Has && me->isMoving())
            me->StopMoving();
        return true;
    }
    if (me->IsMovementPreventedByCasting() && BotConeStand::FinishesCast(due, std::hypot(bossX - me->GetPositionX(), bossY - me->GetPositionY()), nearYd))
        return true;

    bool const bossMoved = std::hypot(bossX - stand.BossX, bossY - stand.BossY) > 3.0f;
    if (!stand.Has || bossMoved || (getMSTimeDiff(stand.PickMs, now) >= PickEveryMs && !fits(stand.X, stand.Y, HereYd)))
    {
        if (!bossMoved && !stand.Has && getMSTimeDiff(stand.PickMs, now) < PickEveryMs)
            return stand.PickMs != 0;
        stand.PickMs = now ? now : 1;
        stand.BossX = bossX;
        stand.BossY = bossY;
        stand.Has = false;
        std::vector<std::tuple<float, float, float>> spots;
        // Until the cone is due the outer rings do too: the nearest spot that is beside it already.
        for (float out : { 0.5f, 2.5f, 4.5f, 9.5f, 14.5f })
            for (int32 step = 0; step < 24; ++step)
            {
                float const angle = float(step) * float(M_PI) / 12.0f;
                float const x = bossX + std::cos(angle) * (nearYd + out);
                float const y = bossY + std::sin(angle) * (nearYd + out);
                if (fits(x, y, 0.0f) && offFront(x, y) >= stand.HalfRad + BotConeStand::EDGE_RAD && !SpotCrowded(me, x, y, 2.0f, false))
                    spots.emplace_back(me->GetExactDist2d(x, y), x, y);
            }
        std::sort(spots.begin(), spots.end());
        VictimHold const free;
        constexpr std::size_t MaxPaths = 6;
        if (knock.SpeedXY > 0.0f)
        {
            auto const keptFrom = [&](float carriedYd)
            {
                return std::stable_partition(spots.begin(), spots.end(), [&, resting = RestingReaches(me, carriedYd)](auto const& spot)
                    { return !ThrownToResting(me, resting, knock, bossX, bossY, std::get<1>(spot), std::get<2>(spot)); });
            };
            // Where the rings a priest takes along reach none from any landing, no place counts for them, only for what notices the priest.
            float const ringYd = BotThrowLanding::RingYd(me);
            auto thrown = keptFrom(ringYd);
            if (ringYd > 0.0f && thrown == spots.begin())
            {
                if (stand.Thrown && fits(me->GetPositionX(), me->GetPositionY(), HereYd)
                    && !ThrownToResting(me, RestingReaches(me), knock, bossX, bossY, me->GetPositionX(), me->GetPositionY()))
                {
                    stand.Thrown = false;
                    return true;
                }
                thrown = keptFrom(0.0f);
            }
            // With no better place the bot keeps the one it has.
            if (thrown == spots.begin())
                stand.Thrown = false;
            else
                spots.erase(thrown, spots.end());
        }
        for (std::size_t i = 0; i < std::min(spots.size(), MaxPaths) && !stand.Has; ++i)
        {
            auto const& [yd, x, y] = spots[i];
            float z = me->GetPositionZ();
            if (!EscapeSpotUsable(me, free, x, y, z) || (tank && !tank->IsWithinLOS(x, y, z + me->GetCollisionHeight())))
                continue;
            stand.Has = true;
            stand.X = x;
            stand.Y = y;
        }
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", stand.Has ? "cone_stand" : "cone_stand_none").Str("target", boss->GetName())
            .UInt("entry", boss->GetEntry()).Real("boss_yd", std::hypot(bossX - me->GetPositionX(), bossY - me->GetPositionY()))
            .Real("off_front_deg", offFront(me->GetPositionX(), me->GetPositionY()) * 180.0f / float(M_PI)).UInt("spots", uint32(spots.size()))
            .Real("spot_x", stand.X).Real("spot_y", stand.Y).Bool("boss_moved", bossMoved).Bool("cone_due", due).Bool("thrown_to_resting", stand.Thrown).Emit();
        if (!stand.Has)
            stand.Thrown = false;
    }
    if (!stand.Has)
        return false;
    // The way goes round the lasting ground between here and there.
    BotGroundWalk::Step const leg = BotGroundWalk::NextStep(me->GetPositionX(), me->GetPositionY(), stand.X, stand.Y, LastingGround(boss));
    float const toX = leg.Around ? leg.X : stand.X, toY = leg.Around ? leg.Y : stand.Y;
    float toZ = me->GetPositionZ();
    me->UpdateAllowedPositionZ(toX, toY, toZ);
    EncounterMoveTo(toX, toY, toZ, "cone_stand", false);
    return true;
}

bool BotAI::HoldEncounterStandUntargeted()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterStand);
    if (!me->IsAlive() || !me->IsInCombat() || sBotLfgMgr->IsPartyTank(me))
        return false;
    CombatPosture const posture = ResolveCombatPosture(me);
    if (posture == CombatPosture::Melee)
        return false;
    BotEncounter::NoGo noGo;
    if (!BotEncounter::ActiveNoGo(me, noGo) || !noGo.Boss || !noGo.Boss->IsAlive() || noGo.Rule->Stand.RangedYd <= 0.0f)
        return false;
    // The target the assist still keeps (a threat hold, a held opener) places the slot as it did while the bot fought it;
    // with none, the boss does.
    Unit* const kept = _assistTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, _assistTarget);
    return UpdateEncounterRoleStand(kept && kept->IsAlive() ? kept : noGo.Boss, posture);
}

bool BotAI::UpdateEncounterRoleStand(Unit* target, CombatPosture posture)
{
    if (!target || posture == CombatPosture::Melee || sBotLfgMgr->IsPartyTank(me))
        return false;
    BotEncounter::NoGo noGo;
    if (!BotEncounter::ActiveNoGo(me, noGo) || noGo.Rule->Stand.RangedYd <= 0.0f)
        return false;
    Group* const group = me->GetGroup();
    if (!group)
        return false;

    bool const healer = posture == CombatPosture::Healer;
    // A healer whose heals come from its damage (Discipline's Atonement) needs its target in reach as a damage dealer
    // does: its slot reaches the boss or a shield's add, not a walking add (it crosses the room and is gone in seconds)
    // nor a pack left over from before the pull; its heal reach stays the reach it measures by.
    bool const reachTarget = !healer || (me->GetPrimarySpecialization() == ChrSpecialization::PriestDiscipline
        && (target == noGo.Boss || (BotEncounter::IsPriorityAddInCombat(target) && !BotEncounter::IsWalkingSpreadAdd(target))));
    float const reach = healer ? sBotRotationMgr->HealRange(me) : PostureReach(me, CombatPosture::Ranged);
    float const radius = healer ? noGo.Rule->Stand.HealerYd : noGo.Rule->Stand.RangedYd;
    float const arc = healer ? noGo.Rule->Stand.HealerArc : noGo.Rule->Stand.RangedArc;

    // A ranged damage dealer on a boss whose shield comes from adds that already fight (the Echoes of Jawae before the
    // Tether of Awakening lands) stands where it also reaches the shield's add that dies first (the one summoned first,
    // which the Skull takes when the shield lands): the dealer keeps on the boss until then and turns to the add without
    // a walk.
    Unit* next = nullptr;
    if (reachTarget && !healer && target == noGo.Boss)
    {
        Creature* boss = nullptr;
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
        if (policy && policy->BossShieldAura && boss == target && !boss->HasAura(policy->BossShieldAura))
            for (uint32 entry : policy->PriorityAdds)
            {
                if (std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), entry) != policy->SpreadAdds.end())
                    continue;
                std::list<Creature*> found;
                BotPerf::Timed(BotPerf::Id::EncounterCasterScan, [&] { me->GetCreatureListWithEntryInGrid(found, entry, EncounterSearchYards); });
                for (Creature* add : found)
                    if (BotEncounter::IsPriorityAddInCombat(add) && me->IsValidAttackTarget(add)
                        && (!next || add->GetGUID().GetCounter() < next->GetGUID().GetCounter()))
                        next = add;
                if (next)
                    break;
            }
    }
    auto const reaches = [&](float px, float py, float pz)
    {
        return target->GetExactDist(px, py, pz) - target->GetCombatReach() <= reach - 1.0f
            && (!next || next->GetExactDist(px, py, pz) - next->GetCombatReach() <= reach - 1.0f);
    };

    // The slot: the members of this posture in guid order over the arc centred on the stand's bearing.
    std::vector<ObjectGuid> same;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->IsAlive() && member->IsInMap(me)
            && !sBotLfgMgr->IsPartyTank(member) && ResolveCombatPosture(member) == posture)
            same.push_back(member->GetGUID());
    std::sort(same.begin(), same.end());
    auto const self = std::find(same.begin(), same.end(), me->GetGUID());
    if (self == same.end())
        return false;
    std::size_t const rank = std::size_t(self - same.begin());
    float const offset = same.size() > 1 ? -arc + 2.0f * arc * float(rank) / float(same.size() - 1) : 0.0f;
    float bearing = noGo.Rule->Stand.Bearing + offset;
    // On an instance whose controller plans the stand, the slot is the bot's stand order's.
    Optional<BotOrder::Order> const order = StandOrder(healer ? BotOrder::PositionRole::Healer : BotOrder::PositionRole::Ranged);
    if (order)
        bearing = order->Position.Bearing;

    // A slot in a ground hazard (a Latent Cultist left on the floor), or on the way a walking hazard (a Latent Cultist
    // circling the well with its area, a Restless Amani) takes over the next EncounterStandSweepMs, moves along the arc or out from it.
    constexpr uint32 EncounterStandSweepMs = 3000;
    // The bot's own spot counts as in a walking hazard EncounterStandHereSweepMs before the hazard reaches it.
    constexpr uint32 EncounterStandHereSweepMs = 1000;
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    bool found = false;
    float x = 0.0f;
    float y = 0.0f;
    float z = me->GetPositionZ();
    for (float const radial : { 0.0f, 3.0f, -3.0f, 6.0f, -6.0f })
    {
        for (float const turn : { 0.0f, 0.12f, -0.12f, 0.24f, -0.24f, 0.36f, -0.36f })
        {
            float const px = noGo.X + std::cos(bearing + turn) * (radius + radial);
            float const py = noGo.Y + std::sin(bearing + turn) * (radius + radial);
            if (BotEncounter::InsideNoGo(noGo, px, py, me->GetCombatReach() + 1.0f)
                || EncounterSpotHazardAhead(me, hazards, noGo.Rule, px, py, EncounterStandSweepMs))
                continue;
            // A damage dealer's slot reaches its target, in three dimensions (a walking add on the raised ground round
            // the hall is yards above the floor the slot is on); a healer's is on the raid's side whatever its target.
            if (reachTarget && !reaches(px, py, z))
                continue;
            x = px;
            y = py;
            found = true;
            break;
        }
        if (found)
            break;
    }
    // A shield's add (an Echo of Jawae) no spot near the bot's own slot reaches: the ring spot nearest the bot that reaches
    // it and sees it, anywhere along the arc and up to EncounterStandWideOutYd out from it, becomes the bot's slot while the
    // add is its target. The ring's ends reach the adds that stand apart round the room; the bot walks along the ring to
    // one rather than leave it.
    if (!found && reachTarget && (next || (BotEncounter::IsPriorityAddInCombat(target) && !BotEncounter::IsWalkingSpreadAdd(target))))
    {
        constexpr float EncounterStandWideStep = 0.06f;
        constexpr float EncounterStandWideOutYd = 12.0f;
        std::vector<std::tuple<float, float, float, float>> wide;
        for (float turn = -arc - 0.6f; turn <= arc + 0.6f; turn += EncounterStandWideStep)
            for (float const radial : { 0.0f, 3.0f, -3.0f, 6.0f, 9.0f, EncounterStandWideOutYd })
            {
                float const angle = noGo.Rule->Stand.Bearing + turn;
                float const px = noGo.X + std::cos(angle) * (radius + radial);
                float const py = noGo.Y + std::sin(angle) * (radius + radial);
                if (!reaches(px, py, z))
                    continue;
                wide.emplace_back(me->GetExactDist2d(px, py), px, py, angle);
            }
        std::sort(wide.begin(), wide.end());
        for (auto const& [yd, px, py, angle] : wide)
        {
            if (BotEncounter::InsideNoGo(noGo, px, py, me->GetCombatReach() + 1.0f)
                || EncounterSpotHazardAhead(me, hazards, noGo.Rule, px, py, EncounterStandSweepMs)
                || !target->IsWithinLOS(px, py, EncounterSpotFloor(me, px, py) + 2.0f))
                continue;
            x = px;
            y = py;
            bearing = angle;
            found = true;
            break;
        }
    }
    auto release = [&](char const* why)
    {
        if (!_roleStandReleased)
            BotEvent("Combat", "encounter", "stand_release").Bot(me).Str("kind", healer ? "healer" : "ranged").Str("why", why)
                .Str("target", target->GetName()).UInt("target_entry", target->GetEntry()).Real("target_yd", me->GetExactDist2d(target)).Emit();
        _roleStandReleased = true;
        _roleStandWalking = false;
        _roleStandHeld = false;
        return false;
    };
    // A damage dealer's walking add that no slot on the arc reaches is given back to the dealers that reach it (as the
    // stand picker gives one back, `BOT_STAND_GIVEN_BACK_MS`): the bot keeps its stand and takes the boss or an add it
    // reaches, rather than leave the ring to walk after the add.
    auto giveBack = [&](char const* why)
    {
        uint32 const at = getMSTime();
        for (auto itr = _standGivenBack.begin(); itr != _standGivenBack.end();)
            itr = getMSTimeDiff(itr->second, at) >= BOT_STAND_GIVEN_BACK_MS ? _standGivenBack.erase(itr) : std::next(itr);
        _standGivenBack[target->GetGUID()] = at ? at : 1;
        BotEvent("Combat", "target", "stand_given_back").Bot(me).Str("unit", target->GetName()).UInt("entry", target->GetEntry())
            .Str("reason", why).Real("distance", me->GetExactDist(target)).Real("dz", me->GetPositionZ() - target->GetPositionZ())
            .Str("by", "role_stand").Emit();
        if (_assistTarget == target->GetGUID())
            StopPartyAssist("no stand slot reaches the walking add: it is given back to the dealers that reach it");
        me->AttackStop();
        MotionMaster* const holdMotion = me->GetMotionMaster();
        MovementGeneratorType const holdActive = holdMotion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (holdActive == CHASE_MOTION_TYPE || holdActive == FOLLOW_MOTION_TYPE)
        {
            holdMotion->MoveIdle();
            me->StopMoving();
        }
        return true;
    };
    bool slotOk = found;
    if (found)
    {
        z = EncounterSpotFloor(me, x, y);
        slotOk = !reachTarget || target->IsWithinLOS(x, y, z + 2.0f);
    }

    // The bot holds the spot it stands on while that spot is outside the no-go disk and every ground hazard, its target
    // is in reach and sight from it (a healer: anywhere) and it is within EncounterStandHoldYd of its slot: the slot
    // shifts with the target, the hazards and the living members, and a walk to it stops the cast or channel under way.
    constexpr float EncounterStandHoldYd = 14.0f;
    float const clearance = me->GetCombatReach() + 1.0f;
    // The hold distance is measured from the slot's own point on the arc: the spot a hazard moves the slot to changes
    // with every hazard.
    float const baseX = noGo.X + std::cos(bearing) * radius;
    float const baseY = noGo.Y + std::sin(bearing) * radius;
    auto nearSlot = [&](float px, float py) { return std::hypot(px - baseX, py - baseY) <= EncounterStandHoldYd; };
    bool const hereNoGo = BotEncounter::InsideNoGo(noGo, me->GetPositionX(), me->GetPositionY(), clearance);
    // A scripted impact still in flight is no reason to leave the spot the bot stands on (the hazard escape walks it out
    // once it is due); a new slot stays clear of it.
    std::vector<BotHazard::Hazard> dueHazards;
    dueHazards.reserve(hazards.size());
    for (BotHazard::Hazard const& hazard : hazards)
        if (!BotHazard::ImpactNotDue(me, hazard))
            dueHazards.push_back(hazard);
    BotHazard::Hazard const* const hereHazardAt = EncounterSpotHazardAhead(me, dueHazards, noGo.Rule, me->GetPositionX(), me->GetPositionY(),
        EncounterStandHereSweepMs);
    bool const hereHazard = hereHazardAt != nullptr;
    bool const hereReach = !reachTarget || reaches(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
    bool const hereLos = !reachTarget || me->IsWithinLOSInMap(target);
    // A damage dealer that a move outside the stand carried off where it stood (a hazard escape, a soak) keeps the spot
    // it was carried to while that spot is clear and its target is in reach and sight from it, however far off its slot:
    // the walk back would stop its casting for a spot it does not need. The spot is held until the target changes or
    // the spot fails; then the bot walks to its slot as before.
    float const carriedYd = _roleStandStood ? std::hypot(me->GetPositionX() - _roleStandStoodX, me->GetPositionY() - _roleStandStoodY) : 0.0f;
    bool const hereClear = !hereNoGo && !hereHazard && hereReach && hereLos;
    bool const hereNearSlot = nearSlot(me->GetPositionX(), me->GetPositionY());
    bool const looseHold = !healer && reachTarget && hereClear && !hereNearSlot && _roleStandStood && !_roleStandWalking
        && target->GetGUID() == _roleStandStoodTarget && (carriedYd > 3.0f || _roleStandLoose);
    bool const hereOk = hereClear && (hereNearSlot || looseHold);
    uint32 const encounterId = noGo.Rule->DungeonEncounterId;
    if (_roleStandHeld && _roleStandHeldEncounter != encounterId)
        _roleStandHeld = false;
    bool const heldOk = _roleStandHeld
        && !BotEncounter::InsideNoGo(noGo, _roleStandHeldX, _roleStandHeldY, clearance)
        && !EncounterSpotHazardAhead(me, dueHazards, noGo.Rule, _roleStandHeldX, _roleStandHeldY, EncounterStandSweepMs)
        && (!reachTarget || (reaches(_roleStandHeldX, _roleStandHeldY, _roleStandHeldZ)
            && target->IsWithinLOS(_roleStandHeldX, _roleStandHeldY, _roleStandHeldZ + 2.0f)))
        && nearSlot(_roleStandHeldX, _roleStandHeldY);

    // A walk the bot's own spot forced (a hazard, the disk, its target out of reach or sight) runs to the spot it walks
    // to; any other walk stops where the bot first stands well enough.
    bool const arrived = _roleStandHeld && me->GetExactDist2d(_roleStandHeldX, _roleStandHeldY) <= 2.0f;
    bool standHere = hereOk && (!_roleStandWalking || !_roleStandWalkForced || arrived);
    float destX = x;
    float destY = y;
    float destZ = z;
    if (standHere)
    {
        _roleStandHeld = true;
        _roleStandHeldEncounter = encounterId;
        _roleStandHeldX = me->GetPositionX();
        _roleStandHeldY = me->GetPositionY();
        _roleStandHeldZ = me->GetPositionZ();
    }
    else if (heldOk)
    {
        destX = _roleStandHeldX;
        destY = _roleStandHeldY;
        destZ = _roleStandHeldZ;
        standHere = arrived;
    }
    else if (slotOk)
    {
        _roleStandHeld = true;
        _roleStandHeldEncounter = encounterId;
        _roleStandHeldX = x;
        _roleStandHeldY = y;
        _roleStandHeldZ = z;
    }
    else if (!healer && !hereHazard && !hereNoGo && BotEncounter::IsWalkingSpreadAdd(target))
        return giveBack(found ? "slot_no_los" : "no_slot");
    else
        return release(found ? "slot_no_los" : "no_slot");
    _roleStandReleased = false;
    if (order && order->State == BotOrder::OrderState::Accepted && standHere)
        FireStandOrder(order->Id);

    uint32 const now = getMSTime();
    uint8 const kindKey = healer ? 5 : 4;
    if (_encounterStandKind != kindKey || getMSTimeDiff(_encounterStandLogMs, now) >= 5000)
    {
        _encounterStandKind = kindKey;
        _encounterStandLogMs = now;
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", healer ? "healer" : "ranged").UInt("encounter", encounterId)
            .Str("target", target->GetName()).UInt("rank", uint32(rank)).UInt("of", uint32(same.size())).Real("spot_x", x).Real("spot_y", y)
            .Real("spot_yd", me->GetExactDist2d(x, y)).Real("held_x", _roleStandHeldX).Real("held_y", _roleStandHeldY)
            .Real("held_yd", me->GetExactDist2d(_roleStandHeldX, _roleStandHeldY)).Real("spot_no_go_yd", std::hypot(x - noGo.X, y - noGo.Y))
            .Real("no_go_yd", std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y)).Real("target_yd", target->GetExactDist2d(destX, destY)).Emit();
    }

    MotionMaster* const motion = me->GetMotionMaster();
    // Out of the disk and every hazard, a walk (or the rest of one) waits for the cast or channel under way to end, as the
    // walk would stop it.
    if (!standHere && !hereHazard && !hereNoGo && me->IsMovementPreventedByCasting())
    {
        if (!_roleStandDeferred)
            BotEvent("Combat", "encounter", "stand_defer").Bot(me).Str("kind", healer ? "healer" : "ranged")
                .Bool("here_reach", hereReach).Bool("here_los", hereLos).Real("dest_yd", me->GetExactDist2d(destX, destY)).Emit();
        _roleStandDeferred = true;
        return true;
    }
    _roleStandDeferred = false;
    if (!standHere)
    {
        // A bot released from its stand on a navmesh island is left to the stand picker's island exit for a while: the
        // walk would only be started and released again on every tick.
        constexpr uint32 EncounterStandIslandHoldMs = 2000;
        if (_roleStandIslandMs && getMSTimeDiff(_roleStandIslandMs, now) < EncounterStandIslandHoldMs)
            return false;
        _roleStandIslandMs = 0;
        if (!_roleStandWalking)
        {
            // What starts this walk: the bot's own spot failing (a hazard, the disk, its target out of reach or
            // sight), a move that carried it off where it stood, or the slot shifting past the hold distance.
            bool const targetChanged = _roleStandStood && target->GetGUID() != _roleStandStoodTarget;
            bool const membersChanged = _roleStandStood && (uint32(rank) != _roleStandStoodRank || uint32(same.size()) != _roleStandStoodOf);
            bool const hazardsChanged = _roleStandStood && uint32(hazards.size()) != _roleStandStoodHazards;
            float const offYd = _roleStandStood ? std::hypot(me->GetPositionX() - _roleStandStoodX, me->GetPositionY() - _roleStandStoodY) : 0.0f;
            char const* trigger = "first";
            if (hereHazard)
                trigger = "hazard";
            else if (hereNoGo)
                trigger = "no_go";
            else if (!_roleStandStood)
                trigger = "first";
            else if (offYd > 3.0f)
                trigger = "displacement";
            else if (!hereReach || !hereLos)
                trigger = targetChanged ? "target_reach_los" : "reach_los";
            else if (membersChanged)
                trigger = "member_list";
            else if (hazardsChanged)
                trigger = "hazard_slot";
            else if (targetChanged)
                trigger = "target_slot";
            else
                trigger = "slot_other";
            BotEvent("Combat", "encounter", "stand_walk").Bot(me).Str("kind", healer ? "healer" : "ranged").Str("trigger", trigger)
                .UInt("encounter", encounterId).Str("target", target->GetName()).UInt("target_entry", target->GetEntry())
                .Real("slot_yd", slotOk ? me->GetExactDist2d(x, y) : -1.0f).Real("dest_yd", me->GetExactDist2d(destX, destY)).Real("off_yd", offYd)
                .Bool("to_held", heldOk).Bool("here_hazard", hereHazard).Bool("here_no_go", hereNoGo)
                .UInt("hazard_spell", hereHazardAt ? hereHazardAt->SpellId : 0)
                .UInt("hazard_entry", hereHazardAt && hereHazardAt->Source->ToCreature() ? hereHazardAt->Source->GetEntry() : 0)
                .Bool("hazard_walking", hereHazardAt && EncounterHazardCarrier(*hereHazardAt))
                .Bool("here_reach", hereReach).Bool("here_los", hereLos).Bool("target_changed", targetChanged)
                .Bool("members_changed", membersChanged).Bool("hazards_changed", hazardsChanged)
                .UInt("rank", uint32(rank)).UInt("of", uint32(same.size())).UInt("hazards", uint32(hazards.size()))
                .Bool("casting", me->HasUnitState(UNIT_STATE_CASTING)).Emit();
            _roleStandWalking = true;
            _roleStandWalkForced = hereHazard || hereNoGo || !hereReach || !hereLos;
        }
        // A bot on a navmesh island (a ledge it was carried onto): the path to its spot stops short of it at the
        // island's edge, and the move would hold the bot there. The stand picker (`UpdateStandSpot`) takes it off the
        // island.
        if (!me->isMoving())
        {
            PathGenerator path(me);
            path.CalculatePath(destX, destY, destZ, false);
            Movement::PointsArray const& points = path.GetPath();
            if ((path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE))
                && (points.empty() || std::hypot(points.back().x - destX, points.back().y - destY) > 5.0f))
            {
                if (!healer && BotEncounter::IsWalkingSpreadAdd(target))
                    return giveBack("island");
                _roleStandIslandMs = now ? now : 1;
                return release("island");
            }
        }
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        StopFollow();
        EncounterMoveTo(destX, destY, destZ, healer ? "healer_stand" : "ranged_stand");
        return true;
    }
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        motion->MoveIdle();
        me->StopMoving();
    }
    if (looseHold && !_roleStandLoose)
        BotEvent("Combat", "encounter", "stand_loose").Bot(me).Str("kind", "ranged").Str("target", target->GetName())
            .Real("carried_yd", carriedYd).Real("slot_yd", std::hypot(me->GetPositionX() - baseX, me->GetPositionY() - baseY)).Emit();
    _roleStandLoose = looseHold;
    _roleStandWalking = false;
    _roleStandStood = true;
    _roleStandStoodX = me->GetPositionX();
    _roleStandStoodY = me->GetPositionY();
    _roleStandStoodTarget = target->GetGUID();
    _roleStandStoodRank = uint32(rank);
    _roleStandStoodOf = uint32(same.size());
    _roleStandStoodHazards = uint32(hazards.size());
    return true;
}
