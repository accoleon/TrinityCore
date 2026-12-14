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

#include "BotPositionOrders.h"
#include "BotAI.h"
#include "BotEncounter.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotPositionPlanner.h"
#include "Creature.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "Timer.h"
#include <algorithm>
#include <list>

namespace
{
    /// How far from a member of the party a walk-out caster is looked for.
    constexpr float BOT_POSITION_SEARCH_YD = 150.0f;
}

namespace BotPositionOrders
{
    bool PlansWalkOut(float ruleYd, bool holdsCaster)
    {
        return ruleYd >= BotPositionPlan::Config().FullWalkOutYd || !holdsCaster;
    }

    void Plan(BotInstanceController& controller, Map* map)
    {
        BotPositionPlan::Lane lane = controller.PositionLane();
        BotPositionPlan::Config const config;
        BotPositionPlan::Snapshot snapshot;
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
            Creature* boss = nullptr;
            for (Player* const member : members)
                if (member->IsAlive() && member->IsInCombat())
                    if (BotEncounter::Policy const* const found = BotEncounter::ActivePolicy(member, &boss))
                    {
                        policy = found;
                        anchor = member;
                        break;
                    }
            if (!policy)
                continue;
            BotEncounter::NoGo noGo;
            bool const hasNoGo = BotEncounter::ActiveNoGo(anchor, noGo);
            bool const hasStand = hasNoGo && policy->Stand.BossYd > 0.0f && noGo.Boss && noGo.Boss->IsAlive();
            if (!hasStand && policy->WalkOuts.empty())
                continue;
            snapshot.Parties.push_back(groupGuid);

            Creature* const standBoss = hasStand ? noGo.Boss : boss;
            for (Player* const player : members)
            {
                BotPositionPlan::Member member;
                member.Guid = player->GetGUID();
                member.Name = player->GetName();
                member.Party = groupGuid;
                member.Bot = sBotMgr->IsBotLoggedIn(player->GetGUID());
                member.Alive = player->IsAlive();
                member.CanMove = !player->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING);
                if (sBotLfgMgr->IsPartyTank(player))
                    member.Role = BotOrder::PositionRole::Tank;
                else
                    switch (BotAI::ResolveCombatPosture(player))
                    {
                        case BotAI::CombatPosture::Melee:  member.Role = BotOrder::PositionRole::Melee; break;
                        case BotAI::CombatPosture::Healer: member.Role = BotOrder::PositionRole::Healer; break;
                        default:                           member.Role = BotOrder::PositionRole::Ranged; break;
                    }
                member.X = player->GetPositionX();
                member.Y = player->GetPositionY();
                member.RunSpeed = player->GetSpeed(MOVE_RUN);
                member.CombatReach = player->GetCombatReach();
                if (standBoss)
                    member.MeleeReachYd = player->GetMeleeRange(standBoss);
                snapshot.Members.push_back(std::move(member));
            }

            if (hasStand)
            {
                BotPositionPlan::StandNeed need;
                need.Party = groupGuid;
                need.Boss = noGo.Boss->GetGUID();
                need.BossEntry = noGo.Boss->GetEntry();
                if (Unit* const victim = BotAI::ThreatVictimOf(noGo.Boss))
                    need.BossVictim = victim->GetGUID();
                need.BossX = noGo.Boss->GetPositionX();
                need.BossY = noGo.Boss->GetPositionY();
                need.BossOrientation = noGo.Boss->GetOrientation();
                need.NoGoX = noGo.X;
                need.NoGoY = noGo.Y;
                need.NoGoRadius = noGo.Radius;
                need.BossYd = policy->Stand.BossYd;
                need.Bearing = policy->Stand.Bearing;
                need.RangedYd = policy->Stand.RangedYd;
                need.HealerYd = policy->Stand.HealerYd;
                need.RangedArc = policy->Stand.RangedArc;
                need.HealerArc = policy->Stand.HealerArc;
                snapshot.Stands.push_back(need);
            }

            for (BotEncounter::WalkOutRule const& rule : policy->WalkOuts)
            {
                std::list<Creature*> found;
                anchor->GetCreatureListWithEntryInGrid(found, rule.CasterEntry, BOT_POSITION_SEARCH_YD);
                for (Creature* const caster : found)
                {
                    if (!caster->IsAlive())
                        continue;
                    Spell const* const spell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL);
                    if (!spell || spell->GetSpellInfo()->Id != rule.CastSpell)
                        continue;
                    Unit* const targetUnit = spell->m_targets.GetUnitTarget();
                    Player* const target = targetUnit ? targetUnit->ToPlayer() : nullptr;
                    if (!target || target->GetGroup() != group || target->GetMap() != map)
                        continue;
                    if (!PlansWalkOut(rule.Yards, BotAI::ThreatVictimOf(caster) == target))
                        continue;
                    BotPositionPlan::WalkOutNeed need;
                    need.Party = groupGuid;
                    need.Caster = caster->GetGUID();
                    need.CasterEntry = caster->GetEntry();
                    need.CastId = spell->m_castId;
                    need.Spell = rule.CastSpell;
                    need.Target = target->GetGUID();
                    need.RuleYd = rule.Yards;
                    need.RemainingMs = spell->GetRemainingCastTime();
                    if (policy->Arena.Radius > 0.0f)
                    {
                        need.HasArena = true;
                        need.ArenaX = policy->Arena.X;
                        need.ArenaY = policy->Arena.Y;
                        need.ArenaRadius = policy->Arena.Radius;
                    }
                    if (hasNoGo)
                    {
                        need.HasNoGo = true;
                        need.NoGoX = noGo.X;
                        need.NoGoY = noGo.Y;
                        need.NoGoRadius = noGo.Radius;
                        need.HasStand = policy->Stand.BossYd > 0.0f;
                        need.StandBearing = policy->Stand.Bearing;
                    }
                    snapshot.WalkOuts.push_back(need);
                }
            }
        }

        lane.Sweep(snapshot, config);
        BotPositionPlan::UsableFn const usable = [map](ObjectGuid guid, float x, float y)
        {
            Player* const bot = ObjectAccessor::GetPlayer(map, guid);
            return bot && BotAI::WalkOutSpotUsable(bot, x, y);
        };
        std::vector<BotPositionPlan::Order> orders = BotPositionPlan::PlanWalkOuts(snapshot, lane, config, usable);
        std::vector<BotPositionPlan::Order> stands = BotPositionPlan::PlanStands(snapshot, lane, config);
        // A bot given a walk-out now holds no stand until it closes.
        std::erase_if(stands, [&orders](BotPositionPlan::Order const& stand)
        {
            return std::any_of(orders.begin(), orders.end(), [&stand](BotPositionPlan::Order const& walkOut) { return walkOut.Bot == stand.Bot; });
        });
        orders.insert(orders.end(), std::make_move_iterator(stands.begin()), std::make_move_iterator(stands.end()));
        lane.Commit(snapshot, std::move(orders));
        BotOrder::EmitChanges(controller.OrderBoard(), map);
    }
}
