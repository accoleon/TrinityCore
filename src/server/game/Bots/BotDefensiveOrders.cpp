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

#include "BotDefensiveOrders.h"
#include "BotDefensiveAura.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include <algorithm>

namespace
{
    using namespace BotRotationDetail;
    namespace Value = BotDefensiveValue;

    // One that is back sooner is part of the rotation, one that takes longer waits for a death that is near.
    constexpr uint32 LEAST_RECOVERY_MS = 10000;
    constexpr uint32 MOST_RECOVERY_MS = 240000;
    // What takes off less than this is no defensive.
    constexpr float LEAST_SHARE = 0.095f;
    // A changed reason to keep one back is reported this often at most.
    constexpr uint32 HELD_REPORT_MS = 2000;
    // A plan older than this decides nothing.
    constexpr uint32 PLAN_FRESH_MS = 1000;
    // An attacker still on its way counts when it arrives within this.
    constexpr uint32 ARRIVES_MS = Value::WEIGHED_MS;
    // More maximum health where a script sets the amount.
    constexpr float SCRIPTED_HEALTH_PCT = 30.0f;

    /// What the aura of \a spell takes off by its client data and the talents of \a bot; nothing for an immunity, which its own rules keep, and for an aura that is
    /// pressed for its attack.
    Value::Effect EffectOf(Player const* bot, uint32 spell)
    {
        Value::Effect effect;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(BotDefensiveAura::Of(spell), DIFFICULTY_NONE);
        if (!info || info->HasAura(SPELL_AURA_SCHOOL_IMMUNITY) || info->HasAura(SPELL_AURA_MOD_ATTACKER_SPELL_HIT_CHANCE) || info->HasAura(SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE)
            || info->HasAreaAuraEffect())
            return effect;
        for (SpellEffectInfo const& part : info->GetEffects())
            if (part.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE) && part.CalcValue(bot) > 0)
                return effect;
        for (SpellEffectInfo const& part : info->GetEffects())
        {
            if (!part.IsAura())
                continue;
            float const amount = float(part.CalcValue(bot));
            switch (part.ApplyAuraName)
            {
                case SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN:
                    if (-amount / 100.0f > effect.Share)
                    {
                        effect.Share = std::min(1.0f, -amount / 100.0f);
                        effect.Schools = uint32(part.MiscValue);
                    }
                    break;
                case SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE:
                case SPELL_AURA_MOD_CREATURE_AOE_DAMAGE_AVOIDANCE:
                    effect.AreaShare = std::max(effect.AreaShare, std::min(1.0f, -amount / 100.0f));
                    break;
                case SPELL_AURA_MOD_DODGE_PERCENT:
                case SPELL_AURA_MOD_PARRY_PERCENT:
                    effect.MeleeShare = std::max(effect.MeleeShare, std::min(1.0f, amount / 100.0f));
                    break;
                case SPELL_AURA_SCHOOL_ABSORB:
                    if (float const absorbPct = BotDefensiveAura::AbsorbPct(spell); absorbPct > 0.0f)
                    {
                        effect.AbsorbPct = absorbPct;
                        effect.AbsorbSchools = uint32(part.MiscValue);
                    }
                    break;
                case SPELL_AURA_MOD_INCREASE_HEALTH:
                case SPELL_AURA_MOD_INCREASE_HEALTH_2:
                case SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT:
                {
                    float const more = part.ApplyAuraName == SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT && amount > 0.0f ? amount : SCRIPTED_HEALTH_PCT;
                    effect.HealthShare = std::max(effect.HealthShare, more / (100.0f + more));
                    break;
                }
                default:
                    break;
            }
        }
        // A few percent beside what the aura is pressed for make no defensive of it.
        if (std::max({ effect.Share, effect.AreaShare, effect.MeleeShare, effect.HealthShare }) < LEAST_SHARE && effect.AbsorbPct <= 0.0f)
            return Value::Effect();
        return effect;
    }

    /// The defensives \a program casts on the bot itself that the value rule decides on, by what their data takes off. What answers a tank's
    /// declared hits is its mitigation, and a group cooldown or an external is another plan's.
    std::vector<uint32> ScopeOf(Player* bot, BotRotationDsl::Program const& program)
    {
        std::vector<uint32> const mitigation = TankHitSpellsOf(program);
        std::vector<std::tuple<uint32, uint32, uint32>> others;
        sBotRotationMgr->ExternalsOf(bot, others);
        sBotRotationMgr->RaidCooldownsOf(bot, others);
        std::vector<uint32> out;
        for (BotRotationDsl::Rule const& rule : program.Rules())
        {
            uint32 const spell = rule.Action.SpellId;
            if (rule.Action.Kind != BotRotationDsl::ActionKind::Cast || !spell || rule.Action.TargetExpr
                || (rule.Action.Target != BotRotationDsl::TargetKind::None && rule.Action.Target != BotRotationDsl::TargetKind::Self)
                || std::find(out.begin(), out.end(), spell) != out.end() || !bot->HasSpell(spell))
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
            // A form or a stance carries small reductions and has no cooldown: the bot stands in it.
            if (!info || (!info->ChargeCategoryId && ModifiedCooldownMs(info, bot) <= LEAST_RECOVERY_MS))
                continue;
            uint32 const recoveryMs = SpellRecoveryMs(info, bot);
            if (recoveryMs <= LEAST_RECOVERY_MS || recoveryMs >= MOST_RECOVERY_MS || !EffectOf(bot, spell).Any()
                || std::find(mitigation.begin(), mitigation.end(), spell) != mitigation.end()
                || std::any_of(others.begin(), others.end(), [&](auto const& one) { return std::get<0>(one) == spell; }))
                continue;
            out.push_back(spell);
        }
        return out;
    }

    /// The cast of \a entry is taken by a living kicker: the controller holds an open order on it.
    bool KickOrdered(BotInstanceController& controller, Player const* player, BotTimeline::Entry const& entry)
    {
        if (!entry.SpellId || !entry.Interruptible)
            return false;
        for (BotKickPlan::Order const& order : controller.KickLane().Orders())
            if (order.Target == entry.Caster && order.Spell == entry.SpellId && BotKickPlan::IsOpen(order.State))
                if (Player const* const kicker = ObjectAccessor::GetPlayer(*player, order.Bot); kicker && kicker->IsAlive())
                    return true;
        return false;
    }

    /// What \a list expects at \a member from now on, ages of \a ageMs counted. The creatures on their way to \a player count with
    /// \a arrivals alone, a cast a kicker has the order for with \a kicked alone.
    Value::Outlook OutlookOf(BotInstanceController& controller, Player const* player, BotTimeline::List const& list, BotTimeline::Member const& member, uint32 ageMs,
        bool arrivals, bool kicked)
    {
        Value::Outlook out;
        float const pct = 100.0f / float(std::max<uint64>(1, member.MaxHealth));
        out.HorizonMs = sBotTimeline->HorizonMs() > ageMs ? sBotTimeline->HorizonMs() - ageMs : 0;
        for (BotTimeline::PathEvent const& event : member.Events)
        {
            if (event.Kind != 0 || event.Ms < ageMs || event.Amount <= 0.0f)
                continue;
            BotTimeline::Entry const* const entry = event.Entry >= 0 && uint32(event.Entry) < list.Entries.size() ? &list.Entries[uint32(event.Entry)] : nullptr;
            if (entry && !kicked && KickOrdered(controller, player, *entry))
                continue;
            bool const melee = entry && !entry->SpellId;
            Value::Incoming hit{ event.Ms - ageMs, event.Amount * pct, melee ? 1u : entry ? entry->SchoolMask : Value::ALL_SCHOOLS, melee, entry && entry->AreaHit };
            // Damage already on the member ticks on; a cast is not known to come again.
            if (!entry)
                out.Streams.push_back({ 0, hit.Pct * 1000.0f / float(std::max<uint32>(1000, sBotTimeline->HorizonMs())), hit.Schools, false, false });
            out.Hits.push_back(hit);
        }
        for (BotTimeline::Entry const& entry : list.Entries)
        {
            if (entry.SpellId || !entry.IntervalMs)
                continue;
            for (BotTimeline::Target const& target : entry.Targets)
            {
                if (target.Member != member.Guid || target.HitUnreduced <= 0.0f)
                    continue;
                float const swing = target.HitUnreduced * pct;
                // A creature on its way swings from its arrival on: the pack that closes at the stand is ahead of the first blow.
                if (!entry.InRange)
                {
                    if (!arrivals || !entry.ArriveMs || entry.ArriveMs > ARRIVES_MS + ageMs)
                        continue;
                    for (uint32 at = std::max(entry.ArriveMs, ageMs); at < ageMs + out.HorizonMs; at += entry.IntervalMs)
                        out.Hits.push_back({ at - ageMs, swing * target.Taken.At(at), 1, true, false });
                }
                out.Streams.push_back({ 0, swing * target.Taken.At(sBotTimeline->HorizonMs()) * 1000.0f / float(entry.IntervalMs), 1, true, false });
            }
        }
        return out;
    }
}

void BotDefensiveOrders::PlanMember(BotInstanceController& controller, Player* player, BotDefensivePlan::Member& member, float fightLeftSec, uint32 nowMs)
{
    MemberState& state = controller.ResourceBoard().Worth.Members[player->GetGUID()];
    float const healthPct = player->GetHealthPct();
    std::erase_if(state.Losses, [&](std::pair<uint32, float> const& loss) { return nowMs - loss.first > Value::LOST_MS; });
    if (state.HealthPct > healthPct && nowMs - state.PlannedMs <= PLAN_FRESH_MS)
        state.Losses.emplace_back(nowMs, state.HealthPct - healthPct);
    state.HealthPct = healthPct;
    state.PlannedMs = nowMs;
    state.Open = false;
    BotRotationDsl::Program const* const program = RotationProgramOf(player);
    if (!program || !player->IsAlive() || !player->IsInCombat())
    {
        state.Decides.clear();
        state.Spell = 0;
        return;
    }
    state.Decides = ScopeOf(player, *program);
    BotTimeline::ListPtr list;
    BotTimeline::View const view = sBotRotationMgr->TimelineViewOf(player, nullptr, &list);
    auto const projected = list ? std::find_if(list->Members.begin(), list->Members.end(), [&](BotTimeline::Member const& one) { return one.Guid == player->GetGUID(); })
        : std::vector<BotTimeline::Member>::const_iterator();
    if (!list || !view.Present || projected == list->Members.end())
    {
        // Nothing is known of what comes: the rows' own conditions decide.
        state.Decides.clear();
        state.Spell = 0;
        return;
    }

    // A pack that chases a tank on the move does not reach it, and what walks at another member is the tank's to take.
    bool const tank = sBotLfgMgr->IsPartyTank(player);
    Value::Outlook outlook = OutlookOf(controller, player, *list, *projected, nowMs - list->BuiltMs, tank && !player->isMoving(), false);
    if (fightLeftSec >= 0.0f)
        outlook.EndMs = std::max<uint32>(uint32(fightLeftSec * 1000.0f), outlook.HorizonMs);
    // A creature that walks at any other member strikes it unless the tank takes it: that is a danger, and no measure of the stretch.
    Value::Outlook const near = OutlookOf(controller, player, *list, *projected, nowMs - list->BuiltMs, !tank || !player->isMoving(), false);
    Value::Outlook const worst = OutlookOf(controller, player, *list, *projected, nowMs - list->BuiltMs, true, true);
    float const lossPct = Value::LossPct(outlook, 0, Value::WEIGHED_MS);
    if (lossPct > 0.0f && nowMs - state.SampledMs >= Value::SAMPLE_MS)
    {
        state.Track.Add(lossPct);
        state.SampledMs = nowMs;
    }

    BotRotationMgr::HealProjection projection;
    sBotRotationMgr->ProjectedHealthPct(player, player, &projection, 0, false);
    Value::Facts facts;
    facts.HealthPct = healthPct;
    for (auto const& [atMs, pct] : state.Losses)
        facts.LostPct += pct;
    facts.HealPctPerSec = projection.HealRatePctPerSec;
    facts.Tank = tank;
    bool const dies = DiesWithout(player);
    facts.Deadly = dies;
    facts.Covered = member.CoveredUntilMs && BotOrder::Diff(member.CoveredUntilMs, nowMs) > int64(Value::CHAIN_MS);
    facts.Endangered = Value::InDanger(facts, near);
    state.Open = dies || facts.Endangered || Value::BlowAhead(facts, worst);
    // A member in danger presses for all that may reach it, at the rate it loses health now at least.
    if (facts.Endangered)
    {
        uint32 const endMs = outlook.EndMs;
        outlook = Value::WithFelt(near, facts.LostPct);
        outlook.EndMs = endMs;
    }

    std::vector<Value::Effect> options;
    std::vector<BotDefensivePlan::Defensive> ready;
    for (BotDefensivePlan::Defensive const& own : OwnDefensivesOf(player, state.Decides, nowMs))
    {
        Value::Effect effect = EffectOf(player, own.Spell);
        effect.DurationMs = own.DurationMs;
        effect.RecoveryMs = own.RecoveryMs;
        for (BotDefensivePlan::Defensive& listed : member.Defensives)
            if (listed.Spell == own.Spell)
            {
                listed.WorthPct = Value::WorthPct(outlook, effect);
                listed.BarPct = Value::BarPct(effect, state.Track, tank);
            }
        // An absorb is spent by what it takes: it leaves the member open to the next stretch.
        if (own.StandsUntilMs)
            facts.Covered = facts.Covered || (effect.AbsorbPct <= 0.0f && BotOrder::Diff(own.StandsUntilMs, nowMs) > int64(Value::CHAIN_MS));
        else if (!own.ReadyInMs && !BotDefensivePlan::KeptForFight(own.Spell, member.Fight, nowMs, BotDefensivePlan::Config().LeadMs))
        {
            options.push_back(effect);
            ready.push_back(own);
        }
    }
    Value::Verdict verdict = Value::Verdict::NoneReady;
    std::optional<Value::Choice> const choice = Value::Choose(facts, outlook, options, state.Track, &verdict);
    uint32 const spell = choice ? ready[choice->Index].Spell : 0;
    uint32 const leadMs = BotDefensivePlan::Config().LeadMs;
    if (choice && (spell != state.Spell || nowMs - state.SinceMs >= leadMs))
    {
        state.SinceMs = nowMs;
        BotEvent("Group", "controller", "defensive_worth").Bot(player).By("framework").UInt("spell", spell).Real("worth_pct", choice->WorthPct)
            .Real("loss_pct", choice->LossPct).Real("bar_pct", choice->BarPct).Real("ahead_pct", lossPct).Real("hp_pct", facts.HealthPct)
            .Real("heal_pct_sec", facts.HealPctPerSec).Bool("tank", tank).Bool("deadly", facts.Deadly).Bool("endangered", facts.Endangered).Real("lost_pct", facts.LostPct).UInt("samples", state.Track.Count())
            .UInt("ready", uint32(options.size())).Real("fight_left_s", fightLeftSec).Emit();
    }
    state.Spell = spell;

    std::vector<uint32> held;
    if (!state.Open)
        for (BotDefensivePlan::Defensive const& own : ready)
            if (own.Spell != spell)
                held.push_back(own.Spell);
    if (held != state.Held || (!held.empty() && uint8(verdict) != state.Verdict && nowMs - state.HeldMs >= HELD_REPORT_MS))
    {
        state.Held = held;
        state.HeldMs = nowMs;
        state.Verdict = uint8(verdict);
        std::string spells;
        for (uint32 const one : held)
            spells += Trinity::StringFormat("{}{}", spells.empty() ? "" : " ", one);
        BotEvent("Group", "controller", "defensive_hold").Bot(player).By("framework").Str("held", spells).Str("why", Value::NameOf(verdict)).Bool("open", state.Open)
            .Bool("endangered", facts.Endangered).Real("hp_pct", facts.HealthPct).Real("lost_pct", facts.LostPct).Real("ahead_pct", lossPct)
            .Real("ahead_3s_pct", Value::LossPct(near, 0, Value::BLOW_MS)).Real("heal_pct_sec", facts.HealPctPerSec).UInt("ready", uint32(ready.size())).Emit();
    }
    if (!choice)
        return;
    if (std::none_of(member.Defensives.begin(), member.Defensives.end(), [&](BotDefensivePlan::Defensive const& listed) { return listed.Spell == spell; }))
        member.Defensives.push_back(ready[choice->Index]);
    member.Hits.push_back({ player->GetGUID(), spell, state.SinceMs + leadMs, facts.HealthPct - lossPct, spell });
}

namespace
{
    BotDefensiveOrders::MemberState const* PlanOf(BotInstanceController& controller, Player const* bot)
    {
        auto const& members = controller.ResourceBoard().Worth.Members;
        auto const found = members.find(bot->GetGUID());
        return found != members.end() && GameTime::GetGameTimeMS() - found->second.PlannedMs <= PLAN_FRESH_MS ? &found->second : nullptr;
    }
}

bool BotDefensiveOrders::Decides(Player const* bot, uint32 spell)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    return plan && std::find(plan->Decides.begin(), plan->Decides.end(), spell) != plan->Decides.end();
}

bool BotDefensiveOrders::Holds(Player const* bot, uint32 spell)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    return plan && !plan->Open && plan->Spell != spell && std::find(plan->Decides.begin(), plan->Decides.end(), spell) != plan->Decides.end();
}
