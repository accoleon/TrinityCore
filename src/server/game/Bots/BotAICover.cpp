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
#include "BotEncounterCover.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace
{
    constexpr float COVER_SEARCH_YD = 100.0f;      // the caster and the covering creature are looked for this far
    constexpr float COVER_HOLD_SLACK_YD = 3.0f;    // a member inside the arc within the stand and this holds where it stands
    constexpr float COVER_MIN_YD = 1.0f;           // nearer than this to the cover the bearing from it means nothing
    constexpr float COVER_ARRIVED_YD = 1.5f;       // a member this near its spot has arrived
    constexpr uint32 COVER_LEAD_MS = 3000;         // the window opens this long before the caster's announced cast starts
    constexpr uint32 COVER_SLACK_MS = 1500;        // and stays open this long after the announced cast's end
    constexpr float COVER_FLOOR_STEP_YD = 3.0f;    // a slot whose floor lies further than this from the cover's is off its floor

    /// Whether the caster's announced timeline (`ScriptedCastTimeline`) lists the rule's spell due within the lead time; the
    /// ms until it starts.
    bool AnnouncedCast(Creature const* caster, uint32 spellId, uint32& dueMs)
    {
        ScriptedCastTimeline const* const timeline = dynamic_cast<ScriptedCastTimeline const*>(caster->GetAI());
        if (!timeline)
            return false;
        std::vector<ScriptedCastTimeline::UpcomingCast> upcoming;
        timeline->GetUpcomingCasts(upcoming);
        bool found = false;
        for (ScriptedCastTimeline::UpcomingCast const& next : upcoming)
            if (next.SpellId == spellId && (!found || uint32(next.Due.count()) < dueMs))
            {
                dueMs = uint32(std::max<int64>(0, next.Due.count()));
                found = true;
            }
        return found;
    }

    /// The cover window of one rule now: the caster's cast of the rule's spell (the covering creature its target, else
    /// the one nearest the caster), the same cast announced due within the lead time or begun since (`windowEndMs`, kept
    /// from the announcement to the cast's end), else a covering creature holding the cast's aura and the nearest living
    /// caster.
    bool FindCover(Player* bot, BotEncounter::CoverRule const& rule, Creature*& cover, Creature*& caster, uint32& windowEndMs)
    {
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
        for (Creature* const candidate : casters)
        {
            if (!candidate->IsAlive() || !candidate->IsInCombat())
                continue;
            if (!nearestCaster || bot->GetExactDist2d(candidate) < bot->GetExactDist2d(nearestCaster))
                nearestCaster = candidate;
            uint32 dueMs = 0;
            uint32 const nowMs = getMSTime();
            if (!BotEncounter::CoverWindowHolds(nowMs, windowEndMs) && AnnouncedCast(candidate, rule.CastSpell, dueMs)
                && BotEncounter::CoverWindowOpens(dueMs, COVER_LEAD_MS))
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(rule.CastSpell, candidate->GetMap()->GetDifficultyID());
                windowEndMs = BotEncounter::CoverWindowEnd(nowMs, dueMs, info ? info->CalcCastTime() : 0, COVER_SLACK_MS);
            }
            bool const announced = BotEncounter::CoverWindowHolds(nowMs, windowEndMs);
            Spell const* const spell = candidate->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            if (!announced && (!spell || spell->GetSpellInfo()->Id != rule.CastSpell))
                continue;
            caster = candidate;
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
    for (BotEncounter::CoverRule const& candidate : policy->Covers)
        if (FindCover(me, candidate, cover, caster, _coverWindowEndMs))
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
    float coverX = 0.0f;
    float coverY = 0.0f;
    CoverPosition(cover, coverX, coverY);
    float x = 0.0f;
    float y = 0.0f;
    float z = cover->GetPositionZ();
    // A slot off the cover's floor (past a ledge, over a drop) is walked to and never reached: the slot moves in toward
    // the cover, then onto the line behind it, until its floor is the cover's.
    {
        float const halfArc = tank ? 0.0f : rule->HalfArc;
        bool placed = false;
        for (float const arcShare : { 1.0f, 0.5f, 0.0f })
        {
            for (float const share : { 1.0f, 0.75f, 0.5f, 0.3f })
            {
                float const slotYd = std::max(yd * share, COVER_MIN_YD + 1.0f);
                BotEncounter::CoverSpot(coverX, coverY, caster->GetPositionX(), caster->GetPositionY(), slotYd, halfArc * arcShare, index,
                    count, x, y);
                z = cover->GetPositionZ();
                me->UpdateAllowedPositionZ(x, y, z);
                if (std::fabs(z - cover->GetPositionZ()) <= COVER_FLOOR_STEP_YD)
                {
                    placed = true;
                    break;
                }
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

    float const spotYd = me->GetExactDist2d(x, y);
    bool const inCover = BotEncounter::InCover(coverX, coverY, caster->GetPositionX(), caster->GetPositionY(), me->GetPositionX(),
        me->GetPositionY(), COVER_MIN_YD, yd + COVER_HOLD_SLACK_YD, rule->HalfArc);
    bool const arrived = spotYd <= COVER_ARRIVED_YD || (!tank && inCover);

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
            .Real("spot_x", x).Real("spot_y", y).Real("spot_yd", spotYd).Bool("tank", tank).Emit();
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
