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
#include "BotEncounterReport.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotPullPlanOrders.h"
#include "Timer.h"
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
#include <cstdlib>
#include "StringFormat.h"
#include "BotHealPredict.h"
#include "ScriptedCreature.h"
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
}

namespace
{
    /// A planned raid cooldown's order is issued this long before its window begins, so it is up when the damage lands.
    constexpr uint32 BOT_COOLDOWN_PLAN_LEAD_MS = 2000;
    /// A boss event seen again within this of its last due time is the same event (a cast in progress pushes it back).
    constexpr uint32 BOT_COOLDOWN_PLAN_SAME_EVENT_MS = 5000;
    /// A planned window whose start moved more than this is planned again.
    constexpr uint32 BOT_COOLDOWN_PLAN_MOVE_MS = 3000;
    /// The damage of a window led by a follow-up hit row is answered for this long from its landing.
    constexpr uint32 BOT_COOLDOWN_PLAN_HIT_WINDOW_MS = 8000;

    struct Upcoming
    {
        BotCooldownPlan::UpcomingWindow Window;
        uint32 DueMs = 0;
    };

    /// The upcoming raid damage windows and tank hits of the bosses engaged with \a anchor, over the whole pending
    /// EventMap of each: a pending event whose `bot_boss_event_cast` cast row (its first site that is not `other`) is a
    /// guide `raid_cooldown` rule's cast gives the rule's window after the cast; one with follow-up hit rows (`other`
    /// rows at a later site) gives a window from the cast's end, or a tank hit when the cast is at the boss's victim.
    void CollectUpcoming(Player* anchor, ObjectGuid party, uint32 now, std::vector<Upcoming>& windows,
        std::vector<BotCooldownBoard::TankHit>& tankHits)
    {
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(anchor);
        if (!policy)
            return;
        for (Creature* const boss : BotEncounter::EngagedBosses(anchor, *policy))
        {
            BossAI const* const ai = dynamic_cast<BossAI const*>(boss->AI());
            if (!ai)
                continue;
            std::string const script = boss->GetScriptName();
            EventMap const& events = ai->GetBossEvents();
            Difficulty const difficulty = boss->GetMap()->GetDifficultyID();
            for (EventMap::PendingEvent const& pending : events.GetPendingEvents())
            {
                if (!events.IsPhaseActive(pending.Phase))
                    continue;
                auto const* const casts = sBotHealPredict->BossEventCasts(script, pending.Id);
                if (!casts)
                    continue;
                uint32 castSpell = 0;
                uint8 castSite = 0;
                BotHealPredict::BossTarget castTarget = BotHealPredict::BossTarget::Other;
                for (BotHealPredict::BossCast const& cast : *casts)
                    if (cast.Target != BotHealPredict::BossTarget::Other && (!castSpell || cast.Site < castSite))
                    {
                        castSpell = cast.SpellId;
                        castSite = cast.Site;
                        castTarget = cast.Target;
                    }
                if (!castSpell)
                    continue;
                // The follow-up hits: the `other` rows after the cast row.
                std::vector<uint32> hits;
                for (BotHealPredict::BossCast const& cast : *casts)
                    if (cast.Target == BotHealPredict::BossTarget::Other && cast.Site > castSite)
                        hits.push_back(cast.SpellId);
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(castSpell, difficulty);
                uint32 const due = now + uint32(std::max<int64>(pending.Due.count(), 0));
                uint32 const land = due + (info ? uint32(std::max<int32>(int32(info->CalcCastTime()), 0)) : 0);
                uint64 const key = (uint64(boss->GetGUID().GetCounter()) << 16) | (pending.Id & 0xFFFF);
                Upcoming upcoming;
                upcoming.DueMs = due;
                upcoming.Window.Key = key;
                upcoming.Window.Party = party;
                upcoming.Window.DriverSpell = castSpell;
                auto const rule = std::find_if(policy->RaidCooldowns.begin(), policy->RaidCooldowns.end(),
                    [&](BotEncounter::RaidCooldownRule const& r) { return r.CastSpell == castSpell; });
                if (rule != policy->RaidCooldowns.end())
                {
                    upcoming.Window.StartMs = due + rule->FromMs;
                    upcoming.Window.EndMs = due + rule->ToMs;
                }
                else if (hits.empty())
                    continue;
                else if (castTarget == BotHealPredict::BossTarget::Victim)
                {
                    if (Unit* const victim = boss->GetVictim(); victim && victim->IsPlayer())
                        tankHits.push_back({ victim->GetGUID(), land, castSpell, key });
                    continue;
                }
                else
                {
                    upcoming.Window.StartMs = land;
                    upcoming.Window.EndMs = land + BOT_COOLDOWN_PLAN_HIT_WINDOW_MS;
                }
                // The window's weight: the expected damage on one member inside it, from the learned damage of the event's spells.
                std::vector<BotCooldownPlan::WindowSpell> spells;
                std::vector<uint32> counted;
                std::vector<uint32> eventSpells{ castSpell };
                eventSpells.insert(eventSpells.end(), hits.begin(), hits.end());
                for (uint32 const spell : eventSpells)
                {
                    if (std::find(counted.begin(), counted.end(), spell) != counted.end())
                        continue;
                    counted.push_back(spell);
                    BotCooldownPlan::WindowSpell row;
                    row.Cast = spell == castSpell;
                    float hitsPerCast = 0.0f;
                    uint32 casts = 0, hitCount = 0;
                    row.HasCast = sBotHealPredict->LearnedCast(boss->GetEntry(), spell, uint8(difficulty), row.Total, hitsPerCast, row.DurationMs, casts);
                    row.HasHit = sBotHealPredict->Learned(boss->GetEntry(), spell, uint8(difficulty), row.Average, hitCount);
                    spells.push_back(row);
                }
                float const weight = BotCooldownPlan::WindowDamage(spells, BotCooldownPlan::Diff(upcoming.Window.EndMs, upcoming.Window.StartMs) > 0
                    ? uint32(BotCooldownPlan::Diff(upcoming.Window.EndMs, upcoming.Window.StartMs)) : 0);
                upcoming.Window.Weight = weight > 0.0f ? weight : 1.0f;
                windows.push_back(upcoming);
            }
        }
    }

    /// The healer the party's pull plan assigned to the group cooldown window of \a driverSpell starting \a startMs (game time;
    /// \a now the game time now), and its planned cooldown.
    ObjectGuid PulledPlanBot(BotInstanceController& controller, ObjectGuid party, uint32 driverSpell, uint32 startMs, uint32 now, uint32* botSpell)
    {
        uint32 const at = getMSTime() + uint32(std::max<int64>(0, BotCooldownPlan::Diff(startMs, now)));
        return BotPullPlanOrders::PlannedBot(controller, party, BotPullPlan::EntryKind::GroupCooldown, driverSpell, 0, at, botSpell);
    }

    bool LiveEntry(BotCooldownPlan::PlanEntry const& entry)
    {
        return entry.Status == BotCooldownPlan::PlanStatus::Planned || entry.Status == BotCooldownPlan::PlanStatus::Issued;
    }

    void LogPlanEntry(Map* map, ObjectGuid party, BotCooldownPlan::PlanEntry const& entry, char const* what, uint32 now)
    {
        BotEvent("Group", "controller", "cooldown_plan").By("framework")
            .UInt("instance", map ? map->GetInstanceId() : 0).UInt("party", party.GetCounter()).Str("what", what)
            .UInt("entry", entry.Id).UInt("driver", entry.Row.DriverSpell).Int("eta_ms", BotCooldownPlan::Diff(entry.Row.StartMs, now))
            .Int("length_ms", BotCooldownPlan::Diff(entry.Row.EndMs, entry.Row.StartMs)).Real("weight", entry.Row.Weight)
            .Str("bot", entry.Row.BotName).UInt("bot_guid", entry.Row.Bot.GetCounter()).UInt("spell", entry.Row.Spell)
            .Str("status", BotCooldownPlan::PlanStatusName(entry.Status)).Str("reason", entry.Reason).Emit();
    }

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
    BotCooldownPlan::Lane board = controller.CooldownLane();
    BotCooldownPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    BotCooldownPlan::Snapshot snapshot;
    snapshot.NowMs = now;
    std::map<ObjectGuid, std::vector<Upcoming>> upcomingByParty;   // the engaged parties' upcoming windows
    std::map<ObjectGuid, std::vector<BotCooldownBoard::TankHit>> tankHitsByParty;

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
                upcomingByParty[groupGuid];
                CollectUpcoming(policyAnchor, groupGuid, now, upcomingByParty[groupGuid], tankHitsByParty[groupGuid]);
                for (BotEncounter::OpenRaidCooldown const& open : BotEncounter::RaidCooldownWindows(policyAnchor))
                {
                    // A window the sequence plan holds is answered by its planned order.
                    auto const& sequence = cooldowns.Sequence[groupGuid];
                    if (std::any_of(sequence.begin(), sequence.end(), [&](BotCooldownPlan::PlanEntry const& entry)
                        {
                            return entry.Status != BotCooldownPlan::PlanStatus::Replanned && entry.Status != BotCooldownPlan::PlanStatus::Cancelled
                                && entry.Row.DriverSpell == open.CastSpell
                                && std::abs(BotCooldownPlan::Diff(entry.Row.StartMs, open.StartMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
                        }))
                        continue;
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
            auto const& guardSequence = cooldowns.Sequence[groupGuid];
            bool const plannedSoon = std::any_of(guardSequence.begin(), guardSequence.end(), [&](BotCooldownPlan::PlanEntry const& entry)
            {
                return LiveEntry(entry) && !BotCooldownPlan::After(entry.Row.StartMs, now + BOT_COOLDOWN_PLAN_LEAD_MS)
                    && BotCooldownPlan::After(entry.Row.EndMs, now);
            });
            if (auto const since = cooldowns.DeadlySince.find(groupGuid); !plannedSoon && since != cooldowns.DeadlySince.end())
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

    // The sequence plan: each engaged party's upcoming raid damage windows get one planned raid cooldown each, planned
    // at the pull, again when a window appears, moves or goes, a planned healer dies or spends its cooldown off the
    // plan; the planned order is issued shortly before its window.
    std::vector<BotCooldownPlan::Order> planned;
    for (ObjectGuid const& party : snapshot.Parties)
    {
        std::vector<BotCooldownPlan::PlanEntry>& sequence = cooldowns.Sequence[party];
        auto const engaged = upcomingByParty.find(party);
        if (engaged == upcomingByParty.end())
        {
            for (BotCooldownPlan::PlanEntry& entry : sequence)
                if (LiveEntry(entry))
                {
                    entry.Status = BotCooldownPlan::PlanStatus::Cancelled;
                    entry.Reason = "pull_end";
                    LogPlanEntry(map, party, entry, "outcome", now);
                }
            sequence.clear();
            cooldowns.Considered.erase(party);
            cooldowns.TankHits.erase(party);
            cooldowns.TankHitsLogged.erase(party);
            continue;
        }
        std::vector<Upcoming> const& upcoming = engaged->second;
        cooldowns.TankHits[party] = tankHitsByParty[party];
        for (BotCooldownBoard::TankHit const& hit : tankHitsByParty[party])
        {
            auto& logged = cooldowns.TankHitsLogged[party];
            uint64 const id = hit.Key ^ (uint64(hit.LandMs / 1000) << 40);
            if (std::find(logged.begin(), logged.end(), id) != logged.end())
                continue;
            logged.push_back(id);
            BotEvent("Group", "controller", "external_plan").By("framework").UInt("instance", map->GetInstanceId())
                .UInt("party", party.GetCounter()).UInt("spell", hit.Spell).UInt("member_guid", hit.Member.GetCounter())
                .Int("eta_ms", BotCooldownPlan::Diff(hit.LandMs, now)).Emit();
        }
        std::vector<BotCooldownPlan::Agent> agents;
        for (BotCooldownPlan::Agent const& agent : snapshot.Agents)
            if (agent.Party == party)
                agents.push_back(agent);
        auto const agentOf = [&](ObjectGuid bot) -> BotCooldownPlan::Agent const*
        {
            for (BotCooldownPlan::Agent const& agent : agents)
                if (agent.Bot == bot)
                    return &agent;
            return nullptr;
        };

        std::string reason;
        auto const close = [&](BotCooldownPlan::PlanEntry& entry, BotCooldownPlan::PlanStatus status, std::string const& why)
        {
            entry.Status = status;
            entry.Reason = why;
            LogPlanEntry(map, party, entry, "outcome", now);
        };
        std::vector<bool> matched(upcoming.size(), false);
        for (BotCooldownPlan::PlanEntry& entry : sequence)
        {
            if (entry.Status == BotCooldownPlan::PlanStatus::Replanned || entry.Status == BotCooldownPlan::PlanStatus::Cancelled)
                continue;
            size_t found = upcoming.size();
            for (size_t i = 0; i < upcoming.size(); ++i)
                if (!matched[i] && upcoming[i].Window.Key == entry.SourceKey
                    && std::abs(BotCooldownPlan::Diff(upcoming[i].DueMs, entry.DueMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS))
                {
                    found = i;
                    break;
                }
            if (found < upcoming.size())
            {
                matched[found] = true;
                if (entry.Status != BotCooldownPlan::PlanStatus::Planned)
                    continue;
                Upcoming const& seen = upcoming[found];
                if (std::abs(BotCooldownPlan::Diff(seen.Window.StartMs, entry.Row.StartMs)) > int64(BOT_COOLDOWN_PLAN_MOVE_MS))
                {
                    close(entry, BotCooldownPlan::PlanStatus::Replanned, "window_moved");
                    reason = "window_moved";
                    continue;
                }
                entry.DueMs = seen.DueMs;
                entry.Row.StartMs = seen.Window.StartMs;
                entry.Row.EndMs = seen.Window.EndMs;
            }
            else if (entry.Status == BotCooldownPlan::PlanStatus::Planned && BotCooldownPlan::After(entry.DueMs, now + 500))
            {
                // The event left the EventMap before it was due: its window will not come.
                close(entry, BotCooldownPlan::PlanStatus::Cancelled, "window_gone");
                continue;
            }
            if (entry.Status != BotCooldownPlan::PlanStatus::Planned)
                continue;
            BotCooldownPlan::Agent const* const agent = agentOf(entry.Row.Bot);
            if (!agent || !agent->Alive)
            {
                close(entry, BotCooldownPlan::PlanStatus::Replanned, "healer_died");
                reason = "healer_died";
                continue;
            }
            uint32 const fireMs = entry.Row.StartMs - BOT_COOLDOWN_PLAN_LEAD_MS;
            for (BotCooldownPlan::Cooldown const& cooldown : agent->Cooldowns)
                if (cooldown.Spell == entry.Row.Spell && cooldown.ReadyInMs
                    && BotCooldownPlan::After(now + cooldown.ReadyInMs, fireMs + 1000))
                {
                    close(entry, BotCooldownPlan::PlanStatus::Replanned, "spent_off_plan");
                    reason = "spent_off_plan";
                }
        }
        auto& considered = cooldowns.Considered[party];
        bool const first = considered.empty() && sequence.empty();
        for (size_t i = 0; i < upcoming.size(); ++i)
            if (!matched[i] && std::none_of(considered.begin(), considered.end(), [&](std::pair<uint64, uint32> const& seen)
                {
                    return seen.first == upcoming[i].Window.Key
                        && std::abs(BotCooldownPlan::Diff(seen.second, upcoming[i].DueMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
                }))
                reason = first ? "pull" : (reason.empty() ? "new_window" : reason);

        if (!reason.empty())
        {
            considered.clear();
            for (Upcoming const& seen : upcoming)
                considered.emplace_back(seen.Window.Key, seen.DueMs);
            // Every row not issued yet is planned again with the windows still ahead.
            std::vector<BotCooldownPlan::UpcomingWindow> windows;
            std::vector<BotCooldownPlan::PlanRow> fixed;
            std::vector<std::pair<uint64, uint32>> sources;   // window key -> due
            for (BotCooldownPlan::PlanEntry& entry : sequence)
            {
                if (entry.Status == BotCooldownPlan::PlanStatus::Issued || entry.Status == BotCooldownPlan::PlanStatus::Fired)
                {
                    BotCooldownPlan::PlanRow row = entry.Row;
                    row.WindowKey = entry.SourceKey ^ (uint64(entry.DueMs / 1000) << 40);
                    fixed.push_back(row);
                    continue;
                }
                if (entry.Status == BotCooldownPlan::PlanStatus::Planned)
                    close(entry, BotCooldownPlan::PlanStatus::Replanned, reason);
                // A window whose event already ran is still ahead: it is no longer pending, so it comes from its row.
                if ((entry.Reason != "window_gone") && !BotCooldownPlan::After(entry.DueMs, now + 500)
                    && BotCooldownPlan::After(entry.Row.StartMs, now) && entry.Status == BotCooldownPlan::PlanStatus::Replanned)
                {
                    uint64 const key = entry.SourceKey ^ (uint64(entry.DueMs / 1000) << 40);
                    if (std::none_of(windows.begin(), windows.end(), [&](BotCooldownPlan::UpcomingWindow const& w) { return w.Key == key; }))
                    {
                        windows.push_back({ key, party, entry.Row.DriverSpell, entry.Row.StartMs, entry.Row.EndMs, entry.Row.Weight });
                        sources.emplace_back(key, entry.DueMs);
                    }
                }
            }
            for (Upcoming const& seen : upcoming)
            {
                uint64 const key = seen.Window.Key ^ (uint64(seen.DueMs / 1000) << 40);
                bool held = false;
                for (BotCooldownPlan::PlanEntry const& entry : sequence)
                    if ((entry.Status == BotCooldownPlan::PlanStatus::Issued || entry.Status == BotCooldownPlan::PlanStatus::Fired)
                        && entry.SourceKey == seen.Window.Key
                        && std::abs(BotCooldownPlan::Diff(seen.DueMs, entry.DueMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS))
                        held = true;
                if (held || !BotCooldownPlan::After(seen.Window.EndMs, now))
                    continue;
                BotCooldownPlan::UpcomingWindow window = seen.Window;
                window.Key = key;
                windows.push_back(window);
                sources.emplace_back(key, seen.DueMs);
            }
            std::erase_if(sequence, [](BotCooldownPlan::PlanEntry const& entry) { return !LiveEntry(entry) && entry.Status != BotCooldownPlan::PlanStatus::Fired; });
            for (BotCooldownPlan::UpcomingWindow& window : windows)
                window.Planned = PulledPlanBot(controller, party, window.DriverSpell, window.StartMs, now, &window.PlannedSpell);
            for (BotCooldownPlan::PlanRow& row : BotCooldownPlan::PlanSequence(windows, agents, now, BOT_COOLDOWN_PLAN_LEAD_MS, fixed))
            {
                BotCooldownPlan::PlanEntry entry;
                entry.Id = ++cooldowns.NextPlanEntry;
                for (auto const& [key, due] : sources)
                    if (key == row.WindowKey)
                        entry.DueMs = due;
                entry.SourceKey = row.WindowKey & ((uint64(1) << 40) - 1);
                entry.Row = std::move(row);
                entry.Row.WindowKey = (uint64(1) << 62) | (uint64(map->GetInstanceId()) << 32) | entry.Id;
                entry.Reason = reason;
                LogPlanEntry(map, party, entry, "plan", now);
                sequence.push_back(std::move(entry));
            }
        }

        // Issue the rows whose window is close, keep the issued rows' windows open and read their outcome.
        for (BotCooldownPlan::PlanEntry& entry : sequence)
        {
            if (entry.Status == BotCooldownPlan::PlanStatus::Planned && !BotCooldownPlan::After(entry.Row.StartMs - BOT_COOLDOWN_PLAN_LEAD_MS, now))
            {
                // The pull plan's healer for the window, re-planned since this row was planned, takes it when its raid
                // cooldown is ready now.
                uint32 plannedSpell = 0;
                ObjectGuid const plannedBot = PulledPlanBot(controller, party, entry.Row.DriverSpell, entry.Row.StartMs, now, &plannedSpell);
                if (!plannedBot.IsEmpty() && plannedBot != entry.Row.Bot)
                    if (BotCooldownPlan::Agent const* const agent = agentOf(plannedBot); agent && agent->Alive && agent->Healer && agent->CanAct)
                    {
                        BotCooldownPlan::Cooldown const* pick = nullptr;
                        for (BotCooldownPlan::Cooldown const& cooldown : agent->Cooldowns)
                            if (cooldown.Raid && !cooldown.ReadyInMs && (!pick || cooldown.Spell == plannedSpell))
                                pick = &cooldown;
                        if (pick)
                        {
                            entry.Row.Bot = agent->Bot;
                            entry.Row.BotName = agent->Name;
                            entry.Row.Spell = pick->Spell;
                            entry.Row.RecoveryMs = pick->RecoveryMs;
                            entry.Row.EffectMs = pick->EffectMs;
                            entry.Reason = "pull_plan";
                            LogPlanEntry(map, party, entry, "plan", now);
                        }
                    }
                BotCooldownPlan::Order order;
                order.Kind = BotCooldownPlan::OrderKind::GroupCooldown;
                order.Party = party;
                order.Bot = entry.Row.Bot;
                order.BotName = entry.Row.BotName;
                order.Spell = entry.Row.Spell;
                order.Cooldown.EffectMs = entry.Row.EffectMs;
                order.Cooldown.WindowKey = entry.Row.WindowKey;
                order.Cooldown.Window = BotCooldownPlan::WindowKind::RaidCooldown;
                order.Cooldown.DriverSpell = entry.Row.DriverSpell;
                order.Cooldown.WindowStartMs = entry.Row.StartMs;
                order.Cooldown.WindowEndMs = entry.Row.EndMs;
                order.Cooldown.Rank = 0;
                planned.push_back(std::move(order));
                entry.Status = BotCooldownPlan::PlanStatus::Issued;
                LogPlanEntry(map, party, entry, "issued", now);
            }
            if (entry.Status == BotCooldownPlan::PlanStatus::Issued)
            {
                // A fired order of the window serves it whoever holds it; else the planned bot's latest order.
                BotCooldownPlan::Order const* latest = nullptr;
                for (BotCooldownPlan::Order const& order : board.Orders())
                    if (order.Cooldown.WindowKey == entry.Row.WindowKey && order.Cooldown.FiredMs
                        && (!latest || latest->Bot != entry.Row.Bot || order.Bot == entry.Row.Bot))
                        latest = &order;
                if (!latest)
                    for (BotCooldownPlan::Order const& order : board.Orders())
                        if (order.Cooldown.WindowKey == entry.Row.WindowKey && order.Bot == entry.Row.Bot && (!latest || order.Id > latest->Id))
                            latest = &order;
                if (latest && (latest->State == BotCooldownPlan::OrderState::Fired || latest->State == BotCooldownPlan::OrderState::Landed
                    || latest->State == BotCooldownPlan::OrderState::Missed))
                {
                    entry.Status = BotCooldownPlan::PlanStatus::Fired;
                    entry.Reason = latest->Bot == entry.Row.Bot ? "fired" : Trinity::StringFormat("fired_by:{}", latest->BotName);
                    LogPlanEntry(map, party, entry, "outcome", now);
                }
                else if (latest && BotCooldownPlan::IsFailed(latest->State) && latest->Bot == entry.Row.Bot)
                {
                    entry.Status = BotCooldownPlan::PlanStatus::Cancelled;
                    entry.Reason = Trinity::StringFormat("order_{}", BotCooldownPlan::ReasonName(latest->Why));
                    LogPlanEntry(map, party, entry, "outcome", now);
                }
                else if (!BotCooldownPlan::After(entry.Row.EndMs, now))
                {
                    entry.Status = BotCooldownPlan::PlanStatus::Cancelled;
                    entry.Reason = "window_closed";
                    LogPlanEntry(map, party, entry, "outcome", now);
                }
            }
            if ((entry.Status == BotCooldownPlan::PlanStatus::Issued || entry.Status == BotCooldownPlan::PlanStatus::Fired)
                && BotCooldownPlan::After(entry.Row.EndMs, now))
            {
                BotCooldownPlan::Window window;
                window.Key = entry.Row.WindowKey;
                window.Party = party;
                window.Kind = BotCooldownPlan::WindowKind::RaidCooldown;
                window.DriverSpell = entry.Row.DriverSpell;
                window.StartMs = entry.Row.StartMs - BOT_COOLDOWN_PLAN_LEAD_MS;
                window.EndMs = entry.Row.EndMs;
                snapshot.Windows.push_back(window);
            }
        }
        std::erase_if(sequence, [&](BotCooldownPlan::PlanEntry const& entry)
        {
            return !LiveEntry(entry) && !BotCooldownPlan::After(entry.Row.EndMs, now);
        });
    }

    board.Sweep(snapshot, config);
    for (BotCooldownPlan::Window& window : snapshot.Windows)
        window.Planned = PulledPlanBot(controller, window.Party, window.DriverSpell, std::max(window.StartMs, now), now, nullptr);
    // A cooldown a healer's planned row needs is not the reactive planner's to spend.
    for (BotCooldownPlan::Agent& agent : snapshot.Agents)
        if (auto const sequence = cooldowns.Sequence.find(agent.Party); sequence != cooldowns.Sequence.end())
            for (BotCooldownPlan::Cooldown& cooldown : agent.Cooldowns)
                if (!cooldown.ReadyInMs && BotCooldownPlan::HoldsOwnCooldowns(sequence->second, agent.Bot, cooldown.Spell, now, BOT_COOLDOWN_PLAN_LEAD_MS))
                    cooldown.ReadyInMs = 1;
    std::vector<std::pair<ObjectGuid, uint64>> noCandidate;
    std::vector<BotCooldownPlan::Order> orders = BotCooldownPlan::PlanCooldowns(snapshot, board, config, noCandidate);
    // A window whose planned order is issued this tick is that order's: the reactive planner gives it none.
    std::erase_if(orders, [&](BotCooldownPlan::Order const& order)
    {
        return std::any_of(planned.begin(), planned.end(), [&](BotCooldownPlan::Order const& mine)
        {
            return mine.Party == order.Party && mine.Cooldown.WindowKey == order.Cooldown.WindowKey;
        });
    });
    for (BotCooldownPlan::Order& order : planned)
        orders.push_back(std::move(order));
    board.Commit(snapshot, std::move(orders), std::move(noCandidate));
    BotOrder::EmitChanges(controller.OrderBoard(), map);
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
        for (BotCooldownPlan::Order const& order : controller->CooldownLane().Orders())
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
        BotOrder::Board& orders = controller->OrderBoard();
        for (auto const& [id, refusal] : answers)
            orders.Ack(id, refusal, now);
        BotOrder::EmitChanges(orders, bot->GetMap());
        for (BotCooldownPlan::Order const& order : controller->CooldownLane().Orders())
            if (order.Bot == bot->GetGUID() && order.Why != BotCooldownPlan::Reason::Own
                && (order.State == BotCooldownPlan::OrderState::Accepted || order.State == BotCooldownPlan::OrderState::Fired))
                holdSpell = order.Spell;
    }
    if (ai)
        ai->SetGroupCooldownOrder(holdSpell);
}

uint32 BotRotationMgr::AssignedGroupCooldown(Player* bot) const
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return 0;
    BotCooldownPlan::Order const* const order = controller->CooldownLane().AcceptedOrderOf(bot->GetGUID());
    return order ? order->Spell : 0;
}

std::optional<bool> BotRotationMgr::CooldownOrderGate(Player* bot, uint32 spell) const
{
    Group const* const group = bot->GetGroup();
    if (!group)
        return std::nullopt;
    ObjectGuid const party = group->GetGUID();
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return std::nullopt;
        BotCooldownPlan::Lane const board = controller->CooldownLane();
        if (!board.Planned(party))
            return std::nullopt;
        if (board.AcceptedOrderOf(bot->GetGUID()))
            return false;
        uint32 const now = GameTime::GetGameTimeMS();
        auto const sequence = controller->CooldownBoard().Sequence.find(party);
        // The bot's own planned row keeps its cooldown for its window: no own cast that would leave it recovering then.
        if (sequence != controller->CooldownBoard().Sequence.end()
            && BotCooldownPlan::HoldsOwnCooldowns(sequence->second, bot->GetGUID(), spell, now, BOT_COOLDOWN_PLAN_LEAD_MS))
            return true;
        // A planned window is due (from its order's lead to its end): its planned order answers it, no own cast in it.
        // Damage the plan does not hold keeps the own rows and the reactive windows outside that span.
        if (sequence != controller->CooldownBoard().Sequence.end())
            for (BotCooldownPlan::PlanEntry const& entry : sequence->second)
                if (LiveEntry(entry) && !BotCooldownPlan::After(entry.Row.StartMs, now + BOT_COOLDOWN_PLAN_LEAD_MS)
                    && BotCooldownPlan::After(entry.Row.EndMs, now))
                    return true;
        // A boss whose guide plans raid cooldowns (`raid_cooldown` rules) is engaged and the planner has not read it yet (its
        // policy anchor is found on a scan every `BOT_COOLDOWN_POLICY_SCAN_MS`): no own cast until the plan stands, so a
        // pull's own rows do not spend the cooldowns its windows are planned to.
        if (bot->IsInCombat() && (sequence == controller->CooldownBoard().Sequence.end() || sequence->second.empty()))
            if (BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(bot); policy && !policy->RaidCooldowns.empty())
            {
                auto const anchor = controller->CooldownBoard().PolicyAnchor.find(party);
                Player const* const anchorPlayer = anchor != controller->CooldownBoard().PolicyAnchor.end()
                    ? ObjectAccessor::FindConnectedPlayer(anchor->second) : nullptr;
                if (!anchorPlayer || !anchorPlayer->IsInCombat() || !anchorPlayer->IsAlive())
                    return true;
            }
        // A group cooldown's effect still runs on the party: one raid cooldown at a time, as the reactive planner keeps.
        if (board.EffectRunning(party, now))
            return true;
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
    controller->CooldownLane().Outcome(bot->GetGUID(), GameTime::GetGameTimeMS());
    BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
}

uint64 BotRotationMgr::FireCooldownOrder(Player* bot, SpellInfo const* info)
{
    Group const* const group = bot->GetGroup();
    if (!group || !info)
        return 0;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return 0;
    uint64 const id = controller->CooldownLane().Fire(bot->GetGUID(), bot->GetName(), group->GetGUID(), info->Id, EffectMsOf(info),
        GameTime::GetGameTimeMS());
    BotCooldownPlan::Order const* const order = controller->CooldownLane().Find(id);
    BotEncounterReport::NoteHealCooldownOrder(bot->GetMap(), bot, info->Id, id, order && order->Why != BotCooldownPlan::Reason::Own);
    BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
    return id;
}

void BotRotationMgr::RaidCooldownsOf(Player* member, std::vector<std::tuple<uint32, uint32, uint32>>& out) const
{
    if (!member || !sBotMgr->IsBotLoggedIn(member->GetGUID()))
        return;
    uint32 const spec = GetRotationSpec(member);
    BotRotationDsl::Program const* const program = spec ? ResolveRotationProgram(member, spec) : nullptr;
    if (!program)
        return;
    for (GroupCooldownRow const& row : GroupCooldownRowsOf(*program))
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(row.Spell, DIFFICULTY_NONE);
        if (!row.Raid || !info || !member->HasSpell(row.Spell))
            continue;
        uint32 readyIn = 0;
        if (!member->GetSpellHistory()->IsReady(info))
            readyIn = uint32(std::max<int64>(1, std::chrono::duration_cast<Milliseconds>(member->GetSpellHistory()->GetRemainingCooldown(info)).count()));
        out.emplace_back(row.Spell, RecoveryMsOf(info), readyIn);
    }
}
