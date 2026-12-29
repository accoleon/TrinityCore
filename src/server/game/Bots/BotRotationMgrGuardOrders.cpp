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

#include "BotAftercare.h"
#include "BotAmbientHeal.h"
#include "BotCooldownBoard.h"
#include "BotExternalPlanner.h"
#include "BotPickUpRules.h"
#include "BotRotationMgr.h"
#include "BotPullApproachOrders.h"
#include "BotAuraLoss.h"
#include "BotBlowHeal.h"
#include "BotBurstOrders.h"
#include "BotBurstPlan.h"
#include "BotConsumables.h"
#include "BotAI.h"
#include "BotDefensiveAura.h"
#include "BotDefensiveOrders.h"
#include "BotDungeonMgr.h"
#include "BotEventLog.h"
#include "BotGatherKit.h"
#include "BotHealPredict.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotOrderEmit.h"
#include "BotQuestMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotHealProjectMath.h"
#include "BotTankRelief.h"
#include "BotTankTools.h"
#include "BotTimeline.h"
#include "BotTravelMgr.h"
#include "BotTurn.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <tuple>

using namespace BotRotationDetail;

namespace
{
    using BotBurstPlan::Action;
    using BotBurstPlan::Cover;

    BotBlowHeal::Config const BLOW;
    constexpr uint32 PARTY_MEMBERS = 5;
    // The melee of a pack takes a member's health in many swings: such a death counts from this health on. A hit that kills counts at any.
    constexpr float MELEE_DEATH_PCT = 60.0f;
    constexpr uint32 LONG_DEFENSIVE_MS = 120000;
    constexpr uint32 LONGEST_DEFENSIVE_MS = 180000;
    // A defensive that is back this soon answers the damage that already runs; one a bleed takes the member below half its health for is not kept.
    constexpr uint32 SHORT_DEFENSIVE_MS = BotTankRelief::SHORT_DEFENSIVE_MS;
    constexpr float SHORT_DEFENSIVE_PCT = 50.0f;
    // A healer keeps this much of its health past the auras on it: it heals the others with the same casts.
    constexpr float HEALER_SPARE_PCT = 20.0f;
    // A member at this much of its health takes little of a heal in before the next hit on it.
    constexpr float HEALED_PCT = 90.0f;
    // A health potion gives half the health once in five minutes: above this most of it is lost, and the member has none at its next low health.
    constexpr float POTION_PCT = 60.0f;
    // A health potion or healthstone of the plan is for a member at this health or less: above it one goes only before a death that is near.
    constexpr float ITEM_HEAL_PCT = 65.0f;
    // The healer stands for a death this near.
    constexpr uint32 STAND_FOR_MS = 5000;
    // It stands for a member at this health or less whose auras take this much more of it in the time it stands for a death.
    constexpr float STAND_FOR_PCT = 70.0f;
    constexpr float STAND_FOR_LOSS_PCT = 15.0f;
    // A cooldown longer than this answers its own blow or belongs to a plan.
    constexpr uint32 LONGEST_HEAL_RECOVERY_MS = 60000;
    // How long a look at the strikes ahead holds.
    constexpr uint32 STRIKE_LOOK_MS = 250;
    // The global cooldown of a heal without haste, and the shortest one haste leaves.
    constexpr float WHOLE_GCD_MS = 1500.0f;
    constexpr float LEAST_GCD_MS = 750.0f;
    constexpr uint32 SPELL_SPIRIT_LINK_TOTEM = 98008;
    constexpr uint32 SPELL_ANTI_MAGIC_ZONE = 51052;
    // A Lightsmith's Holy Power in a party goes to Word of Glory, which heals the one member for more than Light of Dawn gives it.
    constexpr uint32 SPELL_LIGHT_OF_DAWN = 85222;
    constexpr uint32 SPELL_HOLY_BULWARK = 432459;

    /// Whether a damage event strikes its member for sure: no pick of one of several, no cast that may not come, and no melee swing, which the healing of the fight answers.
    bool Certain(BotTimeline::List const& list, BotTimeline::PathEvent const& event)
    {
        if (event.Entry < 0 || uint32(event.Entry) >= list.Entries.size())
            return true;
        BotTimeline::Entry const& entry = list.Entries[uint32(event.Entry)];
        return entry.SpellId && entry.Chance >= 100 && (event.TargetIndex >= entry.Targets.size() || entry.Targets[event.TargetIndex].SplitOver <= 1);
    }

    /// The direct heals of \a bot's rotation that it can cast on a member now, each as the spell its button casts (Healing Wave in place of
    /// Healing Surge for a Restoration shaman).
    std::vector<SpellInfo const*> HealsOf(Player* bot)
    {
        std::vector<SpellInfo const*> heals;
        BotRotationDsl::Program const* const program = RotationProgramOf(bot);
        if (!program)
            return heals;
        bool const moving = bot->isMoving();
        for (BotRotationDsl::Rule const& rule : program->Rules())
        {
            if (rule.Action.Kind != BotRotationDsl::ActionKind::Cast)
                continue;
            SpellInfo const* const button = sSpellMgr->GetSpellInfo(rule.Action.SpellId, DIFFICULTY_NONE);
            if (!button || !bot->HasSpell(button->Id) || (button->Id == SPELL_LIGHT_OF_DAWN && bot->HasSpell(SPELL_HOLY_BULWARK)))
                continue;
            SpellInfo const* const info = static_cast<Unit const*>(bot)->GetCastSpellInfo(button).SpellInfo;
            if (!info || info->IsPassive() || (!IsDirectHealingSpell(info) && !ScriptHealOf(bot, info)) || std::find(heals.begin(), heals.end(), info) != heals.end())
                continue;
            if (!bot->GetSpellHistory()->IsReady(info) || (moving && info->CalcCastTime()))
                continue;
            std::vector<SpellPowerCost> const costs = info->CalcPowerCost(bot, info->GetSchoolMask());
            if (std::any_of(costs.begin(), costs.end(), [&](SpellPowerCost const& cost) { return cost.Power != POWER_HEALTH && bot->GetPower(cost.Power) < cost.Amount; }))
                continue;
            // A cooldown of the plan, and a long one of the rotation, answers its own blow.
            if (info->RecoveryTime > LONGEST_HEAL_RECOVERY_MS || BotBurstOrders::GuardKeptMs(bot, Action::Spell, info->Id))
                continue;
            heals.push_back(info);
        }
        return heals;
    }

    uint32 HealCastMs(Player* bot, SpellInfo const* info)
    {
        int32 castMs = info->CalcCastTime();
        if (castMs <= 0)
            return 0;
        bot->ModSpellCastTime(info, castMs);
        return uint32(std::max<int32>(0, castMs));
    }

    float HealMana(Player* bot, SpellInfo const* info)
    {
        float mana = 0.0f;
        for (SpellPowerCost const& cost : info->CalcPowerCost(bot, info->GetSchoolMask()))
            if (cost.Power == POWER_MANA)
                mana += float(cost.Amount);
        return mana;
    }

    std::vector<float> HealAmounts(Player* bot, SpellInfo const* info, Player* target, std::vector<Player*> const& members, uint32 castMs, uint32 landMs)
    {
        std::vector<HealHit> hits;
        CollectHealEffects(bot, info, target, members, castMs, 0, false, landMs, 1.0f, 0, hits);
        if (SpellInfo const* const more = ScriptHealOf(bot, info))
            CollectHealEffects(bot, more, target, members, castMs, 0, false, landMs, 1.0f, 0, hits);
        std::vector<float> amounts(members.size(), 0.0f);
        for (HealHit const& hit : hits)
            for (std::size_t i = 0; i < members.size(); ++i)
                if (members[i] == hit.Member)
                    amounts[i] += hit.Amount;
        return amounts;
    }

    /// The health each of \a party loses a second until a heal of \a healer is in, by its projection; negative where the others' heals, the heals over
    /// time and the totems raise it.
    std::vector<float> NetLossPerSec(Player* healer, std::vector<Player*> const& party)
    {
        std::vector<float> loses(party.size(), 0.0f);
        float const aheadSec = float(sBotHealPredict->GetPredictMs()) / 1000.0f;
        for (std::size_t i = 0; aheadSec > 0.0f && i < party.size(); ++i)
            loses[i] = (party[i]->GetHealthPct() - sBotRotationMgr->ProjectedHealthPct(healer, party[i])) / 100.0f * float(party[i]->GetMaxHealth()) / aheadSec;
        return loses;
    }

    /// What a heal does on a member on average, its criticals counted, which heal twice as much.
    struct Expected
    {
        float Restores = 0.0f;
        float Whole = 0.0f;             // the overhealing with it
    };
    Expected ExpectedOf(Player const* member, float amount, float lossPerSec, uint32 castMs, float critShare)
    {
        float const health = float(member->GetHealth()), max = float(member->GetMaxHealth());
        return { (1.0f - critShare) * BotBlowHeal::TakenIn(amount, health, max, lossPerSec, castMs) + critShare * BotBlowHeal::TakenIn(2.0f * amount, health, max, lossPerSec, castMs),
            (1.0f + critShare) * amount };
    }

    float HealCritShare(Player const* healer, SpellInfo const* info)
    {
        return info->HasAttribute(SPELL_ATTR0_CU_CAN_CRIT) ? std::clamp(*healer->m_activePlayerData->SpellCritPercentage / 100.0f, 0.0f, 1.0f) : 0.0f;
    }

    /// The recovery of a heal of \a bot: the charges it has (one or none without charges) and when the next is back, were it cast now.
    struct HealRecovery
    {
        uint32 Charges = 0;
        uint32 BackInMs = 0;
        uint32 WholeMs = 0;

        bool Keepable() const { return WholeMs > BLOW.LongMs && WholeMs <= LONGEST_HEAL_RECOVERY_MS; }
    };
    HealRecovery HealRecoveryOf(Player* bot, SpellInfo const* info)
    {
        SpellHistory const* const history = bot->GetSpellHistory();
        HealRecovery recovery;
        if (uint32 const category = info->ChargeCategoryId; category && history->GetMaxCharges(category) > 0)
        {
            recovery.Charges = uint32(std::max<int32>(0, history->GetCharges(category)));
            recovery.WholeMs = uint32(std::max<int32>(0, history->GetChargeRecoveryTime(category)));
            uint32 const running = uint32(std::max<int32>(0, history->GetChargeRecoveryRemaining(category)));
            recovery.BackInMs = running ? running : recovery.WholeMs;
            return recovery;
        }
        recovery.WholeMs = SpellRecoveryMs(info, bot);
        uint32 const runningMs = ReadyInMs(bot, info);
        recovery.Charges = runningMs ? 0 : 1;
        recovery.BackInMs = runningMs ? runningMs : recovery.WholeMs;
        return recovery;
    }

    /// The ticks certain to strike \a player past what the timeline looks ahead, as beats from now up to `DrainMs`: those left of the harmful auras on it,
    /// and the later hits of the casts that are not such an aura yet.
    void AddPastHorizon(BotTimeline::List const& list, Player* player, uint32 ageMs, std::vector<BotBlowHeal::Beat>& beats)
    {
        std::vector<HostilePeriodicTick> ticks;
        CollectHostilePeriodicTicks(player, BLOW.DrainMs, ticks);
        std::vector<std::pair<uint32, float>> later;
        for (HostilePeriodicTick const& tick : ticks)
            BotAuraLoss::Landing({ tick.Amount, tick.FirstMs, uint32(tick.PeriodMs), tick.Ticks, tick.LastShare, tick.LastMs, 0, tick.Taken }, later);
        for (auto const& [atMs, amount] : later)
            if (atMs + ageMs > list.HorizonMs)
                beats.push_back({ atMs, amount });
        for (BotTimeline::Entry const& entry : list.Entries)
            if (entry.SpellId && entry.Chance >= 100)
                for (BotTimeline::Target const& target : entry.Targets)
                    if (target.Member == player->GetGUID() && target.SplitOver <= 1 && !target.OnAura)
                        for (uint32 k = 1; k < target.HitCount(); ++k)
                            if (uint32 const atMs = target.ImpactMs + k * target.HitIntervalMs(); atMs > list.HorizonMs && atMs > ageMs)
                                beats.push_back({ atMs - ageMs, target.HitAt(k) });
    }

    /// The pulses left within `DrainMs` of the healing cooldowns that run on the party's healers and reach \a player, as beats from now. Such a cooldown
    /// ticks on its caster and heals the party from a script, so no aura on the healed member shows it.
    void AddGroupPulses(Player* player, std::vector<BotBlowHeal::Beat>& beats)
    {
        struct Pulse { uint32 Aura; SpellEffIndex Effect; uint32 Heal; };
        constexpr Pulse PULSES[] = { { 108280, EFFECT_1, 114942 } };    // Healing Tide Totem
        Group* const group = player->GetGroup();
        if (!group || group->GetMembersCount() > PARTY_MEMBERS)
            return;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const healer = reference.GetSource();
            if (!healer || !healer->IsAlive() || healer->GetMap() != player->GetMap())
                continue;
            for (Pulse const& pulse : PULSES)
            {
                AuraEffect const* const effect = healer->GetAuraEffect(pulse.Aura, pulse.Effect);
                SpellInfo const* const info = effect && effect->GetPeriod() > 0 ? sSpellMgr->GetSpellInfo(pulse.Heal, DIFFICULTY_NONE) : nullptr;
                if (!info)
                    continue;
                float const amount = HealAmounts(healer, info, healer, { player }, 0, 1).front();
                if (amount <= 0.0f)
                    continue;
                int32 const period = effect->GetPeriod();
                int32 const duration = effect->GetBase()->GetDuration();
                for (int32 at = std::max(1, period - effect->GetPeriodicTimer()); at <= int32(BLOW.DrainMs) && (duration < 0 || at <= duration); at += period)
                    beats.push_back({ uint32(at), -amount });
            }
        }
    }

    /// The healing of the timeline's \a member that is under way: the heals being cast and the ticks of those that run, as beats from now.
    void AddHealsUnderWay(BotTimeline::List const& list, BotTimeline::Member const& member, uint32 ageMs, bool casting, std::vector<BotBlowHeal::Beat>& beats)
    {
        for (BotTimeline::HealPart const& part : member.Parts)
        {
            std::string_view const kind = part.Kind;
            if ((kind != "hot" && !(kind == "cast" && casting)) || !part.Ticks)
                continue;
            uint32 const everyMs = part.Ticks > 1 && list.HorizonMs > part.AtMs ? (list.HorizonMs - part.AtMs) / part.Ticks : 0;
            for (uint32 k = 0; k < part.Ticks; ++k)
                if (uint32 const atMs = part.AtMs + k * everyMs; atMs > ageMs)
                    beats.push_back({ atMs - ageMs, -part.Amount / float(part.Ticks) });
        }
        if (Player* const player = ObjectAccessor::FindPlayer(member.Guid))
            AddGroupPulses(player, beats);
    }

    /// The healing of \a member past what the timeline looks ahead, or not on it: the ticks left of the heals over time that run, and
    /// what it receives without a paid cast, as beats from now up to `DrainMs`.
    void AddHealsToCome(BotTimeline::List const& list, BotTimeline::Member const& member, Player* player, uint32 ageMs, std::vector<BotBlowHeal::Beat>& beats)
    {
        for (AuraEffect const* const effect : player->GetAuraEffectsByType(SPELL_AURA_PERIODIC_HEAL))
        {
            Unit const* const caster = effect->GetCaster();
            int32 const period = effect->GetPeriod();
            if (!caster || period <= 0)
                continue;
            auto const part = std::ranges::find_if(member.Parts, [&](BotTimeline::HealPart const& one)
                { return std::string_view(one.Kind) == "hot" && one.SpellId == effect->GetId() && one.Ticks && one.Healer == caster->GetName(); });
            if (part == member.Parts.end())
                continue;
            int32 const duration = effect->GetBase()->GetDuration();
            for (int32 at = std::max(1, period - effect->GetPeriodicTimer()); at <= int32(BLOW.DrainMs) && (duration < 0 || at <= duration); at += period)
                if (uint32(at) + ageMs > list.HorizonMs)
                    beats.push_back({ uint32(at), -part->Amount / float(part->Ticks) });
        }
        if (float const perSec = BotAmbientHeal::PerSec(player->GetGUID()) * BLOW.AmbientShare; perSec > 0.0f)
            for (uint32 at = BLOW.AmbientFromMs; at <= BLOW.DrainMs; at += IN_MILLISECONDS)
                beats.push_back({ at, -perSec });
    }

    /// How long until what fights \a member next hits it: a swing or a cast of a creature that attacks it, a tick of a harmful effect on it. 0 when
    /// no creature swings at it: what it loses then has a source that is not read here.
    uint32 NextHarmMs(Player* member)
    {
        uint32 nextMs = std::numeric_limits<uint32>::max();
        bool swings = false;
        for (Unit* const enemy : member->getAttackers())
        {
            if (!enemy->IsAlive())
                continue;
            uint32 swingMs = 0;
            if (enemy->HasUnitState(UNIT_STATE_CHARGING))
                return 0;
            if (MeleeSwingDelayMs(enemy, swingMs))
            {
                swings = true;
                nextMs = std::min(nextMs, swingMs);
            }
            if (Spell const* const spell = enemy->GetCurrentSpell(CURRENT_GENERIC_SPELL); spell && spell->getState() == SPELL_STATE_PREPARING)
                nextMs = std::min(nextMs, uint32(std::max<int32>(0, spell->GetTimer())));
        }
        if (!swings)
            return 0;
        for (AuraEffect const* const effect : member->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE))
            if (int32 const period = effect->GetPeriod(); period > 0)
                nextMs = std::min(nextMs, uint32(std::max(0, period - effect->GetPeriodicTimer())));
        return nextMs;
    }

    /// The living healer of \a member's party that reaches it now; null when there is none or it cannot act.
    Player* HealerOf(Player* member)
    {
        Group* const group = member->GetGroup();
        if (!group || group->GetMembersCount() > PARTY_MEMBERS)
            return nullptr;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const one = reference.GetSource(); one && one->GetMap() == member->GetMap() && one->IsAlive() && sBotRotationMgr->IsPartyHealer(one))
                return CanAct(one) && (one == member || (one->IsWithinDistInMap(member, 40.0f) && one->IsWithinLOSInMap(member))) ? one : nullptr;
        return nullptr;
    }

    /// The first heal \a healer lands on \a member from now, as a beat with its amount.
    std::optional<BotBlowHeal::Beat> NextHeal(Player* healer, Player* member)
    {
        uint32 const busyMs = CastLeftMs(healer);
        std::optional<BotBlowHeal::Beat> next;
        std::vector<Player*> const on = { member };
        for (SpellInfo const* const info : HealsOf(healer))
        {
            uint32 const castMs = HealCastMs(healer, info);
            uint32 const gcdMs = uint32(std::max<int64>(0, healer->GetSpellHistory()->GetRemainingGlobalCooldown(info).count()));
            uint32 const atMs = std::max(busyMs, gcdMs) + castMs + BLOW.LandSlackMs;
            float const amount = HealAmounts(healer, info, member, on, castMs, castMs + 1).front();
            if (amount > 0.0f && (!next || atMs < next->Ms || (atMs == next->Ms && amount > next->Amount)))
                next = BotBlowHeal::Beat{ atMs, amount };
        }
        return next;
    }

    /// The ticks of \a member's own deferred pool within `NearMs`, as beats from now.
    void AddDeferredTicks(Player* member, std::vector<BotBlowHeal::Beat>& beats)
    {
        for (AuraEffect const* const ticks : member->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE))
            if (ticks->GetId() == BotTankTools::DEFER_TICK_SPELL && ticks->GetPeriod() > 0)
                for (int32 at = std::max(1, ticks->GetPeriod() - ticks->GetPeriodicTimer()); at <= int32(BLOW.NearMs); at += ticks->GetPeriod())
                    beats.push_back({ uint32(at), float(std::max(0, ticks->GetAmountAsInt())) });
    }

    /// The heal \a tank gives itself with its next cast (a Death Strike it can pay for, with a victim in reach), as a beat from now; none for a tank that
    /// cannot act.
    std::optional<BotBlowHeal::Beat> NextOwnHeal(Player* tank)
    {
        if (!CanAct(tank))
            return std::nullopt;
        SpellInfo const* const strike = sSpellMgr->GetSpellInfo(BotTankTools::RECORD_STRIKE, DIFFICULTY_NONE);
        float const pct = strike ? BotTankTools::RecordHealPct(tank) : 0.0f;
        if (pct <= 0.0f)
            return std::nullopt;
        uint32 const gcdMs = uint32(std::max<int64>(0, tank->GetSpellHistory()->GetRemainingGlobalCooldown(strike).count()));
        return BotBlowHeal::Beat{ std::max(gcdMs, CastLeftMs(tank)) + BLOW.LandSlackMs, pct * float(tank->GetMaxHealth()) / 100.0f };
    }

    /// Whether \a member dies within seconds for sure: by hits certain to strike it, against the healing under way and the healer's next heal, or
    /// as fast as it has just lost its health (`FallsNow`).
    /// The heaviest of the hits counts with its hardest roll.
    /// \a deferred: of a hit only what reaches the member's health counts, the rest with the ticks of its pool.
    /// \a full: asked for the member at its full health, by the known hits alone.
    /// \a healed: the healer's next heal goes to it, whoever stands lower.
    /// \a own: the heal of its own next cast counts too (`NextOwnHeal`).
    /// The ms until then, 0 for a death at any moment; nothing when it lives.
    std::optional<uint32> DeadInMs(Player* member, bool deferred, bool full, bool healed, bool own = false)
    {
        constexpr uint32 UNKICKED_MS = 1000;
        constexpr float ROLL_PCT = (BotHealProjectMath::HIT_ROLL_SPREAD - 1.0f) * 100.0f;
        if (!member || !member->IsAlive())
            return std::nullopt;
        if (!full && FallsNow(member))
            return 0;
        // Outside a fight no forecast is kept for it: what is on it decides.
        if (!full && !member->IsInCombat())
            if (std::optional<uint32> const deadMs = PeriodicDeathMs(member); deadMs && *deadMs <= BLOW.NearMs)
                return deadMs;
        BotTimeline::ListPtr list;
        BotTimeline::View const view = sBotRotationMgr->TimelineViewOf(member, nullptr, &list);
        uint32 const now = GameTime::GetGameTimeMS();
        if (!list || !view.Present || !view.DeadlyStaying || view.StayingLowestPct > ROLL_PCT)
            return std::nullopt;
        auto const projected = std::find_if(list->Members.begin(), list->Members.end(), [&](BotTimeline::Member const& one) { return one.Guid == member->GetGUID(); });
        if (projected == list->Members.end())
            return std::nullopt;

        uint32 const ageMs = now - list->BuiltMs;
        // A stun that lands within `NearMs` takes every later answer: what it holds the member for is judged before it, and all swings of it land.
        BotBlowHeal::Config blow = BLOW;
        bool const stunned = projected->HelplessMs > ageMs && projected->HelplessFromMs <= ageMs + BLOW.NearMs;
        if (stunned)
            blow.NearMs = std::max(blow.NearMs, projected->HelplessMs - ageMs);
        if (BotOrder::Diff(list->BuiltMs + view.StayingCrossMs, now) > int64(blow.NearMs))
            return std::nullopt;
        auto const landsWhole = [&](uint32 ms) { return stunned && ms >= projected->HelplessFromMs && ms < projected->HelplessMs; };
        bool const melee = member->GetHealthPct() <= MELEE_DEATH_PCT;
        std::vector<BotBlowHeal::Beat> beats;
        float absorb = 0.0f;
        float swingShare = 1.0f, castShare = 1.0f;
        if (deferred)
        {
            std::tie(swingShare, castShare) = HealthSharesOf(sBotHealPredict->Read(member->GetGUID()), float(std::max<uint64>(1, member->GetMaxHealth())));
            AddDeferredTicks(member, beats);
        }
        std::optional<std::size_t> heaviest;
        for (BotTimeline::PathEvent const& event : projected->Events)
            if (event.Kind == 2)
                absorb += event.Amount;
            else if (event.Kind == 0 && event.Ms > ageMs
                && (Certain(*list, event) || ((melee || landsWhole(event.Ms)) && event.Entry >= 0 && !list->Entries[uint32(event.Entry)].SpellId)))
            {
                BotTimeline::Entry const* const entry = event.Entry >= 0 ? &list->Entries[uint32(event.Entry)] : nullptr;
                bool const swing = entry && !entry->SpellId;
                // The projection halves a cast an interrupt may still stop: one that ends this soon is stopped no more.
                bool const whole = entry && event.Ms - ageMs <= UNKICKED_MS && event.TargetIndex < entry->Targets.size() && entry->Targets[event.TargetIndex].Halved;
                beats.push_back({ event.Ms - ageMs, event.Amount * (swing ? swingShare : castShare) * (whole ? 2.0f : 1.0f) });
                if (!swing && beats.back().Ms <= blow.NearMs && (!heaviest || beats[*heaviest].Amount < beats.back().Amount))
                    heaviest = beats.size() - 1;
            }
        if (heaviest)
            beats[*heaviest].Amount *= BotHealProjectMath::HIT_ROLL_SPREAD;
        Player* const healer = HealerOf(member);
        AddHealsUnderWay(*list, *projected, ageMs, healer && healer->GetCurrentSpell(CURRENT_GENERIC_SPELL), beats);
        if (own)
            if (std::optional<BotBlowHeal::Beat> const heal = NextOwnHeal(member))
                beats.push_back({ heal->Ms, -heal->Amount });
        float const max = float(std::max<uint64>(1, member->GetMaxHealth()));
        float const health = full ? max : float(member->GetHealth());
        std::optional<uint32> const deadMs = BotBlowHeal::DiesInMs(health, max, absorb, beats, std::nullopt, blow);
        if (!deadMs)
            return std::nullopt;
        // The healer has one next heal: it is the member's that is lowest.
        if (!healer || full || (!healed && std::any_of(list->Members.begin(), list->Members.end(), [&](BotTimeline::Member const& other)
            {
                Player const* const one = other.Guid != member->GetGUID() ? ObjectAccessor::GetPlayer(*member, other.Guid) : nullptr;
                return one && one->IsAlive() && one->GetHealthPct() < member->GetHealthPct();
            })))
            return deadMs;
        return BotBlowHeal::DiesInMs(health, max, absorb, std::move(beats), NextHeal(healer, member), blow);
    }
    bool Dies(Player* member, bool deferred = false, bool full = false) { return DeadInMs(member, deferred, full, false).has_value(); }

    /// Whether \a member dies without its own defensive of \a recoveryMs. The longest one of a tank that defers its damage waits for a death its health
    /// shows: counted whole, the swings of a pack kill such a tank on every pull.
    bool DiesWithoutOwn(Player* member, uint32 recoveryMs)
    {
        return Dies(member, recoveryMs >= LONGEST_DEFENSIVE_MS && BotTankRelief::CountsDeferred(BotTankTools::DefersDamage(member), member->GetHealthPct()));
    }

    /// Whether \a member has another answer than the kept \a spell: a defensive of its own that stands, or a ready one its plan leaves free. For
    /// a member other than the tank only one that takes something off what is ahead: a dodge answers no spell.
    bool CoveredWithout(Player* member, uint32 spell)
    {
        BotRotationDsl::Program const* const program = RotationProgramOf(member);
        if (!program)
            return false;
        bool const tank = sBotLfgMgr->IsPartyTank(member);
        for (BotDefensivePlan::Defensive const& own : OwnDefensivesOf(member, SelfDeadlySpellsOf(*program), GameTime::GetGameTimeMS()))
            if (own.Spell != spell && (tank || BotDefensiveOrders::LastWorthOf(member, own.Spell) > 0.0f) && (own.StandsUntilMs || (!own.ReadyInMs && !BotBurstOrders::GuardKeptMs(member, Action::Spell, own.Spell))))
                return true;
        return false;
    }

    /// Whether \a member can press a defensive of its own now that takes something off what is ahead.
    bool AnswersItself(Player* member)
    {
        BotRotationDsl::Program const* const program = CanAct(member) ? RotationProgramOf(member) : nullptr;
        return program && std::ranges::any_of(OwnDefensivesOf(member, SelfDeadlySpellsOf(*program), GameTime::GetGameTimeMS()), [&](BotDefensivePlan::Defensive const& own)
            { return !own.StandsUntilMs && !own.ReadyInMs && BotDefensiveOrders::LastWorthOf(member, own.Spell) > 0.0f; });
    }

    /// Whether \a spell of \a bot is one its plans keep for a moment: an own defensive, an external or group cooldown, or a spell the guard plan names.
    bool KeptByPlans(Player* bot, uint32 spell)
    {
        if (bot->GetGroup() && BotBurstOrders::GuardNames(bot, spell).value_or(false))
            return true;
        BotRotationDsl::Program const* const program = RotationProgramOf(bot);
        if (!program)
            return false;
        std::vector<uint32> const own = SelfDeadlySpellsOf(*program);
        if (std::find(own.begin(), own.end(), spell) != own.end())
            return true;
        std::vector<std::tuple<uint32, uint32, uint32>> others;
        sBotRotationMgr->ExternalsOf(bot, others);
        sBotRotationMgr->RaidCooldownsOf(bot, others);
        return std::any_of(others.begin(), others.end(), [&](auto const& one) { return std::get<0>(one) == spell; });
    }

    /// Whether the auras on \a member, whose rest is known, call for its own \a spell now: a short one before they take it below half its health,
    /// a long one when they would take all of it, or leave a healer too little.
    bool AurasCallFor(Player* member, uint32 recoveryMs)
    {
        float const lowestPct = sBotRotationMgr->AuraLossOf(member).LowestPct;
        return lowestPct + 1.0f < member->GetHealthPct()
            && lowestPct <= (recoveryMs <= SHORT_DEFENSIVE_MS ? SHORT_DEFENSIVE_PCT : sBotRotationMgr->IsPartyHealer(member) ? HEALER_SPARE_PCT : 0.0f);
    }

    /// Whether \a member's projection calls for a saving cooldown of \a recoveryMs its plan allows now. A pack's swings project every tank low at full
    /// health: a tank is in danger by the relief's count, and its longest defensive waits until that is grave.
    bool Endangered(Player* member, uint32 recoveryMs)
    {
        if (DiesWithoutOwn(member, recoveryMs) || AurasCallFor(member, recoveryMs))
            return true;
        BotTimeline::View const view = sBotRotationMgr->TimelineViewOf(member);
        bool const deadly = view.Present && view.DeadlyStaying;
        if (!sBotLfgMgr->IsPartyTank(member))
            return deadly;
        return (deadly && view.StayingByAbility)
            || (BotPullApproachOrders::ReliefDue(member) && (recoveryMs < LONGEST_DEFENSIVE_MS || BotPullApproachOrders::ReliefGrave(member)));
    }

    /// The share of its health \a tank loses a second, and the ms until it has none left, by its projection. With \a unhealed only the healing that
    /// goes on without a cast counts: the healer's own last heals and a potion say nothing of how long the tank lives without the next one.
    std::pair<float, uint32> TankLossOf(Player* tank, bool unhealed = false)
    {
        BotRotationMgr::HealProjection projection;
        sBotRotationMgr->ProjectedHealthPct(tank, tank, &projection, BotTankRelief::AHEAD_MS, false);
        BotTankRelief::Facts const facts{ projection.NowPct, projection.RateLossPct, projection.EventsLossPct, projection.StaggerPct, projection.HealRatePctPerSec, 0 };
        float const lossPerSec = BotTankRelief::LossPct(facts) * 1000.0f / float(BotTankRelief::AHEAD_MS);
        float healPerSec = std::clamp(facts.HealPctPerSec, 0.0f, BotTankRelief::HEAL_MAX_PCT_SEC);
        if (unhealed)
            healPerSec = std::min(healPerSec, BotAmbientHeal::PerSec(tank->GetGUID()) * 100.0f / float(std::max<uint64>(1, tank->GetMaxHealth())));
        return { lossPerSec, BotBlowHeal::RunsOutMs(tank->GetHealthPct(), lossPerSec, healPerSec) };
    }

    /// The tank of \a healer's party that falls by its projection, in the healer's reach; null with none.
    Player* FallingTankOf(Player* healer)
    {
        Group* const group = healer->GetGroup();
        if (!group || group->GetMembersCount() > PARTY_MEMBERS)
            return nullptr;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const one = reference.GetSource(); one && one != healer && one->GetMap() == healer->GetMap() && one->IsAlive() && sBotLfgMgr->IsPartyTank(one))
                return (BotPullApproachOrders::ReliefDue(one) || Dies(one) || TankLossOf(one).second <= BotBlowHeal::TANK_FALLS_MS) && healer->IsWithinDistInMap(one, 40.0f) && healer->IsWithinLOSInMap(one)
                    && !InterferenceRefuses(healer, one) ? one : nullptr;
        return nullptr;
    }

    /// Whether \a bot's cast in progress keeps a member alive or stops an enemy: its own guard does not break it.
    bool CastSaves(Player* bot)
    {
        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            if (Spell const* const current = bot->GetCurrentSpell(slot))
            {
                SpellInfo const* const info = current->GetSpellInfo();
                if (info->HasEffect(SPELL_EFFECT_INTERRUPT_CAST) || info->HasAura(SPELL_AURA_MOD_STUN))
                    return true;
                if (SpellHealsOrShields(info))
                {
                    Unit* const target = current->m_targets.GetUnitTarget();
                    Player* const healed = target ? target->ToPlayer() : bot;
                    if (Dies(healed))
                        return true;
                    // The order counts this very heal as landed: the member's auras still take it without the heal.
                    if (healed && healed->IsAlive() && healed->GetHealthPct() < HEALED_PCT && AurasCallFor(healed, SHORT_DEFENSIVE_MS))
                        return true;
                }
            }
        return false;
    }

    // Healing Tide Totem, Tranquility, Divine Hymn, Revival, Restoral, Rewind
    constexpr std::array<uint32, 6> GROUP_HEALS = { 108280, 740, 64843, 115310, 388615, 363534 };
    /// Whether a group cooldown takes nothing off the damage that comes: it gives health back alone, and none to a party at full health.
    bool OnlyHeals(uint32 spell) { return std::find(GROUP_HEALS.begin(), GROUP_HEALS.end(), spell) != GROUP_HEALS.end(); }

    /// The group heal \a healer has ready and casts where it stands, on its way too; 0: none.
    uint32 ReadyGroupHeal(Player* healer)
    {
        for (uint32 const spell : GROUP_HEALS)
            if (SpellInfo const* const info = healer->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
                info && healer->GetSpellHistory()->IsReady(info) && !BotAI::GlobalCooldownBars(healer, info)
                && !(BotAI::LeavesOnFoot(healer) && BotAI::CastHoldsInPlace(healer, info)))
                return spell;
        return 0;
    }

    /// Whether a member of \a bot's party beside it is hurt enough for a group heal.
    bool PartyHurt(Player const* bot)
    {
        Group const* const group = bot->GetGroup();
        if (!group)
            return bot->GetHealthPct() <= BotCooldownPlan::LandedLowPct;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->IsAlive() && member->GetMap() == bot->GetMap()
                && member->GetHealthPct() <= BotCooldownPlan::LandedLowPct)
                return true;
        return false;
    }

    /// The one-rule program of a guard step that covers the party, parsed once and kept for the server's life.
    BotRotationDsl::Program const* PartyProgram(uint32 spell)
    {
        static std::mutex mutex;
        static std::map<uint32, std::unique_ptr<BotRotationDsl::Program>> programs;
        std::lock_guard<std::mutex> lock(mutex);
        std::unique_ptr<BotRotationDsl::Program>& slot = programs[spell];
        if (!slot)
        {
            slot = std::make_unique<BotRotationDsl::Program>();
            // An area on the ground goes where its circle holds the most members, any other to the bot itself.
            uint32 const radius = spell == SPELL_SPIRIT_LINK_TOTEM ? 10 : spell == SPELL_ANTI_MAGIC_ZONE ? 8 : 0;
            uint32 const range = spell == SPELL_SPIRIT_LINK_TOTEM ? 40 : 30;
            std::string const text = radius
                ? Trinity::StringFormat("when knows({0}) and ready({0}) and affordable({0}) and ally_link_count({1}, {2}) >= 1 -> cast_at {0} at ally_link({1}, {2})", spell, radius, range)
                : Trinity::StringFormat("when knows({0}) and ready({0}) and affordable({0}) -> cast {0}", spell);
            std::string error;
            if (!BotRotationDsl::Parse(text, *slot, error))
            {
                TC_LOG_ERROR("misc", "BotRotationMgr: guard program '{}' does not parse: {}", text, error);
                slot = std::make_unique<BotRotationDsl::Program>();
            }
        }
        return slot->Empty() ? nullptr : slot.get();
    }

    /// Whether \a info makes its bearer immune to every school.
    bool StopsAll(SpellInfo const* info)
    {
        return std::ranges::any_of(info->GetEffects(), [](SpellEffectInfo const& effect)
            { return effect.IsAura(SPELL_AURA_SCHOOL_IMMUNITY) && (effect.MiscValue & SPELL_SCHOOL_MASK_ALL) == SPELL_SCHOOL_MASK_ALL; });
    }
}

uint32 BotRotationDetail::ImmunityBarredBy(Player const* bot, BotRotationDsl::Program const& program, SpellInfo const* heal)
{
    uint32 const bar = heal->ExcludeTargetAuraSpell;
    if (!bar || bot->HasAura(bar))
        return 0;
    for (uint32 const spell : SelfDeadlySpellsOf(program))
    {
        SpellInfo const* const info = bot->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
        if (!info || (info->ExcludeCasterAuraSpell != bar && info->ExcludeTargetAuraSpell != bar) || !bot->GetSpellHistory()->IsReady(info)
            || IgnoresBar(bot, info))
            continue;
        if (StopsAll(info))
            return spell;
    }
    return 0;
}

float BotRotationDetail::MostHealed(Player* healer, SpellInfo const* info, Player* target)
{
    constexpr float CRITICAL = 2.0f, LACKS_SHARE = 0.1f;
    std::vector<Player*> members;
    if (Group* const group = healer->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const one = reference.GetSource(); one && one->GetMap() == healer->GetMap() && one->IsAlive())
                members.push_back(one);
    if (std::ranges::find(members, target) == members.end())
        members.push_back(target);
    uint32 const castMs = HealCastMs(healer, info);
    std::vector<float> const amounts = HealAmounts(healer, info, target, members, castMs, castMs + 1);
    float most = 0.0f;
    for (std::size_t i = 0; i < members.size(); ++i)
    {
        float const whole = float(members[i]->GetMaxHealth());
        most += std::min(amounts[i] * CRITICAL, std::max(whole - float(members[i]->GetHealth()), whole * LACKS_SHARE));
    }
    // What a heal over time or a shield gives comes later: it counts as a small heal.
    return std::max(most, float(target->GetMaxHealth()) * LACKS_SHARE);
}

bool BotRotationDetail::FallsNow(Player const* member)
{
    // The health is read first: the plan's losses are asked for a member that is low alone.
    return member->IsAlive() && member->IsInCombat() && member->GetHealthPct() <= BotBlowHeal::FALLS_PCT
        && BotBlowHeal::FallsByLoss(member->GetHealthPct(), BotDefensiveOrders::LostPctOf(member), BotDefensiveValue::LOST_MS);
}

uint32 BotRotationDetail::ThrownInMs(Player* member)
{
    uint32 thrownMs = std::numeric_limits<uint32>::max();
    BotTimeline::ListPtr const list = member->IsInCombat() ? AcquireTimeline(member) : nullptr;
    if (!list)
        return thrownMs;
    uint32 const ageMs = GameTime::GetGameTimeMS() - list->BuiltMs;
    for (BotTimeline::Entry const& entry : list->Entries)
    {
        if (!entry.SpellId || entry.Chance < 100)
            continue;
        auto const hit = std::ranges::find_if(entry.Targets, [member](BotTimeline::Target const& target) { return target.Member == member->GetGUID() && target.SplitOver <= 1; });
        if (hit == entry.Targets.end() || hit->ImpactMs <= ageMs || hit->ImpactMs - ageMs >= thrownMs)
            continue;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.SpellId, member->GetMap()->GetDifficultyID());
        if (info && (info->HasEffect(SPELL_EFFECT_KNOCK_BACK) || info->HasEffect(SPELL_EFFECT_KNOCK_BACK_DEST)))
            thrownMs = hit->ImpactMs - ageMs;
    }
    return thrownMs;
}

uint32 BotRotationDetail::CastStrikeInMs(Player* healer)
{
    Group const* const group = healer->GetGroup();
    if (!group || group->GetMembersCount() > PARTY_MEMBERS || !healer->IsInCombat() || !sBotRotationMgr->IsPartyHealer(healer))
        return 0;
    uint32 nextMs = 0;
    for (BotTimeline::PartyHit const& hit : sBotRotationMgr->PartyHits(healer, BLOW.MinPct))
        if (hit.Casting && hit.InMs && (!nextMs || hit.InMs < nextMs))
            nextMs = hit.InMs;
    return nextMs;
}

SpellInfo const* BotRotationDetail::BetterHeal(Player* healer, SpellInfo const* info, Player* on)
{
    // A heal over time restores past its cast: its row decides.
    if (!IsDirectHealingSpell(info) || std::ranges::any_of(info->GetEffects(), [](SpellEffectInfo const& effect) { return effect.IsAura(); }))
        return nullptr;
    std::vector<Player*> party;
    if (Group const* const group = healer->GetGroup())
        for (GroupReference const& ref : group->GetMembers())
            if (Player* const member = ref.GetSource(); member && member->IsAlive() && member->IsInMap(healer))
                party.push_back(member);
    if (std::ranges::find(party, on) == party.end())
        return nullptr;
    std::vector<float> const loses = NetLossPerSec(healer, party);
    float const gcdMs = float(HealGcdMs(healer));
    // The health it restores for its time and the share of it that is not overhealing.
    auto const weigh = [&](SpellInfo const* heal) -> std::pair<float, float>
    {
        uint32 const castMs = HealCastMs(healer, heal);
        std::vector<float> const amounts = HealAmounts(healer, heal, on, party, castMs, castMs + 1);
        float const critShare = HealCritShare(healer, heal);
        float restored = 0.0f, whole = 0.0f;
        for (std::size_t i = 0; i < party.size(); ++i)
        {
            Expected const expected = ExpectedOf(party[i], amounts[i], loses[i], castMs, critShare);
            restored += expected.Restores;
            whole += expected.Whole;
        }
        return whole > 0.0f ? std::pair(restored / std::max(float(castMs), gcdMs), restored / whole) : std::pair(0.0f, 0.0f);
    };
    auto const [ownRate, ownShare] = weigh(info);
    if (ownShare >= BotBlowHeal::SAME_WORTH)
        return nullptr;
    SpellInfo const* best = nullptr;
    float most = ownRate * ownShare;
    uint32 const strikeMs = CastStrikeInMs(healer);
    for (SpellInfo const* const heal : HealsOf(healer))
    {
        if (heal == info || sBotRotationMgr->HealKept(healer, heal, on) || BotAI::GlobalCooldownBars(healer, heal) || WaitsForStrike(healer, heal, on, strikeMs)
            || (on != healer && !healer->IsWithinDistInMap(on, heal->GetMaxRange(true, healer))))
            continue;
        // In the rotation's order: a later one goes only when it does clearly better.
        if (auto const [rate, share] = weigh(heal); rate * share * BotBlowHeal::SAME_WORTH > most)
        {
            best = heal;
            most = rate * share;
        }
    }
    return best;
}

uint32 BotRotationDetail::HealGcdMs(Player const* healer)
{
    return uint32(std::max(LEAST_GCD_MS, WHOLE_GCD_MS * float(healer->m_unitData->ModSpellHaste)));
}

bool BotRotationDetail::WaitsForStrike(Player* healer, SpellInfo const* info, Player const* on, uint32 strikeInMs)
{
    // A stop, a dispel and a long cooldown answer something else or the strike itself; a spell without a global cooldown keeps no hand busy.
    if (!strikeInMs || !info->StartRecoveryTime || info->HasEffect(SPELL_EFFECT_INTERRUPT_CAST) || info->HasEffect(SPELL_EFFECT_DISPEL)
        || info->HasAura(SPELL_AURA_MOD_STUN) || std::max(info->RecoveryTime, info->CategoryRecoveryTime) > LONGEST_HEAL_RECOVERY_MS)
        return false;
    if (on && FallsNow(on))
        return false;
    uint32 const castMs = HealCastMs(healer, info);
    // Only a heal answers the strike it ends after: another cast is counted as if it did not end there.
    return BotBlowHeal::BusyAtStrike(strikeInMs, SpellHealsOrShields(info) ? castMs : 0, std::max(castMs, HealGcdMs(healer)));
}

bool BotRotationDetail::HurtUnderDamage(Player* healer)
{
    /// The damage counted is what comes within this long: a heal cast after one more damage cast still lands before the end of it.
    constexpr uint32 AHEAD_MS = 5000;
    /// Less than this share of its health is what heals over time and totems make good.
    constexpr float LOSS_PCT = 10.0f;
    Group const* const group = healer->GetGroup();
    if (!group || group->GetMembersCount() > PARTY_MEMBERS || !healer->IsInCombat() || !sBotRotationMgr->IsPartyHealer(healer))
        return false;
    // The damage of Discipline and of a Mistweaver heals.
    ChrSpecialization const spec = healer->GetPrimarySpecialization();
    if (spec == ChrSpecialization::PriestDiscipline || spec == ChrSpecialization::MonkMistweaver)
        return false;
    float const rangeYd = sBotRotationMgr->HealRange(healer);
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsAlive() || member->GetHealthPct() > HEALED_PCT || !healer->IsInMap(member)
            || (member != healer && !healer->IsWithinDistInMap(member, rangeYd)))
            continue;
        BotRotationMgr::HealProjection projection;
        sBotRotationMgr->ProjectedHealthPct(healer, member, &projection, AHEAD_MS, false);
        if (projection.LossPct >= LOSS_PCT && (member == healer || healer->IsWithinLOSInMap(member)))
            return true;
    }
    return false;
}

uint32 BotRotationDetail::NextHealMs(Player* member)
{
    Player* const healer = HealerOf(member);
    std::optional<BotBlowHeal::Beat> const next = healer ? NextHeal(healer, member) : std::nullopt;
    return next ? next->Ms : std::numeric_limits<uint32>::max();
}

bool BotRotationDetail::DiesSoon(Player* member)
{
    return Dies(member);
}

bool BotRotationDetail::CanAct(Player const* player)
{
    return !player->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
        && !player->HasAuraType(SPELL_AURA_MOD_SILENCE) && !player->HasAuraType(SPELL_AURA_MOD_PACIFY_SILENCE);
}

uint32 BotRotationDetail::CastLeftMs(Player const* bot)
{
    uint32 leftMs = 0;
    for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        if (Spell const* const current = bot->GetCurrentSpell(slot))
            leftMs = std::max(leftMs, uint32(std::max<int32>(0, current->GetTimer())));
    return leftMs;
}

bool BotRotationDetail::DiesWithout(Player* member)
{
    return BotBlowHeal::DiesWithout(Dies(member), member->GetHealthPct(), sBotRotationMgr->AuraLossOf(member).LowestPct, sBotRotationMgr->IsPartyHealer(member) ? HEALER_SPARE_PCT : 0.0f);
}

namespace
{
    /// What \a member is \a missing by \a landMs, with the heal of \a healer (null: none) that gives it the most for its time.
    BotBlowHeal::Missing MissingOf(Player* healer, Player* member, uint32 landMs, float missing)
    {
        BotBlowHeal::Missing one{ landMs, missing };
        if (!healer)
            return one;
        std::vector<Player*> const on = { member };
        float best = 0.0f;
        for (SpellInfo const* const info : HealsOf(healer))
        {
            uint32 const castMs = HealCastMs(healer, info);
            float const amount = HealAmounts(healer, info, member, on, castMs, castMs + 1).front();
            if (float const perMs = amount / float(std::max(castMs, BLOW.GcdMs)); perMs > best)
            {
                best = perMs;
                one.HealMs = castMs;
                one.Amount = amount;
            }
        }
        return one;
    }

    /// Whether \a healer's Spirit Link Totem is the answer now: \a dying, the members that fall and what each misses, are more than its heals bring
    /// over in turn, and the circle round the lowest member holds enough health to share (`BotBlowHeal::LinkSaves`).
    bool LinkDue(Player* healer, std::vector<BotBlowHeal::Missing> dying)
    {
        constexpr float RADIUS_YD = 10.0f, RANGE_YD = 40.0f;
        Group* const group = healer->GetGroup();
        SpellInfo const* const info = healer->HasSpell(SPELL_SPIRIT_LINK_TOTEM) ? sSpellMgr->GetSpellInfo(SPELL_SPIRIT_LINK_TOTEM, DIFFICULTY_NONE) : nullptr;
        if (!group || group->GetMembersCount() > PARTY_MEMBERS || dying.empty() || !info || !healer->GetSpellHistory()->IsReady(info)
            || BotAI::GlobalCooldownBars(healer, info) || BotBlowHeal::FillsAll(0, dying, BLOW))
            return false;
        uint32 const firstMs = std::ranges::min_element(dying, {}, &BotBlowHeal::Missing::LandMs)->LandMs;
        std::vector<Player*> members;
        std::vector<BotGatherKit::Point> points;
        std::size_t lowest = 0;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const one = reference.GetSource(); one && one->IsAlive() && one->GetMap() == healer->GetMap() && healer->IsWithinDistInMap(one, RANGE_YD + RADIUS_YD))
            {
                if (!members.empty() && one->GetHealthPct() < members[lowest]->GetHealthPct())
                    lowest = members.size();
                members.push_back(one);
                points.push_back({ one->GetPositionX(), one->GetPositionY(), healer->GetExactDist2d(one), true });
            }
        if (members.empty())
            return false;
        BotGatherKit::LinkSpot const spot = BotGatherKit::BestLink(points, lowest, { healer->GetPositionX(), healer->GetPositionY() }, RADIUS_YD, RANGE_YD);
        std::vector<float> held;
        for (Player* const one : members)
            if (spot.Count && one->GetExactDist2d(spot.X, spot.Y) <= RADIUS_YD)
            {
                // One in the air comes down outside the circle.
                if (BotAI::IsThrown(one))
                    return false;
                held.push_back(one->GetHealthPct());
            }
        return BotBlowHeal::LinkSaves(held, firstMs, BLOW);
    }
}

bool BotRotationDetail::FallsPastHealing(ObjectGuid party, Map* map)
{
    Group* const group = sGroupMgr->GetGroupByGUID(party);
    if (!group || group->GetMembersCount() > PARTY_MEMBERS)
        return false;
    std::vector<Player*> members;
    Player* healer = nullptr;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const one = reference.GetSource(); one && one->GetMap() == map && one->IsAlive() && !one->HasAuraType(SPELL_AURA_SPIRIT_OF_REDEMPTION))
        {
            members.push_back(one);
            if (sBotRotationMgr->IsPartyHealer(one) && CanAct(one))
                healer = one;
        }
    if (members.empty())
        return false;
    BotTimeline::ListPtr const list = AcquireTimeline(healer ? healer : members.front());
    if (!list)
        return false;
    uint32 const ageMs = GameTime::GetGameTimeMS() - list->BuiltMs;
    bool const healing = healer && healer->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    std::vector<BotBlowHeal::Patient> patients;
    std::erase_if(members, [&](Player* const player)
    {
        auto const member = std::ranges::find(list->Members, player->GetGUID(), &BotTimeline::Member::Guid);
        if (member == list->Members.end())
            return true;
        BotBlowHeal::Patient patient{ float(player->GetHealth()), float(std::max<uint64>(1, player->GetMaxHealth())) };
        for (BotTimeline::PathEvent const& event : member->Events)
        {
            if (event.Kind == 2)
                patient.Absorb += event.Amount;
            else if (event.Kind == 0 && event.Ms > ageMs && Certain(*list, event))
                patient.Beats.push_back({ event.Ms - ageMs, event.Amount });
        }
        AddPastHorizon(*list, player, ageMs, patient.Beats);
        AddHealsUnderWay(*list, *member, ageMs, healing, patient.Beats);
        AddHealsToCome(*list, *member, player, ageMs, patient.Beats);
        std::ranges::stable_sort(patient.Beats, {}, &BotBlowHeal::Beat::Ms);
        patients.push_back(std::move(patient));
        return false;
    });
    std::vector<BotBlowHeal::Cure> cures;
    uint32 startMs = 0;
    if (healer)
    {
        startMs = CastLeftMs(healer);
        for (SpellInfo const* const info : HealsOf(healer))
        {
            startMs = std::max(startMs, uint32(std::max<int64>(0, healer->GetSpellHistory()->GetRemainingGlobalCooldown(info).count())));
            uint32 const castMs = HealCastMs(healer, info);
            HealRecovery const recovery = HealRecoveryOf(healer, info);
            uint32 const uses = recovery.WholeMs ? recovery.Charges + BLOW.DrainMs / recovery.WholeMs : BLOW.DrainMs / BLOW.GcdMs + 1;
            for (std::size_t i = 0; i < members.size(); ++i)
                if (HealerOf(members[i]) == healer)
                    cures.push_back({ info->Id, i, castMs, uses, HealAmounts(healer, info, members[i], members, castMs, castMs + 1) });
        }
        // The heal a falling tank takes first is lost to the others.
        if (FallingTankOf(healer))
            startMs += BLOW.GcdMs;
    }
    return !BotBlowHeal::OutlivesAll(startMs, std::move(patients), std::move(cures), BLOW);
}

bool BotRotationMgr::DiesUnhealed(Player* member)
{
    return Dies(member) || BotRotationDetail::FallsNow(member);
}

bool BotRotationMgr::FallsAtOnce(Player* member) const
{
    if (!member->IsAlive() || member->getAttackers().size() < 2 || !member->GetMap()->IsDungeon() || sBotLfgMgr->IsPartyTank(member))
        return false;
    BotPickUpRules::Instant instant;
    for (Unit* const attacker : member->getAttackers())
        if (attacker->IsAlive() && attacker->GetVictim() == member && !attacker->HasUnitState(UNIT_STATE_CONTROLLED))
            instant.Add(LooseFactsOf(nullptr, attacker, member));
    return instant.Fells();
}

bool BotRotationMgr::GuardSpellHeld(Player* bot, uint32 spell, Player* saved) const
{
    // Spell Reflection goes by the casts it turns back, which its rotation reads.
    static constexpr uint32 SpellReflection = 23920;
    if (spell == SpellReflection)
        return false;
    // Earth Elemental comes at the moments of the plan that names it, and before a death that is near.
    if (spell == BotRotationDetail::EARTH_ELEMENTAL && BotBurstOrders::GuardNames(bot, spell).value_or(false))
        return !Dies(saved ? saved : bot);
    // The controller ordered it now: that is its moment.
    if (AssignedGroupCooldown(bot) == spell)
        return false;
    if (auto const [ordered, member] = AssignedExternal(bot); ordered == spell && saved && member == saved)
        return false;
    if (BotBurstOrders::KeptForSoak(bot, spell))
        return !Dies(saved ? saved : bot);
    // Pressed whenever it is ready: no later moment and no other defensive is worth keeping it for.
    if ((!saved || saved == bot) && BotBurstPlan::GoesOnCooldown(uint32(bot->GetPrimarySpecialization()), BotBurstPlan::Action::Spell, spell))
        return false;
    // No later use is worth more than a member that the creatures on it fell in one instant.
    if (FallsAtOnce(saved ? saved : bot))
        return false;
    // An own defensive goes by what it takes off while it stands, not by the plan's clock.
    if ((!saved || saved == bot) && BotDefensiveOrders::Decides(bot, spell))
        return BotDefensiveOrders::Holds(bot, spell);
    SpellInfo const* const own = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    // A heal to full goes by the health of the member that gets it: its rows ask for that.
    if (own && own->HasEffect(SPELL_EFFECT_HEAL_MAX_HEALTH))
        return false;
    uint32 const recoveryOfMs = own ? BotRotationDetail::SpellRecoveryMs(own, bot) : 0;
    // A tank's mitigation goes before its long defensives: neither the plan nor one of those keeps it back.
    if ((!saved || saved == bot) && sBotLfgMgr->IsPartyTank(bot))
        if (BotRotationDsl::Program const* const program = RotationProgramOf(bot))
        {
            std::vector<uint32> const walls = SelfDeadlySpellsOf(*program), hits = TankHitSpellsOf(*program);
            if (BotTankRelief::Mitigates(std::find(walls.begin(), walls.end(), spell) != walls.end(), std::find(hits.begin(), hits.end(), spell) != hits.end(), recoveryOfMs))
                return false;
        }
    // The tank of a pack that is about to lose more than it has: what is kept for later goes now, one after the other.
    if (Player* const subject = saved ? saved : bot; BotPullApproachOrders::ReliefDue(subject))
    {
        if (!KeptByPlans(bot, spell))
            return false;
        // Its longest defensive is the last answer of a tank that defers its damage: the stun, the shield and the healing go before it.
        SpellInfo const* const wall = subject == bot ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
        bool const longest = wall && BotRotationDetail::SpellRecoveryMs(wall, bot) >= LONGEST_DEFENSIVE_MS;
        bool const grave = longest && BotPullApproachOrders::ReliefGrave(subject);
        bool const dies = longest && !grave && DiesWithoutOwn(subject, recoveryOfMs);
        bool const wallWaits = longest && !grave && !dies;
        // The pool of one that defers its damage ticks on through every other answer: at a grave need all it has but the longest goes at once.
        bool const last = (subject->GetHealthPct() <= BotTankRelief::LAST_PCT && Dies(subject))
            || (subject == bot && !longest && BotTankTools::DefersDamage(bot) && BotPullApproachOrders::ReliefGrave(subject));
        bool const holds = BotTankRelief::Holds(true, wallWaits, wallWaits || CoveredWithout(subject, spell), last);
        if (longest && !holds && sBotTimeline->Throttle(Trinity::StringFormat("wall_free:{}", bot->GetGUID().GetCounter()), GameTime::GetGameTimeMS(), 1000))
            BotEvent("Combat", "rotation", "wall_free").Bot(bot).UInt("spell", spell).Str("why", grave ? "grave" : dies ? "dies" : "last").Real("hp_pct", bot->GetHealthPct())
                .Bool("defers", BotTankTools::DefersDamage(bot)).Real("pool_pct", float(BotTankTools::DeferredPool(bot)) * 100.0f / float(std::max<uint64>(1, bot->GetMaxHealth()))).Emit();
        return holds;
    }
    bool const onItself = (!saved || saved == bot) && AurasCallFor(bot, recoveryOfMs);
    if (onItself && recoveryOfMs <= SHORT_DEFENSIVE_MS)
        return false;
    if (!BotBurstOrders::GuardKeptMs(bot, Action::Spell, spell))
    {
        // A defensive of three minutes comes at the plan's moments, and otherwise waits for a death that is near.
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        uint32 const recoveryMs = info ? std::max(info->RecoveryTime, info->CategoryRecoveryTime) : 0;
        if (recoveryMs < LONGEST_DEFENSIVE_MS || !BotBurstOrders::GuardNames(bot, spell))
            return false;
        BotRotationDsl::Program const* const program = RotationProgramOf(bot);
        if (!program)
            return false;
        std::vector<uint32> const own = SelfDeadlySpellsOf(*program);
        return std::find(own.begin(), own.end(), spell) != own.end() && ((!onItself && !DiesWithoutOwn(bot, recoveryMs)) || CoveredWithout(bot, spell));
    }
    std::vector<std::tuple<uint32, uint32, uint32>> raid;
    RaidCooldownsOf(bot, raid);
    if (std::none_of(raid.begin(), raid.end(), [&](auto const& one) { return std::get<0>(one) == spell; }))
        return BotBlowHeal::KeepsForPlan(onItself, saved && saved != bot ? DiesWithout(saved) : DiesWithoutOwn(bot, recoveryOfMs), CoveredWithout(saved ? saved : bot, spell));
    if (Group* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->GetMap() == bot->GetMap() && Dies(member))
                return false;
    return true;
}

bool BotRotationMgr::GuardItemHeld(Player* bot, Action what) const
{
    return BotBurstOrders::GuardKeptMs(bot, what, 0) && !BotPullApproachOrders::ReliefDue(bot) && !Dies(bot);
}

void BotRotationMgr::RunFullHeal(Player* bot)
{
    if (!bot->IsAlive())
        return;
    Group* const group = bot->GetGroup();
    if (!group || group->GetMembersCount() > PARTY_MEMBERS)
        return;
    std::vector<Player*> members;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const one = reference.GetSource(); one && one->GetMap() == bot->GetMap() && one->IsAlive())
            members.push_back(one);
    // A member under a harmful effect that outlasts the fight dies outside one.
    if (std::none_of(members.begin(), members.end(), [](Player const* one) { return one->GetHealthPct() <= BotBlowHeal::BLOW_HEAL_PCT && (one->IsInCombat() || BleedsOut(one)); }))
        return;
    BotRotationDsl::Program const* const program = RotationProgramOf(bot);
    if (!program)
        return;
    for (BotRotationDsl::Rule const& rule : program->Rules())
    {
        if (rule.Action.Kind != BotRotationDsl::ActionKind::Cast)
            continue;
        SpellInfo const* const button = sSpellMgr->GetSpellInfo(rule.Action.SpellId, DIFFICULTY_NONE);
        if (!button || !button->HasEffect(SPELL_EFFECT_HEAL_MAX_HEALTH) || !bot->HasSpell(button->Id))
            continue;
        SpellInfo const* const info = static_cast<Unit const*>(bot)->GetCastSpellInfo(button).SpellInfo;
        if (!info)
            return;
        BotBlowHeal::FullHealFacts healer;
        healer.Acts = CanAct(bot);
        healer.Ready = bot->GetSpellHistory()->IsReady(button) && bot->GetSpellHistory()->IsReady(info);
        healer.Free = !BotAI::GlobalCooldownBars(bot, info);
        bool const casts = healer.Acts && healer.Ready && healer.Free;
        std::vector<BotBlowHeal::FullHealFacts> facts(members.size(), healer);
        std::vector<BotBlowHeal::Falling> falling(members.size());
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            Player* const one = members[i];
            falling[i].HealthPct = one->GetHealthPct();
            falling[i].Self = one == bot;
            falling[i].Tank = sBotLfgMgr->IsPartyTank(one);
            falling[i].Threatened = falling[i].Tank && !TargetBars(info, one) && BotPullApproachOrders::ReliefDue(one);
            if (falling[i].HealthPct > (casts ? BotBlowHeal::BLOW_HEAL_PCT : BotBlowHeal::NAMED_PCT))
                continue;
            facts[i].Bars = TargetBars(info, one);
            facts[i].Reach = one == bot || bot->IsWithinDistInMap(one, info->GetMaxRange(true, bot));
            facts[i].Sight = one == bot || bot->IsWithinLOSInMap(one);
            facts[i].Targets = one == bot || !InterferenceRefuses(bot, one);
            std::optional<uint32> const deadMs = DeadInMs(one, false, false, false);
            facts[i].Dies = deadMs.has_value();
            falling[i].Dies = casts && !facts[i].Bars && facts[i].Reach && facts[i].Sight && facts[i].Targets && facts[i].Dies;
            falling[i].DeadMs = deadMs.value_or(0);
            falling[i].Saved = falling[i].Dies && !DeadInMs(one, false, false, true);
            falling[i].Answers = falling[i].Dies && !(one == bot && ImmunityBarredBy(bot, *program, info)) && AnswersItself(one);
            falling[i].LivesFull = falling[i].Dies && falling[i].HealthPct > BotBlowHeal::FULL_HEAL_PCT && !falling[i].Tank && !Dies(one, false, true);
        }
        bool const threatened = std::ranges::any_of(falling, [](BotBlowHeal::Falling const& one) { return one.Tank && one.Threatened; });
        std::optional<std::size_t> const pick = BotBlowHeal::FullHealOn(falling);
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            if (pick == i || falling[i].HealthPct > BotBlowHeal::NAMED_PCT)
                continue;
            facts[i].TankFirst = threatened && !falling[i].Tank && !falling[i].Self;
            char const* const why = BotBlowHeal::NoFullHeal(facts[i]);
            if (sBotTimeline->Throttle(Trinity::StringFormat("no_full_heal:{}:{}", bot->GetGUID().GetCounter(), members[i]->GetGUID().GetCounter()), GameTime::GetGameTimeMS(), 1000))
                BotEvent("Combat", "rotation", "full_heal").Bot(bot).Str("what", "declined").Str("why", why ? why : "other_member").UInt("spell", button->Id)
                    .Str("target", members[i]->GetName()).UInt("target_guid", members[i]->GetGUID().GetCounter()).Real("hp_pct", falling[i].HealthPct)
                    .UInt("ready_in_ms", ReadyInMs(bot, button)).Bool("dies", facts[i].Dies).Real("lost_pct", BotDefensiveOrders::LostPctOf(members[i]))
                    .Real("yd", bot->GetDistance(members[i])).Bool("tank", falling[i].Tank).Bool("in_combat", members[i]->IsInCombat()).Emit();
        }
        if (!pick)
            return;
        Player* const target = members[*pick];
        float const healthPct = target->GetHealthPct();
        uint32 const immunity = target == bot ? ImmunityBarredBy(bot, *program, info) : 0;
        SpellInfo const* const shell = immunity ? sSpellMgr->GetSpellInfo(immunity, DIFFICULTY_NONE) : nullptr;
        if (BotBlowHeal::ImmunityFirst(target == bot, falling[*pick].Tank, shell && !BotAI::GlobalCooldownBars(bot, shell), immunity != 0))
        {
            if (CastLeftMs(bot))
                bot->InterruptNonMeleeSpells(false);
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            SpellCastResult const shut = CastOrdered(bot, bot, shell, "immunity_first");
            BotEvent("Combat", "rotation", "immunity_first").Bot(bot).Str("what", shut == SPELL_CAST_OK ? "cast" : "refused").UInt("spell", immunity)
                .UInt("result", uint32(shut)).UInt("before", button->Id).Real("hp_pct", healthPct).Emit();
            if (shut == SPELL_CAST_OK)
                return;
        }
        // One that waits for the end of the global cooldown alone goes out before the blow that kills: the heal would bar it for its whole aura.
        uint32 const globalMs = shell ? uint32(std::max<int64>(0, bot->GetSpellHistory()->GetRemainingGlobalCooldown(CastOf(bot, shell)).count())) : 0;
        if (globalMs)
        {
            uint32 const now = GameTime::GetGameTimeMS();
            BotTimeline::ListPtr list;
            BotTimeline::View const view = TimelineViewOf(bot, nullptr, &list);
            uint32 const deadInMs = !FallsNow(bot) && list && view.Present && view.DeadlyStaying
                ? uint32(std::max<int64>(0, BotOrder::Diff(list->BuiltMs + view.StayingCrossMs, now))) : NextHarmMs(bot);
            bool const waits = BotBlowHeal::WaitsForImmunity(target == bot, falling[*pick].Tank, globalMs, immunity != 0, deadInMs);
            if (sBotTimeline->Throttle(Trinity::StringFormat("immunity_waits:{}", bot->GetGUID().GetCounter()), now, 1000))
                BotEvent("Combat", "rotation", "immunity_first").Bot(bot).Str("what", waits ? "waits" : "too_late").UInt("spell", immunity).UInt("before", button->Id)
                    .UInt("global_ms", globalMs).UInt("dead_in_ms", deadInMs).Real("hp_pct", healthPct).Emit();
            if (waits)
                return;
        }
        // It costs no global cooldown, but no cast of its own runs beside it.
        uint32 const castLeftMs = CastLeftMs(bot);
        if (castLeftMs)
            bot->InterruptNonMeleeSpells(false);
        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            result = CastOrdered(bot, target, info, "full_heal");
        }
        BotEvent("Combat", "rotation", "full_heal").Bot(bot).Str("what", result == SPELL_CAST_OK ? "cast" : "refused").UInt("spell", button->Id)
            .UInt("result", uint32(result)).Str("target", target->GetName()).UInt("target_guid", target->GetGUID().GetCounter()).Real("hp_pct", healthPct)
            .Bool("tank", falling[*pick].Tank).UInt("cast_left_ms", castLeftMs).UInt("dead_in_ms", falling[*pick].DeadMs).Bool("saved", falling[*pick].Saved)
            .Bool("answers", falling[*pick].Answers).Emit();
        if (result == SPELL_CAST_OK)
            OnTimelineExternalCast(bot, target, button, false);
        return;
    }
}

void BotRotationMgr::PressExternalOrder(Player* bot)
{
    auto const [spell, unit] = AssignedExternal(bot);
    Player* const target = unit ? unit->ToPlayer() : nullptr;
    SpellInfo const* const button = target ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
    if (!button || !bot->IsAlive() || !CanAct(bot))
        return;
    SpellInfo const* const info = CastOf(bot, button);
    if (info->CalcCastTime() > 0 || info->IsChanneled() || ReadyInMs(bot, button) || BotAI::GlobalCooldownBars(bot, info) || TargetBars(info, target)
        || InterferenceRefuses(bot, target))
        return;
    uint32 const castLeftMs = CastLeftMs(bot);
    if (castLeftMs)
    {
        // The group cooldown it was ordered to channel heals every member.
        if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI()); ai && ai->ChannelsGroupCooldown())
            return;
        // Without a known moment the member's health decides.
        uint32 deadInMs = target->GetHealthPct() <= BotBlowHeal::FULL_HEAL_PCT ? 0 : std::numeric_limits<uint32>::max();
        if (BotControllerRef const controller = BotControllerRef::OfObject(bot))
            if (BotExternalPlan::Order const* const order = controller->ExternalLane().AcceptedOrderOf(bot->GetGUID()); order && order->External.CrossMs)
                deadInMs = uint32(std::max<int64>(0, BotOrder::Diff(order->External.CrossMs, GameTime::GetGameTimeMS())));
        if (!BotBlowHeal::ExternalBreaksCast(castLeftMs, deadInMs, CastSaves(bot)))
            return;
        bot->InterruptNonMeleeSpells(false);
    }
    float const healthPct = target->GetHealthPct();
    SpellCastResult result;
    {
        BotCastSiteScope const castSite(BotCastSite::Rotation);
        result = CastOrdered(bot, target, info, "external_order");
    }
    if (result != SPELL_CAST_OK)
    {
        if (StateFor(bot).RefusalLogged.Due((uint64(spell) << 8) | 69u))
            BotEvent("Combat", "rotation", "external_refused").Bot(bot).UInt("spell", spell).Str("target", target->GetName())
                .UInt("target_guid", target->GetGUID().GetCounter()).UInt("result", uint32(result)).UInt("cast_left_ms", castLeftMs).Emit();
        return;
    }
    uint64 const orderId = FireExternalOrder(bot, target, button);
    BotEvent("Combat", "rotation", "external_cast").Bot(bot).UInt("spell", spell).Str("target", target->GetName()).UInt("target_guid", target->GetGUID().GetCounter())
        .UInt("line", 0).Str("row", "order").UInt("order_id", orderId).UInt("cast_left_ms", castLeftMs).Real("target_hp_pct", healthPct).Emit();
    BotBurstOrders::NotePress(bot, Action::Spell, spell, false);
    OnTimelineExternalCast(bot, target, button, true);
}

void BotRotationMgr::RunLastAnswer(Player* bot)
{
    if (!bot->IsAlive() || (!bot->IsInCombat() && !BleedsOut(bot)) || !CanAct(bot))
        return;
    Group const* const group = bot->GetGroup();
    if (!group || group->GetMembersCount() > PARTY_MEMBERS || !Dies(bot))
        return;
    BotRotationDsl::Program const* const program = RotationProgramOf(bot);
    if (!program)
        return;
    uint32 const now = GameTime::GetGameTimeMS();
    bool const tank = sBotLfgMgr->IsPartyTank(bot);
    BotTimeline::ListPtr list;
    BotTimeline::View const view = TimelineViewOf(bot, nullptr, &list);
    uint32 const deadInMs = list && view.Present && view.DeadlyStaying ? uint32(std::max<int64>(0, BotOrder::Diff(list->BuiltMs + view.StayingCrossMs, now))) : 0;
    // The guard plan's later moment for a defensive stands while the tank's own next heal keeps it alive.
    std::optional<bool> diesHealed;
    auto const keptForPlan = [&](uint32 spell)
    {
        std::optional<uint32> const keptMs = tank ? BotBurstOrders::GuardKeptMs(bot, Action::Spell, spell) : std::nullopt;
        if (!keptMs || !*keptMs)
            return false;
        if (!diesHealed)
            diesHealed = DeadInMs(bot, false, false, false, true).has_value();
        return !*diesHealed;
    };
    std::vector<uint32> ready;
    std::vector<float> worths;
    std::optional<uint32> lastPressMs;
    for (BotDefensivePlan::Defensive const& own : OwnDefensivesOf(bot, SelfDeadlySpellsOf(*program), now))
    {
        if (own.StandsUntilMs)
        {
            uint32 const leftMs = uint32(std::max<int64>(0, BotOrder::Diff(own.StandsUntilMs, now)));
            uint32 const sinceMs = own.DurationMs > leftMs ? own.DurationMs - leftMs : 0;
            if (!list || !BotDefensiveValue::Shows(now - sinceMs, list->BuiltMs))
                lastPressMs = std::min(lastPressMs.value_or(sinceMs), sinceMs);
            continue;
        }
        SpellInfo const* const info = own.ReadyInMs || own.Spell == EARTH_ELEMENTAL ? nullptr : sSpellMgr->GetSpellInfo(own.Spell, DIFFICULTY_NONE);
        // The attackers of an immune tank turn to the others.
        if (!info || info->CalcCastTime() > 0 || BotAI::GlobalCooldownBars(bot, CastOf(bot, info)) || (tank && info->HasAura(SPELL_AURA_SCHOOL_IMMUNITY))
            || !BotDefensiveValue::AnswersAt(bot->GetHealthPct(), BotBlowHeal::FULL_HEAL_PCT, StopsAll(info) || BotDefensiveOrders::StopsAhead(bot, own.Spell), deadInMs)
            || keptForPlan(own.Spell))
            continue;
        ready.push_back(own.Spell);
        worths.push_back(BotDefensiveOrders::LastWorthOf(bot, own.Spell));
    }
    if (diesHealed && !*diesHealed && ready.empty())
    {
        if (StateFor(bot).RefusalLogged.Due((uint64(BotTankTools::RECORD_STRIKE) << 8) | 69u))
            BotEvent("Combat", "rotation", "last_answer").Bot(bot).Str("what", "kept").UInt("spell", BotTankTools::RECORD_STRIKE)
                .Real("hp_pct", bot->GetHealthPct()).Real("lost_pct", BotDefensiveOrders::LostPctOf(bot)).Real("own_heal_pct", BotTankTools::RecordHealPct(bot)).Emit();
        return;
    }
    uint32 const castLeftMs = CastLeftMs(bot);
    if (castLeftMs && CastSaves(bot))
        return;
    while (std::optional<std::size_t> const best = BotDefensiveValue::LastAnswer(worths, lastPressMs))
    {
        SpellInfo const* const button = sSpellMgr->GetSpellInfo(ready[*best], DIFFICULTY_NONE);
        float const healthPct = bot->GetHealthPct();
        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            SpellInfo const* const info = CastOf(bot, button);
            result = CastOrdered(bot, bot, info, "last_answer");
            if (result == SPELL_FAILED_SPELL_IN_PROGRESS)
            {
                bot->InterruptNonMeleeSpells(false);
                result = CastOrdered(bot, bot, info, "last_answer");
            }
        }
        if (result == SPELL_CAST_OK || StateFor(bot).RefusalLogged.Due((uint64(button->Id) << 8) | 68u))
            BotEvent("Combat", "rotation", "last_answer").Bot(bot).Str("what", result == SPELL_CAST_OK ? "cast" : "refused").UInt("spell", button->Id)
                .UInt("result", uint32(result)).Real("worth_pct", worths[*best]).Real("hp_pct", healthPct).Real("lost_pct", BotDefensiveOrders::LostPctOf(bot))
                .UInt("ready", uint32(ready.size())).UInt("cast_left_ms", castLeftMs).Emit();
        if (result == SPELL_CAST_OK)
        {
            BotBurstOrders::NotePress(bot, Action::Spell, button->Id, false);
            OnTimelineDefensiveCast(bot, button);
            return;
        }
        worths[*best] = 0.0f;
    }
    // No defensive is left: a health item gives back what a heal under way does not.
    for (BotConsumables::Category const category : { BotConsumables::Category::Healthstone, BotConsumables::Category::HealPotion })
    {
        float const healthPct = bot->GetHealthPct();
        if (healthPct >= (category == BotConsumables::Category::HealPotion ? POTION_PCT : HEALED_PCT) || !BotConsumables::Count(bot, category, true))
            continue;
        if (uint32 const leftMs = CastLeftMs(bot))
        {
            // Its own cast that ends before it dies comes first: the item goes out in the turn after it.
            if (std::optional<uint32> const deadMs = DeadInMs(bot, false, false, false); deadMs && leftMs + 2 * BotTurn::LengthMs() < *deadMs)
                return;
            bot->InterruptNonMeleeSpells(false);
        }
        uint32 item = 0, spell = 0;
        if (BotConsumables::Use(bot, category, bot->IsInCombat(), item, spell) != BotConsumables::UseResult::Used)
            continue;
        sBotQuestMgr->NoteConsumable(bot, category, spell);
        BotBurstOrders::NotePress(bot, category == BotConsumables::Category::Healthstone ? Action::Healthstone : Action::HealthPotion, spell, false);
        BotEvent("Combat", "rotation", "last_answer").Bot(bot).Str("what", BotConsumables::Name(category)).UInt("spell", spell).UInt("item", item)
            .Real("hp_pct", healthPct).Real("lost_pct", BotDefensiveOrders::LostPctOf(bot)).Emit();
        return;
    }
}

void BotRotationMgr::RunGuardOrders(Player* bot)
{
    if (!bot->IsAlive())
        return;
    std::vector<BotBurstOrders::Press> const presses = BotBurstOrders::DueOf(bot, BotBurstPlan::Kind::Guard);
    if (presses.empty())
        return;
    for (BotBurstOrders::Press const& press : presses)
    {
        auto const held = [&](std::string why) { BotBurstOrders::NoteHeld(bot, press.Id, std::move(why)); };
        if (!CanAct(bot))
            return held("stunned");
        if (press.What == Action::Spell && BotBurstOrders::KeptForSoak(bot, press.Spell) && !Dies(bot))
        {
            held("kept_for_soak");
            continue;
        }
        if (Player* const covered = press.For == Cover::Party ? nullptr : press.Target.IsEmpty() ? bot : ObjectAccessor::GetPlayer(*bot, press.Target))
        {
            bool const item = press.What == Action::HealthPotion || press.What == Action::Healthstone;
            SpellInfo const* const step = item ? nullptr : sSpellMgr->GetSpellInfo(press.Spell, DIFFICULTY_NONE);
            uint32 const recoveryMs = item ? LONG_DEFENSIVE_MS : step ? BotRotationDetail::SpellRecoveryMs(step, bot) : 0;
            BotBurstPlan::Danger danger;
            danger.BossMoment = press.BossMoment && !item;
            danger.Saving = item || (recoveryMs > SHORT_DEFENSIVE_MS && press.For == Cover::Member);
            if (!danger.Saving && recoveryMs > SHORT_DEFENSIVE_MS)
                if (BotRotationDsl::Program const* const program = RotationProgramOf(bot))
                {
                    std::vector<uint32> const own = SelfDeadlySpellsOf(*program);
                    danger.Saving = std::find(own.begin(), own.end(), press.Spell) != own.end();
                }
            SpellInfo const* const button = item ? nullptr : sSpellMgr->GetSpellInfo(press.Spell, DIFFICULTY_NONE);
            danger.Stands = !item && (covered->HasAura(BotDefensiveAura::Of(press.Spell))
                || (button && covered->HasAura(BotDefensiveAura::Of(CastOf(bot, button)->Id))));
            danger.Endangered = danger.Saving && !danger.BossMoment && (!item || covered->GetHealthPct() <= ITEM_HEAL_PCT || Dies(covered)) && Endangered(covered, recoveryMs);
            if (!item && covered == bot && BotDefensiveOrders::Decides(bot, press.Spell))
            {
                danger.Saving = true;
                // A tank's boss moment is one the rule weighs as any other.
                danger.BossMoment = danger.BossMoment && !sBotLfgMgr->IsPartyTank(bot);
                danger.Endangered = !BotDefensiveOrders::Holds(bot, press.Spell);
            }
            if (!BotBurstPlan::Presses(danger))
            {
                held(danger.Stands ? "aura_stands" : "no_danger");
                continue;
            }
        }
        uint32 const castLeftMs = CastLeftMs(bot);
        bool const breaks = castLeftMs && BotBurstPlan::BreaksCast(press.LateMs, castLeftMs, CastSaves(bot));
        if (press.What == Action::HealthPotion || press.What == Action::Healthstone)
        {
            BotConsumables::Category const category = press.What == Action::HealthPotion ? BotConsumables::Category::HealPotion : BotConsumables::Category::Healthstone;
            if (castLeftMs && !breaks)
            {
                held("casting");
                continue;
            }
            if (breaks)
                bot->InterruptNonMeleeSpells(false);
            uint32 item = 0, spell = 0;
            if (BotConsumables::Use(bot, category, bot->IsInCombat(), item, spell) == BotConsumables::UseResult::Used)
            {
                sBotQuestMgr->NoteConsumable(bot, category, spell);
                BotBurstOrders::NotePress(bot, press.What, spell, false);
            }
            else
                held("no_item_ready");
            continue;
        }
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(press.Spell, DIFFICULTY_NONE);
        if (!info)
            continue;
        if (BotAI::GlobalCooldownBars(bot, CastOf(bot, info)))
        {
            held("global_cooldown");
            continue;
        }
        if (press.For == Cover::Party)
        {
            if (castLeftMs && !breaks)
            {
                held("casting");
                continue;
            }
            // One that only heals waits for the damage it was planned for: without any the step runs out, and the cooldown is there for the next.
            if (OnlyHeals(press.Spell) && !PartyHurt(bot))
            {
                held("party_healthy");
                continue;
            }
            BotRotationDsl::Program const* const program = PartyProgram(press.Spell);
            if (!program)
                continue;
            if (breaks)
                bot->InterruptNonMeleeSpells(false);
            BotRotationState& state = StateFor(bot);
            state.BurstStep = true;
            bool const pressed = RunDslRotation(bot, *program, false);
            state.BurstStep = false;
            if (!pressed)
                held(state.IdleWhy.empty() ? "not_ready" : state.IdleWhy);
            else
                OnTimelineGroupCooldownCast(bot, info);
            continue;
        }
        Player* const target = press.Target.IsEmpty() ? bot : ObjectAccessor::GetPlayer(*bot, press.Target);
        if (!target || !target->IsAlive())
        {
            held("target_dead");
            continue;
        }
        // An aura that forbids it (Forbearance) outlasts the step: no cast of its own is broken for it.
        if (target == bot ? BarredMs(bot, info) != 0 : TargetBars(info, target))
        {
            held("barred");
            continue;
        }
        // An own cooldown that is cast at an enemy (a guardian summoned beside it) goes at the one the bot fights.
        bool const atEnemy = target == bot && (info->GetExplicitTargetMask() & TARGET_FLAG_UNIT_ENEMY) && !(info->GetExplicitTargetMask() & TARGET_FLAG_UNIT_ALLY);
        Unit* const at = atEnemy ? bot->GetVictim() : target;
        if (!at)
        {
            held("no_enemy_in_reach");
            continue;
        }
        // A redirect hands its caster what it takes off the member: a caster that falls by it keeps it.
        if (RedirectPressFells(bot, target, info))
        {
            held("caster_falls");
            continue;
        }
        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            SpellInfo const* const cast = CastOf(bot, info);
            result = CastOrdered(bot, at, cast, "guard_plan");
            if (result == SPELL_FAILED_SPELL_IN_PROGRESS && breaks)
            {
                bot->InterruptNonMeleeSpells(false);
                result = CastOrdered(bot, at, cast, "guard_plan");
            }
        }
        if (result != SPELL_CAST_OK)
        {
            held(Trinity::StringFormat("cast_result_{}", uint32(result)));
            continue;
        }
        BotBurstOrders::NotePress(bot, Action::Spell, press.Spell, false);
        if (press.For == Cover::Member)
            OnTimelineExternalCast(bot, target, info, false);
        else
            OnTimelineDefensiveCast(bot, info);
    }
}

void BotRotationMgr::PlanBlowOrders(BotInstanceController& controller, Map* map)
{
    uint32 const now = GameTime::GetGameTimeMS();
    BotOrder::Board& board = controller.OrderBoard();
    std::vector<uint64> seen;
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
        if (!group || group->GetMembersCount() > PARTY_MEMBERS)
            continue;
        Player* healer = nullptr;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->GetMap() == map && member->IsAlive() && member->IsInCombat() && IsPartyHealer(member))
                healer = member;
        if (!healer)
            continue;
        BotTimeline::ListPtr const list = AcquireTimeline(healer);
        if (!list)
            continue;
        uint32 const ageMs = now - list->BuiltMs;
        bool const healing = healer->GetCurrentSpell(CURRENT_GENERIC_SPELL) != nullptr;
        float const measuredPerSec = controller.CooldownBoard().OfParty(groupGuid).Fight.HealPerMemberSec;
        // The healing between the hits of a train: the healer turns to itself first; the others get \a perSec, what the party's members were healed for so far.
        auto const flowTo = [&](Player* player, float perSec)
        {
            BotBlowHeal::Flow flow{ perSec, BLOW.GcdMs };
            if (player == healer)
                if (std::optional<BotBlowHeal::Beat> const own = NextHeal(healer, healer))
                    flow = { std::max(perSec, own->Amount * 1000.0f / float(std::max(own->Ms, BLOW.GcdMs))), std::min(own->Ms, 2 * BLOW.GcdMs) };
            return flow;
        };
        for (BotTimeline::Member const& member : list->Members)
        {
            // The list may be older than the last heal or hit: the member's health is read now.
            Player* const player = ObjectAccessor::GetPlayer(map, member.Guid);
            if (!player || !player->IsAlive() || player->HasAuraType(SPELL_AURA_SPIRIT_OF_REDEMPTION))
                continue;
            float const health = float(player->GetHealth());
            auto const strikesIn = [&](BotTimeline::PathEvent const& event) { return event.Kind == 0 && event.Ms > ageMs && Certain(*list, event); };
            // The first known blow on the member: a cast the server has announced, a circle it carries, a strike of a creature that burns the party.
            BotTimeline::Entry const* blow = nullptr;
            BotTimeline::Target const* on = nullptr;
            for (BotTimeline::Entry const& entry : list->Entries)
                if (std::string_view const source = entry.Source; entry.SpellId && entry.Chance >= 100 && (source == "cast_bar" || source == "boss_event"
                    || entry.Burns() || entry.Flies() || entry.Bearer == member.Guid))
                    for (BotTimeline::Target const& target : entry.Targets)
                        if (target.Member == member.Guid && target.SplitOver <= 1 && target.ImpactMs > ageMs && !target.OnAura
                            && target.HitAt(0) * 100.0f >= BLOW.MinPct * float(member.MaxHealth) && (!on || target.ImpactMs < on->ImpactMs))
                        {
                            blow = &entry;
                            on = &target;
                        }
            BotBlowHeal::Member before;
            before.Health = health;
            before.Max = float(std::max<uint64>(1, member.MaxHealth));
            for (BotTimeline::PathEvent const& event : member.Events)
                if (event.Kind == 2)
                    before.Absorb += event.Amount;
            uint32 blowMs = 0;
            uint32 const spell = blow ? blow->SpellId : 0;
            if (blow)
            {
                blowMs = on->ImpactMs;
                int32 const index = int32(blow - list->Entries.data());
                std::vector<BotBlowHeal::Beat> after;
                for (BotTimeline::PathEvent const& event : member.Events)
                    if (strikesIn(event) && !(event.Entry == index && event.Ms <= blowMs))
                    {
                        if (event.Ms <= blowMs)
                            before.Loss += event.Amount;
                        else
                            after.push_back({ event.Ms - blowMs, event.Amount });
                    }
                // The ticks past what the timeline looks ahead: the blow's own still count.
                for (uint32 k = 1; k < on->HitCount(); ++k)
                    if (uint32 const atMs = k * on->HitIntervalMs(); blowMs + atMs > list->HorizonMs)
                        after.push_back({ atMs, on->HitAt(k) });
                before.Blow = BotBlowHeal::TrainOf(on->HitAt(0), after, flowTo(player, measuredPerSec));
            }
            // Without one ahead, the damage under way that takes the member's whole health, the ticks of what already struck it among it: the
            // hit that would kill it is the blow.
            else
            {
                std::vector<BotBlowHeal::Beat> beats;
                for (BotTimeline::PathEvent const& event : member.Events)
                    if (strikesIn(event))
                        beats.push_back({ event.Ms - ageMs, event.Amount });
                // What strikes past the timeline's look ahead is as certain.
                AddPastHorizon(*list, player, ageMs, beats);
                // So is the healing that needs no cast of the healer, over the same time: a loss it makes good is no blow.
                AddHealsUnderWay(*list, member, ageMs, healing, beats);
                AddHealsToCome(*list, member, player, ageMs, beats);
                std::stable_sort(beats.begin(), beats.end(), [](BotBlowHeal::Beat const& a, BotBlowHeal::Beat const& b) { return a.Ms < b.Ms; });
                std::optional<std::size_t> const last = BotBlowHeal::DrainedBy(health, before.Max, before.Absorb, beats, BLOW);
                if (!last)
                    continue;
                blowMs = beats[*last].Ms + ageMs;
                // The member stands against all that follows the deadly hit, not that one alone. The healing without a paid cast is among the beats already.
                std::vector<BotBlowHeal::Beat> after;
                for (std::size_t i = *last + 1; i < beats.size() && beats[i].Ms <= BLOW.DrainMs; ++i)
                    after.push_back({ beats[i].Ms - beats[*last].Ms, beats[i].Amount });
                float const paidPerSec = std::max(0.0f, measuredPerSec - BotAmbientHeal::PerSec(player->GetGUID()) * BLOW.AmbientShare);
                before.Blow = BotBlowHeal::TrainOf(beats[*last].Amount, after, flowTo(player, paidPerSec));
                BotBlowHeal::CountBefore(before, beats, *last);
            }
            if (blow)
            {
                std::vector<BotBlowHeal::Beat> pulses;
                AddGroupPulses(player, pulses);
                for (BotBlowHeal::Beat const& pulse : pulses)
                    if (pulse.Ms + ageMs < blowMs)
                        before.Heals -= pulse.Amount;
                for (BotTimeline::HealPart const& part : member.Parts)
                    if (std::string_view const kind = part.Kind; ((kind == "cast" && healing) || kind == "hot") && part.AtMs > ageMs && part.AtMs < blowMs)
                        before.Heals += part.Ticks > 1 && list->HorizonMs > part.AtMs
                            ? part.Amount * std::min(1.0f, float(blowMs - part.AtMs) / float(list->HorizonMs - part.AtMs)) : part.Amount;
            }
            BotBlowHeal::Standing const standing = BotBlowHeal::StandingOf(before, BLOW);
            uint32 const landMs = list->BuiltMs + blowMs;

            BotOrder::Order* order = nullptr;
            for (BotOrder::Order const& one : board.Of(BotOrder::OrderKind::Blow))
                if (one.Target == member.Guid && one.Blow.Spell == spell && BotOrder::IsUnfired(one.State) && std::abs(BotOrder::Diff(one.Blow.LandMs, landMs)) < 4000)
                    order = board.Find(one.Id);
            if (!order)
            {
                if (standing.Short <= 0.0f)
                    continue;
                BotOrder::Order fresh;
                fresh.Kind = BotOrder::OrderKind::Blow;
                fresh.Bot = healer->GetGUID();
                fresh.BotName = healer->GetName();
                fresh.Party = groupGuid;
                fresh.Target = member.Guid;
                fresh.Blow.Spell = spell;
                fresh.Blow.LandMs = landMs;
                order = &board.Issue(std::move(fresh), now);
            }
            order->Blow.LandMs = landMs;
            order->Blow.SeenMs = now;
            order->Blow.Damage = before.Blow;
            order->Blow.Max = before.Max;
            order->Blow.Health = before.Health;
            order->Blow.Absorb = before.Absorb;
            order->Blow.Before = standing.Before;
            order->Blow.Need = standing.Need;
            order->Blow.Short = standing.Short;
            order->Blow.Beyond = standing.Beyond;
            order->Blow.Falls = !blow || BotBlowHeal::FallsTo(before, on->HitAt(0));
            seen.push_back(order->Id);
        }
    }

    // A blow that lands, or is called off, ends its order: filled when the member stood above it at the last look.
    std::vector<uint64> ended;
    for (BotOrder::Order const& order : board.Of(BotOrder::OrderKind::Blow))
        if (BotOrder::IsUnfired(order.State) && std::find(seen.begin(), seen.end(), order.Id) == seen.end())
            ended.push_back(order.Id);
    for (uint64 const id : ended)
        if (BotOrder::Order* const order = board.Find(id))
        {
            // One look without the blow is no end: the timeline is built again several times a second.
            if (BotOrder::Diff(order->Blow.LandMs, now) > 0 && BotOrder::Diff(now, order->Blow.SeenMs) < 600)
                continue;
            bool const landed = BotOrder::Diff(order->Blow.LandMs, now) <= 500;
            if (!landed)
                board.SetState(*order, BotOrder::OrderState::Expired, BotOrder::Reason::TargetGone, now);
            else if (order->Blow.Short <= 0.0f)
                board.SetState(*order, BotOrder::OrderState::Fired, BotOrder::Reason::None, now);
            else
                board.SetState(*order, BotOrder::OrderState::Expired, BotOrder::Reason::Deadline, now);
        }
}

bool BotRotationMgr::CastAssignedDispel(Player* bot, uint32 spell, Unit* bearer, char const* before)
{
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    if (!info || !bot->GetSpellHistory()->IsReady(info))
        return false;
    // It waits for the global cooldown: a heal now would take the dispel's time.
    if (BotAI::GlobalCooldownBars(bot, info))
        return true;
    SpellCastResult result;
    {
        BotCastSiteScope const castSite(BotCastSite::Rotation);
        result = CastOrdered(bot, bearer, info, "dispel_order");
    }
    if (result != SPELL_CAST_OK)
        return false;
    uint64 const orderId = FireDispelOrder(bot, bearer, info);
    BotEvent("Combat", "rotation", "dispel_cast").Bot(bot).UInt("spell", spell).Str("target", bearer->GetName()).UInt("target_guid", bearer->GetGUID().GetCounter())
        .Str("row", before).UInt("order_id", orderId).Emit();
    return true;
}

bool BotRotationMgr::RunDeadlyDispel(Player* bot, bool casting)
{
    if (!bot->IsAlive() || !CanAct(bot) || !DeadlyDispelWaits(bot))
        return false;
    if (casting)
    {
        // The group cooldown it was ordered to channel heals every member: it is no cast of one member's.
        if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI()); ai && ai->ChannelsGroupCooldown())
            return false;
        // Broken under the global cooldown it would only be lost earlier.
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(AssignedDispel(bot).first, DIFFICULTY_NONE);
        uint32 const leftMs = CastLeftMs(bot);
        if (!info || BotAI::GlobalCooldownBars(bot, info) || !BotBlowHeal::DispelBreaksCast(leftMs, CastSaves(bot)))
            return false;
        Spell const* const generic = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        Spell const* const running = generic ? generic : bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "deadly_dispel").UInt("spell", running ? running->GetSpellInfo()->Id : 0)
            .UInt("left_ms", leftMs).Emit();
        bot->InterruptNonMeleeSpells(false);
    }
    // The cooldown it was ordered to channel heals every member.
    else if (uint32 const ordered = AssignedGroupCooldown(bot))
        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(ordered, DIFFICULTY_NONE); info && bot->GetSpellHistory()->IsReady(info))
            return false;
    auto const [spell, bearer] = AssignedDispel(bot);
    return spell && CastAssignedDispel(bot, spell, bearer, "deadly");
}

namespace
{
    /// A damage dealer that a timed blow kills through the healing it gets, with no defensive of its own left, heals itself before it lands.
    bool HealsItself(Player* bot, bool casting)
    {
        /// It leaves the heal to the healer until this long before the last moment for its own casts.
        constexpr int64 HEALER_FIRST_MS = 1000;
        /// Its own heals go out when they give this share of what is missing in time: the healer's fill the rest.
        constexpr float OWN_SHARE = 0.8f;
        Group const* const group = bot->GetGroup();
        BotRotationDsl::Program const* const program = RotationProgramOf(bot);
        if (!program || !group || group->GetMembersCount() > PARTY_MEMBERS || !bot->IsInCombat() || sBotLfgMgr->IsPartyTank(bot) || !CanAct(bot)
            || bot->GetHealthPct() >= HEALED_PCT)
            return false;
        uint32 const now = GameTime::GetGameTimeMS();
        int64 landInMs = 0;
        float missing = 0.0f;
        {
            BotControllerRef const controller = BotControllerRef::OfObject(bot);
            if (!controller)
                return false;
            for (BotOrder::Order const& order : controller->OrderBoard().Of(BotOrder::OrderKind::Blow))
            {
                if (order.Target != bot->GetGUID() || !BotOrder::IsUnfired(order.State) || order.Blow.Short <= 0.0f || !BotOrder::After(order.Blow.LandMs, now))
                    continue;
                if (int64 const inMs = BotOrder::Diff(order.Blow.LandMs, now); !landInMs || inMs < landInMs)
                {
                    landInMs = inMs;
                    missing = order.Blow.Short;
                }
            }
        }
        if (!landInMs)
            return false;
        for (BotDefensivePlan::Defensive const& own : OwnDefensivesOf(bot, SelfDeadlySpellsOf(*program), now))
            if (!own.StandsUntilMs && int64(own.ReadyInMs) < landInMs)
                return false;
        SpellInfo const* best = nullptr;
        float most = 0.0f;
        uint32 bestMs = 0;
        std::vector<Player*> const on = { bot };
        for (SpellInfo const* const info : HealsOf(bot))
        {
            uint32 const castMs = HealCastMs(bot, info);
            if (int64(castMs + BLOW.LandSlackMs) > landInMs || (castMs && BotAI::LeavesOnFoot(bot) && BotAI::CastHoldsInPlace(bot, info)))
                continue;
            if (float const heals = HealAmounts(bot, info, bot, on, castMs, uint32(landInMs)).front(); heals > most)
            {
                best = info;
                most = heals;
                bestMs = castMs;
            }
        }
        if (!best)
            return false;
        int64 const needMs = int64(std::ceil(missing * OWN_SHARE / most)) * int64(std::max(bestMs, BLOW.GcdMs)) + int64(BLOW.LandSlackMs);
        if (landInMs < needMs || landInMs > needMs + HEALER_FIRST_MS)
            return false;
        if (casting)
        {
            Spell const* const current = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            // A cast that ends in time for the heal goes on.
            if (!current || CastSaves(bot) || current->GetSpellInfo()->Id == best->Id || int64(CastLeftMs(bot) + bestMs + BLOW.LandSlackMs) <= landInMs)
                return false;
            BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "drops_cast").UInt("spell", current->GetSpellInfo()->Id).UInt("cast_left_ms", CastLeftMs(bot))
                .UInt("land_in_ms", uint32(landInMs)).Emit();
            bot->InterruptNonMeleeSpells(false);
            return true;
        }
        if (BotAI::GlobalCooldownBars(bot, best))
            return true;
        float const orderedPct = bot->GetHealthPct();
        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            result = bot->CastSpell(bot, best->Id);
        }
        if (result != SPELL_CAST_OK)
            return false;
        BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "own_cast").UInt("spell", best->Id).Str("target", bot->GetName()).UInt("cast_ms", bestMs)
            .UInt("land_in_ms", uint32(landInMs)).Real("short", missing).Real("heals", most).Real("hp_pct", orderedPct).Bool("kept", false).Emit();
        return true;
    }
}

namespace
{
    /// Begins the heal of \a healer that is in just after the strike \a strikeInMs from now, on the member the strike leaves lowest.
    bool PreparesHeal(Player* healer, uint32 strikeInMs)
    {
        if (!strikeInMs || healer->isMoving() || BotAI::LeavesOnFoot(healer))
            return false;
        std::vector<std::pair<SpellInfo const*, uint32>> timed;
        uint32 const thrownMs = BotRotationDetail::ThrownInMs(healer);
        for (SpellInfo const* const info : HealsOf(healer))
            if (uint32 const castMs = HealCastMs(healer, info); BotBlowHeal::LandsAfterStrike(strikeInMs, castMs) && castMs < thrownMs
                && !BotAI::GlobalCooldownBars(healer, info))
                timed.emplace_back(info, castMs);
        if (timed.empty())
            return false;
        std::vector<Player*> members;
        std::vector<BotBlowHeal::Struck> struck;
        for (GroupReference const& reference : healer->GetGroup()->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsAlive() && member->IsInMap(healer)
                && (member == healer || healer->IsWithinLOSInMap(member)) && !InterferenceRefuses(healer, member))
            {
                BotRotationMgr::HealProjection projection;
                sBotRotationMgr->ProjectedHealthPct(healer, member, &projection, strikeInMs + BotBlowHeal::AFTER_STRIKE_MS, false);
                members.push_back(member);
                struck.push_back({ projection.NowPct - projection.LossPct, sBotLfgMgr->IsPartyTank(member) });
            }
        std::optional<std::size_t> const lowest = BotBlowHeal::PreparedFor(struck);
        if (!lowest)
            return false;
        Player* const member = members[*lowest];
        std::vector<Player*> const on = { member };
        SpellInfo const* best = nullptr;
        float most = 0.0f;
        for (auto const& [info, castMs] : timed)
            if ((member == healer || healer->IsWithinDistInMap(member, info->GetMaxRange(true, healer))) && !sBotDungeonMgr->HealWaitsForTank(healer, member, info))
                if (float const amount = HealAmounts(healer, info, member, on, castMs, castMs + 1).front(); amount > most)
                {
                    best = info;
                    most = amount;
                }
        if (!best)
            return false;
        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            result = healer->CastSpell(member, best->Id);
        }
        if (result != SPELL_CAST_OK)
            return false;
        BotEvent("Combat", "rotation", "blow_heal").Bot(healer).Str("what", "prepared").UInt("spell", best->Id).Str("target", member->GetName())
            .UInt("cast_ms", HealCastMs(healer, best)).UInt("land_in_ms", strikeInMs).Real("after_pct", struck[*lowest].AfterPct).Real("heals", most)
            .Real("hp_pct", member->GetHealthPct()).Emit();
        return true;
    }
}

namespace
{
    /// Strikes an enemy for the last of the holy power that Word of Glory takes, when that heal is then in before the hit \a landMs from now and
    /// gives \a member what it is \a shortBy or nearly as much as \a heal does.
    bool BuildsForFreeHeal(Player* healer, Player* member, BotBlowHeal::Heal const& heal, float shortBy, uint32 landMs, uint32 gcdMs)
    {
        static constexpr uint32 WORD_OF_GLORY = 85673;
        static constexpr int32 HOLY_POWER_COST = 3;
        static constexpr float NEARLY = 0.6f;
        // Judgment, whose button casts Hammer of Wrath during Avenging Wrath, and Holy Shock
        static constexpr std::array<uint32, 2> BUILDERS = { 275773, 20473 };
        if (healer->GetClass() != CLASS_PALADIN || !healer->HasSpell(WORD_OF_GLORY) || member->GetHealthPct() <= BotBlowHeal::FULL_HEAL_PCT)
            return false;
        int32 const lacks = HOLY_POWER_COST - healer->GetPower(POWER_HOLY_POWER);
        if (lacks <= 0 || uint32(lacks) * gcdMs + BLOW.LandSlackMs > landMs)
            return false;
        Unit* enemy = healer->GetVictim();
        if (!enemy)
            enemy = member->GetVictim();
        SpellInfo const* const word = sSpellMgr->GetSpellInfo(WORD_OF_GLORY, DIFFICULTY_NONE);
        if (!enemy || !enemy->IsAlive() || !word || !healer->IsValidAttackTarget(enemy))
            return false;
        std::vector<Player*> const on = { member };
        if (HealAmounts(healer, word, member, on, 0, 1).front() < std::min(shortBy, heal.Amounts[heal.Target] * NEARLY))
            return false;
        std::vector<SpellInfo const*> ready;
        for (uint32 const builder : BUILDERS)
            if (SpellInfo const* const button = healer->HasSpell(builder) ? sSpellMgr->GetSpellInfo(builder, DIFFICULTY_NONE) : nullptr)
                if (SpellInfo const* const info = static_cast<Unit const*>(healer)->GetCastSpellInfo(button).SpellInfo; info && healer->GetSpellHistory()->IsReady(info))
                    ready.push_back(info);
        if (int32(ready.size()) < lacks)
            return false;
        BotAI::FaceForAction(healer, enemy);
        for (SpellInfo const* const info : ready)
        {
            if (BotAI::GlobalCooldownBars(healer, info))
                return true;
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            if (healer->CastSpell(enemy, info->Id) != SPELL_CAST_OK)
                continue;
            BotEvent("Combat", "rotation", "blow_heal").Bot(healer).Str("what", "builds").UInt("spell", info->Id).UInt("instead", heal.Spell)
                .Str("target", member->GetName()).UInt("land_in_ms", landMs).Int("lacks", lacks).Real("short", shortBy).Real("hp_pct", member->GetHealthPct()).Emit();
            return true;
        }
        return false;
    }
}

bool BotRotationMgr::RunBlowOrders(Player* bot, bool casting)
{
    if (!bot->IsAlive())
        return false;
    if (!IsPartyHealer(bot))
        return HealsItself(bot, casting);
    if (Group const* const group = bot->GetGroup(); group && group->GetMembersCount() <= PARTY_MEMBERS && IsPartyHealer(bot))
        PartyStrikeInMs(bot, BLOW.KeepMs);
    if (!CanAct(bot))
        return false;
    // The cooldown it was ordered to channel heals every member: no heal of one starts before it.
    if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI()); !casting && ai && ai->StandsForGroupCooldown())
        return false;
    if (uint32 const ordered = casting ? 0 : AssignedGroupCooldown(bot))
        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(ordered, DIFFICULTY_NONE); info && bot->GetSpellHistory()->IsReady(info))
            return false;
    uint32 const now = GameTime::GetGameTimeMS();
    std::vector<Player*> members;
    std::vector<float> shorts;
    std::vector<float> runs;            // the damage a second that runs on each
    std::vector<uint32> lands;
    std::vector<bool> falls;            // whether the blow kills it before a heal after it lands
    std::vector<bool> loses;            // whether other damage takes health off it before the blow
    uint32 landMs = 0;
    BotTimeline::ListPtr const list = bot->IsInCombat() ? AcquireTimeline(bot) : nullptr;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return false;
        BotOrder::Board& board = controller->OrderBoard();
        std::vector<uint64> issued;
        for (BotOrder::Order const& order : board.Of(BotOrder::OrderKind::Blow))
        {
            if (order.Bot != bot->GetGUID() || !BotOrder::IsUnfired(order.State) || !BotOrder::After(order.Blow.LandMs, now))
                continue;
            if (order.State == BotOrder::OrderState::Issued)
                issued.push_back(order.Id);
            Player* const member = ObjectAccessor::GetPlayer(*bot, order.Target);
            if (!member || !member->IsAlive())
                continue;
            members.push_back(member);
            shorts.push_back(order.Blow.Short);
            uint32 inMs = uint32(BotOrder::Diff(order.Blow.LandMs, now));
            // The effects on it may take the last of its health before the blow lands, against the healing under way.
            if (order.Blow.Short > 0.0f && member->GetHealthPct() <= BotBlowHeal::FULL_HEAL_PCT)
            {
                std::vector<BotBlowHeal::Beat> healing;
                if (list)
                    if (auto const listed = std::ranges::find(list->Members, member->GetGUID(), &BotTimeline::Member::Guid); listed != list->Members.end())
                    {
                        AddHealsUnderWay(*list, *listed, now - list->BuiltMs, casting, healing);
                        AddHealsToCome(*list, *listed, member, now - list->BuiltMs, healing);
                    }
                inMs = std::min(inMs, std::max<uint32>(1, PeriodicDeathMs(member, std::move(healing)).value_or(inMs)));
            }
            lands.push_back(inMs);
            falls.push_back(order.Blow.Falls);
            loses.push_back(order.Blow.Before < order.Blow.Health);
            runs.push_back(order.Blow.Spell ? 0.0f : order.Blow.Damage);
            landMs = landMs ? std::min(landMs, inMs) : inMs;
        }
        for (uint64 const id : issued)
            board.Ack(id, BotOrder::Reason::None, now);
        if (!issued.empty())
            BotOrder::EmitChanges(board, bot->GetMap());
    }
    // A strike on the party that is being cast: the healer's global cooldown is free as it lands, and a heal with a cast time is in just after it.
    uint32 const strikeMs = casting ? 0 : BotRotationDetail::CastStrikeInMs(bot);
    if (std::none_of(shorts.begin(), shorts.end(), [](float missing) { return missing > 0.0f; }))
        return PreparesHeal(bot, strikeMs);

    // On its way out of harmful ground or a strike it heals with what it casts on the move: the walk cancels the rest.
    bool leaves = !casting && BotAI::LeavesOnFoot(bot);
    // Spiritwalker's Grace lets it cast on the way: a member that falls, and that no heal on the move brings over, gets the larger heal in time.
    constexpr uint32 SpiritwalkersGrace = 79206;
    if (SpellInfo const* const grace = leaves && bot->HasSpell(SpiritwalkersGrace) ? sSpellMgr->GetSpellInfo(SpiritwalkersGrace, DIFFICULTY_NONE) : nullptr;
        grace && bot->GetSpellHistory()->IsReady(grace))
    {
        std::vector<float> moving(members.size(), 0.0f), standing(members.size(), 0.0f);    // the largest heal on each that lands in time
        for (SpellInfo const* const info : HealsOf(bot))
        {
            uint32 const castMs = HealCastMs(bot, info);
            std::vector<float>& largest = BotAI::CastHoldsInPlace(bot, info) ? standing : moving;
            for (std::size_t i = 0; i < members.size(); ++i)
                if (falls[i] && shorts[i] > 0.0f && castMs + BLOW.LandSlackMs <= lands[i] && !HealKept(bot, info)
                    && (members[i] == bot || (bot->IsWithinDistInMap(members[i], info->GetMaxRange(true, bot)) && bot->IsWithinLOSInMap(members[i]))))
                    largest[i] = std::max(largest[i], HealAmounts(bot, info, members[i], members, castMs, landMs)[i]);
        }
        for (std::size_t i = 0; i < members.size() && leaves; ++i)
            if (falls[i] && moving[i] < shorts[i] && standing[i] > moving[i])
            {
                BotCastSiteScope const castSite(BotCastSite::Rotation);
                if (bot->CastSpell(bot, SpiritwalkersGrace) != SPELL_CAST_OK)
                    break;
                leaves = false;
                BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "casts_on_the_move").UInt("spell", SpiritwalkersGrace)
                    .Str("target", members[i]->GetName()).UInt("land_in_ms", lands[i]).Real("short", shorts[i]).Emit();
            }
    }
    // Members that fall sooner than the heals reach them one after the other: the link shares the health of those that stand well.
    if (!casting)
    {
        std::vector<BotBlowHeal::Missing> dying;
        for (std::size_t i = 0; i < members.size(); ++i)
            if (falls[i] && shorts[i] > 0.0f && members[i]->GetHealthPct() <= BotBlowHeal::LINK_BELOW_PCT)
                dying.push_back(MissingOf(bot, members[i], lands[i], shorts[i]));
        if (Player* const tank = FallingTankOf(bot); tank && tank->GetHealthPct() <= BotBlowHeal::LINK_BELOW_PCT && std::ranges::find(members, tank) == members.end())
        {
            // What the global cooldown after its last moment takes: a heal that does not make that good only puts its death off.
            auto const [lossPerSec, runsOutMs] = TankLossOf(tank, true);
            dying.push_back(MissingOf(bot, tank, runsOutMs, lossPerSec * float(tank->GetMaxHealth()) / 100.0f * float(BLOW.GcdMs) / float(IN_MILLISECONDS)));
        }
        if (LinkDue(bot, std::move(dying)))
            if (BotRotationDsl::Program const* const program = PartyProgram(SPELL_SPIRIT_LINK_TOTEM))
            {
                BotRotationState& state = StateFor(bot);
                state.BurstStep = true;
                bool const pressed = RunDslRotation(bot, *program, false);
                state.BurstStep = false;
                if (pressed)
                {
                    OnTimelineGroupCooldownCast(bot, sSpellMgr->GetSpellInfo(SPELL_SPIRIT_LINK_TOTEM, DIFFICULTY_NONE));
                    BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "links").UInt("spell", SPELL_SPIRIT_LINK_TOTEM).UInt("land_in_ms", landMs).Emit();
                    return true;
                }
            }
    }
    // A member falls across the edge of an area that no cast at one member passes: a group heal has no target and passes it.
    if (!casting)
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            constexpr float GROUP_HEAL_YD = 40.0f;
            if (shorts[i] <= 0.0f || members[i]->GetHealthPct() > BotBlowHeal::LINK_BELOW_PCT || !(falls[i] || BotRotationDetail::FallsNow(members[i]))
                || !BotRotationDetail::InterferenceRefuses(bot, members[i]) || !bot->IsWithinDistInMap(members[i], GROUP_HEAL_YD))
                continue;
            uint32 const heal = ReadyGroupHeal(bot);
            BotRotationDsl::Program const* const program = heal ? PartyProgram(heal) : nullptr;
            if (!program)
                break;
            BotRotationState& state = StateFor(bot);
            state.BurstStep = true;
            bool const pressed = RunDslRotation(bot, *program, false);
            state.BurstStep = false;
            if (!pressed)
                break;
            OnTimelineGroupCooldownCast(bot, sSpellMgr->GetSpellInfo(heal, DIFFICULTY_NONE));
            BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "group_across").UInt("spell", heal).Str("target", members[i]->GetName())
                .UInt("land_in_ms", lands[i]).Real("hp_pct", members[i]->GetHealthPct()).Emit();
            return true;
        }
    // The whole party: a chained heal goes on over the members no blow is ordered for, and what it fills on them counts.
    std::vector<Player*> party = members;
    if (Group const* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const one = reference.GetSource(); one && one->IsAlive() && one->GetMap() == bot->GetMap() && std::find(party.begin(), party.end(), one) == party.end())
                party.push_back(one);
    std::vector<float> const partyLoses = NetLossPerSec(bot, party);
    std::vector<BotBlowHeal::Heal> heals;
    std::vector<bool> instant(members.size(), false);   // whether a heal without a cast time reaches it
    uint32 fastestMs = landMs + 1;
    uint32 const thrownMs = casting ? std::numeric_limits<uint32>::max() : BotRotationDetail::ThrownInMs(bot);
    for (SpellInfo const* const info : HealsOf(bot))
    {
        uint32 const castMs = HealCastMs(bot, info);
        if ((leaves || castMs >= thrownMs) && BotAI::CastHoldsInPlace(bot, info))
            continue;
        bool const kept = HealKept(bot, info);
        float const mana = HealMana(bot, info);
        float const critShare = HealCritShare(bot, info);
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            // A kept heal is only for one that the strike itself kills: the others get it afterwards.
            if (shorts[i] <= 0.0f || (kept && !falls[i]) || (members[i] != bot && (!bot->IsWithinDistInMap(members[i], info->GetMaxRange(true, bot)) || !bot->IsWithinLOSInMap(members[i]))))
                continue;
            std::vector<float> amounts = HealAmounts(bot, info, members[i], party, castMs, landMs);
            float filled = 0.0f, takenIn = 0.0f, whole = 0.0f;
            for (std::size_t k = 0; k < party.size(); ++k)
            {
                Expected const expected = ExpectedOf(party[k], amounts[k], partyLoses[k], castMs, critShare);
                filled += expected.Restores * (1.0f - party[k]->GetHealthPct() / 100.0f);
                takenIn += expected.Restores;
                whole += expected.Whole;
            }
            amounts.resize(members.size());
            instant[i] = instant[i] || (!castMs && amounts[i] > 0.0f);
            float const restores = members[i]->GetHealthPct() > BotBlowHeal::FULL_HEAL_PCT ? 0.0f
                : BotBlowHeal::TakenIn(amounts[i], float(members[i]->GetHealth()), float(members[i]->GetMaxHealth()), runs[i], castMs);
            for (std::size_t k = 0; k < amounts.size(); ++k)
            {
                // One in after the strike that kills its member gives it nothing.
                if ((kept && !falls[k]) || (falls[k] && castMs && castMs + BLOW.LandSlackMs > lands[k]))
                    amounts[k] = 0.0f;
                if (runs[k] > 0.0f || members[k]->GetHealthPct() >= HEALED_PCT)
                {
                    float const full = amounts[k];
                    amounts[k] = BotBlowHeal::TakenIn(full, float(members[k]->GetHealth()), float(members[k]->GetMaxHealth()), runs[k], castMs);
                    if (BotBlowHeal::Wasted(amounts[k], full, lands[k], BLOW)
                        || BotBlowHeal::WaitsForLoss(float(members[k]->GetHealth()), float(members[k]->GetMaxHealth()), castMs, lands[k], BLOW))
                        amounts[k] = 0.0f;
                }
            }
            // Only a member the strike itself kills, or one that falls before it, has a heal that costs the hand at the strike.
            if (!falls[i] && BotRotationDetail::WaitsForStrike(bot, info, members[i], strikeMs))
                continue;
            heals.push_back({ info->Id, i, castMs, std::move(amounts), kept, restores, mana, filled, whole > 0.0f ? std::min(1.0f, takenIn / whole) : 1.0f });
            fastestMs = std::min(fastestMs, castMs);
        }
    }
    std::size_t const self = std::size_t(std::find(members.begin(), members.end(), bot) - members.begin());
    // Dead it heals nobody: the ms its own quickest heal in time takes, when a cast of \a nextMs before it is one too many.
    auto const ownHealFirst = [&](uint32 nextMs) -> std::optional<uint32>
    {
        if (self >= members.size() || shorts[self] <= 0.0f)
            return std::nullopt;
        std::optional<uint32> ownMs;
        for (BotBlowHeal::Heal const& heal : heals)
            if (heal.Amounts[self] > 0.0f && heal.CastMs + BLOW.LandSlackMs <= lands[self])
                ownMs = std::min(ownMs.value_or(heal.CastMs), heal.CastMs);
        return ownMs && BotBlowHeal::SelfFirst(lands[self], *ownMs, nextMs, BLOW) ? ownMs : std::nullopt;
    };
    uint32 const gcdMs = HealGcdMs(bot);
    auto const [dispel, bearer] = AssignedDispel(bot);
    float const lossPoints = dispel ? float(AssignedDispelLossPct(bot)) * float(bearer->GetMaxHealth()) / 100.0f : 0.0f;
    // What each member would not miss with the aura off.
    std::vector<float> removed(members.size(), 0.0f);
    if (dispel)
        if (auto const [aura, caster] = AssignedDispelAura(bot); aura)
            for (std::size_t i = 0; i < members.size(); ++i)
                if (members[i] == bearer)
                {
                    std::vector<HostilePeriodicTick> ticks;
                    CollectHostilePeriodicTicks(bearer, lands[i], ticks);
                    std::vector<BotAuraLoss::Ticks> own;
                    for (HostilePeriodicTick const& tick : ticks)
                        if (tick.Effect->GetId() == aura && tick.Effect->GetCasterGUID() == caster)
                            own.push_back({ tick.Amount, tick.FirstMs, uint32(tick.PeriodMs), tick.Ticks, tick.LastShare, tick.LastMs, 0, tick.Taken });
                    removed[i] = BotAuraLoss::Loss(own);
                }
    if (casting)
    {
        Spell const* const current = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (!current)
            return false;
        Unit* const target = current->m_targets.GetUnitTarget();
        uint32 const leftMs = uint32(std::max<int32>(0, current->GetTimer()));
        // It falls before a heal cast on itself after this one, and one begun now lands: whomever this cast saves, the party needs its healer.
        if (std::optional<uint32> const ownMs = self < members.size() && falls[self] && target != bot ? ownHealFirst(leftMs) : std::nullopt;
            ownMs && !BotAI::GlobalCooldownBars(bot, current->GetSpellInfo()) && (!SpellHealsOrShields(current->GetSpellInfo())
                || HealAmounts(bot, current->GetSpellInfo(), target ? target->ToPlayer() : bot, members, leftMs, landMs)[self] <= 0.0f))
        {
            BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "drops_cast").UInt("spell", current->GetSpellInfo()->Id).UInt("cast_left_ms", leftMs)
                .UInt("land_in_ms", lands[self]).Bool("own", true).Emit();
            bot->InterruptNonMeleeSpells(false);
            return true;
        }
        if (CastSaves(bot))
            return false;
        // The dispel after this cast takes the aura's part of the shortfall off its bearer in time.
        for (std::size_t i = 0; dispel && i < members.size(); ++i)
            if (members[i] == bearer && leftMs + BLOW.LandSlackMs < lands[i])
                shorts[i] = std::max(0.0f, shorts[i] - removed[i]);
        if (SpellHealsOrShields(current->GetSpellInfo()) && target && target == FallingTankOf(bot) && BotBlowHeal::TankHealStands(leftMs, landMs))
            return false;
        std::vector<float> const amounts = SpellHealsOrShields(current->GetSpellInfo())
            ? HealAmounts(bot, current->GetSpellInfo(), target ? target->ToPlayer() : bot, members, leftMs, landMs) : std::vector<float>();
        if (!BotBlowHeal::DropsCast(shorts, amounts, leftMs, fastestMs, landMs, BLOW))
            return false;
        BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "drops_cast").UInt("spell", current->GetSpellInfo()->Id).UInt("cast_left_ms", leftMs)
            .UInt("land_in_ms", landMs).Emit();
        bot->InterruptNonMeleeSpells(false);
        return true;
    }

    // The tank that falls has the next heal unless another member dies by it (`BotBlowHeal::TankFirst`), or by an aura the healer is to dispel.
    if (Player* const tank = FallingTankOf(bot))
    {
        auto const [lossPerSec, runsOutMs] = TankLossOf(tank, true);
        float const maxHealth = float(tank->GetMaxHealth());
        std::vector<Player*> const on = { tank };
        std::vector<BotBlowHeal::Heal> forTank;
        for (SpellInfo const* const info : HealsOf(bot))
            if (bot->IsWithinDistInMap(tank, info->GetMaxRange(true, bot)) && !(leaves && BotAI::CastHoldsInPlace(bot, info)))
            {
                uint32 const castMs = HealCastMs(bot, info);
                float const full = HealAmounts(bot, info, tank, on, castMs, castMs + 1).front();
                // What it misses, and what it loses until the heal is in.
                float const taken = BotBlowHeal::TakenIn(full, float(tank->GetHealth()), maxHealth, lossPerSec * maxHealth / 100.0f, castMs);
                if (taken > 0.0f && taken >= full * BLOW.TakenShare)
                    forTank.push_back({ info->Id, 0, castMs, { taken }, HealKept(bot, info) });
            }
        std::vector<std::pair<uint32, float>> free;
        for (BotBlowHeal::Heal const& heal : forTank)
            if (!heal.Kept)
                free.emplace_back(heal.CastMs, heal.Amounts.front());
        if (BotBlowHeal::SpendsOnTank(free, lossPerSec * maxHealth / 100.0f, runsOutMs, BLOW))
            for (BotBlowHeal::Heal& heal : forTank)
                heal.Kept = false;
        uint32 firstMs = 0;
        std::vector<BotBlowHeal::Dying> others;
        for (std::size_t i = 0; i < members.size(); ++i)
            if (members[i] != tank && shorts[i] > 0.0f)
            {
                firstMs = firstMs ? std::min(firstMs, lands[i]) : lands[i];
                uint32 healMs = lands[i];
                for (BotBlowHeal::Heal const& heal : heals)
                    if (heal.Target == i && heal.Amounts[i] > 0.0f)
                        healMs = std::min(healMs, heal.CastMs);
                others.push_back({ lands[i], healMs });
            }
        // Its own blow orders come sooner than the loss of the last seconds shows.
        uint32 deadMs = runsOutMs;
        for (std::size_t i = 0; i < members.size(); ++i)
            if (members[i] == tank && shorts[i] > 0.0f)
                deadMs = std::min(deadMs, lands[i]);
        auto const quickest = std::min_element(forTank.begin(), forTank.end(), [](BotBlowHeal::Heal const& a, BotBlowHeal::Heal const& b) { return a.CastMs < b.CastMs; });
        if (firstMs && quickest != forTank.end() && !ownHealFirst(std::max(quickest->CastMs, gcdMs)) && BotBlowHeal::TankFirst({ deadMs, quickest->CastMs }, others, BLOW))
        {
            if (dispel && BotBlowHeal::DeadlyDispelFirst(lossPoints, float(bearer->GetHealth()), { deadMs, quickest->CastMs }, BLOW) && CastAssignedDispel(bot, dispel, bearer, "before_tank_heal"))
                return true;
            std::vector<float> const misses = { maxHealth };
            while (std::optional<std::size_t> const best = BotBlowHeal::Pick(misses, forTank, deadMs, BLOW))
            {
                BotBlowHeal::Heal const heal = forTank[*best];
                if (BotAI::GlobalCooldownBars(bot, sSpellMgr->GetSpellInfo(heal.Spell, DIFFICULTY_NONE)))
                    return true;
                float const orderedPct = tank->GetHealthPct();
                SpellCastResult result;
                {
                    BotCastSiteScope const castSite(BotCastSite::Rotation);
                    result = bot->CastSpell(tank, heal.Spell);
                }
                if (result == SPELL_CAST_OK)
                {
                    BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "tank_first").UInt("spell", heal.Spell).Str("target", tank->GetName())
                        .UInt("cast_ms", heal.CastMs).UInt("land_in_ms", firstMs).UInt("tank_dead_ms", deadMs).Real("loss_pct_per_sec", lossPerSec).Real("heals", heal.Amounts.front())
                        .Real("hp_pct", orderedPct).Emit();
                    return true;
                }
                forTank.erase(forTank.begin() + std::ptrdiff_t(*best));
            }
        }
    }

    std::vector<bool> const first = BotBlowHeal::FirstOf(lands, BLOW);
    std::vector<float> firstShorts = shorts;
    for (std::size_t i = 0; i < firstShorts.size(); ++i)
        if (!first[i])
            firstShorts[i] = 0.0f;
    // The next heal goes to a member that falls before the one after it, the healer itself no sooner than the others.
    BotBlowHeal::KeepUrgent(firstShorts, lands, heals, std::max(BLOW.NearMs, gcdMs + fastestMs + BLOW.LandSlackMs), BLOW);
    BotBlowHeal::KeepFalling(firstShorts, falls, lands, heals, BLOW);
    // One that stands full now and falls by the blow after the next tick on it: the heal between the two needs this global cooldown.
    for (std::size_t i = 0; i < members.size(); ++i)
        if (shorts[i] > 0.0f && falls[i] && loses[i] && instant[i] && BotBlowHeal::KeepsHandFree(lands[i], gcdMs, BLOW)
            && std::ranges::none_of(heals, [i](BotBlowHeal::Heal const& heal) { return heal.Amounts[i] > 0.0f; }))
            return true;
    // Its own blow weighs more only while no other member falls before it: what comes later is healed after that one.
    bool othersFirst = false;
    for (std::size_t i = 0; self < members.size() && i < members.size(); ++i)
        othersFirst = othersFirst || (i != self && shorts[i] > 0.0f && falls[i] && lands[i] < lands[self]);
    std::size_t const weighed = othersFirst ? std::size_t(-1) : self;
    while (!heals.empty())
    {
        std::optional<std::size_t> best = BotBlowHeal::Pick(firstShorts, heals, landMs, BLOW, weighed);
        // Nothing helps the first ones: the later ones are healed meanwhile.
        if (!best)
            best = BotBlowHeal::Pick(shorts, heals, *std::max_element(lands.begin(), lands.end()), BLOW, weighed);
        if (!best)
            break;
        // A healer that would not live to give itself the heal after this one takes this one, unless this one brings it over too.
        bool own = false;
        if (self < members.size() && heals[*best].Amounts[self] < shorts[self] && ownHealFirst(std::max(heals[*best].CastMs, gcdMs)))
        {
            std::vector<float> mine(shorts.size(), 0.0f);
            mine[self] = shorts[self];
            if (std::optional<std::size_t> const forSelf = BotBlowHeal::Pick(mine, heals, lands[self], BLOW, self))
            {
                best = forSelf;
                own = true;
            }
        }
        BotBlowHeal::Heal const heal = heals[*best];
        // The Paladin's free heal comes as soon as a cast that costs mana: the strike that builds the holy power for it goes first.
        if (heal.CastMs && BuildsForFreeHeal(bot, members[heal.Target], heal, shorts[heal.Target], lands[heal.Target], gcdMs))
            return true;
        // A member about to fall by whatever strikes it has the heal before a bearer that stands well has the dispel.
        // So has the healer that falls itself, whoever bears the aura.
        bool const healFirst = (own && bearer != bot) || (members[heal.Target]->GetHealthPct() <= BotBlowHeal::FALLS_PCT && members[heal.Target] != bearer && bearer
            && bearer->GetHealthPct() > BotBlowHeal::FULL_HEAL_PCT);
        if (lossPoints > 0.0f && !healFirst && BotBlowHeal::DispelFirst(lossPoints, heal, shorts, lands, removed, BLOW) && CastAssignedDispel(bot, dispel, bearer, "before_blow_heal"))
            return true;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(heal.Spell, DIFFICULTY_NONE);
        // It waits for the global cooldown: another cast now would take the heal's time.
        if (BotAI::GlobalCooldownBars(bot, info))
            return true;
        // An instant heal lands within the cast: the row shows the health it was ordered at.
        float const orderedPct = members[heal.Target]->GetHealthPct();
        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            result = bot->CastSpell(members[heal.Target], heal.Spell);
        }
        if (result == SPELL_CAST_OK)
        {
            BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "cast").UInt("spell", heal.Spell).Str("target", members[heal.Target]->GetName())
                .UInt("cast_ms", heal.CastMs).UInt("land_in_ms", landMs).Real("short", shorts[heal.Target]).Real("heals", heal.Amounts[heal.Target])
                .Real("hp_pct", orderedPct).Bool("kept", heal.Kept).Emit();
            return true;
        }
        std::erase_if(heals, [&](BotBlowHeal::Heal const& one) { return one.Spell == heal.Spell && one.Target == heal.Target; });
    }
    return PreparesHeal(bot, strikeMs);
}

bool BotRotationMgr::HealsForLife(Player const* bot) const
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    uint32 const now = GameTime::GetGameTimeMS();
    for (BotOrder::Order const& order : controller->OrderBoard().Of(BotOrder::OrderKind::Blow))
        if (order.Bot == bot->GetGUID() && BotOrder::IsUnfired(order.State) && BotOrder::After(order.Blow.LandMs, now) && BotOrder::Diff(order.Blow.LandMs, now) <= int64(STAND_FOR_MS) && order.Blow.Short > 0.0f)
            if (Player const* const member = ObjectAccessor::GetPlayer(*bot, order.Target); member && member->IsAlive()
                && (member == bot || (bot->IsWithinDistInMap(member, 40.0f) && bot->IsWithinLOSInMap(member))))
                return true;
    return false;
}

namespace BotRotationDetail
{
    float PeriodicLossPct(Player const* member)
    {
        // Longer than a periodic effect of a creature runs on once its caster is dead.
        constexpr uint32 LOOK_AHEAD_MS = 30000;
        std::vector<HostilePeriodicTick> ticks;
        CollectHostilePeriodicTicks(const_cast<Player*>(member), LOOK_AHEAD_MS, ticks);
        float loss = 0.0f;
        for (HostilePeriodicTick const& tick : ticks)
            loss += tick.Amount * (float(tick.Ticks) + tick.LastShare);
        // The effect of a caster that has left the map ticks on for its own amount.
        for (AuraType const type : { SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_DAMAGE_PERCENT })
            for (AuraEffect const* const effect : member->GetAuraEffectsByType(type))
                if (!effect->GetCaster() && !effect->GetSpellInfo()->IsPositive() && effect->GetPeriod() > 0 && effect->GetBase()->GetDuration() > 0)
                {
                    float const tick = float(std::max(0, effect->GetAmountAsInt()));
                    loss += (type == SPELL_AURA_PERIODIC_DAMAGE ? tick : tick * float(member->GetMaxHealth()) / 100.0f)
                        * float(BotHealProjectMath::PeriodicTicksWithin(effect->GetPeriod() - effect->GetPeriodicTimer(), effect->GetPeriod(),
                            effect->GetBase()->GetDuration(), LOOK_AHEAD_MS, false));
                }
        return loss * 100.0f / float(std::max<uint64>(1, member->GetMaxHealth()));
    }

    std::optional<uint32> PeriodicDeathMs(Player* member, std::vector<BotBlowHeal::Beat> beats)
    {
        std::vector<HostilePeriodicTick> ticks;
        CollectHostilePeriodicTicks(member, BLOW.DrainMs, ticks);
        for (HostilePeriodicTick const& tick : ticks)
        {
            for (uint32 k = 0; k < tick.Ticks; ++k)
                beats.push_back({ tick.TickMs(k), tick.TickAt(k) });
            if (float const last = tick.LastTick(); last > 0.0f)
                beats.push_back({ tick.LastMs, last });
        }
        std::ranges::sort(beats, {}, &BotBlowHeal::Beat::Ms);
        std::optional<std::size_t> const last = BotBlowHeal::DrainedBy(float(member->GetHealth()), float(member->GetMaxHealth()),
            std::max(0.0f, float(member->GetTotalAuraModifier(SPELL_AURA_SCHOOL_ABSORB))), beats, BLOW);
        return last ? std::optional<uint32>(beats[*last].Ms) : std::nullopt;
    }

    bool BleedsOut(Player const* member)
    {
        return member->IsAlive() && !member->IsInCombat() && member->GetMap()->IsDungeon()
            && BotAftercare::Deadly(member->GetHealthPct(), PeriodicLossPct(member));
    }
}

Player* BotRotationMgr::AftercarePatient(Player* bot) const
{
    Group const* const group = bot->GetGroup();
    if (!group || !bot->IsAlive() || bot->IsInCombat() || !bot->GetMap()->IsDungeon() || !IsPartyHealer(bot))
        return nullptr;
    BotRunRef const run = BotRunRef::OfBot(bot->GetGUID());
    Player const* const tank = run.Member() && run && !run->Tank.IsEmpty() ? ObjectAccessor::GetPlayer(*bot, run->Tank) : nullptr;
    bool const tankAhead = tank && tank->IsAlive() && !bot->IsWithinDistInMap(tank, HealRange(bot));
    std::vector<Player*> members;
    std::vector<BotAftercare::Patient> patients;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->GetMap() == bot->GetMap() && member->IsAlive()
            && bot->IsWithinDistInMap(member, 40.0f) && bot->IsWithinLOSInMap(member))
        {
            float const lossPct = PeriodicLossPct(member);
            if (!BotAftercare::Holds(member->GetHealthPct(), lossPct, tankAhead))
                continue;
            members.push_back(member);
            patients.push_back({ member->GetHealthPct(), lossPct });
        }
    std::optional<std::size_t> const first = BotAftercare::First(patients);
    return first ? members[*first] : nullptr;
}

bool BotRotationMgr::RunAftercare(Player* bot)
{
    Player* const patient = AftercarePatient(bot);
    if (!patient || !CanAct(bot) || bot->HasUnitState(UNIT_STATE_CASTING))
        return false;
    // On its way out of harmful ground it stands for no cast: the ground ends the cast again, and it stays there.
    BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
    bool const leaves = ai && ai->MoveOwnerLive() == MoveOwner::Hazard;
    // The mount of the way to the next pull refuses every heal (SPELL_FAILED_NOT_MOUNTED).
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    // A cast needs its feet still, and the heals are read as they are cast from where it stands.
    if (bot->isMoving() && !leaves)
        bot->StopMoving();
    if (!bot->IsStandState())
        bot->SetStandState(UNIT_STAND_STATE_STAND);
    float const maxHealth = float(patient->GetMaxHealth());
    std::vector<Player*> const on = { patient };
    std::vector<BotAftercare::Heal> heals;
    for (SpellInfo const* const info : HealsOf(bot))
        if (patient == bot || bot->IsWithinDistInMap(patient, info->GetMaxRange(true, bot)))
        {
            uint32 const castMs = HealCastMs(bot, info);
            if (leaves && castMs)
                continue;
            heals.push_back({ info->Id, castMs, HealAmounts(bot, info, patient, on, castMs, castMs + 1).front() * 100.0f / maxHealth });
        }
    float const lossPct = PeriodicLossPct(patient);
    while (std::optional<std::size_t> const best = BotAftercare::Pick(heals, 100.0f - patient->GetHealthPct(), lossPct / 10.0f))
    {
        BotAftercare::Heal const heal = heals[*best];
        // Ghost Wolf and the forms like it refuse the heal.
        if (sSpellMgr->GetSpellInfo(heal.Spell, DIFFICULTY_NONE)->CheckShapeshift(bot->GetShapeshiftForm()) != SPELL_CAST_OK)
            bot->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
        if (BotAI::GlobalCooldownBars(bot, sSpellMgr->GetSpellInfo(heal.Spell, DIFFICULTY_NONE)))
            return true;
        float const healthPct = patient->GetHealthPct();
        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            result = CastOrdered(bot, patient, sSpellMgr->GetSpellInfo(heal.Spell, DIFFICULTY_NONE), "aftercare");
        }
        BotEvent("Combat", "rotation", "aftercare").Bot(bot).Str("what", result == SPELL_CAST_OK ? "cast" : "refused").UInt("spell", heal.Spell)
            .Str("target", patient->GetName()).UInt("cast_ms", heal.CastMs).Real("hp_pct", healthPct).Real("loss_pct", lossPct)
            .Real("heals_pct", heal.Pct).UInt("result", uint32(result)).Emit();
        if (result == SPELL_CAST_OK)
            return true;
        heals.erase(heals.begin() + std::ptrdiff_t(*best));
    }
    return false;
}

bool BotRotationMgr::HealsFromPlace(Player* bot) const
{
    if (HealsForLife(bot))
        return true;
    Group* const group = bot->GetGroup();
    if (!group)
        return false;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member->GetMap() != bot->GetMap() || !member->IsAlive() || member->GetHealthPct() > STAND_FOR_PCT
            || (member != bot && (!bot->IsWithinDistInMap(member, 40.0f) || !bot->IsWithinLOSInMap(member))))
            continue;
        std::vector<HostilePeriodicTick> ticks;
        CollectHostilePeriodicTicks(member, STAND_FOR_MS, ticks);
        std::vector<BotAuraLoss::Ticks> losses;
        for (HostilePeriodicTick const& tick : ticks)
            losses.push_back({ tick.Amount, tick.FirstMs, uint32(tick.PeriodMs), tick.Ticks, tick.LastShare, tick.LastMs, 0, tick.Taken });
        if (BotAuraLoss::Loss(losses) * 100.0f >= STAND_FOR_LOSS_PCT * float(member->GetMaxHealth()))
            return true;
    }
    return false;
}

uint32 BotRotationMgr::PartyStrikeInMs(Player* bot, uint32 withinMs)
{
    Group* const group = bot->GetGroup();
    if (!group || !bot->IsInCombat())
        return 0;
    BotRotationState& state = StateFor(bot);
    uint32 const now = GameTime::GetGameTimeMS();
    if (!state.StrikeLookMs || now - state.StrikeLookMs >= STRIKE_LOOK_MS || state.StrikeWithinMs != withinMs)
    {
        // The strike of the last look has landed: what the healer had ready for it.
        if (state.StrikeAhead && !BotOrder::After(state.StrikeAtMs, now))
            BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "struck").UInt("ago_ms", now - state.StrikeAtMs).Str("heals_ready", state.StrikeHeals).Emit();
        state.StrikeLookMs = std::max<uint32>(now, 1);
        state.StrikeWithinMs = withinMs;
        uint32 nextMs = 0;
        auto const note = [&](uint32 inMs) { nextMs = nextMs ? std::min(nextMs, std::max<uint32>(inMs, 1)) : std::max<uint32>(inMs, 1); };
        // A cast that runs; one whose ticks run already has struck.
        for (BotTimeline::PartyHit const& hit : PartyHits(bot, BLOW.MinPct))
            if (hit.Casting && hit.InMs && hit.InMs <= withinMs)
                note(hit.InMs);
        Map* const map = bot->GetMap();
        std::vector<Player*> members;
        std::vector<Unit*> enemies;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->GetMap() == map && member->IsAlive())
            {
                if (!sBotLfgMgr->IsPartyTank(member))
                    members.push_back(member);
                for (Unit* const attacker : member->getAttackers())
                    if (attacker && attacker->IsAlive() && attacker->GetMap() == map && std::find(enemies.begin(), enemies.end(), attacker) == enemies.end())
                        enemies.push_back(attacker);
                AddTimelineCasters(member, map, enemies);
            }
        for (Unit* const enemy : enemies)
        {
            std::vector<PredictedCast> casts;
            CollectPredictedCasts(enemy, withinMs, casts);
            for (PredictedCast const& cast : casts)
            {
                if (cast.Chance < 100 || cast.Info->CanBeInterrupted(bot, enemy))
                    continue;
                uint32 struck = 0;
                for (Player* const member : members)
                {
                    uint32 splitOver = 1, damageSplit = 1;
                    if (IncomingShare(enemy, cast.Info, member, group, cast.Unit, nullptr, cast.Target, cast.MaxDist, splitOver, damageSplit, cast.Targets) < 1.0f || splitOver > 1)
                        continue;
                    uint32 const leaveMs = std::max({ ConeLeaveMs(enemy, cast.Info, member, cast.Target, cast.Unit), CasterCircleLeaveMs(enemy, cast.Info, member),
                        VictimCircleLeaveMs(enemy, cast.Info, member) });
                    if (BotBlowHeal::WalksOut(leaveMs, cast.LandMs > cast.DueMs ? cast.LandMs - cast.DueMs : 0))
                        continue;
                    bool learned = false;
                    if (UnreducedHitDamage(enemy, cast.Info, member, nullptr, learned, false, damageSplit) * cast.DamageShare * 100.0f >= BLOW.MinPct * float(member->GetMaxHealth()))
                        ++struck;
                }
                if (struck >= 2)
                    note(cast.LandMs);
            }
        }
        state.StrikeAtMs = now + nextMs;
        state.StrikeAhead = nextMs != 0;
        state.StrikeHeals.clear();
        if (BotRotationDsl::Program const* const program = state.StrikeAhead ? RotationProgramOf(bot) : nullptr)
        {
            std::vector<uint32> named;
            for (BotRotationDsl::Rule const& rule : program->Rules())
                if (rule.Action.Kind == BotRotationDsl::ActionKind::Cast && bot->HasSpell(rule.Action.SpellId)
                    && std::find(named.begin(), named.end(), rule.Action.SpellId) == named.end())
                    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(rule.Action.SpellId, DIFFICULTY_NONE); info && (IsDirectHealingSpell(info) || ScriptHealOf(bot, info)))
                        if (HealRecovery const recovery = HealRecoveryOf(bot, info); recovery.Keepable())
                        {
                            named.push_back(info->Id);
                            state.StrikeHeals += Trinity::StringFormat("{}{}:{}:{}", state.StrikeHeals.empty() ? "" : " ", info->Id, recovery.Charges, recovery.BackInMs);
                        }
        }
    }
    return state.StrikeAhead && BotOrder::After(state.StrikeAtMs, now) ? uint32(BotOrder::Diff(state.StrikeAtMs, now)) : 0;
}

bool BotRotationMgr::HealKept(Player* bot, SpellInfo const* info, Player* on)
{
    Group const* const group = bot->GetGroup();
    if (!group || group->GetMembersCount() > PARTY_MEMBERS || !IsPartyHealer(bot) || (!IsDirectHealingSpell(info) && !ScriptHealOf(bot, info)))
        return false;
    HealRecovery const recovery = HealRecoveryOf(bot, info);
    if (!recovery.Keepable() && !info->CalcCastTime() && !info->IsChanneled()
        && BotBlowHeal::KeepsInstant(BotRotationDetail::CastStrikeInMs(bot), recovery.Charges ? recovery.Charges - 1 : 0, recovery.BackInMs, recovery.WholeMs))
        return !Dies(on);
    return recovery.Keepable() && BotBlowHeal::KeepsForStrike(PartyStrikeInMs(bot, BLOW.KeepMs), recovery.Charges ? recovery.Charges - 1 : 0, recovery.BackInMs,
        recovery.WholeMs, BLOW) && !Dies(on);
}
