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

namespace
{
    constexpr float COVER_SEARCH_YD = 100.0f;      // the caster and the covering creature are looked for this far
    constexpr float COVER_HOLD_SLACK_YD = 3.0f;    // a member inside the arc within the stand and this holds where it stands
    constexpr float COVER_MIN_YD = 1.0f;           // nearer than this to the cover the bearing from it means nothing
    constexpr float COVER_ARRIVED_YD = 1.5f;       // a member this near its spot has arrived

    /// The cover window of one rule now: the caster's cast at a covering creature, else a covering creature holding the
    /// cast's aura and the nearest living caster.
    bool FindCover(Player* bot, BotEncounter::CoverRule const& rule, Creature*& cover, Creature*& caster)
    {
        cover = nullptr;
        caster = nullptr;
        std::list<Creature*> casters;
        bot->GetCreatureListWithEntryInGrid(casters, rule.CasterEntry, COVER_SEARCH_YD);
        Creature* nearestCaster = nullptr;
        for (Creature* const candidate : casters)
        {
            if (!candidate->IsAlive() || !candidate->IsInCombat())
                continue;
            if (!nearestCaster || bot->GetExactDist2d(candidate) < bot->GetExactDist2d(nearestCaster))
                nearestCaster = candidate;
            Spell const* const spell = candidate->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            if (!spell || spell->GetSpellInfo()->Id != rule.CastSpell)
                continue;
            Unit* const target = spell->m_targets.GetUnitTarget();
            if (Creature* const targetCreature = target ? target->ToCreature() : nullptr; targetCreature && targetCreature->GetEntry() == rule.CoverEntry
                && targetCreature->IsAlive())
            {
                cover = targetCreature;
                caster = candidate;
                return true;
            }
        }
        if (!nearestCaster)
            return false;
        std::list<Creature*> covers;
        bot->GetCreatureListWithEntryInGrid(covers, rule.CoverEntry, COVER_SEARCH_YD);
        for (Creature* const candidate : covers)
            if (candidate->IsAlive() && candidate->HasAura(rule.CastSpell))
            {
                cover = candidate;
                caster = nearestCaster;
                return true;
            }
        return false;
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
        if (FindCover(me, candidate, cover, caster))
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
    float x = 0.0f;
    float y = 0.0f;
    BotEncounter::CoverSpot(cover->GetPositionX(), cover->GetPositionY(), caster->GetPositionX(), caster->GetPositionY(), yd,
        tank ? 0.0f : rule->HalfArc, index, count, x, y);

    float const spotYd = me->GetExactDist2d(x, y);
    bool const inCover = BotEncounter::InCover(cover->GetPositionX(), cover->GetPositionY(), caster->GetPositionX(), caster->GetPositionY(),
        me->GetPositionX(), me->GetPositionY(), COVER_MIN_YD, yd + COVER_HOLD_SLACK_YD, rule->HalfArc);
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
            TC_LOG_INFO("bots", "Bot cover: {} behind {} ({:.1f} yd from it, {:.1f} yd from the spot)", me->GetName(), cover->GetName(),
                me->GetExactDist2d(cover), spotYd);
        }
        if (me->isMoving() && _encounterMoveGen
            && me->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE) == _encounterMoveGen)
            me->StopMoving();
        if (Unit* const victim = me->GetVictim(); victim && victim->IsAlive())
            FaceForAction(me, victim);
        return true;
    }
    float z = me->GetPositionZ();
    me->UpdateAllowedPositionZ(x, y, z);
    EncounterMoveTo(x, y, z, "cover");
    return true;
}
