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

#include "BotPaceOrders.h"
#include "BotAI.h"
#include "BotAIInternal.h"
#include "BotCrossOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotPaceRules.h"
#include "BotPullerOrders.h"
#include "BotShelterOrders.h"
#include "BotWayRules.h"
#include "Creature.h"
#include "BotGateOrders.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "Log.h"
#include "Map.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>
#include <map>
#include <utility>
#include <vector>

namespace
{
    using Run = BotInstanceController::Run;

    struct Row
    {
        uint32 Spell = 0;
        BotPaceRules::Ability Ability;
    };
    /// spec id (0: every spec) -> its rows in table order. Written at boot only.
    std::map<uint32, std::vector<Row>> Rows;

    /// The yards a second of a run, and the seconds a route pull before the next boss takes.
    constexpr float PACE_YD_S = 7.0f;
    constexpr uint32 PULL_MS = 45000;
    /// The reach of a group speed spell, and how far ahead a dash or leap is tested for waiting creatures.
    constexpr float GROUP_SPEED_YD = 15.0f;
    constexpr float JUMP_TEST_YD = 40.0f;

    BotPaceRules::Clock ClockOf(Player* bot, SpellInfo const* info)
    {
        BotPaceRules::Clock clock;
        clock.CooldownMs = std::max(info->RecoveryTime, info->CategoryRecoveryTime);
        if (info->ChargeCategoryId && bot->GetSpellHistory()->GetMaxCharges(info->ChargeCategoryId) > 0)
        {
            clock.Charges = bot->GetSpellHistory()->GetCharges(info->ChargeCategoryId);
            clock.MaxCharges = bot->GetSpellHistory()->GetMaxCharges(info->ChargeCategoryId);
            clock.RechargeMs = uint32(std::max(0, bot->GetSpellHistory()->GetChargeRecoveryTime(info->ChargeCategoryId)));
        }
        return clock;
    }

    /// Whether a jump toward the point comes within the aggro radius of a creature that waits.
    bool JumpWakes(Player* bot, float x, float y)
    {
        float const yd = bot->GetExactDist2d(x, y);
        float const part = yd > JUMP_TEST_YD ? JUMP_TEST_YD / yd : 1.0f;
        float const toX = bot->GetPositionX() + (x - bot->GetPositionX()) * part;
        float const toY = bot->GetPositionY() + (y - bot->GetPositionY()) * part;
        std::vector<BotDungeonRoute::Threat> threats;
        for (auto const& [spawnId, creature] : bot->GetMap()->GetCreatureBySpawnIdStore())
            if (creature && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat() && creature->HasReactState(REACT_AGGRESSIVE)
                && bot->GetExactDist2d(creature) < JUMP_TEST_YD * 2.0f && IsFightableHostile(bot, creature))
                threats.push_back({ creature->GetPositionX(), creature->GetPositionY(), AggroRadius(creature, bot) + BotWayRules::MARGIN_YD, 1 });
        return BotDungeonRoute::ApproachCost(bot->GetPositionX(), bot->GetPositionY(), toX, toY, threats) != 0;
    }
}

void BotPaceOrders::Load()
{
    Rows.clear();
    uint32 rows = 0, refused = 0;
    if (QueryResult result = CharacterDatabase.Query("SELECT spec_id, spell, min_yd, kept_for, need_s, charges_kept FROM bot_walk_pace ORDER BY spec_id, ordinal"))
    {
        do
        {
            Field* const fields = result->Fetch();
            Row row;
            row.Spell = fields[1].GetUInt32();
            if (!BotAI::PaceAbilityKind(row.Spell, row.Ability.Jump, row.Ability.Group))
            {
                TC_LOG_ERROR("sql.sql", "Table `bot_walk_pace` names spell {} (spec {}), which is no movement ability of the bots", row.Spell, fields[0].GetUInt32());
                ++refused;
                continue;
            }
            row.Ability.MinYd = fields[2].GetFloat();
            std::string const kept = fields[3].GetString();
            row.Ability.For = kept == "boss" ? BotPaceRules::Kept::Boss : kept == "fight" ? BotPaceRules::Kept::Fight : BotPaceRules::Kept::None;
            row.Ability.NeedMs = fields[4].GetUInt32() * 1000;
            row.Ability.ChargesKept = fields[5].GetInt32();
            Rows[fields[0].GetUInt32()].push_back(row);
            ++rows;
        } while (result->NextRow());
    }
    BotEvent("Debug", "startup", "walk_pace_load").By("framework").UInt("rows", rows).UInt("refused", refused).Emit();
    TC_LOG_INFO("server.loading", ">> Loaded {} bot walk abilities ({} refused)", rows, refused);
}

void BotPaceOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    if (Rows.empty())
        return;
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Run* const runPtr = controller.FindRun(groupGuid);
        if (!runPtr || map->GetId() != runPtr->MapId)
            continue;
        Run& run = *runPtr;
        Player* const tank = ObjectAccessor::GetPlayer(map, run.Tank);
        Group* const group = tank ? tank->GetGroup() : nullptr;
        if (!group || !tank->IsAlive() || !tank->isMoving() || !run.PullRoute.KeyLevel || !run.Guided || run.Wipe || run.Ending || run.Entry
            || run.Recovery.Active || !run.Pull.Leftover.empty() || BotCrossOrders::IsCrossing(tank) || BotShelterOrders::PartySeeks(tank))
            continue;
        float const tankLeft = SplineLeftYd(tank);
        if (tankLeft <= 0.0f)
            continue;

        std::vector<Player*> members;
        float farthest = 0.0f;
        bool fights = false;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map && member->IsAlive())
            {
                members.push_back(member);
                // A member away to use an object comes back by itself: the walk does not wait for it.
                if (!BotGateOrders::OnErrand(controller, run, member))
                    farthest = std::max(farthest, member->GetExactDist2d(tank));
                fights = fights || member->IsInCombat();
            }
        if (fights)
            continue;

        std::size_t before = 0;
        if (BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(tank, run); route && run.Guide)
        {
            std::vector<std::vector<Creature*>> creatures;
            before = BotPullerOrders::PendingRoutePulls(controller, tank, run, *route, creatures).size();
        }
        G3D::Vector3 const end = tank->movespline->FinalDestination();
        bool const gathers = run.Chain.ChainGathering || run.Pull.Walk != Run::PullState::WalkPlanState::None;
        // The walk out to a pull's first creature: its spline ends at the next waypoint, the creature stands beyond it.
        float outYd = 0.0f;
        if (gathers && !run.Pull.WalkRegroup && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size()
            && std::none_of(run.Pull.WalkLegs.begin(), run.Pull.WalkLegs.end(), [](auto const& leg) { return leg.Drawn; }))
            if (Creature const* const first = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[run.Pull.WalkLegIdx].Target))
                outYd = std::max(tankLeft, tank->GetExactDist2d(first));
        for (Player* const member : members)
        {
            if (!member->IsStandState() || (member == tank && gathers && outYd <= 0.0f) || (member != tank && !member->isMoving()))
                continue;
            BotPaceRules::Walk walk;
            walk.Tank = member == tank;
            walk.Gathers = walk.Tank && gathers;
            walk.LeftYd = walk.Gathers ? outYd : tankLeft + (walk.Tank ? 0.0f : member->GetExactDist2d(tank));
            walk.SpedUp = walk.Tank && member->GetSpeedRate(MOVE_RUN) >= BotPaceRules::SPED_UP_RATE;
            walk.FarthestYd = farthest;
            walk.TankBeside = member->GetExactDist2d(tank) <= GROUP_SPEED_YD;
            walk.Others = uint32(members.size()) - 1;
            for (Player const* const other : members)
                walk.Beside += other != member && member->GetExactDist2d(other) <= GROUP_SPEED_YD ? 1 : 0;
            walk.FightMs = uint32(tankLeft / PACE_YD_S * 1000.0f);
            walk.BossMs = walk.FightMs + uint32(before) * PULL_MS;
            bool used = false;
            auto const& table = std::as_const(Rows);
            auto const own = table.find(uint32(member->GetPrimarySpecialization()));
            for (uint32 const spec : { uint32(member->GetPrimarySpecialization()), 0u })
            {
                auto const it = table.find(spec);
                if (it == table.end())
                    continue;
                for (Row const& row : it->second)
                {
                    // A spec's own row replaces the one of every spec.
                    if (!member->HasSpell(row.Spell) || (!spec && own != table.end() && std::any_of(own->second.begin(), own->second.end(),
                            [&](Row const& mine) { return mine.Spell == row.Spell; })))
                        continue;
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(row.Spell, map->GetDifficultyID());
                    if (!info || !member->GetSpellHistory()->IsReady(info)
                        || BotPaceRules::Decide(row.Ability, ClockOf(member, info), walk) != BotPaceRules::Use::Yes)
                        continue;
                    // The others dash up to the tank, never past it.
                    bool const toTank = row.Ability.Jump && !walk.Tank;
                    float const x = toTank ? tank->GetPositionX() : end.x;
                    float const y = toTank ? tank->GetPositionY() : end.y;
                    float const z = toTank ? tank->GetPositionZ() : end.z;
                    if (row.Ability.Jump && JumpWakes(member, x, y))
                        continue;
                    if ((used = BotAI::UsePaceAbility(member, row.Spell, x, y, z)))
                    {
                        // The dash ended the walk's move: the puller's next tick gives it again from where it landed.
                        if (walk.Tank && row.Ability.Jump)
                            run.Walk.GuideMoveTarget = nullptr;
                        break;
                    }
                }
                if (used)
                    break;
            }
        }
    }
}
