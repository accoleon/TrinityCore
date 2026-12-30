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
#include "BotAI.h"
#include "BotBurstOrders.h"
#include "BotBurstPlan.h"
#include "BotDefensiveAura.h"
#include "BotDungeonRoute.h"
#include "BotEventLog.h"
#include "BotHealPredict.h"
#include "BotInstanceController.h"
#include "BotKickPlanner.h"
#include "BotLfgMgr.h"
#include "BotPaceOrders.h"
#include "BotPrePull.h"
#include "BotPullApproach.h"
#include "BotPullApproachOrders.h"
#include "BotResourceBoard.h"
#include "BotRootOrders.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotPlanMemo.h"
#include "BotTankRelief.h"
#include "BotTankTools.h"
#include "BotTimeline.h"
#include "BotWakeGate.h"
#include "GameTime.h"
#include "Creature.h"
#include "Group.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include <algorithm>
#include <optional>
#include <limits>
#include <map>
#include <set>
#include <tuple>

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
    // What a member is expected to take is reported this often.
    constexpr uint32 FORECAST_REPORT_MS = 3000;
    // A plan older than this decides nothing.
    constexpr uint32 PLAN_FRESH_MS = 1000;
    // An attacker still on its way counts when it arrives within this.
    constexpr uint32 ARRIVES_MS = Value::WEIGHED_MS;
    // A tank's answer to its declared hits that is back sooner is its mitigation; one that takes longer is weighed.
    constexpr uint32 MITIGATION_RECOVERY_MS = 60000;
    // The gather ahead of a tank is projected this often.
    constexpr uint32 GATHER_READ_MS = 500;
    // The route ahead of a party is read this often, and walked at this pace.
    constexpr uint32 AHEAD_READ_MS = 1000;
    constexpr float WALK_YD_PER_S = 6.0f;
    // More maximum health where a script sets the amount.
    constexpr float SCRIPTED_HEALTH_PCT = 30.0f;

    /// What the aura of \a spell takes off by its client data and the talents of \a bot; nothing for an immunity, which its own rules keep, and for an aura that is
    /// pressed for its attack. \a last: as the last answer of a dying member these count too.
    Value::Effect ReadEffect(Player const* bot, uint32 spell, bool last)
    {
        Value::Effect effect;
        SpellInfo const* const button = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        SpellInfo const* const info = button ? sSpellMgr->GetSpellInfo(BotDefensiveAura::Of(BotRotationDetail::CastOf(bot, button)->Id), DIFFICULTY_NONE) : nullptr;
        if (!info)
            return effect;
        if (last)
        {
            for (SpellEffectInfo const& part : info->GetEffects())
                if (part.IsAura(SPELL_AURA_SCHOOL_IMMUNITY) || (part.IsAura(SPELL_AURA_MOD_ATTACKER_SPELL_HIT_CHANCE) && part.CalcValue(bot) <= -100))
                {
                    effect.Share = 1.0f;
                    effect.Schools = uint32(part.MiscValue);
                    return effect;
                }
        }
        else if (info->HasAura(SPELL_AURA_SCHOOL_IMMUNITY) || info->HasAura(SPELL_AURA_MOD_ATTACKER_SPELL_HIT_CHANCE) || info->HasAura(SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE)
            || info->HasAreaAuraEffect())
            return effect;
        for (SpellEffectInfo const& part : info->GetEffects())
            if (!last && part.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE) && part.CalcValue(bot) > 0)
                return effect;
        for (SpellEffectInfo const& part : info->GetEffects())
        {
            if (!part.IsAura())
                continue;
            float const amount = float(part.CalcValue(bot));
            switch (part.ApplyAuraName)
            {
                case SPELL_AURA_MECHANIC_IMMUNITY:
                    effect.StopsStun = effect.StopsStun || part.MiscValue == MECHANIC_STUN;
                    break;
                case SPELL_AURA_MOD_PACIFY:
                case SPELL_AURA_MOD_PACIFY_SILENCE:
                    effect.StopsStrikes = true;
                    break;
                case SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN:
                    if (-amount / 100.0f > effect.Share)
                    {
                        effect.Share = std::min(1.0f, -amount / 100.0f);
                        effect.Schools = uint32(part.MiscValue);
                    }
                    break;
                case SPELL_AURA_SPLIT_DAMAGE_PCT:
                    effect.Share = std::max(effect.Share, std::min(1.0f, amount / 100.0f));
                    effect.Schools = uint32(part.MiscValue);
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

    /// `ReadEffect`, read once in one planning.
    Value::Effect EffectOf(Player const* bot, uint32 spell, bool last = false)
    {
        struct Effect;
        return BotPlanMemo::Of<Effect>(bot, spell | uint64(last) << 32, [&] { return ReadEffect(bot, spell, last); });
    }

    /// The defensives \a program casts on the bot itself that the value rule decides on, by what their data takes off. What answers a tank's
    /// declared hits and is back soon is its mitigation, and a group cooldown or an external is another plan's. \a effects: what each takes off.
    std::vector<uint32> ScopeOf(Player* bot, BotRotationDsl::Program const& program, std::map<uint32, Value::Effect>& effects)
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
            if (recoveryMs <= LEAST_RECOVERY_MS || recoveryMs >= MOST_RECOVERY_MS
                || (recoveryMs <= MITIGATION_RECOVERY_MS && std::find(mitigation.begin(), mitigation.end(), spell) != mitigation.end())
                || std::any_of(others.begin(), others.end(), [&](auto const& one) { return std::get<0>(one) == spell; }))
                continue;
            Value::Effect const effect = EffectOf(bot, spell);
            if (!effect.Any())
                continue;
            effects.emplace(spell, effect);
            out.push_back(spell);
        }
        return out;
    }

    /// The cast of \a entry is taken by a living kicker: the controller holds an open order on it. One not carried out this shortly before the
    /// cast ends is not counted on.
    bool KickOrdered(BotInstanceController& controller, Player const* player, BotTimeline::Entry const& entry)
    {
        constexpr int64 LATE_MS = 1000;
        if (!entry.SpellId || !entry.Interruptible)
            return false;
        uint32 const now = getMSTime();
        for (BotKickPlan::Order const& order : controller.KickLane().Orders())
            if (order.Target == entry.Caster && order.Spell == entry.SpellId && BotKickPlan::IsOpen(order.State)
                && (!BotKickPlan::IsUnfired(order.State) || BotKickPlan::Diff(order.Kick.EndMs, now) > LATE_MS))
                if (Player const* const kicker = ObjectAccessor::GetPlayer(*player, order.Bot); kicker && kicker->IsAlive())
                    return true;
        return false;
    }

    /// What \a list expects at \a member from now on, ages of \a ageMs counted. The creatures on their way to \a player count with
    /// \a arrivals alone, a cast a kicker has the order for with \a kicked alone, a strike it still has the time to walk out of with \a walked alone.
    /// \a behind: it walks away from what swings at it. A member that is no tank is asked of each creature: it keeps no pack in front of it.
    Value::Outlook OutlookOf(BotInstanceController& controller, Player const* player, BotTimeline::List const& list, BotTimeline::Member const& member, uint32 ageMs,
        bool arrivals, bool kicked, bool walked = false, bool behind = false)
    {
        Value::Outlook out;
        float const pct = 100.0f / float(std::max<uint64>(1, member.MaxHealth));
        out.HorizonMs = sBotTimeline->HorizonMs() > ageMs ? sBotTimeline->HorizonMs() - ageMs : 0;
        bool const turns = !behind && player->isMoving() && !sBotLfgMgr->IsPartyTank(player);
        auto const strikesBack = [&](BotTimeline::Entry const& entry)
        {
            if (!turns)
                return behind;
            Unit const* const attacker = ObjectAccessor::GetUnit(*player, entry.Caster);
            return attacker && !player->HasInArc(float(M_PI), attacker);
        };
        for (BotTimeline::PathEvent const& event : member.Events)
        {
            if (event.Kind != 0 || event.Ms < ageMs || event.Amount <= 0.0f)
                continue;
            BotTimeline::Entry const* const entry = event.Entry >= 0 && uint32(event.Entry) < list.Entries.size() ? &list.Entries[uint32(event.Entry)] : nullptr;
            if (entry && !kicked && KickOrdered(controller, player, *entry))
                continue;
            // The member walks out of what it still has the time to leave: that is no loss, unless it is held there.
            if (entry && !walked && event.TargetIndex < entry->Targets.size() && Value::Leaves(entry->LandMs, entry->DueMs, ageMs, entry->Targets[event.TargetIndex].LeaveMs))
                continue;
            bool const melee = entry && !entry->SpellId;
            Value::Incoming hit{ event.Ms - ageMs, event.Amount * pct, melee ? 1u : entry ? entry->SchoolMask : event.Schools ? event.Schools : Value::ALL_SCHOOLS, melee, entry && entry->AreaHit };
            hit.Burns = entry && entry->Burns();
            hit.Flies = entry && entry->Flies();
            hit.Behind = melee && strikesBack(*entry);
            if (melee && event.TargetIndex < entry->Targets.size())
                if (BotTimeline::Target const& target = entry->Targets[event.TargetIndex]; event.Ms >= target.HelplessFromMs && event.Ms < target.HelplessMs)
                    hit.Unavoided = target.LandedShare;
            // Damage already on the member ticks on; a cast is not known to come again.
            if (!entry)
                out.Streams.push_back({ 0, hit.Pct * 1000.0f / float(std::max<uint32>(1000, sBotTimeline->HorizonMs())), hit.Schools, false, false });
            out.Hits.push_back(hit);
        }
        for (BotTimeline::Entry const& entry : list.Entries)
        {
            if (!entry.IntervalMs)
                continue;
            for (BotTimeline::Target const& target : entry.Targets)
            {
                // A creature that burns the party strikes on past the horizon while it lives.
                if (entry.SpellId)
                {
                    if (target.Member == member.Guid && target.HitUnreduced > 0.0f && entry.EndMs > sBotTimeline->HorizonMs())
                        out.Streams.push_back({ 0, target.HitUnreduced * pct * target.Taken.At(sBotTimeline->HorizonMs()) * 1000.0f / float(entry.IntervalMs), entry.SchoolMask, false,
                            entry.AreaHit, entry.EndMs == UINT32_MAX ? UINT32_MAX : entry.EndMs - std::min(entry.EndMs, ageMs) });
                    continue;
                }
                if (target.Member != member.Guid || target.HitUnreduced <= 0.0f)
                    continue;
                float const swing = target.HitUnreduced * pct;
                bool const back = turns && strikesBack(entry);
                // A creature on its way swings from its arrival on: the pack that closes at the stand is ahead of the first blow.
                if (!entry.InRange)
                {
                    if (!arrivals || !entry.ArriveMs || entry.ArriveMs > ARRIVES_MS + ageMs)
                        continue;
                    for (uint32 at = std::max(entry.ArriveMs, ageMs); at < std::min(ageMs + out.HorizonMs, entry.EndMs); at += entry.IntervalMs)
                        out.Hits.push_back({ .Ms = at - ageMs, .Pct = target.SwingAt(at) * pct, .Melee = true, .Behind = back });
                }
                out.Streams.push_back({ .Pct = swing * target.Taken.At(sBotTimeline->HorizonMs()) * 1000.0f / float(entry.IntervalMs), .Melee = true,
                    .EndMs = entry.EndMs == UINT32_MAX ? UINT32_MAX : entry.EndMs - std::min(entry.EndMs, ageMs), .Behind = back });
            }
        }
        return out;
    }

    /// Whether \a tank draws a gather and stands between two of its creatures, or for one that follows, for a moment only.
    bool WalksOn(BotInstanceController& controller, Player const* tank)
    {
        Group const* const group = tank->GetGroup();
        auto const* const run = group ? controller.FindRun(group->GetGUID()) : nullptr;
        return run && run->Tank == tank->GetGUID() && run->Pull.WalkGather && run->Chain.ChainGathering && !run->Pull.WalkCollapseMs
            && (run->Pull.Jail.Wait == BotPullJail::Wait::None || run->Pull.Jail.Wait == BotPullJail::Wait::Trail
                || run->Pull.Jail.Wait == BotPullJail::Wait::Passing);
    }

    /// Reads the time until \a player's party meets the nearest pull ahead of it on its route, with \a fightLeftSec of this fight to go.
    Value::Ahead AheadOf(BotInstanceController& controller, Player const* player, Group const* group, float fightLeftSec)
    {
        Value::Ahead ahead;
        auto const* const run = controller.FindRun(group->GetGUID());
        if (!run || run->MapId != player->GetMapId())
            return ahead;
        Player const* const tank = ObjectAccessor::GetPlayer(player->GetMap(), run->Tank);
        Player const* const from = tank ? tank : player;
        uint32 const fightMs = uint32(std::clamp(fightLeftSec, 0.0f, 3600.0f) * 1000.0f);
        auto const reach = [&](float x, float y) { return fightMs + BotPrePull::BossEtaMs(from->GetExactDist2d(x, y), WALK_YD_PER_S); };
        auto const sooner = [](std::optional<uint32>& ms, uint32 other) { ms = std::min(ms.value_or(other), other); };
        if (BotDungeonRoute::Route const* const route = run->PullRoute.Route.get())
            for (BotDungeonRoute::Pull const& pull : route->Pulls)
            {
                if (pull.Place() <= run->PullRoute.LastPull || pull.Spawns.empty())
                    continue;
                Creature const* waiting = nullptr;
                for (uint64 const spawn : pull.Spawns)
                {
                    auto const range = player->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawn);
                    for (auto it = range.first; it != range.second && !waiting; ++it)
                        if (it->second->IsAlive() && !it->second->IsInCombat())
                            waiting = it->second;
                }
                if (!waiting)
                    continue;
                uint32 const ms = reach(waiting->GetPositionX(), waiting->GetPositionY());
                // The end of the fight is not known: neither is when the next pull is met.
                if (fightLeftSec >= 0.0f)
                    sooner(ahead.NextMs, ms);
            }
        return ahead;
    }

    /// Reports what \a player is expected to take, by parts, once in `FORECAST_REPORT_MS`, and each circle a member carries and
    /// each strike of a creature that burns the party that is about to land on it.
    void ReportForecast(Player const* player, BotTimeline::List const& list, Value::Outlook const& all, Value::Outlook const& standing,
        BotDefensiveOrders::MemberState& state, uint32 nowMs)
    {
        for (BotTimeline::Entry const& entry : list.Entries)
        {
            bool const burns = entry.Burns();
            ObjectGuid const from = burns ? entry.Caster : entry.Bearer;
            if (from.IsEmpty())
                continue;
            auto const target = std::find_if(entry.Targets.begin(), entry.Targets.end(), [&](BotTimeline::Target const& one) { return one.Member == player->GetGUID(); });
            uint32 const landsMs = list.BuiltMs + entry.LandMs;
            // The reckoned landing of one circle moves by less than this, and the ticks of one lie farther apart.
            constexpr int64 SAME_LANDING_MS = 900;
            if (target == entry.Targets.end() || landsMs <= nowMs)
                continue;
            auto const seen = state.Circles.find(from);
            if (seen != state.Circles.end() && BotOrder::Diff(landsMs, seen->second) < SAME_LANDING_MS)
                continue;
            state.Circles[from] = landsMs;
            BotEvent("Group", "controller", burns ? "burn_ahead" : "carried_ahead").Bot(player).By("framework").UInt("spell", entry.SpellId).UInt("bearer", uint32(from.GetCounter()))
                .UInt("lands_in_ms", landsMs - nowMs).Real("ahead_pct", (burns ? target->HitDamage : target->Total) * 100.0f / float(std::max<uint64>(1, player->GetMaxHealth()))).Str("source", entry.Source).Emit();
        }
        if (nowMs - state.ForecastMs < FORECAST_REPORT_MS)
            return;
        state.ForecastMs = nowMs;
        auto const swings = [](Value::Outlook const& outlook, uint32 lengthMs)
        {
            Value::Outlook melee = outlook;
            std::erase_if(melee.Hits, [](Value::Incoming const& hit) { return !hit.Melee; });
            std::erase_if(melee.Streams, [](Value::Incoming const& stream) { return !stream.Melee; });
            return Value::LossPct(melee, 0, lengthMs);
        };
        constexpr uint32 SHORT_MS = Value::BLOW_MS, LONG_MS = Value::WEIGHED_MS;
        BotEvent("Group", "controller", "defensive_forecast").Bot(player).By("framework").Real("ahead_3s_pct", Value::LossPct(all, 0, SHORT_MS))
            .Real("ahead_pct", Value::LossPct(all, 0, LONG_MS)).Real("swings_3s_pct", swings(standing, SHORT_MS)).Real("swings_pct", swings(standing, LONG_MS))
            .Real("arriving_3s_pct", swings(all, SHORT_MS) - swings(standing, SHORT_MS)).Real("arriving_pct", swings(all, LONG_MS) - swings(standing, LONG_MS)).Emit();
    }

    /// Whether \a attacker's script declares the hits of \a spell (`ScriptedCastTimeline`): those still to come stand in the timeline.
    bool DeclaresHits(Unit const* attacker, uint32 spell)
    {
        Creature const* const creature = attacker->ToCreature();
        ScriptedCastTimeline const* const timeline = creature ? dynamic_cast<ScriptedCastTimeline const*>(creature->AI()) : nullptr;
        if (!timeline)
            return false;
        std::vector<ScriptedCastTimeline::UpcomingCast> casts;
        timeline->GetUpcomingCasts(casts);
        return std::ranges::any_of(casts, [&](ScriptedCastTimeline::UpcomingCast const& cast) { return (cast.HitSpellId ? cast.HitSpellId : cast.SpellId) == spell; });
    }

    /// Whether an aura of \a hit's still ticks on \a player, or its creature still lives where no aura dealt it. A declared cast's hit that has
    /// landed is over.
    bool GoesOn(Player const* player, BotHealPredict::Struck const& hit)
    {
        if (!hit.Aura)
        {
            Unit const* const attacker = ObjectAccessor::GetUnit(*player, hit.Attacker);
            return attacker && attacker->IsAlive() && !(hit.Cast && DeclaresHits(attacker, hit.Spell));
        }
        Aura const* const aura = player->GetAura(hit.Aura, hit.Attacker);
        if (!aura)
            return false;
        for (AuraEffect const* const effect : aura->GetAuraEffects())
            if (effect && effect->IsPeriodic() && (aura->IsPermanent() || effect->GetRemainingTicks()))
                return true;
        return false;
    }

    /// The part of the \a lostPct that \a player lost over `LOST_MS` whose source still strikes it.
    /// \a casts: a cast's single hit counts while its caster lives.
    float GoingLossPct(Player const* player, float lostPct, bool casts = true)
    {
        if (lostPct <= 0.0f)
            return 0.0f;
        std::vector<Value::Struck> struck;
        for (BotHealPredict::Struck const& hit : sBotHealPredict->StruckOf(player->GetGUID(), Value::LOST_MS))
            struck.push_back({ float(hit.Amount) * 100.0f / float(std::max<uint64>(1, player->GetMaxHealth())), (hit.Cast && !casts) || !GoesOn(player, hit) });
        return Value::GoingPct(lostPct, struck);
    }

    /// The creatures of the gather \a open that fight the party of \a tank and are held now, each with its part of what they all do to the tank.
    std::vector<Value::Held> HeldOf(BotGatherCapacity::Decision const& open, Player* tank, Group const* group, uint32 key)
    {
        std::vector<Value::Held> out;
        std::set<ObjectGuid> guids(open.Creatures.begin(), open.Creatures.end());
        guids.insert(open.Beside.begin(), open.Beside.end());
        double sum = 0.0, squares = 0.0;
        for (ObjectGuid const& guid : guids)
        {
            Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
            double perSec = 0.0;
            if (!creature || !creature->IsAlive() || !BotWakeGate::FightsParty(creature, group) || !BotGatherCapacity::TankIncoming(creature->GetEntry(), key, perSec))
                continue;
            sum += perSec;
            squares += perSec * perSec;
            if (uint32 const helplessMs = HelplessMs(creature))
                out.push_back({ float(helplessMs > GATHER_READ_MS ? helplessMs - GATHER_READ_MS : 0) / 1000.0f, float(perSec), float(perSec * perSec),
                    float(creature->GetBaseAttackTime(BASE_ATTACK)) / 1000.0f });
        }
        if (sum <= 0.0)
            return { };
        for (Value::Held& one : out)
        {
            one.Share = float(one.Share / sum);
            one.SquaresShare = float(one.SquaresShare / squares);
        }
        return out;
    }

    /// The seconds of the gather \a tank draws or stands in, from now to its projected kill (`BotGatherCapacity::TankAhead`): each creature from the moment it
    /// joins to its death, with the enrages the deaths before it give. Empty without a gather. \a seconds, \a bodies: the same in health, for every member.
    std::vector<Value::Second> GatherAhead(BotInstanceController& controller, Player* tank, std::vector<BotGatherProjection::TankSecond>& seconds, std::vector<ObjectGuid>& bodies)
    {
        std::vector<Value::Second> out;
        seconds.clear();
        bodies.clear();
        Group const* const group = tank->GetGroup();
        auto const* const run = group ? controller.FindRun(group->GetGUID()) : nullptr;
        if (!run || run->Tank != tank->GetGUID())
            return out;
        auto const party = controller.GatherCapacity().Parties.find(group->GetGUID());
        if (party == controller.GatherCapacity().Parties.end() || !party->second.Open.Open || party->second.Open.ProjKillSec <= 0.0)
            return out;
        bool const draws = BotTankRelief::Draws(run->Pull.WalkGather, run->Chain.ChainGathering, run->Pull.WalkCollapseMs != 0);
        // The fight has not begun and the tank does not draw yet: nothing of it comes.
        if (!draws && !party->second.Open.FirstFightMs)
            return out;
        std::map<ObjectGuid, float> joins;
        float standSec = 0.0f;
        if (draws)
        {
            float waitSec = 0.0f;
            standSec = BotPullApproachOrders::PackStandSec(tank, *run, &waitSec);
            float const speed = std::max(1.0f, BotPaceOrders::SteadySpeed(tank)) * BotPullApproach::DRAW_PACE / BotPullApproach::DRAW_TAKES;
            float x = tank->GetPositionX(), y = tank->GetPositionY(), yards = 0.0f;
            for (std::size_t i = run->Pull.WalkLegIdx; i < run->Pull.WalkLegs.size(); ++i)
                if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, run->Pull.WalkLegs[i].Target); creature && creature->IsAlive())
                {
                    yards += creature->GetExactDist2d(x, y);
                    x = creature->GetPositionX();
                    y = creature->GetPositionY();
                    float const sec = std::min(waitSec + yards / speed, standSec);
                    joins.emplace(creature->GetGUID(), sec);
                    for (ObjectGuid const& other : run->Pull.WalkLegs[i].Members)
                        joins.emplace(other, sec);
                }
        }
        float const pct = 100.0f / float(std::max<uint64>(1, tank->GetMaxHealth()));
        seconds = BotGatherCapacity::TankAhead(controller, tank, *run, joins, standSec, getMSTime(), &bodies);
        // The creatures held now swing together when that ends.
        std::vector<Value::Held> const held = HeldOf(party->second.Open, tank, group, run->PullRoute.KeyLevel ? run->PullRoute.KeyLevel : 2);
        for (std::size_t at = 0; !held.empty() && at < seconds.size(); ++at)
        {
            Value::HeldParts const parts = Value::HeldSwings(held, uint32(at));
            seconds[at].Loss *= parts.Loss;
            seconds[at].Deviation *= parts.Scatter;
        }
        for (BotGatherProjection::TankSecond const& at : seconds)
            out.push_back({ float(at.Loss) * pct, float(at.Healed) * pct, float(at.Deviation) * pct, float(out.size()) >= standSec });
        if (std::none_of(out.begin(), out.end(), [](Value::Second const& second) { return second.Pct > 0.0f; }))
            out.clear();
        return out;
    }

    /// The gather ahead of \a tank as \a state holds it, projected anew every `GATHER_READ_MS`.
    std::vector<Value::Second> const& GatherOf(BotInstanceController& controller, Player* tank, BotDefensiveOrders::MemberState& state, uint32 nowMs)
    {
        if (!state.GatherMs || nowMs - state.GatherMs >= GATHER_READ_MS)
        {
            state.Gather = GatherAhead(controller, tank, state.GatherSeconds, state.GatherBodies);
            state.GatherMs = nowMs;
        }
        return state.Gather;
    }

    /// Orders \a player's defensive that returns its health: up right before a heavy blow of \a outlook, taken back once that has landed.
    void PlanKept(Player const* player, Value::Outlook const& outlook, BotDefensiveOrders::MemberState& state, uint32 nowMs)
    {
        for (BotDefensiveAura::HealthReturn const& kept : BotDefensiveAura::HEALTH_RETURNS)
        {
            SpellInfo const* const info = player->HasSpell(kept.Button) ? sSpellMgr->GetSpellInfo(kept.Button, DIFFICULTY_NONE) : nullptr;
            if (!info)
                continue;
            state.KeptButton = kept.Button;
            float const healthPct = player->GetHealthPct();
            if (player->HasAura(kept.Aura, player->GetGUID()))
            {
                if (state.KeptPct < 0.0f)
                    state.KeptPct = healthPct;
                if (Value::TakesHealthBack(healthPct, state.KeptPct, outlook))
                    state.KeptCast = kept.Back;
                else if (state.KeptPct - healthPct >= Value::RETURN_GAIN_PCT && nowMs - state.KeptWaitMs >= HELD_REPORT_MS)
                {
                    state.KeptWaitMs = nowMs;
                    BotEvent("Combat", "rotation", "health_return").Bot(player).Str("what", "waits").Str("why", "heavy_hit").UInt("spell", kept.Back).Real("hp_pct", healthPct)
                        .Real("saved_pct", state.KeptPct).Real("ahead_1s_pct", Value::LossPct(outlook, 0, Value::RETURN_CLEAR_MS + 1)).Emit();
                }
                return;
            }
            state.KeptPct = -1.0f;
            state.KeptAt.reset();
            if (std::optional<uint32> const landsMs = ReadyInMs(player, info) ? std::nullopt : Value::KeepsHealth(healthPct, outlook))
            {
                state.KeptCast = kept.Button;
                state.KeptLandMs = nowMs + std::max<uint32>(1, *landsMs);
            }
            return;
        }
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
    state.Near = Value::Outlook();
    state.Open = false;
    state.External = { };
    state.KeptButton = state.KeptCast = state.KeptLandMs = 0;
    BotRotationDsl::Program const* const program = RotationProgramOf(player);
    state.Decides.clear();
    std::map<uint32, Value::Effect> effects;    // of the spells of `ScopeOf`, which the loops over them below read again
    std::vector<uint32> onCooldown;     // the rotation presses these whenever they are ready: the rule only counts what they take off
    if (program && player->IsAlive())
    {
        state.Decides = ScopeOf(player, *program, effects);
        uint32 const spec = uint32(player->GetPrimarySpecialization());
        std::copy_if(state.Decides.begin(), state.Decides.end(), std::back_inserter(onCooldown), [&](uint32 spell) { return BotBurstPlan::GoesOnCooldown(spec, BotBurstPlan::Action::Spell, spell); });
        std::erase_if(state.Decides, [&](uint32 spell) { return std::find(onCooldown.begin(), onCooldown.end(), spell) != onCooldown.end(); });
    }
    if (!program || !player->IsAlive() || !player->IsInCombat())
    {
        state.Spell = 0;
        return;
    }
    BotTimeline::ListPtr list;
    BotTimeline::View const view = sBotRotationMgr->TimelineViewOf(player, nullptr, &list);
    auto const projected = list ? std::find_if(list->Members.begin(), list->Members.end(), [&](BotTimeline::Member const& one) { return one.Guid == player->GetGUID(); })
        : std::vector<BotTimeline::Member>::const_iterator();
    if (!list)
    {
        // Without a timeline the rows' own conditions decide.
        state.Decides.clear();
        state.Spell = 0;
        return;
    }
    if (!view.Present || projected == list->Members.end())
    {
        PlanKept(player, Value::Outlook(), state, nowMs);
        // Nothing comes: nothing goes out by a clock.
        state.Open = healthPct <= Value::HALF_PCT || DiesWithout(player);
        if (DiesWithout(player))
        {
            state.GuardKept.clear();
            state.PlanKept.clear();
        }
        state.Spell = 0;
        return;
    }

    // A pack that chases a tank on the move does not reach it, and what walks at another member is the tank's to take.
    bool const tank = sBotLfgMgr->IsPartyTank(player);
    bool const walks = player->isMoving() || (tank && WalksOn(controller, player));
    std::vector<Value::Second> const gather = tank ? GatherOf(controller, player, state, nowMs) : std::vector<Value::Second>();
    bool const behind = !gather.empty() && !gather.front().Faces && player->isMoving();
    Value::Outlook outlook = OutlookOf(controller, player, *list, *projected, nowMs - list->BuiltMs, tank && !walks, false, false, behind);
    // A creature that walks at any other member strikes it unless the tank takes it: that is a danger, and no measure of the stretch.
    Value::Outlook const near = tank ? outlook : OutlookOf(controller, player, *list, *projected, nowMs - list->BuiltMs, true, false, false, behind);
    // The one without what is on its way, which a member's stretch and a walking tank's leave out already.
    std::optional<Value::Outlook> const arrived = (tank && !walks) || behind ? std::nullopt : std::optional<Value::Outlook>(outlook);
    if (fightLeftSec >= 0.0f)
        outlook.EndMs = std::max<uint32>(uint32(fightLeftSec * 1000.0f), outlook.HorizonMs);
    PlanKept(player, near, state, nowMs);
    state.Near = near;
    // An external that stands against other schools than those that hurt the member (Blessing of Protection under a magic effect) covers nothing.
    uint32 standing = 0;
    if (uint32 const endMs = ExternalAuraEndMs(player, nowMs, &standing); endMs && member.CoveredUntilMs == endMs)
        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(BotDefensiveAura::Of(standing), DIFFICULTY_NONE))
            if (uint32 const schools = AnsweredSchools(info); schools && !Value::Carries(near, schools))
                member.CoveredUntilMs = 0;
    Value::Outlook const worst = OutlookOf(controller, player, *list, *projected, nowMs - list->BuiltMs, true, true, true);
    float const lossPct = Value::LossPct(outlook, 0, Value::WEIGHED_MS);
    if (lossPct > 0.0f && nowMs - state.SampledMs >= Value::SAMPLE_MS)
    {
        state.Track.Add(lossPct, nowMs);
        state.SampledMs = nowMs;
    }
    Value::Ahead ahead;
    if (Group const* const group = player->GetGroup())
    {
        BotDefensiveOrders::PartyState& party = controller.ResourceBoard().Worth.Parties[group->GetGUID()];
        if (!party.AheadMs || nowMs - party.AheadMs >= AHEAD_READ_MS)
        {
            party.Ahead = AheadOf(controller, player, group, fightLeftSec);
            party.AheadMs = nowMs;
        }
        ahead = party.Ahead;
    }
    if (fightLeftSec >= 0.0f)
        ahead.FightMs = uint32(std::min(fightLeftSec, 3600.0f) * 1000.0f);
    ahead.RestPct = Value::LossPct(outlook, Value::WEIGHED_MS, Value::WEIGHED_MS);
    ahead.Tank = tank;

    ReportForecast(player, *list, near, arrived ? *arrived : OutlookOf(controller, player, *list, *projected, nowMs - list->BuiltMs, false, false), state, nowMs);

    BotRotationMgr::HealProjection projection;
    sBotRotationMgr->ProjectedHealthPct(player, player, &projection, 0, false);
    Value::Facts facts;
    facts.HealthPct = healthPct;
    for (auto const& [atMs, pct] : state.Losses)
        facts.LostPct += pct;
    facts.Gathers = !gather.empty();
    facts.LostPct = GoingLossPct(player, facts.LostPct, !facts.Gathers);
    if (facts.Gathers)
        facts.ShortHealPct = BotTankTools::RecordHealPct(player);
    facts.HealPctPerSec = projection.HealRatePctPerSec;
    facts.Tank = tank;
    bool const dies = DiesWithout(player);
    facts.Deadly = dies;
    facts.Covered = member.CoveredUntilMs && BotOrder::Diff(member.CoveredUntilMs, nowMs) > int64(Value::CHAIN_MS);
    // A tank with a gather is weighed by the plan of it, once what stands on it is known.
    facts.Endangered = !facts.Gathers && Value::InDanger(facts, near);
    bool const blowAhead = Value::BlowAhead(facts, worst);
    // A member in danger presses for all that may reach it, at the rate it loses health now at least.
    if (facts.Endangered || (facts.Gathers && facts.Deadly))
    {
        uint32 const endMs = outlook.EndMs;
        outlook = Value::WithFelt(near, facts.LostPct);
        outlook.EndMs = endMs;
    }

    std::vector<Value::Effect> options;
    std::vector<BotDefensivePlan::Defensive> ready;
    std::vector<Value::Planned> longs;
    std::vector<int32> longOf;      // by option: its place in `longs` (negative: an absorb)
    // A defensive that takes this long to come back is kept for the guard plan's moment of it. Its place in `longs`, and the ms until that moment.
    uint32 const guardKeptRecoveryMs = tank ? 120000 : BotTankRelief::SHORT_DEFENSIVE_MS;
    std::map<std::size_t, uint32> guardMs;
    std::map<std::size_t, uint32> absorbGuardMs;    // the same of an absorb, by option
    state.GuardKept.clear();
    state.PlanKept.clear();
    // A member without a gather's plan gives it up when the next blows leave it next to nothing.
    bool const lasts = healthPct - std::max(Value::LossPct(near, 0, Value::BLOW_MS), facts.LostPct) > Value::DIES_PCT;
    // One other than the tank keeps what the guard plan needs later while it lives through the next blow and what stands on it by the heals that come: a boss's
    // blow on the whole party leaves everyone next to nothing each time, and the plan has the members answer it in turn.
    // What strikes it again and again kills it past that blow: the projection has all of it, with the heals that come.
    bool const outlives = tank ? lasts : !dies && !(view.DeadlyStaying && view.StayingLowestPct <= 0.0f);
    auto const planned = [&](BotDefensivePlan::Defensive const& own, Value::Effect const& effect, bool free)
    {
        MemberState::Recovery& recovery = state.Recoveries[own.Spell];
        if (own.StandsUntilMs && !recovery.PressedMs)
            recovery.PressedMs = nowMs;
        else if (!own.StandsUntilMs && !own.ReadyInMs && recovery.PressedMs)
        {
            recovery.SeenMs = nowMs - recovery.PressedMs;
            recovery.PressedMs = 0;
        }
        uint32 const wholeMs = std::max<uint32>(1, own.RecoveryMs), recoveryMs = recovery.SeenMs ? std::min(recovery.SeenMs, wholeMs) : wholeMs;
        Value::Planned one;
        one.Takes = effect;
        one.Free = free;
        one.RecoverySec = recoveryMs / 1000;
        one.ReadySec = uint32(uint64(own.ReadyInMs) * recoveryMs / wholeMs / 1000) + (own.ReadyInMs ? 1 : 0);
        one.StandsSec = own.StandsUntilMs ? uint32(std::max<int64>(0, BotOrder::Diff(own.StandsUntilMs, nowMs) + 500) / 1000) : 0;
        longs.push_back(one);
    };
    // Dispersion 47585 takes the strikes off the member as well: one on a creature killed first keeps it back while it lives through the next blows,
    // the harm ends sooner with that creature.
    BotAI const* const ai = dynamic_cast<BotAI const*>(player->GetAI());
    bool const strikesFirst = lasts && ai && ai->OrderedKillFirst();
    auto const barsStrikes = [](uint32 spell)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(BotDefensiveAura::Of(spell), DIFFICULTY_NONE);
        return info && (info->HasAura(SPELL_AURA_MOD_STUN) || info->HasAura(SPELL_AURA_MOD_PACIFY) || info->HasAura(SPELL_AURA_MOD_PACIFY_SILENCE));
    };
    uint32 answerMs = 0;            // a gathering tank: until the next answer to its loss
    bool justPressed = false;       // one of its own has yet to show in the projection
    for (BotDefensivePlan::Defensive const& own : OwnDefensivesOf(player, state.Decides, nowMs))
    {
        Value::Effect effect = effects.at(own.Spell);
        effect.DurationMs = own.DurationMs;
        effect.RecoveryMs = own.RecoveryMs;
        std::optional<uint32> const guardInMs = own.RecoveryMs >= guardKeptRecoveryMs && !own.StandsUntilMs && !own.ReadyInMs
            ? BotBurstOrders::GuardKeptMs(controller, player, BotBurstPlan::Action::Spell, own.Spell) : std::nullopt;
        if (guardInMs && *guardInMs && !facts.Gathers && outlives)
        {
            state.GuardKept.push_back(own.Spell);
            if (!tank)
                state.PlanKept.push_back(own.Spell);
            continue;
        }
        // What saves its life from a jailer's strike waits for a strike that finds it held: that one kills from full health.
        if (!tank && !dies && !own.StandsUntilMs && !own.ReadyInMs && BotRootOrders::KeptForStrike(player, own.Spell))
        {
            state.GuardKept.push_back(own.Spell);
            state.PlanKept.push_back(own.Spell);
            continue;
        }
        if (strikesFirst && !own.StandsUntilMs && !own.ReadyInMs && barsStrikes(own.Spell))
        {
            state.GuardKept.push_back(own.Spell);
            continue;
        }
        for (BotDefensivePlan::Defensive& listed : member.Defensives)
            if (listed.Spell == own.Spell)
            {
                listed.WorthPct = Value::WorthPct(outlook, effect);
                listed.BarPct = Value::BarPct(effect, state.Track, ahead);
            }
        // An absorb is spent by what it takes: it leaves the member open to the next stretch.
        if (own.StandsUntilMs)
        {
            justPressed = justPressed || !Value::Shows(own.StandsUntilMs - own.DurationMs, list->BuiltMs);
            if (effect.AbsorbPct <= 0.0f)
                planned(own, effect, false);
            // A dodge stands against the swings from the front alone: under a spell, or on a walk away from its attacker, the member is open.
            facts.Covered = facts.Covered || (effect.AbsorbPct <= 0.0f && BotOrder::Diff(own.StandsUntilMs, nowMs) > int64(Value::CHAIN_MS) && Value::Carries(near, effect));
        }
        else if (!own.ReadyInMs && !BotDefensivePlan::KeptForFight(own.Spell, member.Fight, nowMs, BotDefensivePlan::Config().LeadMs, own.AgainInMs))
        {
            options.push_back(effect);
            ready.push_back(own);
            longOf.push_back(effect.AbsorbPct <= 0.0f ? int32(longs.size()) : -1);
            if (effect.AbsorbPct > 0.0f && facts.Gathers)
                if (std::optional<uint32> const inMs = BotBurstOrders::GuardKeptMs(controller, player, BotBurstPlan::Action::Spell, own.Spell))
                    absorbGuardMs[options.size() - 1] = *inMs;
            if (effect.AbsorbPct <= 0.0f)
            {
                planned(own, effect, false);
                if (guardInMs && facts.Gathers)
                {
                    // The others are planned round it.
                    guardMs[longs.size() - 1] = *guardInMs;
                    longs.back().ReadySec = std::max(longs.back().ReadySec, (*guardInMs + 999) / 1000);
                }
            }
        }
        else if (effect.AbsorbPct <= 0.0f)
            planned(own, effect, false);
    }
    std::size_t const decided = options.size();
    for (BotDefensivePlan::Defensive const& own : OwnDefensivesOf(player, onCooldown, nowMs))
    {
        if (!facts.Gathers && !own.StandsUntilMs)
            continue;
        Value::Effect effect = effects.at(own.Spell);
        effect.DurationMs = own.DurationMs;
        effect.RecoveryMs = own.RecoveryMs;
        // More parry leaves what does not come from the front as it is: the next one goes beside it.
        if (own.StandsUntilMs && (effect.Share > 0.0f || effect.HealthShare > 0.0f))
        {
            justPressed = justPressed || !Value::Shows(own.StandsUntilMs - own.DurationMs, list->BuiltMs);
            facts.Covered = facts.Covered || BotOrder::Diff(own.StandsUntilMs, nowMs) > int64(Value::CHAIN_MS);
        }
        if (!facts.Gathers)
            continue;
        // In danger one that is back soon goes before what the plan keeps.
        if (!own.StandsUntilMs && !own.ReadyInMs)
        {
            options.push_back(effect);
            ready.push_back(own);
            longOf.push_back(int32(longs.size()));
        }
        planned(own, effect, true);
    }
    if (facts.Gathers)
    {
        // The externals of the others that lower what reaches the tank are planned beside its own.
        std::vector<std::pair<ObjectGuid, uint32>> externals;
        std::vector<bool> redirects;
        std::size_t const firstExternal = longs.size();
        for (GroupReference const& reference : player->GetGroup()->GetMembers())
        {
            Player* const other = reference.GetSource();
            if (!other || other == player || !other->IsAlive() || !other->IsInWorld() || other->GetMap() != player->GetMap())
                continue;
            std::vector<std::tuple<uint32, uint32, uint32>> spells;
            sBotRotationMgr->ExternalsOf(other, spells);
            for (auto const& [spell, recoveryMs, readyInMs] : spells)
            {
                Value::Effect effect = EffectOf(other, spell);
                SpellInfo const* const info = effect.Share > 0.0f ? sSpellMgr->GetSpellInfo(BotDefensiveAura::Of(spell), DIFFICULTY_NONE) : nullptr;
                if (!info)
                    continue;
                effect.DurationMs = StandsMs(info, other);
                Aura const* const standing = player->GetAura(info->Id, other->GetGUID());
                Value::Planned one;
                one.Takes = effect;
                one.RecoverySec = recoveryMs / 1000;
                one.ReadySec = (readyInMs + 999) / 1000;
                one.StandsSec = standing ? uint32(std::max(0, standing->GetDuration()) + 500) / 1000 : 0;
                // One whose caster would fall to what it takes over does not go up now.
                if (!one.ReadySec && sBotRotationMgr->RedirectFells(other, player, info, 0.0f))
                    one.ReadySec = 1;
                longs.push_back(one);
                externals.emplace_back(other->GetGUID(), spell);
                redirects.push_back(info->HasAura(SPELL_AURA_SPLIT_DAMAGE_PCT));
            }
        }
        std::vector<Value::Use> const uses = Value::PlanUses(gather, longs);
        uint32 const peakSec = uint32(std::max_element(gather.begin(), gather.end(), [](Value::Second const& a, Value::Second const& b) { return a.Danger(1.0f) < b.Danger(1.0f); })
            - gather.begin());
        for (int32 const at : longOf)
        {
            // The rotation presses these itself; what only raises the parry is kept for the stand.
            if (ahead.Goes.size() >= decided)
            {
                Value::Effect const& takes = longs[std::size_t(at)].Takes;
                ahead.Goes.push_back(false);
                ahead.Kept.push_back(!gather.front().Faces && takes.Share <= 0.0f && takes.HealthShare <= 0.0f);
                continue;
            }
            if (auto const guard = at >= 0 ? guardMs.find(std::size_t(at)) : guardMs.end(); guard != guardMs.end())
            {
                ahead.Goes.push_back(!guard->second && gather.front().Pct > 0.0f);
                ahead.Kept.push_back(guard->second != 0);
                continue;
            }
            if (auto const guard = absorbGuardMs.find(ahead.Goes.size()); guard != absorbGuardMs.end())
            {
                ahead.Goes.push_back(!guard->second && gather.front().Pct > 0.0f);
                ahead.Kept.push_back(guard->second != 0);
                continue;
            }
            ahead.Goes.push_back(at >= 0 && uses[std::size_t(at)].Now && gather.front().Pct > 0.0f);
            ahead.Kept.push_back(at >= 0 && Value::KeptForGather(uses[std::size_t(at)], longs[std::size_t(at)].RecoverySec, peakSec));
        }
        for (std::size_t i = 0; i < externals.size() && !state.External.second; ++i)
            if (uses[firstExternal + i].Now && gather.front().Pct > 0.0f && (!redirects[i]
                || Value::LeastPct(gather, longs, healthPct, longs[firstExternal + i].Takes.DurationMs / 1000, Value::FALLS_DEVIATIONS) <= Value::REDIRECT_PCT))
                state.External = externals[i];
        // The tank is in danger when the gather takes all it has before the healer's next heal lands, beyond what its own heal gives back.
        answerMs = Value::BLOW_MS;
        facts.ReachesPct = Value::ReachesPct(gather, longs, answerMs, Value::DANGER_DEVIATIONS);
        if (Value::InDanger(facts, near))
        {
            answerMs = std::clamp(NextHealMs(player), Value::LEAST_ANSWER_MS, Value::BLOW_MS);
            facts.ReachesPct = Value::ReachesPct(gather, longs, answerMs, Value::DANGER_DEVIATIONS);
        }
        // The next one waits until the forecast shows what the last one takes off.
        facts.Endangered = Value::InDanger(facts, near) && !justPressed;
        facts.Falls = facts.Endangered && facts.HealthPct + facts.ShortHealPct <= Value::ReachesPct(gather, longs, answerMs, Value::FALLS_DEVIATIONS);
        Value::Outlook casts = near;
        std::erase_if(casts.Hits, [](Value::Incoming const& hit) { return hit.Melee; });
        std::erase_if(casts.Streams, [](Value::Incoming const& stream) { return stream.Melee; });
        facts.Deadly = facts.Deadly && !justPressed
            && !Value::HealsFirst(facts, Value::ReachesPct(gather, longs, Value::LEAST_ANSWER_MS, Value::DANGER_DEVIATIONS), Value::LossPct(casts, 0, Value::BLOW_MS));
    }
    state.Open = Value::Opens(facts, blowAhead);
    Value::Verdict verdict = Value::Verdict::NoneReady;
    std::optional<Value::Choice> const choice = Value::Choose(facts, outlook, options, state.Track, &verdict, ahead);
    uint32 const spell = choice ? ready[choice->Index].Spell : 0;
    // A dying tank with a plan of its gather gets the one that is chosen, not whichever its rotation names first.
    state.Open = state.Open && !(facts.Gathers && choice);
    // The relief's call for any defensive is the plan's to answer.
    if (facts.Gathers && !state.Open)
        std::erase_if(member.Hits, [&](BotDefensivePlan::Hit const& hit) { return hit.Caster == player->GetGUID() && !hit.Spell && !hit.Planned; });
    uint32 const leadMs = BotDefensivePlan::Config().LeadMs;
    if (choice && (spell != state.Spell || nowMs - state.SinceMs >= leadMs))
    {
        state.SinceMs = nowMs;
        auto const peak = std::max_element(gather.begin(), gather.end(), [](Value::Second const& a, Value::Second const& b) { return a.Danger(1.0f) < b.Danger(1.0f); });
        BotEvent("Group", "controller", "defensive_worth").Bot(player).By("framework").UInt("spell", spell).Real("worth_pct", choice->WorthPct)
            .Real("loss_pct", choice->LossPct).Real("bar_pct", choice->BarPct).Real("ahead_pct", lossPct).Real("hp_pct", facts.HealthPct)
            .Real("heal_pct_sec", facts.HealPctPerSec).Bool("tank", tank).Bool("deadly", facts.Deadly).Bool("endangered", facts.Endangered).Real("lost_pct", facts.LostPct).UInt("samples", state.Track.Count())
            .UInt("ready", uint32(options.size())).Real("fight_left_s", fightLeftSec)
            .Real("usual_pct", state.Track.UsualBest(options[choice->Index].RecoveryMs).value_or(-1.0f)).Int("next_ms", ahead.NextMs ? int32(*ahead.NextMs) : -1)
            .Real("rest_pct", ahead.RestPct).Bool("gathers", facts.Gathers).Real("gather_now_pct", gather.empty() ? -1.0f : gather.front().Pct)
            .Real("gather_danger", gather.empty() ? -1.0f : gather.front().Danger(1.0f))
            .Real("gather_peak_danger", peak == gather.end() ? -1.0f : peak->Danger(1.0f)).Int("gather_peak_s", peak == gather.end() ? -1 : int32(peak - gather.begin()))
            .UInt("gather_left_s", uint32(gather.size())).Real("reaches_pct", facts.ReachesPct).Real("short_heal_pct", facts.ShortHealPct)
            .Bool("falls", facts.Falls).Bool("goes", choice->Index < ahead.Goes.size() && ahead.Goes[choice->Index]).Bool("kept", choice->Index < ahead.Kept.size() && ahead.Kept[choice->Index])
            .UInt("answer_ms", answerMs).Emit();
    }
    state.Spell = spell;

    std::vector<uint32> held;
    if (!state.Open)
        for (std::size_t i = 0; i < decided; ++i)
            if (ready[i].Spell != spell)
                held.push_back(ready[i].Spell);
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
    // The ticks of the auras on it kill through all that stands on it already: the projection counts that.
    bool const byAuras = view.DeadlyStaying && view.StayingByAbility && view.StayingDriver < 0;
    member.Hits.push_back({ player->GetGUID(), spell, state.SinceMs + leadMs, facts.HealthPct - lossPct, spell, byAuras || facts.Gathers, 0, (byAuras && !justPressed) || facts.Gathers });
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

std::optional<float> BotDefensiveOrders::RedirectLeavesPct(Player* caster, Player const* tank, SpellInfo const* info)
{
    BotControllerRef const controller = BotControllerRef::OfObject(caster);
    MemberState const* const plan = controller ? PlanOf(*controller, tank) : nullptr;
    if (!plan || plan->GatherSeconds.empty())
        return std::nullopt;
    auto const body = std::find(plan->GatherBodies.begin(), plan->GatherBodies.end(), caster->GetGUID());
    if (body == plan->GatherBodies.end())
        return std::nullopt;
    float sharePct = 0.0f;
    for (SpellEffectInfo const& part : info->GetEffects())
        if (part.IsAura(SPELL_AURA_SPLIT_DAMAGE_PCT))
            sharePct = std::max(sharePct, float(part.CalcValue(caster)));
    // Its own immunity to every school (Divine Shield) stops what is handed for as long as it lasts.
    int32 immuneMs = 0;
    for (AuraEffect const* const immunity : caster->GetAuraEffectsByType(SPELL_AURA_SCHOOL_IMMUNITY))
        if ((uint32(immunity->GetMiscValue()) & SPELL_SCHOOL_MASK_ALL) == SPELL_SCHOOL_MASK_ALL)
            immuneMs = std::max(immuneMs, immunity->GetBase()->IsPermanent() ? std::numeric_limits<int32>::max() : immunity->GetBase()->GetDuration());
    std::size_t const at = std::size_t(body - plan->GatherBodies.begin());
    double aimed = 0.0;
    if (uint32(immuneMs) < Value::WEIGHED_MS)
    {
        aimed = double(AheadPctOf(caster, Value::WEIGHED_MS)) * double(caster->GetMaxHealth()) / 100.0;
        for (std::size_t second = 0; second < std::min<std::size_t>(Value::WEIGHED_MS / 1000, plan->GatherSeconds.size()); ++second)
            if (at < plan->GatherSeconds[second].Members.size())
                aimed -= plan->GatherSeconds[second].Members[at].Loss;
    }
    return float(BotGatherProjection::RedirectLeavesPct(plan->GatherSeconds, at, double(sharePct) / 100.0, (StandsMs(info, caster) + 999) / 1000,
        std::size_t(immuneMs / 1000), double(caster->GetHealth()), double(caster->GetMaxHealth()), aimed));
}

std::pair<ObjectGuid, uint32> BotDefensiveOrders::ExternalFor(BotInstanceController& controller, Player const* tank)
{
    MemberState const* const plan = PlanOf(controller, tank);
    return plan ? plan->External : std::pair<ObjectGuid, uint32>();
}

bool BotDefensiveOrders::Decides(Player const* bot, uint32 spell)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    return plan && ((spell && plan->KeptButton == spell) || std::find(plan->Decides.begin(), plan->Decides.end(), spell) != plan->Decides.end());
}

bool BotDefensiveOrders::Holds(Player const* bot, uint32 spell)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    if (plan && spell && (plan->KeptButton == spell || std::find(plan->GuardKept.begin(), plan->GuardKept.end(), spell) != plan->GuardKept.end()))
        return true;
    return plan && !plan->Open && plan->Spell != spell && std::find(plan->Decides.begin(), plan->Decides.end(), spell) != plan->Decides.end();
}

bool BotDefensiveOrders::KeptForPlan(Player const* bot, uint32 spell)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    return plan && std::find(plan->PlanKept.begin(), plan->PlanKept.end(), spell) != plan->PlanKept.end();
}

float BotDefensiveOrders::WorthOf(Player* bot, uint32 spell)
{
    Value::Effect effect = EffectOf(bot, spell);
    SpellInfo const* const info = effect.Any() ? sSpellMgr->GetSpellInfo(BotDefensiveAura::Of(spell), DIFFICULTY_NONE) : nullptr;
    if (!info)
        return 0.0f;
    effect.DurationMs = StandsMs(info, bot);
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    return plan ? Value::WorthPct(plan->Near, effect) : 0.0f;
}

float BotDefensiveOrders::LastWorthOf(Player* bot, uint32 spell)
{
    Value::Effect effect = EffectOf(bot, spell, true);
    SpellInfo const* const info = effect.Any() ? sSpellMgr->GetSpellInfo(BotDefensiveAura::Of(spell), DIFFICULTY_NONE) : nullptr;
    if (!info)
        return 0.0f;
    effect.DurationMs = StandsMs(info, bot);
    float const lostPct = LostPctOf(bot);
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    return plan ? Value::WorthPct(Value::WithFelt(plan->Near, lostPct), effect) : 0.0f;
}

bool BotDefensiveOrders::StopsAhead(Player* bot, uint32 spell)
{
    Value::Effect const effect = EffectOf(bot, spell, true);
    BotControllerRef const controller = effect.Share >= 1.0f ? BotControllerRef::OfObject(bot) : BotControllerRef();
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    return plan && !plan->Near.Hits.empty() && Value::Carries(plan->Near, effect.Schools);
}

float BotDefensiveOrders::AheadPctOf(Player const* bot, uint32 lengthMs)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    return plan ? Value::LossPct(plan->Near, 0, lengthMs) : 0.0f;
}

bool BotDefensiveOrders::WearsStance(Player* bot, uint32 stance)
{
    Value::Effect const effect = EffectOf(bot, stance);
    SpellInfo const* const info = effect.Any() ? sSpellMgr->GetSpellInfo(stance, DIFFICULTY_NONE) : nullptr;
    BotControllerRef const controller = info ? BotControllerRef::OfObject(bot) : BotControllerRef();
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    if (!plan)
        return false;
    return Value::WearsStance(plan->Near, effect, bot->GetHealthPct(), bot->HasAura(stance, bot->GetGUID()),
        std::max(info->RecoveryTime, info->CategoryRecoveryTime));
}

float BotDefensiveOrders::LostPctOf(Player const* player)
{
    BotControllerRef const controller = BotControllerRef::OfObject(player);
    MemberState const* const plan = controller ? PlanOf(*controller, player) : nullptr;
    float lost = 0.0f;
    if (plan)
        for (auto const& [atMs, pct] : plan->Losses)
            if (GameTime::GetGameTimeMS() - atMs <= Value::LOST_MS)
                lost += pct;
    return GoingLossPct(player, lost);
}

float BotDefensiveOrders::NearLossPct(Player const* bot)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    float loss = 0.0f;
    if (plan)
        for (Value::Incoming const& hit : plan->Near.Hits)
            if (!hit.Burns && hit.Ms < Value::BLOW_MS)
                loss += hit.Pct;
    return loss;
}

std::pair<uint32, uint32> BotDefensiveOrders::KeptCastOf(Player const* bot)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    return plan ? std::pair(plan->KeptCast, plan->KeptLandMs) : std::pair<uint32, uint32>();
}

void BotDefensiveOrders::NoteKept(Player const* bot)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return;
    MemberState& state = controller->ResourceBoard().Worth.Members[bot->GetGUID()];
    bool const up = state.KeptLandMs != 0;
    state.KeptPct = up ? bot->GetHealthPct() : -1.0f;
    state.KeptAt = up ? std::optional<Position>(bot->GetPosition()) : std::nullopt;
    state.KeptCast = state.KeptLandMs = 0;
}

std::optional<Position> BotDefensiveOrders::KeptPlaceOf(Player const* bot)
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    MemberState const* const plan = controller ? PlanOf(*controller, bot) : nullptr;
    return plan ? plan->KeptAt : std::nullopt;
}
