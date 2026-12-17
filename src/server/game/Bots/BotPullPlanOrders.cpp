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

#include "BotPullPlanOrders.h"
#include "BotAI.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotPullPlan.h"
#include "BotRotationMgr.h"
#include "Creature.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "ObjectAccessor.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <map>
#include <set>

namespace
{
    /// How often the plans are checked.
    constexpr uint32 BOT_PULL_PLAN_INTERVAL_MS = 250;
    /// How far from a living member the encounter's boss is looked for (the plan is written once the party is that near).
    constexpr float BOT_PULL_PLAN_SEARCH_YD = 100.0f;
    /// How often a party with no boss near is searched again.
    constexpr uint32 BOT_PULL_PLAN_SEARCH_MS = 2000;
    /// A refusal's re-plans of one party are at most this often; a death and a phase change re-plan at once.
    constexpr uint32 BOT_PULL_PLAN_REFUSAL_REPLAN_MS = 2000;
    /// A refusing member is left out of its kind's entries for this long.
    constexpr uint32 BOT_PULL_PLAN_REFUSAL_EXCLUDE_MS = 15000;

    /// A soak entry is assigned its members from this long before its cast, again each tick as the members move...
    constexpr uint32 BOT_PULL_PLAN_SOAK_ASSIGN_MS = 20000;
    /// ...and the assignment is final from this long before it.
    constexpr uint32 BOT_PULL_PLAN_SOAK_FREEZE_MS = 2500;
    /// How far from the anchor a soak's caster is looked for.
    constexpr float BOT_PULL_PLAN_SOAK_SEARCH_YD = 150.0f;
    /// A kick entry is assigned the kicker that reaches its caster from this long before its cast, each tick...
    constexpr uint32 BOT_PULL_PLAN_KICK_ASSIGN_MS = 10000;
    /// ...and the assignment is final from this long before it.
    constexpr uint32 BOT_PULL_PLAN_KICK_FREEZE_MS = 1500;

    /// Bloodlust and its equals: the casts, and the buffs they leave on the raid.
    constexpr uint32 LustSpells[] = { 2825, 32182, 80353, 390386, 264667 };
    /// The hunter pet's Primal Rage: a pet's cast, no member's lust entry.
    constexpr uint32 LustPetSpell = 264667;
    /// The exhaustion auras that refuse a lust (Sated, Exhaustion, Temporal Displacement, Exhaustion (evoker), Fatigued,
    /// Insanity).
    constexpr uint32 ExhaustionAuras[] = { 57724, 57723, 80354, 390435, 264689, 95809 };

    struct Members
    {
        std::vector<Player*> All;
        Player* Anchor = nullptr;       // the first living member
    };

    Members MembersOf(Group* group, Map const* map)
    {
        Members out;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource())
                if (member->IsInWorld() && member->GetMap() == map)
                {
                    out.All.push_back(member);
                    if (!out.Anchor && member->IsAlive())
                        out.Anchor = member;
                }
        return out;
    }

    BotEncounter::Policy const* PolicyOfBoss(uint32 mapId, uint32 entry)
    {
        for (BotEncounter::Policy const& policy : BotEncounter::Policies())
            if (policy.MapId == mapId && std::find(policy.BossEntries.begin(), policy.BossEntries.end(), entry) != policy.BossEntries.end())
                return &policy;
        return nullptr;
    }

    /// The policy of a walk-out rule \a caster's entry casts on its map.
    BotEncounter::Policy const* PolicyOfCaster(Creature const* caster)
    {
        for (BotEncounter::Policy const& policy : BotEncounter::Policies())
            if (policy.MapId == caster->GetMapId())
                for (BotEncounter::WalkOutRule const& rule : policy.WalkOuts)
                    if (!rule.CasterEntry || rule.CasterEntry == caster->GetEntry())
                        return &policy;
        return nullptr;
    }

    /// The nearest living boss of an encounter policy on \a map with a declared pull timeline, not of an encounter the party
    /// has killed (\a killed: its boss entries).
    Creature* FindPlannedBoss(Player* anchor, Map const* map, std::set<uint32> const& killed)
    {
        Creature* nearest = nullptr;
        for (BotEncounter::Policy const& policy : BotEncounter::Policies())
        {
            if (policy.MapId != map->GetId())
                continue;
            if (std::any_of(policy.BossEntries.begin(), policy.BossEntries.end(), [&](uint32 entry) { return killed.count(entry) != 0; }))
                continue;
            for (uint32 const entry : policy.BossEntries)
                if (Creature* const boss = anchor->FindNearestCreature(entry, BOT_PULL_PLAN_SEARCH_YD, true))
                    if (boss->AI() && dynamic_cast<ScriptedPullTimeline const*>(boss->AI())
                        && (!nearest || anchor->GetDistance(boss) < anchor->GetDistance(nearest)))
                        nearest = boss;
        }
        return nearest;
    }

    BotPullPlan::EntryKind EntryKindOf(BotOrder::OrderKind kind)
    {
        switch (kind)
        {
            case BotOrder::OrderKind::Kick: return BotPullPlan::EntryKind::Kick;
            case BotOrder::OrderKind::GroupCooldown: return BotPullPlan::EntryKind::GroupCooldown;
            case BotOrder::OrderKind::External: return BotPullPlan::EntryKind::External;
            case BotOrder::OrderKind::Soak: return BotPullPlan::EntryKind::Soak;
            case BotOrder::OrderKind::WalkOut: return BotPullPlan::EntryKind::WalkOut;
            case BotOrder::OrderKind::Stand: return BotPullPlan::EntryKind::Stand;
            case BotOrder::OrderKind::Spread: return BotPullPlan::EntryKind::Spread;
            case BotOrder::OrderKind::Stack: return BotPullPlan::EntryKind::Stack;
            case BotOrder::OrderKind::Lust: return BotPullPlan::EntryKind::Lust;
            default: return BotPullPlan::EntryKind::Target;
        }
    }

    bool Damaging(SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_HEALTH_LEECH)
                || (effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE || effect.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH
                    || effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE_PERCENT)))
                return true;
        return false;
    }

    /// The input of one party's plan: the declared phases with their starts (seen, or projected from the boss's health
    /// fall since the pull, else from the phase lengths the script expects), the casts of every phase from the current one
    /// with the policy's rules on them, and the members.
    BotPullPlan::Input ReadInput(BotInstanceController& controller, BotPullPlanBoard::Party const& party, ObjectGuid partyGuid,
        Creature* boss, Members const& members, uint32 nowRel, std::string const& reason)
    {
        ScriptedPullTimeline const* const timeline = dynamic_cast<ScriptedPullTimeline const*>(boss->AI());
        BotEncounter::Policy const* const policy = PolicyOfBoss(boss->GetMapId(), boss->GetEntry());
        std::vector<ScriptedPullTimeline::PlannedPhase> phases;
        std::vector<ScriptedPullTimeline::PlannedCast> casts;
        timeline->GetPullTimeline(phases, casts);

        BotPullPlan::Input in;
        in.Party = partyGuid;
        in.Encounter = policy ? policy->DungeonEncounterId : 0;
        in.Boss = boss->GetEntry();
        in.Version = party.Has ? party.Plan.Version + 1 : 1;
        in.Reason = reason;
        in.NowMs = party.Engaged ? nowRel : 0;
        in.Phase = party.Engaged ? party.Phase : 0;
        in.Excluded = party.Excluded;
        in.LustSpent = party.LustSpent;

        uint32 prevStart = 0;
        uint32 prevExpected = 0;
        for (std::size_t i = 0; i < phases.size(); ++i)
        {
            ScriptedPullTimeline::PlannedPhase const& declared = phases[i];
            BotPullPlan::PhaseDef phase;
            phase.Id = declared.Id;
            phase.Name = declared.Name;
            phase.TargetOrder = declared.TargetOrder;
            if (auto const seen = party.PhaseSeen.find(declared.Id); seen != party.PhaseSeen.end())
            {
                phase.StartMs = seen->second;
                phase.Seen = true;
            }
            else if (declared.Start == ScriptedPullTimeline::PhaseStart::Pull)
                phase.StartMs = 0;
            else
            {
                phase.StartMs = prevStart + prevExpected;
                // A health threshold of the phase being fought: its start projected from the boss's fall since the phase began.
                if (declared.Start == ScriptedPullTimeline::PhaseStart::HealthPct && party.Engaged && i > 0
                    && party.Phase == phases[i - 1].Id && nowRel > prevStart + 5000)
                {
                    float const fallen = 100.0f - boss->GetHealthPct();
                    float const left = boss->GetHealthPct() - declared.StartHealthPct;
                    if (fallen > 1.0f && left > 0.0f)
                        phase.StartMs = nowRel + uint32(left / (fallen / float(nowRel - prevStart)));
                }
                phase.StartMs = std::max({ phase.StartMs, prevStart, in.NowMs });
            }
            prevStart = phase.StartMs;
            prevExpected = uint32(declared.ExpectedMs.count());
            in.Phases.push_back(phase);
        }
        for (std::size_t i = 0; i < in.Phases.size(); ++i)
            in.Phases[i].LengthMs = i + 1 < in.Phases.size() && in.Phases[i + 1].StartMs > in.Phases[i].StartMs
                ? in.Phases[i + 1].StartMs - in.Phases[i].StartMs : uint32(phases[i].ExpectedMs.count());

        Difficulty const difficulty = boss->GetMap()->GetDifficultyID();
        for (ScriptedPullTimeline::PlannedCast const& declared : casts)
        {
            auto const phase = std::find_if(in.Phases.begin(), in.Phases.end(), [&](BotPullPlan::PhaseDef const& p) { return p.Id == declared.Phase; });
            if (phase == in.Phases.end())
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(declared.SpellId, difficulty);
            if (!info)
                continue;
            std::vector<uint32> repeats;
            for (Milliseconds const repeat : declared.Repeats)
                repeats.push_back(uint32(repeat.count()));
            for (uint32 const at : BotPullPlan::Expand(uint32(declared.First.count()), repeats, phase->LengthMs))
            {
                BotPullPlan::CastDef cast;
                cast.Phase = declared.Phase;
                cast.Spell = declared.SpellId;
                cast.CasterEntry = declared.CasterEntry ? declared.CasterEntry : boss->GetEntry();
                cast.PhaseMs = at;
                cast.CastMs = uint32(std::max<int32>(0, info->CalcCastTime()));
                cast.Interruptible = cast.CastMs > 0 && members.Anchor && info->CanBeInterrupted(members.Anchor, boss);
                cast.Damaging = Damaging(info);
                if (policy)
                {
                    for (BotEncounter::RaidCooldownRule const& rule : policy->RaidCooldowns)
                        if (rule.CastSpell == declared.SpellId)
                        {
                            cast.RaidCooldown = true;
                            cast.WindowFromMs = rule.FromMs;
                            cast.WindowToMs = rule.ToMs;
                        }
                    // A soak at an areatrigger is planned as its window only: its soaker is the soak planner's once the
                    // areatrigger forms (`AssignSoaks` passes over it).
                    for (BotEncounter::SoakRule const& rule : policy->Soaks)
                        if (rule.CastSpell == declared.SpellId && (!rule.CasterEntry || rule.CasterEntry == cast.CasterEntry))
                        {
                            cast.Soak = true;
                            cast.Soakers = rule.Soakers;
                        }
                    // An aura that lands an area round its bearer on expiry, as the position planner reads it: a spread
                    // (or a stack, for a shared area) window.
                    if (BotHazard::SpellAreaRow const* const row = BotHazard::CarriedAreaRowOf(declared.SpellId))
                        if (!row->GatherEntry && policy->Carried.Aura != row->TriggerSpellId)
                        {
                            SpellInfo const* const area = sSpellMgr->GetSpellInfo(row->AreaSpellId, DIFFICULTY_NONE);
                            if (area && area->HasAttribute(SPELL_ATTR0_CU_SHARE_DAMAGE))
                                cast.StackAura = true;
                            else
                                cast.SpreadAura = true;
                        }
                    for (BotEncounter::WalkOutRule const& rule : policy->WalkOuts)
                        if (rule.CastSpell == declared.SpellId && (!rule.CasterEntry || rule.CasterEntry == cast.CasterEntry))
                            cast.WalkOut = true;
                }
                in.Casts.push_back(cast);
            }
        }

        BotKickBoard const& kicks = controller.KickBoard();
        for (Player* const player : members.All)
        {
            BotPullPlan::MemberDef member;
            member.Guid = player->GetGUID();
            member.Name = player->GetName();
            member.Alive = player->IsAlive() && !party.Dead.count(player->GetGUID());
            if (sBotLfgMgr->IsPartyTank(player))
                member.RoleOf = BotPullPlan::Role::Tank;
            else if (sBotRotationMgr->IsPartyHealer(player))
                member.RoleOf = BotPullPlan::Role::Healer;
            else if (sBotMgr->IsBotLoggedIn(player->GetGUID()))
                switch (BotAI::ResolveCombatPosture(player))
                {
                    case BotAI::CombatPosture::Melee: member.RoleOf = BotPullPlan::Role::Melee; break;
                    case BotAI::CombatPosture::Healer: member.RoleOf = BotPullPlan::Role::Healer; break;
                    default: member.RoleOf = BotPullPlan::Role::Ranged; break;
                }
            else
                member.RoleOf = sBotRotationMgr->IsPartyHealer(player) ? BotPullPlan::Role::Healer : BotPullPlan::Role::Ranged;
            if (sBotMgr->IsBotLoggedIn(player->GetGUID()))
            {
                uint32 left = 0, recovery = 0;
                if (SpellInfo const* const kick = sBotRotationMgr->KickSpellOf(player, left, recovery))
                {
                    member.Kick = { kick->Id, recovery, left };
                    auto const rank = kicks.InterruptRank.find(player->GetGUID());
                    member.KickRank = rank != kicks.InterruptRank.end() ? rank->second : uint8(0xFE);
                }
                std::vector<std::tuple<uint32, uint32, uint32>> abilities;
                sBotRotationMgr->RaidCooldownsOf(player, abilities);
                for (auto const& [spell, recoveryMs, readyIn] : abilities)
                    member.RaidCooldowns.push_back({ spell, recoveryMs, readyIn });
                abilities.clear();
                sBotRotationMgr->ExternalsOf(player, abilities);
                for (auto const& [spell, recoveryMs, readyIn] : abilities)
                    member.Externals.push_back({ spell, recoveryMs, readyIn });
                for (uint32 const lust : LustSpells)
                    if (lust != LustPetSpell && player->HasSpell(lust))
                    {
                        member.Lust = lust;
                        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(lust, DIFFICULTY_NONE))
                            if (!player->GetSpellHistory()->IsReady(info))
                                member.LustReadyInMs = uint32(std::max<int64>(1,
                                    std::chrono::duration_cast<Milliseconds>(player->GetSpellHistory()->GetRemainingCooldown(info)).count()));
                        break;
                    }
            for (uint32 const aura : ExhaustionAuras)
                member.Sated = member.Sated || player->HasAura(aura);
            }
            in.Members.push_back(std::move(member));
        }
        return in;
    }

    void EmitPlan(InstanceMap const* map, BotPullPlanBoard::Party const& party, uint32 nowRel)
    {
        BotPullPlan::Plan const& plan = party.Plan;
        std::map<std::string, uint32> counts;
        for (BotPullPlan::Entry const& entry : plan.Entries)
            ++counts[BotPullPlan::EntryKindName(entry.Kind)];
        std::string countText = "{";
        for (auto const& [kind, count] : counts)
            countText += Trinity::StringFormat("{}\"{}\":{}", countText.size() > 1 ? "," : "", kind, count);
        countText += '}';
        BotEvent("Group", "controller", "plan").By("framework").UInt("instance", map->GetInstanceId())
            .UInt("party", plan.Party.GetCounter()).UInt("encounter", plan.Encounter).UInt("boss_entry", plan.Boss)
            .UInt("version", plan.Version).Str("reason", plan.Reason).Bool("before_pull", !party.Engaged)
            .Int("at_ms", party.Engaged ? int64(nowRel) : -1).UInt("phase", plan.Phase)
            .UInt("entries", uint32(plan.Entries.size())).Json("counts", countText)
            .Json("phases", BotPullPlan::PhasesJson(plan)).Json("plan", BotPullPlan::EntriesJson(plan)).Emit();
    }

    void Replan(BotInstanceController& controller, InstanceMap* map, BotPullPlanBoard::Party& party, ObjectGuid partyGuid, Creature* boss,
        Members const& members, uint32 now, std::string const& reason)
    {
        uint32 const nowRel = party.Engaged ? now - party.PullMs : 0;
        BotPullPlan::Input const in = ReadInput(controller, party, partyGuid, boss, members, nowRel, reason);
        BotPullPlan::Plan plan = BotPullPlan::Build(in, party.Has ? &party.Plan : nullptr);
        party.Plan = std::move(plan);
        if (!party.Has)
            party.BuiltMs = now;
        party.Has = true;
        party.LastReplanMs = now;
        party.PendingReasons.clear();
        EmitPlan(map, party, nowRel);
    }

    void EmitAssign(InstanceMap const* map, ObjectGuid partyGuid, BotPullPlan::Plan const& plan, BotPullPlan::Entry const& entry,
        uint32 nowRel, char const* how)
    {
        std::string bots = "[";
        for (std::size_t i = 0; i < entry.BotNames.size(); ++i)
            bots += Trinity::StringFormat("{}\"{}\"", i ? "," : "", entry.BotNames[i]);
        bots += ']';
        BotEvent("Group", "controller", "plan_assign").By("framework").UInt("instance", map->GetInstanceId())
            .UInt("party", partyGuid.GetCounter()).UInt("version", plan.Version).UInt("entry", entry.Id)
            .Str("kind", BotPullPlan::EntryKindName(entry.Kind)).UInt("spell", entry.Spell).UInt("caster_entry", entry.CasterEntry)
            .UInt("planned_ms", entry.AtMs).UInt("at_ms", nowRel).Str("how", how).Str("bot", entry.BotName)
            .Json("bots", bots).Bool("final", entry.Assigned).Emit();
    }

    /// The soak entries of the next `BOT_PULL_PLAN_SOAK_ASSIGN_MS` get their members from where the party stands now: the
    /// circle on the member its caster holds (the cast marks its top-threat member), or round the caster; final from
    /// `BOT_PULL_PLAN_SOAK_FREEZE_MS` before the cast.
    void AssignSoaks(InstanceMap const* map, BotPullPlanBoard::Party& party, ObjectGuid partyGuid, Creature* boss, Members const& members,
        uint32 nowRel)
    {
        BotEncounter::Policy const* const policy = PolicyOfBoss(boss->GetMapId(), boss->GetEntry());
        if (!policy || policy->Soaks.empty() || !members.Anchor)
            return;
        std::vector<uint32> due;
        for (BotPullPlan::Entry const& entry : party.Plan.Entries)
            if (entry.Kind == BotPullPlan::EntryKind::Soak && !entry.Assigned && entry.AtMs > nowRel
                && entry.AtMs - nowRel <= BOT_PULL_PLAN_SOAK_ASSIGN_MS)
                due.push_back(entry.Id);
        if (due.empty())
            return;

        std::vector<BotPullPlan::SoakMember> soakMembers;
        for (Player* const player : members.All)
        {
            BotPullPlan::SoakMember member;
            member.Guid = player->GetGUID();
            member.Name = player->GetName();
            member.Bot = sBotMgr->IsBotLoggedIn(player->GetGUID());
            member.Alive = player->IsAlive();
            member.Tank = sBotLfgMgr->IsPartyTank(player);
            member.Healer = sBotRotationMgr->IsPartyHealer(player);
            member.X = player->GetPositionX();
            member.Y = player->GetPositionY();
            member.RunSpeed = player->GetSpeed(MOVE_RUN);
            soakMembers.push_back(member);
        }
        for (uint32 const id : due)
        {
            auto const entry = std::find_if(party.Plan.Entries.begin(), party.Plan.Entries.end(), [id](BotPullPlan::Entry const& e) { return e.Id == id; });
            if (entry == party.Plan.Entries.end())
                continue;
            BotEncounter::SoakRule const* rule = nullptr;
            for (BotEncounter::SoakRule const& r : policy->Soaks)
                if (r.CastSpell == entry->Spell && !r.AtAreaTrigger && (!r.CasterEntry || r.CasterEntry == entry->CasterEntry))
                    rule = &r;
            if (!rule)
                continue;
            Creature* const caster = members.Anchor->FindNearestCreature(entry->CasterEntry, BOT_PULL_PLAN_SOAK_SEARCH_YD, true);
            if (!caster)
                continue;
            BotPullPlan::SoakProjection projection;
            projection.Radius = rule->Radius;
            projection.RuleSoakers = rule->Soakers;
            projection.AtCaster = rule->AtCaster;
            projection.LandInMs = (entry->AtMs - nowRel) + (entry->EndMs > entry->AtMs ? entry->EndMs - entry->AtMs : 0);
            if (rule->AtCaster)
            {
                projection.X = caster->GetPositionX();
                projection.Y = caster->GetPositionY();
            }
            else
            {
                Unit* const victim = caster->GetVictim();
                Player* const marked = victim ? victim->ToPlayer() : nullptr;
                if (!marked || !marked->IsAlive() || std::none_of(members.All.begin(), members.All.end(), [marked](Player* p) { return p == marked; }))
                    continue;
                projection.Marked = marked->GetGUID();
                projection.X = marked->GetPositionX();
                projection.Y = marked->GetPositionY();
            }
            bool const freeze = entry->AtMs - nowRel <= BOT_PULL_PLAN_SOAK_FREEZE_MS;
            bool const first = entry->Bot.IsEmpty() && entry->Bots.empty();
            bool const changed = BotPullPlan::AssignSoak(party.Plan, id, soakMembers, projection, freeze);
            auto const after = std::find_if(party.Plan.Entries.begin(), party.Plan.Entries.end(), [id](BotPullPlan::Entry const& e) { return e.Id == id; });
            if (after != party.Plan.Entries.end() && (freeze || first) && (changed || freeze))
                EmitAssign(map, partyGuid, party.Plan, *after, nowRel, freeze ? "projected_final" : "projected");
        }
    }

    /// The kick entries of the next `BOT_PULL_PLAN_KICK_ASSIGN_MS` get the kicker that reaches the caster from where it stands
    /// now (its planned kicker while that one does); final from `BOT_PULL_PLAN_KICK_FREEZE_MS` before the cast.
    void AssignKicks(BotInstanceController& controller, InstanceMap const* map, BotPullPlanBoard::Party& party, ObjectGuid partyGuid,
        Members const& members, uint32 nowRel)
    {
        if (!members.Anchor)
            return;
        std::vector<uint32> due;
        for (BotPullPlan::Entry const& entry : party.Plan.Entries)
            if (entry.Kind == BotPullPlan::EntryKind::Kick && !entry.Assigned && entry.AtMs >= nowRel
                && entry.AtMs - nowRel <= BOT_PULL_PLAN_KICK_ASSIGN_MS)
                due.push_back(entry.Id);
        if (due.empty())
            return;
        BotKickBoard const& kicks = controller.KickBoard();
        for (uint32 const id : due)
        {
            auto const entry = std::find_if(party.Plan.Entries.begin(), party.Plan.Entries.end(), [id](BotPullPlan::Entry const& e) { return e.Id == id; });
            if (entry == party.Plan.Entries.end())
                continue;
            Creature* const caster = members.Anchor->FindNearestCreature(entry->CasterEntry, BOT_PULL_PLAN_SOAK_SEARCH_YD, true);
            if (!caster)
                continue;
            std::vector<BotPullPlan::KickCandidate> candidates;
            for (Player* const player : members.All)
            {
                if (!player->IsAlive() || !sBotMgr->IsBotLoggedIn(player->GetGUID()))
                    continue;
                uint32 left = 0, recovery = 0;
                SpellInfo const* const kick = sBotRotationMgr->KickSpellOf(player, left, recovery);
                if (!kick || caster->IsImmunedToSpell(kick, MAX_EFFECT_MASK, player))
                    continue;
                BotPullPlan::KickCandidate candidate;
                candidate.Guid = player->GetGUID();
                candidate.Name = player->GetName();
                candidate.Spell = kick->Id;
                auto const rank = kicks.InterruptRank.find(player->GetGUID());
                candidate.Rank = rank != kicks.InterruptRank.end() ? rank->second : uint8(0xFE);
                candidate.ReadyAtMs = nowRel + left;
                candidate.RecoveryMs = recovery;
                candidate.InRange = player->GetDistance(caster) <= kick->GetMaxRange(false, player) && player->IsWithinLOSInMap(caster);
                candidates.push_back(std::move(candidate));
            }
            bool const freeze = party.Engaged && entry->AtMs - nowRel <= BOT_PULL_PLAN_KICK_FREEZE_MS;
            if (BotPullPlan::AssignKick(party.Plan, id, candidates, freeze))
            {
                auto const after = std::find_if(party.Plan.Entries.begin(), party.Plan.Entries.end(), [id](BotPullPlan::Entry const& e) { return e.Id == id; });
                if (after != party.Plan.Entries.end())
                    EmitAssign(map, partyGuid, party.Plan, *after, nowRel, "reach");
            }
        }
    }

    /// A planned group cooldown or external whose member's ability will not be back by its window (spent off the plan): a
    /// re-plan reason, once per entry.
    void FindSpent(InstanceMap const* map, BotPullPlanBoard::Party& party, uint32 nowRel)
    {
        for (BotPullPlan::Entry const& entry : party.Plan.Entries)
        {
            if ((entry.Kind != BotPullPlan::EntryKind::GroupCooldown && entry.Kind != BotPullPlan::EntryKind::External)
                || entry.State != BotPullPlan::Status::Planned || entry.Bot.IsEmpty() || !entry.BotSpell || entry.AtMs <= nowRel)
                continue;
            if (!party.SpentNoted.insert(entry.Id).second)
                continue;
            Player* const player = ObjectAccessor::GetPlayer(map, entry.Bot);
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.BotSpell, DIFFICULTY_NONE);
            bool spent = false;
            if (player && info && !player->GetSpellHistory()->IsReady(info))
            {
                int64 const left = std::chrono::duration_cast<Milliseconds>(player->GetSpellHistory()->GetRemainingCooldown(info)).count();
                spent = left > int64(std::max(entry.EndMs, entry.AtMs)) - int64(nowRel);
            }
            if (spent)
                party.PendingReasons.push_back(Trinity::StringFormat("spent:{}:{}", entry.BotName, BotPullPlan::EntryKindName(entry.Kind)));
            else
                party.SpentNoted.erase(entry.Id);
        }
    }

    BotPullPlanBoard::Party* PlanOf(BotInstanceController& controller, ObjectGuid party)
    {
        BotPullPlanBoard& board = controller.PullPlanBoard();
        auto const found = board.Parties.find(party);
        if (found == board.Parties.end() || !found->second.Has)
            return nullptr;
        return &found->second;
    }

    uint32 RelOf(BotPullPlanBoard::Party const& party, uint32 atMs)
    {
        if (!party.Engaged)
            return 0;
        int64 const rel = int64(int32(atMs - party.PullMs));
        return uint32(std::max<int64>(0, rel));
    }

    void EndPlan(InstanceMap const* map, BotPullPlanBoard::Party& party, uint32 now, char const* result)
    {
        if (party.Has && party.Engaged)
        {
            uint32 planned = 0, used = 0, castsSeen = 0, casts = 0;
            for (BotPullPlan::Entry const& entry : party.Plan.Entries)
            {
                if (entry.Kind == BotPullPlan::EntryKind::Cast)
                {
                    ++casts;
                    castsSeen += entry.ActualMs >= 0 ? 1 : 0;
                    continue;
                }
                ++planned;
                used += entry.Orders ? 1 : 0;
            }
            BotEvent("Group", "controller", "plan_end").By("framework").UInt("instance", map->GetInstanceId())
                .UInt("party", party.Plan.Party.GetCounter()).UInt("encounter", party.Plan.Encounter).Str("result", result)
                .UInt("duration_ms", now - party.PullMs).UInt("versions", party.Plan.Version).UInt("entries", planned)
                .UInt("entries_used", used).UInt("casts", casts).UInt("casts_seen", castsSeen).Emit();
        }
        party = BotPullPlanBoard::Party();
    }
}

namespace BotPullPlanOrders
{
    void Update(BotInstanceController& controller, InstanceMap* map)
    {
        BotPullPlanBoard& board = controller.PullPlanBoard();
        uint32 const now = getMSTime();
        // The refusals since the last tick, by party.
        std::map<ObjectGuid, std::vector<BotOrder::Order>> refusals;
        for (BotOrder::Order& order : controller.OrderBoard().TakeRefusals())
            if (BotPullPlan::CountedKind(order.Kind))
                refusals[order.Party].push_back(std::move(order));
        if (getMSTimeDiff(board.LastPlanMs, now) < BOT_PULL_PLAN_INTERVAL_MS && refusals.empty())
            return;
        board.LastPlanMs = now;

        std::vector<ObjectGuid> const groups = controller.RunGroups();
        std::erase_if(board.Parties, [&](auto const& entry) { return std::find(groups.begin(), groups.end(), entry.first) == groups.end(); });
        for (ObjectGuid const& groupGuid : groups)
        {
            Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
            if (!group)
                continue;
            Members const members = MembersOf(group, map);
            BotPullPlanBoard::Party& party = board.Parties[groupGuid];

            Creature* boss = party.Boss.IsEmpty() ? nullptr : map->GetCreature(party.Boss);
            if (!boss)
            {
                if (party.Has)
                {
                    std::set<uint32> killed = std::move(party.Killed);
                    EndPlan(map, party, now, "boss_gone");
                    party.Killed = std::move(killed);
                }
                if (!members.Anchor || (party.SearchMs && now < party.SearchMs))
                    continue;
                party.SearchMs = now + BOT_PULL_PLAN_SEARCH_MS;
                boss = FindPlannedBoss(members.Anchor, map, party.Killed);
                if (!boss)
                    continue;
                party.Boss = boss->GetGUID();
                party.BossEntry = boss->GetEntry();
            }
            if (!boss->IsAlive())
            {
                // A killed encounter is not planned again; the run's next boss is planned as the party comes near it.
                std::set<uint32> killed = std::move(party.Killed);
                if (BotEncounter::Policy const* const policy = PolicyOfBoss(boss->GetMapId(), boss->GetEntry()))
                    killed.insert(policy->BossEntries.begin(), policy->BossEntries.end());
                killed.insert(boss->GetEntry());
                EndPlan(map, party, now, "kill");
                party.Killed = std::move(killed);
                party.SearchMs = now + BOT_PULL_PLAN_SEARCH_MS;
                continue;
            }
            ScriptedPullTimeline const* timeline = boss->AI() ? dynamic_cast<ScriptedPullTimeline const*>(boss->AI()) : nullptr;
            if (!timeline)
                continue;
            bool const engaged = boss->IsEngaged();

            if (!engaged)
            {
                if (party.Engaged)
                {
                    // The boss reset: a wipe. The next approach plans the next pull.
                    ObjectGuid const bossGuid = party.Boss;
                    uint32 const bossEntry = party.BossEntry;
                    std::set<uint32> killed = std::move(party.Killed);
                    EndPlan(map, party, now, "wipe");
                    party.Boss = bossGuid;
                    party.BossEntry = bossEntry;
                    party.Killed = std::move(killed);
                    continue;
                }
                // A party walking past one planned boss to another plans the encounter it comes nearer.
                if (members.Anchor && now >= party.SearchMs)
                {
                    party.SearchMs = now + BOT_PULL_PLAN_SEARCH_MS;
                    Creature* const nearer = FindPlannedBoss(members.Anchor, map, party.Killed);
                    if (nearer && PolicyOfBoss(nearer->GetMapId(), nearer->GetEntry()) != PolicyOfBoss(boss->GetMapId(), boss->GetEntry()))
                    {
                        std::set<uint32> killed = std::move(party.Killed);
                        party = BotPullPlanBoard::Party();
                        party.Killed = std::move(killed);
                        party.SearchMs = now + BOT_PULL_PLAN_SEARCH_MS;
                        party.Boss = nearer->GetGUID();
                        party.BossEntry = nearer->GetEntry();
                        boss = nearer;
                        timeline = dynamic_cast<ScriptedPullTimeline const*>(boss->AI());
                        if (!timeline || boss->IsEngaged())
                            continue;
                    }
                }
                // Before the pull: the plan is written once the party is near, and again when a member dies meanwhile.
                std::vector<std::string> deaths;
                for (Player* const member : members.All)
                    if (!member->IsAlive() && party.Dead.insert(member->GetGUID()).second)
                        deaths.push_back(member->GetName());
                    else if (member->IsAlive())
                        party.Dead.erase(member->GetGUID());
                if (!party.Has)
                    Replan(controller, map, party, groupGuid, boss, members, now, "pull");
                else if (!deaths.empty())
                    for (std::string const& name : deaths)
                        Replan(controller, map, party, groupGuid, boss, members, now, "death:" + name);
                AssignKicks(controller, map, party, groupGuid, members, 0);
                continue;
            }

            if (!party.Engaged)
            {
                party.Engaged = true;
                party.PullMs = now;
                party.Phase = timeline->CurrentPullPhase();
                party.PhaseSeen[party.Phase] = 0;
                bool const before = party.Has;
                if (!party.Has)
                    Replan(controller, map, party, groupGuid, boss, members, now, "pull_late");
                for (BotPullPlan::PhaseDef& phase : party.Plan.Phases)
                    if (phase.Id == party.Phase)
                    {
                        phase.StartMs = 0;
                        phase.Seen = true;
                    }
                BotEvent("Group", "controller", "plan_pull").By("framework").UInt("instance", map->GetInstanceId())
                    .UInt("party", groupGuid.GetCounter()).UInt("encounter", party.Plan.Encounter).UInt("version", party.Plan.Version)
                    .Bool("planned_before", before).UInt("built_before_ms", before ? now - party.BuiltMs : 0).Emit();
            }
            uint32 const nowRel = now - party.PullMs;

            // Bloodlust seen on the raid: the lust entry takes its time.
            if (!party.LustSpent)
                for (Player* const member : members.All)
                {
                    bool lusted = false;
                    for (uint32 const lust : LustSpells)
                        lusted = lusted || member->HasAura(lust);
                    if (!lusted)
                        continue;
                    party.LustSpent = true;
                    for (BotPullPlan::Entry& entry : party.Plan.Entries)
                        if (entry.Kind == BotPullPlan::EntryKind::Lust && entry.ActualMs < 0)
                        {
                            entry.ActualMs = nowRel;
                            BotEvent("Group", "controller", "plan_actual").By("framework").UInt("instance", map->GetInstanceId())
                                .UInt("party", groupGuid.GetCounter()).UInt("entry", entry.Id).Str("kind", "lust")
                                .UInt("spell", entry.BotSpell).Str("bot", entry.BotName).UInt("planned_ms", entry.AtMs).UInt("actual_ms", nowRel)
                                .Str("seen_on", member->GetName()).Emit();
                        }
                    break;
                }

            uint8 const phase = timeline->CurrentPullPhase();
            if (phase && phase != party.Phase)
            {
                party.Phase = phase;
                party.PhaseSeen[phase] = nowRel;
                Replan(controller, map, party, groupGuid, boss, members, now, Trinity::StringFormat("phase:{}", phase));
            }

            // A death re-plans at once, one plan per death: the deaths reported by the bots' death edge (a member a battle
            // resurrection brought back before this tick is planned as it stands now), then the members seen dead.
            for (ObjectGuid const& guid : party.DeathsSeen)
            {
                auto const member = std::find_if(members.All.begin(), members.All.end(), [&guid](Player* p) { return p->GetGUID() == guid; });
                if (member == members.All.end() || party.Dead.count(guid))
                    continue;
                if (!(*member)->IsAlive())
                    party.Dead.insert(guid);
                Replan(controller, map, party, groupGuid, boss, members, now, "death:" + (*member)->GetName());
            }
            party.DeathsSeen.clear();
            for (Player* const member : members.All)
            {
                if (member->IsAlive())
                {
                    party.Dead.erase(member->GetGUID());
                    continue;
                }
                if (!party.Dead.insert(member->GetGUID()).second)
                    continue;
                Replan(controller, map, party, groupGuid, boss, members, now, "death:" + member->GetName());
            }

            // A refusal leaves its bot out of its kind's entries for a while; a refusal of an order its plan entry gave that
            // bot re-plans (the re-plans throttled), another changes no entry.
            if (auto const refused = refusals.find(groupGuid); refused != refusals.end())
                for (BotOrder::Order const& order : refused->second)
                {
                    // The tank lane's orders follow the boss's tank, not a plan entry.
                    if (order.Kind == BotOrder::OrderKind::Tank)
                        continue;
                    party.Excluded.push_back({ order.Bot, EntryKindOf(order.Kind), nowRel + BOT_PULL_PLAN_REFUSAL_EXCLUDE_MS });
                    if (order.PlanEntry && !order.PlanSameBot)
                        continue;
                    party.PendingReasons.push_back(Trinity::StringFormat("refusal:{}:{}:{}", order.BotName, BotOrder::KindName(order.Kind),
                        BotOrder::ReasonName(order.Why)));
                }
            std::erase_if(party.Excluded, [nowRel](BotPullPlan::Input::Exclusion const& e) { return e.UntilMs <= nowRel; });
            FindSpent(map, party, nowRel);
            if (!party.PendingReasons.empty() && getMSTimeDiff(party.LastReplanMs, now) >= BOT_PULL_PLAN_REFUSAL_REPLAN_MS)
            {
                std::string reason = party.PendingReasons.front();
                if (party.PendingReasons.size() > 1)
                    reason += Trinity::StringFormat(" (+{})", party.PendingReasons.size() - 1);
                Replan(controller, map, party, groupGuid, boss, members, now, reason);
            }
            AssignSoaks(map, party, groupGuid, boss, members, nowRel);
            AssignKicks(controller, map, party, groupGuid, members, nowRel);
        }
    }

    void Link(BotInstanceController& controller, BotOrder::Order& order)
    {
        if (order.Kind == BotOrder::OrderKind::Tank)
            return;
        BotPullPlanBoard& board = controller.PullPlanBoard();
        auto const found = board.Parties.find(order.Party);
        if (found == board.Parties.end() || !found->second.Has)
            return;
        BotPullPlanBoard::Party& party = found->second;
        BotPullPlan::OrderRef ref;
        ref.Kind = order.Kind;
        ref.Bot = order.Bot;
        ref.AtMs = party.Engaged ? getMSTime() - party.PullMs : 0;
        ref.Phase = party.Engaged ? party.Phase : (party.Plan.Phases.empty() ? 0 : party.Plan.Phases.front().Id);
        switch (order.Kind)
        {
            case BotOrder::OrderKind::Kick:
                ref.Spell = order.Spell;
                ref.TargetEntry = order.TargetEntry;
                break;
            case BotOrder::OrderKind::GroupCooldown:
                ref.Spell = order.Cooldown.Window == BotOrder::WindowKind::RaidCooldown ? order.Cooldown.DriverSpell : 0;
                break;
            case BotOrder::OrderKind::Soak:
            case BotOrder::OrderKind::WalkOut:
            case BotOrder::OrderKind::Spread:
            case BotOrder::OrderKind::Stack:
                ref.Spell = order.Spell;
                break;
            case BotOrder::OrderKind::Stand:
                ref.Role = order.Position.Role;
                break;
            case BotOrder::OrderKind::Target:
                ref.TargetEntry = order.TargetEntry;
                break;
            default:
                break;
        }
        order.PlanVersion = party.Plan.Version;
        order.PlanEntry = BotPullPlan::Match(party.Plan, ref, order.PlanSameBot);
    }

    void NoteCastStart(Spell const* spell)
    {
        Creature const* const caster = spell && spell->GetCaster() ? spell->GetCaster()->ToCreature() : nullptr;
        if (!caster || caster->IsControlledByPlayer() || !caster->GetMap()->IsDungeon())
            return;
        BotControllerRef const controller = BotControllerRef::OfObject(caster);
        if (!controller)
            return;
        BotPullPlanBoard& board = controller->PullPlanBoard();
        uint32 const now = getMSTime();
        for (auto& [partyGuid, party] : board.Parties)
        {
            if (!party.Has || !party.Engaged)
                continue;
            uint32 const nowRel = now - party.PullMs;
            uint32 const id = BotPullPlan::NoteCast(party.Plan, spell->GetSpellInfo()->Id, caster->GetEntry(), nowRel);
            if (!id)
                continue;
            auto const entry = std::find_if(party.Plan.Entries.begin(), party.Plan.Entries.end(), [id](BotPullPlan::Entry const& e) { return e.Id == id; });
            if (entry == party.Plan.Entries.end())
                continue;
            auto const phaseStart = party.PhaseSeen.find(entry->Phase);
            int32 const shift = [&]
            {
                auto const s = party.Plan.Shifts.find({ entry->Phase, entry->CasterEntry, entry->Spell });
                return s != party.Plan.Shifts.end() ? s->second : 0;
            }();
            BotEvent("Group", "controller", "plan_actual").By("framework").UInt("instance", caster->GetInstanceId())
                .UInt("party", partyGuid.GetCounter()).UInt("entry", id).Str("kind", "cast").UInt("spell", entry->Spell)
                .UInt("caster_entry", caster->GetEntry()).UInt("phase", entry->Phase).UInt("planned_ms", entry->AtMs)
                .UInt("actual_ms", nowRel).UInt("phase_planned_ms", entry->PhaseMs)
                .Int("phase_actual_ms", phaseStart != party.PhaseSeen.end() ? int64(nowRel) - int64(phaseStart->second) : -1)
                .Int("shift_ms", shift).UInt("plan_version", party.Plan.Version).Emit();
        }

        // A walk-out cast: its target is the member the boss picked to walk out, named in the plan as the cast begins.
        BotEncounter::Policy const* const policy = PolicyOfCaster(caster);
        if (!policy)
            return;
        bool walkOut = false;
        for (BotEncounter::WalkOutRule const& rule : policy->WalkOuts)
            if (rule.CastSpell == spell->GetSpellInfo()->Id && (!rule.CasterEntry || rule.CasterEntry == caster->GetEntry()))
                walkOut = true;
        Unit* const targetUnit = walkOut ? spell->m_targets.GetUnitTarget() : nullptr;
        Player* const target = targetUnit ? targetUnit->ToPlayer() : nullptr;
        if (!target || !target->GetGroup())
            return;
        auto const found = board.Parties.find(target->GetGroup()->GetGUID());
        if (found == board.Parties.end() || !found->second.Has || !found->second.Engaged)
            return;
        BotPullPlanBoard::Party& party = found->second;
        uint32 const nowRel = now - party.PullMs;
        uint32 const id = BotPullPlan::AssignWalkOut(party.Plan, spell->GetSpellInfo()->Id, caster->GetEntry(), nowRel, target->GetGUID(),
            target->GetName());
        if (!id)
            return;
        auto const entry = std::find_if(party.Plan.Entries.begin(), party.Plan.Entries.end(), [id](BotPullPlan::Entry const& e) { return e.Id == id; });
        if (entry != party.Plan.Entries.end())
            EmitAssign(static_cast<InstanceMap const*>(caster->GetMap()), found->first, party.Plan, *entry, nowRel, "cast_target");
    }

    void NoteDeath(Player* member)
    {
        if (!member || !member->GetGroup() || !member->GetMap() || !member->GetMap()->IsDungeon())
            return;
        BotControllerRef const controller = BotControllerRef::OfObject(member);
        if (!controller)
            return;
        BotPullPlanBoard& board = controller->PullPlanBoard();
        auto const found = board.Parties.find(member->GetGroup()->GetGUID());
        if (found == board.Parties.end() || !found->second.Has || !found->second.Engaged)
            return;
        found->second.DeathsSeen.push_back(member->GetGUID());
    }

    ObjectGuid PlannedBot(BotInstanceController& controller, ObjectGuid partyGuid, BotPullPlan::EntryKind kind, uint32 spell,
        uint32 casterEntry, uint32 atMs, uint32* botSpell)
    {
        if (botSpell)
            *botSpell = 0;
        BotPullPlanBoard::Party const* const party = PlanOf(controller, partyGuid);
        if (!party)
            return ObjectGuid::Empty;
        BotPullPlan::Entry const* const entry = BotPullPlan::Assignee(party->Plan, kind, spell, casterEntry, RelOf(*party, atMs));
        if (!entry)
            return ObjectGuid::Empty;
        if (botSpell)
            *botSpell = entry->BotSpell;
        return entry->Bot;
    }

    std::vector<ObjectGuid> PlannedSoakers(BotInstanceController& controller, ObjectGuid partyGuid, uint32 spell, uint32 casterEntry, uint32 atMs)
    {
        std::vector<ObjectGuid> out;
        BotPullPlanBoard::Party const* const party = PlanOf(controller, partyGuid);
        if (!party)
            return out;
        BotPullPlan::Entry const* const entry = BotPullPlan::Assignee(party->Plan, BotPullPlan::EntryKind::Soak, spell, casterEntry,
            RelOf(*party, atMs));
        if (!entry)
            return out;
        if (!entry->Bot.IsEmpty())
            out.push_back(entry->Bot);
        out.insert(out.end(), entry->Bots.begin(), entry->Bots.end());
        return out;
    }
}
