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
#include "BotEncounterCover.h"
#include "BotEventLog.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotTankOrders.h"
#include "Group.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace
{
    constexpr float COVER_SEARCH_YD = 100.0f;      // the caster and the covering creature are looked for this far
    constexpr float COVER_HOLD_SLACK_YD = 3.0f;    // a member inside the arc within the stand and this holds where it stands
    constexpr float COVER_MIN_YD = 1.0f;           // nearer than this to the cover the bearing from it means nothing
    constexpr float COVER_ARRIVED_YD = 1.5f;       // a member this near its spot has arrived
    constexpr float COVER_FRONT_ARRIVED_YD = 1.0f; // ... with a stand before the cover, whose protection narrows toward the caster
    constexpr uint32 COVER_LEAD_MS = 3000;         // the window opens this long before the caster's announced cast starts
    constexpr uint32 COVER_SLACK_MS = 1500;        // and stays open this long after the announced cast's end
    constexpr uint32 COVER_HIT_NEAR_MS = 1500;     // the covered cast's first hit this near: the cover outranks the hazard escape
    constexpr float COVER_REACH_CLEAR_YD = 1.5f;   // a slot stands this far outside a still creature's reach
    constexpr float COVER_THROW_YD = 11.0f;        // the covered cast's end throws the members this far straight away from the caster
    constexpr float COVER_THROW_MARGIN_YD = 0.5f;  // the flight keeps this far off a still creature's reach
    constexpr float COVER_THROW_ARRIVED_YD = 0.3f; // a member this near such a spot has arrived
    constexpr float COVER_THROW_DEEP_YD = 4.0f;    // a melee member looks for such a spot this deep in the protection
    constexpr float COVER_THROW_FAR_YD = 8.0f;     // ... one that fights at range this deep

    /// `BotEncounter::AnnouncedCover` of the caster's announced timeline (`ScriptedCastTimeline`).
    bool AnnouncedCast(Creature const* caster, uint32 spellId, uint32& dueMs)
    {
        ScriptedCastTimeline const* const timeline = dynamic_cast<ScriptedCastTimeline const*>(caster->GetAI());
        if (!timeline)
            return false;
        std::vector<ScriptedCastTimeline::UpcomingCast> upcoming;
        timeline->GetUpcomingCasts(upcoming);
        return BotEncounter::AnnouncedCover(upcoming, spellId, dueMs);
    }

    /// The cover window of one rule now: the caster's cast of the rule's spell (the covering creature its target, else
    /// the one nearest the caster), the same cast announced due within the lead time or begun since (`windowEndMs`, kept
    /// from the announcement to the cast's end), else a covering creature holding the cast's aura and the nearest living
    /// caster.
    bool FindCover(Player* bot, BotEncounter::CoverRule const& rule, Creature*& cover, Creature*& caster, uint32& windowEndMs, uint32& hitInMs)
    {
        hitInMs = 0;
        cover = nullptr;
        caster = nullptr;
        std::list<Creature*> casters;
        bot->GetCreatureListWithEntryInGrid(casters, rule.CasterEntry, COVER_SEARCH_YD);
        std::list<Creature*> covers;
        bot->GetCreatureListWithEntryInGrid(covers, rule.CoverEntry, COVER_SEARCH_YD);
        std::erase_if(covers, [](Creature const* candidate) { return !candidate->IsAlive(); });
        if (covers.empty())
            return false;
        Creature* nearestCaster = nullptr;
        uint32 const nowMs = getMSTime();
        for (Creature* const candidate : casters)
        {
            if (!candidate->IsAlive() || !candidate->IsInCombat())
                continue;
            if (!nearestCaster || bot->GetExactDist2d(candidate) < bot->GetExactDist2d(nearestCaster))
                nearestCaster = candidate;
            uint32 dueMs = 0;
            if (!BotEncounter::CoverWindowHolds(nowMs, windowEndMs) && AnnouncedCast(candidate, rule.CastSpell, dueMs)
                && BotEncounter::CoverWindowOpens(dueMs, COVER_LEAD_MS))
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(rule.CastSpell, candidate->GetMap()->GetDifficultyID());
                windowEndMs = BotEncounter::CoverWindowEnd(nowMs, dueMs, info ? info->CalcCastTime() : 0, COVER_SLACK_MS);
            }
            bool const announced = BotEncounter::CoverWindowHolds(nowMs, windowEndMs);
            // A channel with a cast time keeps the channelled slot through its cast bar, so every slot is read.
            Spell const* const spell = candidate->FindCurrentSpellBySpellId(rule.CastSpell);
            if (!announced && !spell)
                continue;
            if (spell && !BotEncounter::CoverSettled(spell->getState() == SPELL_STATE_PREPARING, spell->GetTimer(), spell->GetCastTime()))
                continue;
            caster = candidate;
            // The covered cast's first hit: the rest of its cast when it is under way, else the end of the announced cast.
            if (spell)
                hitInMs = BotEncounter::CoverHitIn(spell->getState() == SPELL_STATE_PREPARING, spell->GetTimer());
            else
                hitInMs = uint32(std::max<int32>(0, int32(windowEndMs - nowMs) - int32(COVER_SLACK_MS)));
            Unit* const target = spell ? spell->m_targets.GetUnitTarget() : nullptr;
            for (Creature* const covering : covers)
                if (covering == target)
                    cover = covering;
            if (!cover)
                cover = *std::min_element(covers.begin(), covers.end(), [candidate](Creature const* a, Creature const* b)
                {
                    return candidate->GetExactDist2dSq(a) < candidate->GetExactDist2dSq(b);
                });
            return true;
        }
        if (!nearestCaster)
            return false;
        for (Creature* const candidate : covers)
            if (candidate->HasAura(rule.CastSpell))
            {
                cover = candidate;
                caster = nearestCaster;
                return true;
            }
        return false;
    }

    /// Where the covering creature stands for the window: the end of its move while it moves (a leap to its spot).
    void CoverPosition(Creature const* cover, float& x, float& y)
    {
        x = cover->GetPositionX();
        y = cover->GetPositionY();
        if (cover->movespline && !cover->movespline->Finalized())
        {
            G3D::Vector3 const dest = cover->movespline->FinalDestination();
            if (dest.x != 0.0f || dest.y != 0.0f)
            {
                x = dest.x;
                y = dest.y;
            }
        }
    }
}

bool BotAI::UpdateEncounterCover()
{
    if (!me->IsAlive() || !me->IsInCombat())
        return false;
    Group const* const group = me->GetGroup();
    if (!group)
        return false;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    if (!policy || policy->Covers.empty())
        return false;
    BotEncounter::CoverRule const* rule = nullptr;
    Creature* cover = nullptr;
    Creature* caster = nullptr;
    uint32 hitInMs = 0;
    for (BotEncounter::CoverRule const& candidate : policy->Covers)
        if (FindCover(me, candidate, cover, caster, _coverWindowEndMs, hitInMs))
        {
            rule = &candidate;
            break;
        }
    if (!rule)
    {
        _coverLoggedCover.Clear();
        _coverArrivedLogged = false;
        return false;
    }
    // A tank sent into a tank soak's impact stands there: the soak outranks the cover.
    bool const tank = sBotLfgMgr->IsPartyTank(me);
    if (tank && TankSoakHeld())
        return false;
    if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
        return false;

    // The members' slots: the tanks on the line, the others on the arc in guid order.
    std::vector<ObjectGuid> others;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->IsAlive() && member->IsInMap(me) && !sBotLfgMgr->IsPartyTank(member))
            others.push_back(member->GetGUID());
    std::sort(others.begin(), others.end());
    uint32 index = 0;
    uint32 count = 1;
    float yd = rule->TankYd;
    if (!tank)
    {
        auto const it = std::find(others.begin(), others.end(), me->GetGUID());
        index = uint32(std::distance(others.begin(), it));
        count = uint32(others.size());
        yd = rule->StandYd;
    }
    // The still creatures whose reach hurts a member standing there (an Echo of Nalorakk's touch). Until the covered cast's
    // first hit is near, a member inside one leaves it first (the hazard escape runs) and no slot lies inside one. One that only passes a
    // reach walks on: its way leads round the reach, and the escape would send it back at every step.
    bool const hitFar = hitInMs > COVER_HIT_NEAR_MS;
    std::vector<BotHazard::Hazard> reaches;
    {
        for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE))
            if (hazard.ReachEntry && hazard.Source && !hazard.Frontal)
                reaches.push_back(hazard);
        for (BotHazard::Hazard const& hazard : reaches)
            if (hitFar && BotHazard::GetHazardDistance(me, hazard) <= hazard.Radius)
            {
                if (_coverReachLogMs == 0 || getMSTimeDiff(_coverReachLogMs, getMSTime()) > 3000)
                {
                    _coverReachLogMs = getMSTime() ? getMSTime() : 1;
                    BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "cover_reach_first").UInt("spell", rule->CastSpell)
                        .Str("source", hazard.Source->GetName()).Real("yd", me->GetExactDist2d(hazard.Source)).UInt("hit_in_ms", hitInMs).Emit();
                }
                return false;
            }
    }
    auto const clearOfReaches = [&](float px, float py)
    {
        for (BotHazard::Hazard const& hazard : reaches)
        {
            float cx = 0.0f;
            float cy = 0.0f;
            BotHazard::GetCentre(hazard, cx, cy);
            if (std::hypot(px - cx, py - cy) < hazard.Radius + me->GetCombatReach() + hazard.SourceReach() + COVER_REACH_CLEAR_YD)
                return false;
        }
        return true;
    };

    float coverX = 0.0f;
    float coverY = 0.0f;
    CoverPosition(cover, coverX, coverY);
    float x = 0.0f;
    float y = 0.0f;
    // The ground under the cover: one that lands or leaps hangs above it.
    float coverFloorZ = cover->GetPositionZ();
    cover->UpdateAllowedPositionZ(coverX, coverY, coverFloorZ);
    float z = coverFloorZ;
    // A slot off the cover's floor (past a ledge, over a drop) is walked to and never reached: the slot moves in toward
    // the cover, then onto the line behind it, until its floor is the cover's. A slot inside a still creature's reach is
    // turned along the arc (the tank's line does not turn), then left for the nearest covered spot out of every reach, before it is given up.
    {
        float const halfArc = tank ? 0.0f : rule->HalfArc;
        bool placed = false;
        for (bool const needClear : { true, false })
        {
            if (!needClear && !tank && !reaches.empty())
            {
                std::vector<BotEncounter::CoverReach> touches;
                for (BotHazard::Hazard const& hazard : reaches)
                {
                    BotEncounter::CoverReach touch;
                    BotHazard::GetCentre(hazard, touch.X, touch.Y);
                    touch.Radius = hazard.Radius + me->GetCombatReach() + hazard.SourceReach();
                    touches.push_back(touch);
                }
                if (BotEncounter::CoverThrowSpot(coverX, coverY, caster->GetPositionX(), caster->GetPositionY(), BotEncounter::CoverFront(yd),
                    COVER_THROW_FAR_YD, rule->HalfArc, COVER_SEARCH_YD, 0.0f, COVER_REACH_CLEAR_YD, me->GetPositionX(), me->GetPositionY(), touches, x, y))
                {
                    z = coverFloorZ;
                    me->UpdateAllowedPositionZ(x, y, z);
                    if (BotEncounter::OnCoverFloor(z, coverFloorZ))
                    {
                        placed = true;
                        break;
                    }
                }
            }
            for (float const arcShare : { 1.0f, 0.5f, 0.0f })
            {
                for (float const share : { 1.0f, 0.75f, 0.5f, 0.3f })
                {
                    float const slotYd = yd < 0.0f ? yd : std::max(yd * share, COVER_MIN_YD + 1.0f);
                    for (float const turn : { 0.0f, 0.15f, -0.15f, 0.3f, -0.3f, 0.45f, -0.45f })
                    {
                        if (turn != 0.0f && (!needClear || tank || reaches.empty()))
                            continue;
                        BotEncounter::CoverSpot(coverX, coverY, caster->GetPositionX(), caster->GetPositionY(), slotYd, halfArc * arcShare,
                            index, count, x, y);
                        if (turn != 0.0f)
                        {
                            float const dx = x - coverX;
                            float const dy = y - coverY;
                            x = coverX + dx * std::cos(turn) - dy * std::sin(turn);
                            y = coverY + dx * std::sin(turn) + dy * std::cos(turn);
                            if (yd < 0.0f || !BotEncounter::InCover(coverX, coverY, caster->GetPositionX(), caster->GetPositionY(), x, y,
                                COVER_MIN_YD, yd + COVER_HOLD_SLACK_YD, rule->HalfArc))
                                continue;
                        }
                        if (needClear && !clearOfReaches(x, y))
                            continue;
                        z = coverFloorZ;
                        me->UpdateAllowedPositionZ(x, y, z);
                        if (BotEncounter::OnCoverFloor(z, coverFloorZ))
                        {
                            placed = true;
                            break;
                        }
                    }
                    if (placed)
                        break;
                }
                if (placed)
                    break;
            }
            if (placed)
                break;
        }
        if (!placed)
        {
            BotEncounter::CoverSpot(coverX, coverY, caster->GetPositionX(), caster->GetPositionY(), yd, halfArc, index, count, x, y);
            z = me->GetPositionZ();
            me->UpdateAllowedPositionZ(x, y, z);
        }
    }

    float const frontYd = BotEncounter::CoverFront(yd);
    // The cast's end throws the member straight away from the caster: a spot whose flight meets a still creature's reach is left for
    // the nearest covered one whose flight does not, one in melee reach for a member that fights there.
    bool flightClear = true;
    bool slotClear = true;
    bool throwSpot = false;
    bool inThrowCover = false;
    if (!reaches.empty() && frontYd > 0.0f)
    {
        std::vector<BotEncounter::CoverReach> thrown;
        for (BotHazard::Hazard const& hazard : reaches)
        {
            BotEncounter::CoverReach reach;
            BotHazard::GetCentre(hazard, reach.X, reach.Y);
            reach.Radius = hazard.Radius + me->GetCombatReach() + hazard.SourceReach();
            thrown.push_back(reach);
        }
        float const casterX = caster->GetPositionX();
        float const casterY = caster->GetPositionY();
        auto const clearFrom = [&](float px, float py)
        {
            return BotEncounter::ThrowClearYd(casterX, casterY, px, py, COVER_THROW_YD, thrown) >= COVER_THROW_MARGIN_YD;
        };
        flightClear = clearFrom(me->GetPositionX(), me->GetPositionY());
        slotClear = clearFrom(x, y);
        if (!slotClear)
        {
            bool const melee = tank || ResolveCombatPosture(me) == CombatPosture::Melee;
            std::vector<BotEncounter::CoverThrowLimit> limits;
            if (melee)
                limits.push_back({ COVER_THROW_DEEP_YD, me->GetMeleeRange(caster) - COVER_THROW_MARGIN_YD });
            // The caster follows its tank: only the others leave its reach for such a spot.
            if (!tank)
                limits.push_back({ COVER_THROW_FAR_YD, COVER_SEARCH_YD });
            float px = 0.0f;
            float py = 0.0f;
            if (std::optional<BotEncounter::CoverThrowLimit> const limit = BotEncounter::CoverThrowWithin(limits, coverX, coverY, casterX, casterY,
                frontYd, rule->HalfArc, COVER_THROW_YD, COVER_THROW_MARGIN_YD, me->GetPositionX(), me->GetPositionY(), thrown, px, py, COVER_REACH_CLEAR_YD))
            {
                float pz = coverFloorZ;
                me->UpdateAllowedPositionZ(px, py, pz);
                if (BotEncounter::OnCoverFloor(pz, coverFloorZ))
                {
                    x = px;
                    y = py;
                    z = pz;
                    throwSpot = true;
                    inThrowCover = BotEncounter::InCover(coverX, coverY, casterX, casterY, me->GetPositionX(), me->GetPositionY(), COVER_MIN_YD,
                        limit->DeepYd, rule->HalfArc, frontYd) && me->GetExactDist2d(caster) <= limit->CasterYd;
                }
            }
        }
    }

    float const spotYd = me->GetExactDist2d(x, y);
    bool const inCover = BotEncounter::InCover(coverX, coverY, caster->GetPositionX(), caster->GetPositionY(), me->GetPositionX(),
        me->GetPositionY(), COVER_MIN_YD, yd + frontYd + COVER_HOLD_SLACK_YD, rule->HalfArc, frontYd);
    // A melee dealer holds only where it still reaches the caster, a member whose flight meets a reach only where no spot is better.
    bool const arrived = throwSpot ? (flightClear && inThrowCover) || spotYd <= COVER_THROW_ARRIVED_YD
        : spotYd <= BotEncounter::CoverArrivedYd(flightClear, slotClear, yd < 0.0f ? COVER_FRONT_ARRIVED_YD : COVER_ARRIVED_YD, COVER_THROW_ARRIVED_YD) || (!tank && inCover && (flightClear || !slotClear)
            && (ResolveCombatPosture(me) != CombatPosture::Melee || me->IsWithinMeleeRange(caster)));

    uint32 const now = getMSTime();
    if (_coverLoggedCover != cover->GetGUID() || getMSTimeDiff(_coverLoggedMs, now) > 15000)
    {
        _coverLoggedCover = cover->GetGUID();
        _coverLoggedMs = now;
        _coverArrivedLogged = false;
        TC_LOG_INFO("bots", "Bot cover: {} takes slot {}/{} {:.1f} yd behind {} from {} (spell {}): spot ({:.1f}, {:.1f}) {:.1f} yd away",
            me->GetName(), index + 1, count, yd, cover->GetName(), caster->GetName(), rule->CastSpell, x, y, spotYd);
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "cover").UInt("spell", rule->CastSpell)
            .Str("cover", cover->GetName()).Str("caster", caster->GetName()).UInt("slot", index + 1).UInt("slots", count)
            .Real("spot_x", x).Real("spot_y", y).Real("spot_yd", spotYd).Bool("tank", tank).Bool("flight_clear", flightClear)
            .Bool("throw_spot", throwSpot).Emit();
    }
    if (arrived)
    {
        if (!_coverArrivedLogged)
        {
            _coverArrivedLogged = true;
            TC_LOG_INFO("bots", "Bot cover: {} behind {} ({:.1f} yd from its spot ({:.1f}, {:.1f}), {:.1f} yd from the slot)", me->GetName(),
                cover->GetName(), me->GetExactDist2d(coverX, coverY), coverX, coverY, spotYd);
        }
        if (me->isMoving() && _encounterMoveGen
            && me->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE) == _encounterMoveGen)
            me->StopMoving();
        if (Unit* const victim = me->GetVictim(); victim && victim->IsAlive())
            FaceForAction(me, victim);
        return true;
    }
    EncounterMoveTo(x, y, z, "cover");
    return true;
}

bool BotAI::UpdateTankCoverStand(Creature* boss, BotEncounter::Policy const& policy)
{
    // What the fight leaves on the floor decides where the boss is held: the widest lane for the cover's leap and the throw, round
    // the boss or a few yards on. A drop still carried counts where its bearer takes it, so the way begins before it lands. A guide's
    // spot (`tank_at`) comes first: the tank leads the boss to its place while the order says so, and holds it from the bearing nearest
    // the guide's side whose lane is clear; the widest lane is for a place that has none.
    constexpr float LANE_YD = 20.0f;         // from the boss to where the throw ends
    constexpr float LEAD_YD = 8.0f;          // the tank leads the boss this far at most for one stand
    constexpr float ENOUGH_YD = 9.0f;        // room beside the lane past which more is worth nothing
    constexpr float NEED_YD = 2.0f;          // room a lane at the guide's place has
    constexpr float BETTER_YD = 2.0f;        // the stand held is left for one with this much more room
    constexpr float MOVED_YD = 2.0f;         // the boss this far from where a held stand was chosen: it is chosen again
    constexpr float FLOOR_MARGIN_YD = 5.0f;
    constexpr float ARRIVED_YD = 1.0f;
    constexpr uint32 LONG_CAST_MS = 60000;   // a channel: no lead before it ends
    std::vector<BotEncounter::CoverReach> reaches;
    std::vector<std::pair<float, float>> places;
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE))
        if (hazard.ReachEntry && hazard.Source && !hazard.Frontal && !hazard.Moving)
        {
            BotEncounter::CoverReach reach;
            BotHazard::GetCentre(hazard, reach.X, reach.Y);
            reach.Radius = hazard.Radius + me->GetCombatReach() + hazard.SourceReach();
            reaches.push_back(reach);
        }
    if (Group const* const group = me->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            BotAI const* const ai = member && member != me && member->IsAlive() && member->IsInMap(me) ? dynamic_cast<BotAI const*>(member->GetAI()) : nullptr;
            BotEncounter::CoverReach reach;
            BotHazard::CarriedArea area;
            if (!ai || !ai->GetCarriedSpot(reach.X, reach.Y) || !BotHazard::GetCarriedArea(member, area) || !area.Row->GatherEntry)
                continue;
            if (BotHazard::CreatureReachRow const* const row = BotHazard::GetCreatureReach(area.Row->GatherEntry))
            {
                reach.Radius = row->Reach + me->GetCombatReach();
                reaches.push_back(reach);
            }
        }
    std::optional<BotOrder::Order> spot;
    if (BotControllerRef const controller = BotControllerRef::OfObject(me))
        spot = BotTankOrders::OpenOf(*controller, me->GetGUID(), BotOrder::TankRole::At);
    bool const guided = spot && spot->Target == boss->GetGUID() && spot->Tank.HasPlace;
    if (reaches.empty() && !guided)
    {
        _hasCoverStand = false;
        return false;
    }
    for (BotEncounter::CoverReach const& reach : reaches)
        places.emplace_back(std::round(reach.X), std::round(reach.Y));
    std::sort(places.begin(), places.end());

    float const bossX = boss->GetPositionX();
    float const bossY = boss->GetPositionY();
    float const standYd = BotEncounter::CoverTankYd(me->GetMeleeRange(boss), BotEncounter::CoverLeapRoomYd);
    float const pullYd = me->GetMeleeRange(boss);
    // The cover lands behind the tank wherever that is as the covered cast starts: a stand it does not reach by then is none. Once the
    // cast has started there is no such hurry.
    float const dueSec = BotTankOrders::CoverDueSec(boss, policy);
    float const runYd = dueSec > 0.0f ? BotEncounter::CoverRunYd(dueSec, me->GetSpeed(MOVE_RUN)) : std::numeric_limits<float>::max();
    bool const held = _hasCoverStand && _coverStandBoss == boss->GetGUID();
    bool chosen = false;
    if (guided)
    {
        bool const walks = spot->Tank.Walks;
        // A held stand stays while the order and the boss do and its lane keeps its room.
        bool const same = held && _coverStandGuided && _coverStand.Straight == walks
            && std::hypot(_coverStand.BossX - (walks ? spot->Tank.PlaceX : bossX), _coverStand.BossY - (walks ? spot->Tank.PlaceY : bossY)) <= MOVED_YD
            && BotEncounter::CoverLaneRoom(_coverStand.BossX, _coverStand.BossY, _coverStand.Bearing, standYd, LANE_YD, reaches) >= NEED_YD;
        BotEncounter::CoverStand stand = _coverStand;
        chosen = same || BotEncounter::CoverStandAt(walks ? spot->Tank.PlaceX : bossX, walks ? spot->Tank.PlaceY : bossY, spot->Tank.Side, standYd,
            LANE_YD, policy.Arena.X, policy.Arena.Y, policy.Arena.Radius - FLOOR_MARGIN_YD, NEED_YD, reaches, stand);
        // While the order leads the boss it counts the time itself (`CoverWalks`).
        if (chosen && !same && !walks)
        {
            float holdX = 0.0f, holdY = 0.0f;
            BotEncounter::CoverStandSpot(stand, bossX, bossY, standYd, pullYd, BotEncounter::CoverLedYd, holdX, holdY);
            chosen = me->GetExactDist2d(holdX, holdY) <= runYd;
        }
        // With no way past the reaches to where the boss is led from, it is not led: the tank takes the widest lane it has.
        if (chosen && walks && std::hypot(spot->Tank.PlaceX - bossX, spot->Tank.PlaceY - bossY) > BotEncounter::CoverLedYd)
            chosen = BotEncounter::CoverPullSpotClear(spot->Tank.PlaceX, spot->Tank.PlaceY, bossX, bossY, pullYd, me->GetPositionX(), me->GetPositionY(), reaches).has_value();
        if (chosen && !same)
        {
            stand.Straight = walks;
            _hasCoverStand = true;
            _coverStandBoss = boss->GetGUID();
            _coverStand = stand;
            _coverStandReaches = places;
            BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank_cover_guide").UInt("encounter", policy.DungeonEncounterId)
                .UInt("order_id", spot->Id).Bool("walks", walks).Real("boss_hp_pct", boss->GetHealthPct()).Real("boss_x", bossX).Real("boss_y", bossY)
                .Real("to_x", stand.BossX).Real("to_y", stand.BossY).Real("spot_x", spot->Tank.X).Real("spot_y", spot->Tank.Y)
                .Real("spot_yd", me->GetExactDist2d(spot->Tank.X, spot->Tank.Y)).Real("side", spot->Tank.Side).Real("bearing", stand.Bearing)
                .Real("clear_yd", stand.ClearYd).UInt("reaches", uint32(reaches.size())).Emit();
        }
    }
    if (bool const wasGuided = std::exchange(_coverStandGuided, guided && chosen); !chosen && (!held || wasGuided || places != _coverStandReaches))
    {
        BotEncounter::CoverStand stand;
        if (!BotEncounter::ChooseCoverStand(bossX, bossY, me->GetPositionX(), me->GetPositionY(), standYd, pullYd, LANE_YD, LEAD_YD,
            policy.Arena.X, policy.Arena.Y, policy.Arena.Radius - FLOOR_MARGIN_YD, ENOUGH_YD, reaches, stand, runYd))
        {
            _hasCoverStand = false;
            return false;
        }
        _coverStandReaches = std::move(places);
        float const heldClear = held ? BotEncounter::LaneClearYd(_coverStand.BossX, _coverStand.BossY, _coverStand.Bearing, LANE_YD, reaches) : -1000.0f;
        if (!held || wasGuided || std::min(stand.ClearYd, ENOUGH_YD) > std::min(heldClear, ENOUGH_YD) + BETTER_YD)
        {
            _hasCoverStand = true;
            _coverStandBoss = boss->GetGUID();
            _coverStand = stand;
            BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank_cover_stand").UInt("encounter", policy.DungeonEncounterId)
                .Real("boss_x", bossX).Real("boss_y", bossY).Real("to_x", stand.BossX).Real("to_y", stand.BossY).Real("bearing", stand.Bearing)
                .Real("clear_yd", stand.ClearYd).Real("held_clear_yd", heldClear).UInt("reaches", uint32(reaches.size())).Emit();
        }
        else
            _coverStand.ClearYd = heldClear;
    }

    float x = 0.0f;
    float y = 0.0f;
    BotEncounter::CoverStandSpot(_coverStand, bossX, bossY, standYd, pullYd, BotEncounter::CoverLedYd, x, y);
    if (_coverStand.Straight && std::hypot(_coverStand.BossX - bossX, _coverStand.BossY - bossY) > BotEncounter::CoverLedYd)
    {
        if (std::optional<std::pair<float, float>> const clear = BotEncounter::CoverPullSpotClear(_coverStand.BossX, _coverStand.BossY, bossX, bossY, pullYd,
            me->GetPositionX(), me->GetPositionY(), reaches))
            std::tie(x, y) = *clear;
    }
    else if (!_coverStand.Straight)
    {
        // Led on by a stand of its own choice: the tank steps in while there is still time for it before the covered cast.
        BotEncounter::CoverStand place = _coverStand;
        place.BossX = bossX;
        place.BossY = bossY;
        float holdX = 0.0f, holdY = 0.0f;
        BotEncounter::CoverStandSpot(place, bossX, bossY, standYd, pullYd, BotEncounter::CoverLedYd, holdX, holdY);
        if (me->GetExactDist2d(holdX, holdY) >= runYd)
            std::tie(x, y) = std::pair(holdX, holdY);
    }
    // A boss that casts stays where it is: the tank takes its place round it, and goes ahead in time to be there as the cast ends. One
    // that is held to its place is not led.
    if (boss->HasUnitState(UNIT_STATE_CASTING | UNIT_STATE_ROOT))
    {
        Spell const* const cast = boss->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        uint32 const castLeftMs = cast && cast->getState() == SPELL_STATE_PREPARING ? uint32(std::max(cast->GetTimer(), 0)) : uint32(LONG_CAST_MS);
        if (boss->HasUnitState(UNIT_STATE_ROOT) || !BotEncounter::CoverLeadStarts(me->GetExactDist2d(x, y), me->GetSpeed(MOVE_RUN), castLeftMs))
        {
            BotEncounter::CoverStand place = _coverStand;
            place.BossX = bossX;
            place.BossY = bossY;
            BotEncounter::CoverStandSpot(place, bossX, bossY, standYd, pullYd, BotEncounter::CoverLedYd, x, y);
        }
    }
    if (me->GetExactDist2d(x, y) > ARRIVED_YD)
    {
        MotionMaster* const motion = me->GetMotionMaster();
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        EncounterMoveTo(x, y, EncounterSpotFloor(me, x, y), "tank_cover_stand");
        return true;
    }
    if (guided && !spot->Tank.Walks && spot->State == BotOrder::OrderState::Accepted
        && boss->GetExactDist2d(spot->Tank.PlaceX, spot->Tank.PlaceY) <= BotEncounter::CoverLedYd)
        if (BotControllerRef const controller = BotControllerRef::OfObject(me))
            BotTankOrders::Fire(*controller, spot->Id, me->GetMap());
    if (me->isMoving())
        me->StopMoving();
    FaceForAction(me, boss);
    return true;
}

bool BotAI::UpdateTankCoverHold(Unit* target)
{
    // An encounter with a cover rule and an arena: Zul'jarra-style cover creatures land behind the tank, so the fight walks the
    // way the tank faces away from. The tank holds the boss from the arena centre's side, which keeps the leap, the slams and
    // the members' slots on the floor. It stands well inside its own reach, so the members on a cover that lands past it still
    // reach the boss, and with no still creature's reach (an Echo of Nalorakk) on the lane behind it: the cast's end throws the
    // members on the cover straight back along it.
    constexpr float HOLD_TOLERANCE_YD = 1.0f;    // a clear lane is kept through a drift this small
    constexpr float TURN_TOLERANCE_YD = 0.25f;   // ... a blocked one is left at once: a yard at the tank is three at the lane's end
    constexpr float LANE_MARGIN_YD = 2.0f;       // room beside the lane a turn looks for first
    constexpr float SIDE_TOLERANCE = 0.7f;       // radians either side of the bearing from the boss to that side
    constexpr float LANE_TOLERANCE = float(M_PI); // ... when no lane inside that is clear
    constexpr float LANE_YD = 16.0f;             // the lane behind the tank: the cover's leap and the throw
    if (!target || !me->IsAlive() || !me->IsInCombat() || !sBotLfgMgr->IsPartyTank(me))
        return false;
    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || policy->Covers.empty() || policy->Arena.Radius <= 0.0f || !boss || boss != target || !boss->IsAlive()
        || boss->GetVictim() != me
        || me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_CASTING))
        return false;
    if (UpdateTankCoverStand(boss, *policy))
        return true;
    if (boss->isMoving())
        return false;
    float const centreYd = std::hypot(policy->Arena.X - boss->GetPositionX(), policy->Arena.Y - boss->GetPositionY());
    float const standYd = BotEncounter::CoverTankYd(me->GetMeleeRange(boss), BotEncounter::CoverLeapRoomYd);
    bool const near = me->GetExactDist2d(boss) <= standYd + HOLD_TOLERANCE_YD;
    float const tankBearing = std::atan2(me->GetPositionY() - boss->GetPositionY(), me->GetPositionX() - boss->GetPositionX());
    std::vector<BotEncounter::CoverReach> reaches;
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE))
        if (hazard.ReachEntry && hazard.Source && !hazard.Frontal && !hazard.Moving)
        {
            BotEncounter::CoverReach reach;
            BotHazard::GetCentre(hazard, reach.X, reach.Y);
            reach.Radius = hazard.Radius + me->GetCombatReach() + hazard.SourceReach() + COVER_REACH_CLEAR_YD;
            reaches.push_back(reach);
        }
    std::vector<std::pair<float, float>> const walk = BotEncounter::CoverWalk(policy->TankAts, boss->GetEntry());
    float const toSide = BotEncounter::CoverSide(boss->GetPositionX(), boss->GetPositionY(), policy->Arena.X, policy->Arena.Y,
        me->GetPositionX(), me->GetPositionY(), walk);
    auto const laneClear = [&](float bearing, float marginYd = 0.0f)
    {
        std::vector<BotEncounter::CoverReach> wide = reaches;
        for (BotEncounter::CoverReach& reach : wide)
            reach.Radius += marginYd;
        return BotEncounter::LaneClear(boss->GetPositionX(), boss->GetPositionY(), bearing, standYd, standYd + LANE_YD, wide);
    };
    float const off = std::fabs(std::remainder(tankBearing - toSide, 2.0f * float(M_PI)));
    float const side = walk.size() < 2 && centreYd < BotEncounter::CoverCentreNearYd ? float(M_PI) : SIDE_TOLERANCE;
    float const bearing = BotEncounter::CoverHoldBearing(tankBearing, toSide, side, LANE_TOLERANCE, LANE_MARGIN_YD, laneClear);
    float const toleranceYd = laneClear(tankBearing) ? HOLD_TOLERANCE_YD : TURN_TOLERANCE_YD;
    if (near && std::fabs(std::remainder(bearing - tankBearing, 2.0f * float(M_PI))) * standYd <= toleranceYd)
        return false;
    float const x = boss->GetPositionX() + std::cos(bearing) * standYd;
    float const y = boss->GetPositionY() + std::sin(bearing) * standYd;
    float const z = EncounterSpotFloor(me, x, y);
    uint32 const now = getMSTime();
    if (!_encounterStillHomeLogMs || getMSTimeDiff(_encounterStillHomeLogMs, now) >= 5000)
    {
        _encounterStillHomeLogMs = now ? now : 1;
        BotEvent("Combat", "encounter", "stand").Bot(me).Str("kind", "tank_cover_hold").UInt("encounter", policy->DungeonEncounterId)
            .Real("spot_x", x).Real("spot_y", y).Real("spot_yd", me->GetExactDist2d(x, y)).Real("centre_yd", centreYd)
            .Real("off_rad", off).Real("turn_rad", std::remainder(bearing - tankBearing, 2.0f * float(M_PI))).UInt("reaches", uint32(reaches.size()))
            .Bool("lane_clear", laneClear(bearing)).Emit();
    }
    MotionMaster* const motion = me->GetMotionMaster();
    if (me->GetExactDist2d(x, y) > toleranceYd)
    {
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            motion->Remove(CHASE_MOTION_TYPE);
        EncounterMoveTo(x, y, z, "tank_cover_hold");
        return true;
    }
    if (me->isMoving())
        me->StopMoving();
    FaceForAction(me, boss);
    return true;
}
