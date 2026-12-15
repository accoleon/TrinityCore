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
#include "BotHazardMgr.h"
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
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include <algorithm>
#include <list>
#include <tuple>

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

    bool PlansCarriedRow(BotHazard::SpellAreaRow const& row, BotEncounter::Policy const* policy)
    {
        return policy && !row.GatherEntry && policy->Carried.Aura != row.TriggerSpellId;
    }

    bool SharedArea(uint32 areaSpellId)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(areaSpellId, DIFFICULTY_NONE);
        return info && info->HasAttribute(SPELL_ATTR0_CU_SHARE_DAMAGE);
    }

    void NoteAreaHit(WorldObject* caster, uint32 spellId, Unit* target)
    {
        if (!caster || !target || !caster->GetMap() || !caster->GetMap()->IsDungeon())
            return;
        BotControllerRef const controller = BotControllerRef::OfObject(caster);
        if (!controller)
            return;
        // How far from its expiry an aura's area is taken for the order's landing.
        constexpr int64 LANDING_WINDOW_MS = 1500;
        uint32 const now = getMSTime();
        BotPositionPlan::Lane lane = controller->PositionLane();
        std::vector<std::tuple<uint64, bool, float, float>> hits;
        for (BotOrder::Order const& order : controller->OrderBoard().All())
        {
            if ((order.Kind != BotOrder::OrderKind::Spread && order.Kind != BotOrder::OrderKind::Stack) || order.Position.AreaSpell != spellId
                || !BotOrder::IsOpen(order.State) || std::abs(BotOrder::Diff(now, order.Position.DeadlineMs)) > LANDING_WINDOW_MS)
                continue;
            Player* const bot = ObjectAccessor::GetPlayer(*caster, order.Bot);
            if (!bot)
                continue;
            if (bot == target)
                hits.emplace_back(order.Id, true, bot->GetPositionX(), bot->GetPositionY());
            // A spread's area that reached another member: within the area and both reaches of the bearer.
            else if (order.Kind == BotOrder::OrderKind::Spread
                && bot->GetExactDist2d(target) <= order.Position.AreaYd + bot->GetCombatReach() + target->GetCombatReach())
                hits.emplace_back(order.Id, false, 0.0f, 0.0f);
        }
        for (auto const& [id, onBot, x, y] : hits)
            lane.NoteLanding(id, onBot, x, y);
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

            // The auras on the members whose expiry lands an area the controller places.
            std::size_t const spreadsBefore = snapshot.Spreads.size();
            for (Player* const player : members)
            {
                BotHazard::CarriedArea carried;
                if (!player->IsAlive() || !BotHazard::GetCarriedArea(player, carried) || !PlansCarriedRow(*carried.Row, policy))
                    continue;
                Aura const* const aura = player->GetAura(carried.Row->TriggerSpellId);
                BotPositionPlan::SpreadNeed need;
                need.Party = groupGuid;
                need.Bearer = player->GetGUID();
                need.CastId = carried.AuraCastId;
                if (aura)
                {
                    need.AuraCaster = aura->GetCasterGUID();
                    if (Unit const* const caster = aura->GetCaster(); caster && caster->IsCreature())
                        need.AuraCasterEntry = caster->GetEntry();
                }
                need.Spell = carried.Row->TriggerSpellId;
                need.AreaSpell = carried.Row->AreaSpellId;
                need.AreaYd = carried.Radius;
                need.RemainingMs = carried.RemainingMs;
                need.Stack = SharedArea(carried.Row->AreaSpellId);
                Creature const* const centre = hasStand ? noGo.Boss : boss;
                if (centre)
                {
                    need.HasCentre = true;
                    need.CentreX = centre->GetPositionX();
                    need.CentreY = centre->GetPositionY();
                }
                if (hasNoGo)
                {
                    need.HasNoGo = true;
                    need.NoGoX = noGo.X;
                    need.NoGoY = noGo.Y;
                    need.NoGoRadius = noGo.Radius;
                }
                if (policy->Arena.Radius > 0.0f)
                {
                    need.HasArena = true;
                    need.ArenaX = policy->Arena.X;
                    need.ArenaY = policy->Arena.Y;
                    need.ArenaRadius = policy->Arena.Radius;
                }
                snapshot.Spreads.push_back(need);
            }
            if (!hasStand && policy->WalkOuts.empty() && snapshot.Spreads.size() == spreadsBefore)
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
                if (member.Role != BotOrder::PositionRole::Healer)
                {
                    bool const melee = member.Role != BotOrder::PositionRole::Ranged;
                    if (Unit const* const victim = player->GetVictim(); victim && victim->IsAlive())
                    {
                        member.HasVictim = true;
                        member.VictimX = victim->GetPositionX();
                        member.VictimY = victim->GetPositionY();
                        member.VictimReachYd = melee ? player->GetMeleeRange(victim)
                            : BotAI::PostureReach(player, BotAI::CombatPosture::Ranged) + player->GetCombatReach() + victim->GetCombatReach();
                    }
                    if (!melee && standBoss)
                        member.CentreReachYd = BotAI::PostureReach(player, BotAI::CombatPosture::Ranged) + player->GetCombatReach()
                            + standBoss->GetCombatReach();
                }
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
        std::vector<BotPositionPlan::Order> areas = BotPositionPlan::PlanSpreads(snapshot, lane, config, usable);
        orders.insert(orders.end(), std::make_move_iterator(areas.begin()), std::make_move_iterator(areas.end()));
        std::vector<BotPositionPlan::Order> stands = BotPositionPlan::PlanStands(snapshot, lane, config);
        // A bot given a walk-out, a spread or a stack now holds no stand until it closes.
        std::erase_if(stands, [&orders](BotPositionPlan::Order const& stand)
        {
            return std::any_of(orders.begin(), orders.end(), [&stand](BotPositionPlan::Order const& walkOut) { return walkOut.Bot == stand.Bot; });
        });
        orders.insert(orders.end(), std::make_move_iterator(stands.begin()), std::make_move_iterator(stands.end()));
        lane.Commit(snapshot, std::move(orders));
        BotOrder::EmitChanges(controller.OrderBoard(), map);
    }
}
