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

#include "BotSoakOrders.h"
#include "AreaTrigger.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotPullPlanOrders.h"
#include "BotRotationMgr.h"
#include "BotSoakPlanner.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "Timer.h"
#include <cmath>
#include <list>

namespace
{
    /// How far from a member of the party a soak caster is looked for.
    constexpr float BOT_SOAK_SEARCH_YD = 150.0f;
}

namespace BotSoakOrders
{
    void Plan(BotInstanceController& controller, Map* map)
    {
        BotSoakPlan::Lane lane = controller.SoakLane();
        BotSoakPlan::Config const config;
        BotSoakPlan::Snapshot snapshot;
        snapshot.NowMs = getMSTime();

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

            // The engaged encounter, read from the first living member in combat near one of its bosses.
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
            if (!policy || policy->Soaks.empty())
                continue;
            snapshot.Parties.push_back(groupGuid);

            for (Player* const player : members)
            {
                BotSoakPlan::Member member;
                member.Guid = player->GetGUID();
                member.Name = player->GetName();
                member.Party = groupGuid;
                member.Bot = sBotMgr->IsBotLoggedIn(player->GetGUID());
                member.Alive = player->IsAlive();
                member.CanMove = !player->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING);
                member.Tank = sBotLfgMgr->IsPartyTank(player);
                if (ChrSpecializationEntry const* const spec = sChrSpecializationStore.LookupEntry(uint32(player->GetPrimarySpecialization())))
                    member.Tank = member.Tank || spec->Role == uint8(ChrSpecializationRole::Tank);
                member.Healer = sBotRotationMgr->IsPartyHealer(player);
                member.X = player->GetPositionX();
                member.Y = player->GetPositionY();
                member.RunSpeed = player->GetSpeed(MOVE_RUN);
                for (BotEncounter::SoakRule const& rule : policy->Soaks)
                    if (rule.PreferLowAura && member.StacksOf(rule.PreferLowAura) == 0)
                    {
                        uint32 stacks = 0;
                        auto const [first, last] = player->GetAppliedAuras().equal_range(rule.PreferLowAura);
                        for (auto it = first; it != last; ++it)
                            stacks += it->second->GetBase()->GetStackAmount();
                        member.AuraStacks.emplace_back(rule.PreferLowAura, stacks);
                    }
                snapshot.Members.push_back(std::move(member));
            }

            for (BotEncounter::SoakRule const& rule : policy->Soaks)
            {
                std::list<Creature*> found;
                anchor->GetCreatureListWithEntryInGrid(found, rule.CasterEntry, BOT_SOAK_SEARCH_YD);
                for (Creature* const caster : found)
                {
                    if (!caster->IsAlive())
                        continue;
                    if (rule.AtAreaTrigger)
                    {
                        // Each areatrigger the caster's spell created is a circle round itself, answered until it is gone.
                        for (AreaTrigger* const areaTrigger : caster->GetAreaTriggers(rule.CastSpell))
                        {
                            if (!areaTrigger->IsInWorld() || areaTrigger->IsRemoved())
                                continue;
                            BotSoakPlan::Cast cast;
                            cast.Party = groupGuid;
                            cast.Caster = areaTrigger->GetGUID();
                            cast.CasterEntry = caster->GetEntry();
                            cast.CastId = areaTrigger->GetGUID();
                            cast.Spell = rule.CastSpell;
                            cast.Radius = rule.Radius;
                            cast.RuleSoakers = rule.Soakers;
                            cast.AtCaster = true;
                            cast.PreferLowAura = rule.PreferLowAura;
                            cast.RemainingMs = areaTrigger->GetDuration();
                            cast.X = areaTrigger->GetPositionX();
                            cast.Y = areaTrigger->GetPositionY();
                            for (BotHazard::PendingImpactInfo const& impact : BotHazard::PendingImpactsOf(map->GetId(), map->GetInstanceId(), 0))
                                if (std::hypot(impact.X - cast.X, impact.Y - cast.Y) <= impact.Radius + rule.Radius)
                                    cast.UnderImpact = true;
                            snapshot.Casts.push_back(cast);
                        }
                        continue;
                    }
                    Spell const* const spell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL);
                    if (!spell || spell->GetSpellInfo()->Id != rule.CastSpell)
                        continue;
                    BotSoakPlan::Cast cast;
                    cast.Party = groupGuid;
                    cast.Caster = caster->GetGUID();
                    cast.CasterEntry = caster->GetEntry();
                    cast.CastId = spell->m_castId;
                    cast.Spell = rule.CastSpell;
                    cast.Radius = rule.Radius;
                    cast.RuleSoakers = rule.Soakers;
                    cast.AtCaster = rule.AtCaster;
                    cast.PreferLowAura = rule.PreferLowAura;
                    cast.RemainingMs = spell->GetRemainingCastTime();
                    cast.Planned = BotPullPlanOrders::PlannedSoakers(controller, groupGuid, rule.CastSpell, caster->GetEntry(), snapshot.NowMs);
                    if (rule.AtCaster)
                    {
                        cast.X = caster->GetPositionX();
                        cast.Y = caster->GetPositionY();
                    }
                    else
                    {
                        Unit* const markedUnit = spell->m_targets.GetUnitTarget();
                        Player* const marked = markedUnit ? markedUnit->ToPlayer() : nullptr;
                        if (!marked || !marked->IsAlive() || marked->GetGroup() != group || marked->GetMap() != map)
                            continue;
                        cast.Marked = marked->GetGUID();
                        cast.X = marked->GetPositionX();
                        cast.Y = marked->GetPositionY();
                    }
                    snapshot.Casts.push_back(cast);
                }
            }
        }

        lane.Sweep(snapshot, config);
        std::vector<BotSoakPlan::Order> orders = BotSoakPlan::PlanSoaks(snapshot, lane, config);
        lane.Commit(snapshot, std::move(orders));
        BotOrder::EmitChanges(controller.OrderBoard(), map);
    }

    bool IsSoakCast(uint32 spellId)
    {
        for (BotEncounter::Policy const& policy : BotEncounter::Policies())
            for (BotEncounter::SoakRule const& rule : policy.Soaks)
                if (rule.CastSpell == spellId && !rule.AtAreaTrigger)
                    return true;
        return false;
    }

    void NoteCastLanded(WorldObject* caster, ObjectGuid castId, uint32 spellId, std::vector<ObjectGuid> const& hit)
    {
        if (!caster || !caster->GetMap() || !caster->GetMap()->IsDungeon())
            return;
        BotControllerRef const controller = BotControllerRef::OfObject(caster);
        if (!controller)
            return;
        BotSoakPlan::Lane lane = controller->SoakLane();
        if (!lane.Tracks(caster->GetGUID(), castId))
            return;
        BotSoakPlan::LandResult const result = lane.Land(caster->GetGUID(), castId, hit, getMSTime());
        BotOrder::EmitChanges(controller->OrderBoard(), caster->GetMap());
        if (!result.Tracked)
            return;
        Unit const* const unit = caster->ToUnit();
        BotEvent("Group", "controller", "soak").Guid(caster->GetGUID()).By("framework")
            .UInt("caster_entry", unit && unit->IsCreature() ? unit->GetEntry() : 0).UInt("cast_id", castId.GetCounter())
            .UInt("spell", spellId).UInt("planned", result.Planned).UInt("ordered", result.Ordered)
            .UInt("landed", result.Landed).UInt("missed", result.Missed).UInt("unordered", result.Unordered)
            .UInt("hits", uint32(hit.size())).Emit();
    }
}
