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

#include "BotRotationMgr.h"
#include "BotAI.h"
#include "BotCooldownPlanner.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotMgr.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "BotRotationMgrInternal.h"
#include <algorithm>

using namespace BotRotationDetail;

namespace
{
    /// A group-deadly window stays open this long after the deadly count was last reached (the old healers-first hold).
    constexpr uint32 BOT_COOLDOWN_DEADLY_HOLD_MS = 1500;
    /// The effect length a cooldown with no duration of its own (an instant heal) covers its party for.
    constexpr uint32 BOT_COOLDOWN_DEFAULT_EFFECT_MS = 6000;
    /// With no member within reach of an engaged boss, the party's members are searched again this often.
    constexpr uint32 BOT_COOLDOWN_POLICY_SCAN_MS = 500;
    /// The recovery a cooldown with none in its spell data is ranked by.
    constexpr uint32 BOT_COOLDOWN_DEFAULT_RECOVERY_MS = 180000;

    struct GroupCooldownRow
    {
        uint32 Spell = 0;
        bool Raid = false;
        bool Deadly = false;
    };

    uint32 EffectMsOf(SpellInfo const* info)
    {
        int32 const duration = info ? info->GetDuration() : 0;
        return duration > 0 ? uint32(std::clamp(duration, 4000, 15000)) : BOT_COOLDOWN_DEFAULT_EFFECT_MS;
    }

    uint32 RecoveryMsOf(SpellInfo const* info)
    {
        uint32 const recovery = info ? std::max<uint32>(info->RecoveryTime, info->CategoryRecoveryTime) : 0;
        return recovery ? recovery : BOT_COOLDOWN_DEFAULT_RECOVERY_MS;
    }

    BotCooldownPlan::Reason CooldownOrderRefusal(Player* bot, uint32 spell)
    {
        using Reason = BotCooldownPlan::Reason;
        if (!bot->IsAlive())
            return Reason::Dead;
        if (bot->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return Reason::Stunned;
        if (bot->HasAuraType(SPELL_AURA_MOD_SILENCE))
            return Reason::Silenced;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!info || !bot->HasSpell(spell))
            return Reason::NotKnown;
        if (!bot->GetSpellHistory()->IsReady(info))
            return Reason::Cooldown;
        return Reason::None;
    }

    void EmitCooldownOrderChanges(BotCooldownPlan::Board& board, Map const* map)
    {
        if (!board.HasChanges())
            return;
        for (BotCooldownPlan::Change const& order : board.TakeChanges())
        {
            BotEvent event("Group", "controller", "order");
            if (Player const* const player = map ? ObjectAccessor::GetPlayer(map, order.Bot) : nullptr)
                event.Bot(player);
            else
                event.Guid(order.Bot);
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(order.Spell, DIFFICULTY_NONE);
            bool const own = order.Why == BotCooldownPlan::Reason::Own;
            event.By("framework").UInt("order_id", order.Id).Str("kind", "group_cooldown").Str("bot", order.BotName)
                .UInt("party", order.Party.GetCounter()).UInt("spell", order.Spell)
                .Str("spell_name", info ? (*info->SpellName)[LOCALE_enUS] : "")
                .Str("state", BotKickPlan::StateName(order.State)).Str("reason", BotCooldownPlan::ReasonName(order.Why))
                .UInt("attempt", order.Attempt).UInt("replaces", order.Replaces).UInt("rank", order.Rank)
                .UInt("window_id", own ? 0 : order.WindowKey).Str("driver", own ? "" : BotCooldownPlan::KindName(order.Kind))
                .UInt("driver_spell", order.DriverSpell)
                .Int("window_start_in_ms", own ? 0 : BotCooldownPlan::Diff(order.WindowStartMs, order.StateMs))
                .Int("window_end_in_ms", own ? 0 : BotCooldownPlan::Diff(order.WindowEndMs, order.StateMs))
                .Emit();
        }
    }
}

namespace
{
    /// The group cooldowns \a program casts from rows gated by `group_cooldown_claimed`, and which windows their rows answer.
    std::vector<GroupCooldownRow> GroupCooldownRowsOf(BotRotationDsl::Program const& program)
    {
        std::vector<GroupCooldownRow> out;
        for (BotRotationDsl::Rule const& rule : program.Rules())
        {
            if (!rule.Guard || !rule.Action.SpellId || !ExprReferencesGate(*rule.Guard, BotRotationDsl::G_GroupCooldownClaimed))
                continue;
            auto it = std::find_if(out.begin(), out.end(), [&](GroupCooldownRow const& row) { return row.Spell == rule.Action.SpellId; });
            if (it == out.end())
            {
                out.push_back({ rule.Action.SpellId, false, false });
                it = std::prev(out.end());
            }
            if (ExprReferencesGate(*rule.Guard, BotRotationDsl::G_RaidCooldownWindow))
                it->Raid = true;
            if (ExprReferencesGate(*rule.Guard, BotRotationDsl::G_DeadlyCount))
                it->Deadly = true;
        }
        return out;
    }
}

void BotRotationMgr::PlanCooldownOrders(BotInstanceController& controller, Map* map)
{
    BotCooldownBoard& cooldowns = controller.CooldownBoard();
    BotCooldownPlan::Board& board = cooldowns.Orders;
    BotCooldownPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    BotCooldownPlan::Snapshot snapshot;
    snapshot.NowMs = now;

    if (sBotTimeline->GroupCooldown())
    {
        for (ObjectGuid const& groupGuid : controller.RunGroups())
        {
            Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
            if (!group)
                continue;
            std::vector<Player*> members;
            Player* anchor = nullptr;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMap() == map && sBotMgr->IsBotLoggedIn(member->GetGUID()))
                    {
                        members.push_back(member);
                        if (!anchor && member->IsAlive() && member->IsInCombat())
                            anchor = member;
                    }
            if (members.empty())
                continue;
            snapshot.Parties.push_back(groupGuid);

            // The party's windows open now: the engaged encounter's raid damage events (read from a member within reach of
            // the engaged boss: the last one that was, else the first found) and the group-deadly window.
            Player* policyAnchor = nullptr;
            if (anchor)
            {
                auto const cached = cooldowns.PolicyAnchor.find(groupGuid);
                for (Player* const member : members)
                    if (cached != cooldowns.PolicyAnchor.end() && member->GetGUID() == cached->second && member->IsAlive()
                        && member->IsInCombat() && BotEncounter::ActivePolicy(member))
                        policyAnchor = member;
                auto const nextScan = cooldowns.PolicyScanMs.find(groupGuid);
                if (!policyAnchor && (nextScan == cooldowns.PolicyScanMs.end() || !BotCooldownPlan::After(nextScan->second, now)))
                {
                    for (Player* const member : members)
                        if (member->IsAlive() && member->IsInCombat() && BotEncounter::ActivePolicy(member))
                        {
                            policyAnchor = member;
                            break;
                        }
                    cooldowns.PolicyScanMs[groupGuid] = now + BOT_COOLDOWN_POLICY_SCAN_MS;
                }
                if (policyAnchor)
                    cooldowns.PolicyAnchor[groupGuid] = policyAnchor->GetGUID();
            }
            if (policyAnchor)
            {
                for (BotEncounter::OpenRaidCooldown const& open : BotEncounter::RaidCooldownWindows(policyAnchor))
                {
                    BotCooldownPlan::Window window;
                    window.Key = (uint64(open.CastMs) << 24) | (open.CastSpell & 0xFFFFFF);
                    window.Party = groupGuid;
                    window.Kind = BotCooldownPlan::WindowKind::RaidCooldown;
                    window.DriverSpell = open.CastSpell;
                    window.StartMs = open.StartMs;
                    window.EndMs = open.EndMs;
                    snapshot.Windows.push_back(window);
                }
            }
            bool const reached = anchor && TimelineDeadlyCount(anchor) >= sBotTimeline->GroupCooldownMembers();
            if (reached)
            {
                cooldowns.DeadlyLastMs[groupGuid] = now;
                cooldowns.DeadlySince.try_emplace(groupGuid, now);
            }
            else if (auto const last = cooldowns.DeadlyLastMs.find(groupGuid);
                last != cooldowns.DeadlyLastMs.end() && BotCooldownPlan::Diff(now, last->second) >= int64(BOT_COOLDOWN_DEADLY_HOLD_MS))
            {
                cooldowns.DeadlyLastMs.erase(last);
                cooldowns.DeadlySince.erase(groupGuid);
            }
            if (auto const since = cooldowns.DeadlySince.find(groupGuid); since != cooldowns.DeadlySince.end())
            {
                BotCooldownPlan::Window window;
                window.Key = uint64(since->second) << 24;
                window.Party = groupGuid;
                window.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
                window.StartMs = since->second;
                window.EndMs = cooldowns.DeadlyLastMs[groupGuid] + BOT_COOLDOWN_DEADLY_HOLD_MS;
                snapshot.Windows.push_back(window);
            }

            for (Player* const member : members)
            {
                BotCooldownPlan::Agent agent;
                agent.Bot = member->GetGUID();
                agent.Name = member->GetName();
                agent.Party = groupGuid;
                agent.Healer = IsPartyHealer(member);
                agent.Alive = member->IsAlive();
                agent.CanAct = !member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
                    && !member->HasAuraType(SPELL_AURA_MOD_SILENCE);
                uint32 const spec = GetRotationSpec(member);
                BotRotationDsl::Program const* const program = spec ? ResolveRotationProgram(member, spec) : nullptr;
                if (program)
                    for (GroupCooldownRow const& row : GroupCooldownRowsOf(*program))
                    {
                        SpellInfo const* const info = sSpellMgr->GetSpellInfo(row.Spell, DIFFICULTY_NONE);
                        if (!info || !member->HasSpell(row.Spell))
                            continue;
                        BotCooldownPlan::Cooldown cooldown;
                        cooldown.Spell = row.Spell;
                        cooldown.Raid = row.Raid;
                        cooldown.Deadly = row.Deadly;
                        cooldown.RecoveryMs = RecoveryMsOf(info);
                        cooldown.EffectMs = EffectMsOf(info);
                        if (!member->GetSpellHistory()->IsReady(info))
                            cooldown.ReadyInMs = uint32(std::max<int64>(1,
                                std::chrono::duration_cast<Milliseconds>(member->GetSpellHistory()->GetRemainingCooldown(info)).count()));
                        agent.Cooldowns.push_back(cooldown);
                    }
                snapshot.Agents.push_back(std::move(agent));
            }
        }
    }

    board.Sweep(snapshot, config);
    std::vector<std::pair<ObjectGuid, uint64>> noCandidate;
    std::vector<BotCooldownPlan::Order> orders = BotCooldownPlan::PlanCooldowns(snapshot, board, config, noCandidate);
    board.Commit(snapshot, std::move(orders), std::move(noCandidate));
    EmitCooldownOrderChanges(board, map);
}

void BotRotationMgr::RunCooldownOrders(Player* bot)
{
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    BotCooldownPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    struct Mine { uint64 Id; BotCooldownPlan::OrderState State; uint32 Spell; uint32 StateMs; };
    std::vector<Mine> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
        {
            if (ai)
                ai->SetGroupCooldownOrder(0);
            return;
        }
        for (BotCooldownPlan::Order const& order : controller->CooldownBoard().Orders.Orders())
            if (order.Bot == bot->GetGUID() && order.Why != BotCooldownPlan::Reason::Own && BotCooldownPlan::IsUnfired(order.State))
                mine.push_back({ order.Id, order.State, order.Spell, order.StateMs });
    }

    std::vector<std::pair<uint64, BotCooldownPlan::Reason>> answers;
    for (Mine const& order : mine)
    {
        BotCooldownPlan::Reason refusal = CooldownOrderRefusal(bot, order.Spell);
        if (refusal == BotCooldownPlan::Reason::None && order.State == BotCooldownPlan::OrderState::Accepted
            && BotCooldownPlan::Diff(now, order.StateMs) > int64(config.FireTimeoutMs))
            refusal = BotCooldownPlan::Reason::Busy;
        if (order.State == BotCooldownPlan::OrderState::Issued || refusal != BotCooldownPlan::Reason::None)
            answers.emplace_back(order.Id, refusal);
    }

    uint32 holdSpell = 0;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return;
        BotCooldownPlan::Board& board = controller->CooldownBoard().Orders;
        for (auto const& [id, refusal] : answers)
            board.Ack(id, refusal, now);
        EmitCooldownOrderChanges(board, bot->GetMap());
        for (BotCooldownPlan::Order const& order : board.Orders())
            if (order.Bot == bot->GetGUID() && order.Why != BotCooldownPlan::Reason::Own
                && (order.State == BotCooldownPlan::OrderState::Accepted || order.State == BotCooldownPlan::OrderState::Fired))
                holdSpell = order.Spell;
    }
    if (ai)
        ai->SetGroupCooldownOrder(holdSpell);
}

std::optional<bool> BotRotationMgr::CooldownOrderGate(Player* bot) const
{
    Group const* const group = bot->GetGroup();
    if (!group)
        return std::nullopt;
    ObjectGuid const party = group->GetGUID();
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return std::nullopt;
        BotCooldownPlan::Board const& board = controller->CooldownBoard().Orders;
        if (!board.Planned(party))
            return std::nullopt;
        if (board.AcceptedOrderOf(bot->GetGUID()))
            return false;
        bool noCandidate = false;
        if (board.OpenWindow(party, noCandidate))
        {
            if (noCandidate)
                return std::nullopt;
            return true;
        }
    }
    // A window the planner opens on its next tick (it plans every 100 ms) already holds the rows back.
    if (BotEncounter::RaidCooldownWindow(bot) || TimelineDeadlyCount(bot) >= sBotTimeline->GroupCooldownMembers())
        return true;
    return std::nullopt;
}

void BotRotationMgr::NoteGroupCooldownOutcome(Player* bot, Unit const* target)
{
    if (!bot || !target)
        return;
    if (target != bot)
    {
        Player const* const member = target->ToPlayer();
        if (!member || !bot->GetGroup() || member->GetGroup() != bot->GetGroup())
            return;
    }
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return;
    BotCooldownPlan::Board& board = controller->CooldownBoard().Orders;
    board.Outcome(bot->GetGUID(), GameTime::GetGameTimeMS());
    EmitCooldownOrderChanges(board, bot->GetMap());
}

uint64 BotRotationMgr::FireCooldownOrder(Player* bot, SpellInfo const* info)
{
    Group const* const group = bot->GetGroup();
    if (!group || !info)
        return 0;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return 0;
    BotCooldownPlan::Board& board = controller->CooldownBoard().Orders;
    uint64 const id = board.Fire(bot->GetGUID(), bot->GetName(), group->GetGUID(), info->Id, EffectMsOf(info), GameTime::GetGameTimeMS());
    EmitCooldownOrderChanges(board, bot->GetMap());
    return id;
}
