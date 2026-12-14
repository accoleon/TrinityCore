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

#include "BotAI.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "Config.h"
#include "BotEventLog.h"
#include "BotEncounter.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotRotationMgr.h"
#include "BotTargetPlanner.h"
#include "Creature.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraDefines.h"
#include "Timer.h"
#include <algorithm>
#include <list>
#include <unordered_map>

namespace
{
    /// The units of an engaged encounter are searched this far from the member it is read from.
    constexpr float TargetPlanSearchYards = 150.0f;
    /// A dealer's rate counts only after this much of its fight (its first casts are no rate yet).
    constexpr uint32 FightRateMinMs = 3000;
    /// The per-unit damage map of a bot is cleared past this size (a long trash fight).
    constexpr std::size_t DamageByUnitCap = 512;

    bool Contains(std::vector<uint32> const& list, uint32 entry)
    {
        return std::find(list.begin(), list.end(), entry) != list.end();
    }

    int32 IndexOf(std::vector<uint32> const& list, uint32 entry)
    {
        auto const itr = std::find(list.begin(), list.end(), entry);
        return itr == list.end() ? -1 : int32(itr - list.begin());
    }

    BotAI* AiOf(Player* player)
    {
        return player ? dynamic_cast<BotAI*>(player->GetAI()) : nullptr;
    }
}

float BotAI::FightHealingRate() const
{
    if (!_fightHealingSinceMs)
        return 0.0f;
    uint32 const elapsed = getMSTimeDiff(_fightHealingSinceMs, getMSTime());
    if (elapsed < FightRateMinMs)
        return 0.0f;
    return float(double(_fightHealing) * 1000.0 / double(elapsed));
}

namespace
{
    /// An encounter whose walking adds cast a raid-wide rite when they reach the boss's home, and what the strategy
    /// choice reads of it. From the encounter's script (boss_the_venomous_abyss.cpp, Nek'zali the Soulcoiler): a
    /// Restless Amani at the Soulcoil Well casts Soulcoil Rite and gives her Soulcoil Rite Energy; at full energy she
    /// takes Uncoiled Rage; a wave is six Amani; Stage Two fills her energy 4 every 9 s; at 50% health the Intermission
    /// brings two Echoes of Jawae whose death ends it, and Stage Two's Uncoiling empties her energy. So the energy only
    /// builds up to her enrage until the next emptying: the horizon the kill is measured against is the end of the
    /// Intermission before it, her death after it.
    struct WalkingAddRite
    {
        uint32 Encounter;
        uint32 RiteSpell;               // the rite's raid damage and damage over time
        uint32 EnergySpell;             // its energize on the boss
        uint32 BlightSpell;             // a walking add's death: raid damage
        uint32 BlightDotSpell;          // and a stacking damage over time on every player
        uint32 AddsPerWave;
        float WaveEverySecEarly;        // the waves before the phase (Stage One: every 68.5 s)
        float WaveEverySecLate;         // and after it (Stage Two: every 40 s)
        float FirstWaveSecEarly;        // the first wave after the pull (40 s) and after the phase (22.5 s)
        float FirstWaveSecLate;
        float RiseSec[3];               // a wave's three rises after its start, two adds each
        float EnergyPerSecFloor;        // the boss's least energy gain a second
        float PhasePct;                 // the boss's health where its phase adds come
        float PhaseAddHealthOfBoss;     // their health together, as a share of the boss's maximum (the reference kill's 85.9 M of 223.0 M)
        uint32 PhaseAddEntry;
        // The priors a pull replaces by its own measure (raid finder Nek'zali kills, tools/dps-model `taken`): a rite's
        // direct hit per player, its damage over time per player, stack and second, and the raid's damage taken a second
        // per player besides the rite.
        float RiteBurstPerPlayer;
        float RiteDotPerPlayerSec;
        float BaseTakenPerPlayerSec;
    };
    WalkingAddRite const WalkingAddRites[] =
    {
        { 3470, 1288772, 1288773, 1294729, 1307939, 6, 68.5f, 40.0f, 40.0f, 22.5f, { 12.7f, 13.9f, 15.2f }, 4.0f / 9.0f, 50.0f,
          0.385f, 263050, 20200.0f, 76900.0f / 25.0f, 204000.0f / 25.0f },
    };

    /// A healer spec's effective healing a second against its item level (clamped to the fitted range) and its overheal
    /// share, from tools/dps-model `fit --metric healing` over raid finder Nek'zali kills: the capacity is the gross rate,
    /// healing over (1 - overheal share).
    struct HealerPrior { uint32 Spec; float A; float B; float MinIlvl; float MaxIlvl; float Overheal; };
    HealerPrior const HealerPriors[] =
    {
        { 65, -272652.4f, 1079.8576f, 275.7f, 332.3f, 0.4056f },
        { 105, -116321.8f, 537.7900f, 263.0f, 328.9f, 0.4991f },
        { 256, -85516.0f, 530.9155f, 273.6f, 331.1f, 0.5765f },
        { 257, 56720.5f, 0.0f, 278.7f, 329.6f, 0.6942f },
        { 264, 41986.5f, 0.0f, 277.8f, 331.2f, 0.2087f },
        { 270, 55060.2f, 0.0f, 292.0f, 327.8f, 0.4246f },
        { 1468, 6669.2f, 74.8684f, 254.4f, 330.2f, 0.3867f },
    };

    HealerPrior const* HealerPriorOf(Player const* healer)
    {
        uint32 const spec = uint32(healer->GetPrimarySpecialization());
        for (HealerPrior const& prior : HealerPriors)
            if (prior.Spec == spec)
                return &prior;
        return nullptr;
    }

    float PriorGrossHealing(Player const* healer)
    {
        HealerPrior const* const prior = HealerPriorOf(healer);
        if (!prior)
            return 0.0f;
        float const ilvl = std::clamp(healer->GetAverageItemLevel(), prior->MinIlvl, prior->MaxIlvl);
        return std::max(0.0f, prior->A + prior->B * ilvl) / (1.0f - prior->Overheal);
    }

    /// What one cast of \a direct (and its damage over time \a dot, 0: the same spell) does to one player, from the spell
    /// data at \a difficulty with \a caster's scaling: the direct hit, the damage over time per stack and tick, the tick,
    /// the duration and the stack cap.
    struct EventCost { float Burst = 0.0f; float DotPerTick = 0.0f; float TickSec = 1.0f; float DotSec = 0.0f; uint32 MaxStacks = 1; };
    EventCost CostOf(uint32 direct, uint32 dot, Unit const* caster, Difficulty difficulty)
    {
        EventCost cost;
        for (uint32 spellId : { direct, dot ? dot : direct })
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, difficulty);
            if (!info)
                continue;
            for (SpellEffectInfo const& effect : info->GetEffects())
            {
                if (spellId == direct && effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE))
                    cost.Burst += float(effect.CalcValue(caster));
                if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE) && (spellId == dot || !dot))
                {
                    cost.DotPerTick += float(effect.CalcValue(caster));
                    cost.TickSec = effect.ApplyAuraPeriod ? float(effect.ApplyAuraPeriod) / 1000.0f : 1.0f;
                    cost.DotSec = info->GetMaxDuration() > 0 ? float(info->GetMaxDuration()) / 1000.0f : 0.0f;
                    cost.MaxStacks = std::max(1u, info->StackAmount);
                }
            }
            if (direct == dot || !dot)
                break;
        }
        return cost;
    }

    WalkingAddRite const* RiteOf(uint32 encounter)
    {
        for (WalkingAddRite const& rite : WalkingAddRites)
            if (rite.Encounter == encounter)
                return &rite;
        return nullptr;
    }

    /// The party's damage a second expected before a pull: the sum of its members' per-spec rates. The rates are the
    /// median damage a second per player of each spec over five raid finder Nek'zali kills on the bots tip
    /// (docs/evidence/i1777a/prior-per-spec.txt); a spec not listed counts its role's floor. A learned per-spec model
    /// replaces this function.
    float PriorRaidRate(std::vector<Player*> const& members)
    {
        static std::unordered_map<uint32, float> const perSpec =
        {
            { 250, 46.8f }, { 102, 98.5f }, { 104, 42.1f }, { 105, 5.9f }, { 62, 153.7f }, { 63, 65.7f }, { 64, 77.9f },
            { 65, 18.2f }, { 70, 104.4f }, { 256, 15.2f }, { 257, 16.4f }, { 258, 86.0f }, { 262, 190.4f }, { 263, 153.4f },
            { 264, 34.3f }, { 71, 73.4f }, { 72, 63.3f },
        };
        float total = 0.0f;
        for (Player* const member : members)
        {
            if (!member->IsAlive())
                continue;
            auto const itr = perSpec.find(uint32(member->GetPrimarySpecialization()));
            float const kps = itr != perSpec.end() ? itr->second
                : sBotLfgMgr->IsPartyTank(member) ? 40.0f : sBotRotationMgr->IsPartyHealer(member) ? 15.0f : 80.0f;
            total += kps * 1000.0f;
        }
        return total;
    }

    /// The pull's measured rate replaces the prior over its first this many seconds.
    constexpr float MeasuredRateFullSec = 20.0f;

    float EnergyOf(uint32 spellId)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info)
            return 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_ENERGIZE) || effect.IsEffect(SPELL_EFFECT_ENERGIZE_PCT) || effect.IsAura())
                if (effect.BasePoints > 0)
                    return effect.BasePoints;
        return 0.0f;
    }
}

float BotAI::FightDamageRate() const
{
    if (!_fightDamageSinceMs)
        return 0.0f;
    uint32 const elapsed = getMSTimeDiff(_fightDamageSinceMs, getMSTime());
    if (elapsed < FightRateMinMs)
        return 0.0f;
    return float(double(_fightDamage) * 1000.0 / double(elapsed));
}

namespace
{
    /// The walking-add strategy of one party on \a rite's encounter: the projection of the kill against the boss's full
    /// energy and the health curves of both sides (`BotTargetPlan::ChooseStrategy`), kept by `KeepStrategy`, or the
    /// strategy a GM forced on the instance. Writes `Group.controller.target_strategy` on a change and
    /// `Group.controller.target_projection` every 5 s.
    void ChooseWalkingAddStrategy(BotInstanceController& controller, Map* map, WalkingAddRite const& rite, ObjectGuid groupGuid,
        std::vector<Player*> const& members, Creature* boss, Player* reader, uint32 encounter, uint32 now,
        BotTargetPlan::Party& party)
    {
        BotTargetBoard& board = controller.TargetBoard();
        BotTargetBoard::Strategy& strategy = board.Strategies[groupGuid];
        BotTargetPlan::StrategyInput input;
        double maxHealth = 0.0;
        double health = 0.0;
        double meanHealthPct = 0.0;
        float lowestPct = 100.0f;
        uint32 living = 0;
        uint32 fightMs = 0;
        uint32 fightFrom = 0;
        double healed = 0.0;
        double priorCapacity = 0.0;
        double overhealSum = 0.0;
        uint32 overhealN = 0;
        double mana = 0.0;
        double maxMana = 0.0;
        input.PriorRatePerSec = PriorRaidRate(members);
        for (Player* const member : members)
        {
            BotAI* const ai = AiOf(member);
            if (ai)
            {
                input.MeasuredRatePerSec += ai->FightDamageRate();
                if (uint32 const since = ai->FightSinceMs())
                {
                    fightMs = std::max(fightMs, getMSTimeDiff(since, now));
                    fightFrom = fightFrom ? std::min(fightFrom, since) : since;
                }
            }
            if (sBotRotationMgr->IsPartyHealer(member) && member->IsAlive())
            {
                if (ai)
                    healed += double(ai->FightHealing());
                priorCapacity += PriorGrossHealing(member);
                if (HealerPrior const* const prior = HealerPriorOf(member))
                {
                    overhealSum += prior->Overheal;
                    ++overhealN;
                }
                if (member->GetMaxPower(POWER_MANA) > 0)
                {
                    mana += member->GetPower(POWER_MANA);
                    maxMana += member->GetMaxPower(POWER_MANA);
                }
            }
            maxHealth += member->GetMaxHealth();
            if (member->IsAlive())
            {
                health += member->GetHealth();
                meanHealthPct += member->GetHealthPct();
                lowestPct = std::min(lowestPct, member->GetHealthPct());
                ++living;
            }
        }
        if (members.empty() || maxHealth <= 0.0)
            return;
        float const memberMaxHealth = float(maxHealth / double(members.size()));
        float const toPct = 100.0f / memberMaxHealth;           // per player amount -> share of a member's health
        float const raidToPct = float(100.0 / maxHealth);       // raid amount -> share of the raid's health
        float const fightSec = float(fightMs) / 1000.0f;
        if (!strategy.FightFromMs || (fightFrom && fightFrom != strategy.FightFromMs && getMSTimeDiff(strategy.FightFromMs, fightFrom) > 30000))
        {
            strategy = BotTargetBoard::Strategy();
            strategy.FightFromMs = fightFrom ? fightFrom : now;
            strategy.ManaFrom = maxMana > 0.0 ? float(mana / maxMana) : 0.0f;
        }
        input.MeasuredWeight = std::min(1.0f, fightSec / MeasuredRateFullSec);
        float const raidHealthPct = living ? float(meanHealthPct / living) : 0.0f;

        // The healers' capacity: their highest healing a second over 5 s on this pull, made gross by their overheal share,
        // never under the per-spec prior.
        strategy.Healing.emplace_back(now, healed);
        while (strategy.Healing.size() > 2 && getMSTimeDiff(strategy.Healing.front().first, now) > 5000)
        {
            auto const& front = strategy.Healing.front();
            float const sec = float(getMSTimeDiff(front.first, now)) / 1000.0f;
            if (sec >= 4.5f)
                strategy.PeakHealPerSec = std::max(strategy.PeakHealPerSec, float((healed - front.second) / sec));
            strategy.Healing.pop_front();
        }
        float const overheal = overhealN ? float(overhealSum / overhealN) : 0.4f;
        float const measuredCapacity = strategy.PeakHealPerSec / (1.0f - overheal);
        float const capacity = std::max(measuredCapacity, float(priorCapacity));

        // The damage taken besides the add events: the healing so far and the health missing, over the fight, against the prior.
        float const measuredTaken = fightSec >= 10.0f ? float((healed + (maxHealth - health)) / fightSec) : 0.0f;
        float const priorTaken = rite.BaseTakenPerPlayerSec * float(members.size());
        float const baseTaken = fightSec >= 10.0f ? input.MeasuredWeight * measuredTaken + (1.0f - input.MeasuredWeight) * priorTaken : priorTaken;

        // Mana: the healers' measured spend from the pull, their mana left over it.
        float const manaShare = maxMana > 0.0 ? float(mana / maxMana) : 1.0f;
        float const manaSpendPerSec = fightSec >= 10.0f ? (strategy.ManaFrom - manaShare) / fightSec : 0.0f;
        float const manaSec = manaSpendPerSec > 0.0f ? manaShare / manaSpendPerSec : 1e9f;

        uint32 phaseAddsAlive = 0;
        double phaseAddsWork = 0.0;
        std::vector<float> walkingEta;
        bool newWalker = false;
        for (BotTargetPlan::Enemy const& enemy : party.Enemies)
        {
            if (enemy.Kind == BotTargetPlan::UnitKind::Walking)
            {
                ++input.AddsWalking;
                walkingEta.push_back(enemy.EtaSec);
                if (strategy.Walkers.insert(enemy.Guid).second)
                {
                    newWalker = true;
                    strategy.WalkSec = std::max(strategy.WalkSec, enemy.EtaSec);
                }
            }
            if (enemy.Entry == rite.PhaseAddEntry)
            {
                ++phaseAddsAlive;
                phaseAddsWork += double(enemy.Health);
            }
        }
        if (newWalker && (!strategy.WaveMs || getMSTimeDiff(strategy.WaveMs, now) > 25000))
            strategy.WaveMs = now - uint32(rite.RiseSec[0] * 1000.0f);
        bool const beforePhase = boss->GetHealthPct() > rite.PhasePct && !phaseAddsAlive;
        if (!beforePhase && !phaseAddsAlive && !strategy.StageTwoMs)
            strategy.StageTwoMs = now;
        if (beforePhase)
            phaseAddsWork = double(boss->GetMaxHealth()) * rite.PhaseAddHealthOfBoss;
        double const killWork = double(boss->GetHealth()) + phaseAddsWork;
        input.WorkLeft = beforePhase ? double(boss->GetHealth()) - double(boss->GetMaxHealth()) * rite.PhasePct / 100.0 + phaseAddsWork
            : phaseAddsAlive ? phaseAddsWork : double(boss->GetHealth());
        Powers const power = boss->GetPowerType();
        input.Energy = float(boss->GetPower(power));
        input.MaxEnergy = float(boss->GetMaxPower(power));
        if (!strategy.EnergyFromMs || input.Energy < strategy.EnergyFrom)
        {
            strategy.EnergyFrom = input.Energy;
            strategy.EnergyFromMs = now;
        }
        uint32 const energyMs = getMSTimeDiff(strategy.EnergyFromMs, now);
        float const measuredEnergy = energyMs >= 5000 ? (input.Energy - strategy.EnergyFrom) * 1000.0f / float(energyMs) : 0.0f;
        input.EnergyPerSec = std::max(measuredEnergy, rite.EnergyPerSecFloor);
        input.EnergyPerAdd = EnergyOf(rite.EnergySpell);
        input.AddsPerWave = rite.AddsPerWave;
        bool const early = beforePhase || phaseAddsAlive;
        input.WaveEverySec = early ? rite.WaveEverySecEarly : rite.WaveEverySecLate;

        // The add events: the walking adds alive at their walk, then the waves to come (a wave's three rises, two adds
        // each, then the walk) up to five minutes out.
        float const walkSec = strategy.WalkSec > 0.0f ? strategy.WalkSec : 20.0f;
        float nextWaveSec;
        if (!early && strategy.StageTwoMs && (!strategy.WaveMs || int32(strategy.WaveMs - strategy.StageTwoMs) < 0))
            nextWaveSec = rite.FirstWaveSecLate - float(getMSTimeDiff(strategy.StageTwoMs, now)) / 1000.0f;
        else if (strategy.WaveMs)
            nextWaveSec = input.WaveEverySec - float(getMSTimeDiff(strategy.WaveMs, now)) / 1000.0f;
        else
            nextWaveSec = rite.FirstWaveSecEarly - fightSec;
        while (nextWaveSec < 0.0f)
            nextWaveSec += input.WaveEverySec;
        std::vector<float> arrivals = walkingEta;
        for (float wave = nextWaveSec; wave < 300.0f; wave += input.WaveEverySec)
            for (float rise : rite.RiseSec)
                for (uint32 i = 0; i < rite.AddsPerWave / 3; ++i)
                    arrivals.push_back(wave + rise + walkSec);

        EventCost const riteData = CostOf(rite.RiteSpell, 0, boss, map->GetDifficultyID());
        EventCost const blight = CostOf(rite.BlightSpell, rite.BlightDotSpell, boss, map->GetDifficultyID());
        BotTargetPlan::HealthCurveInput common;
        common.RaidHealthPct = raidHealthPct;
        common.SpreadPct = living ? std::max(0.0f, raidHealthPct - lowestPct) : 0.0f;
        common.BaseTakenPctPerSec = baseTaken * raidToPct;
        common.HealPctPerSec = capacity * raidToPct;
        common.ManaSec = manaSec;
        if (BotCooldownBoard const* const cooldowns = &controller.CooldownBoard())
            if (auto const itr = cooldowns->Sequence.find(groupGuid); itr != cooldowns->Sequence.end())
                for (BotCooldownPlan::PlanEntry const& entry : itr->second)
                    if (entry.Status == BotCooldownPlan::PlanStatus::Planned || entry.Status == BotCooldownPlan::PlanStatus::Issued
                        || entry.Status == BotCooldownPlan::PlanStatus::Fired)
                    {
                        float const from = float(int32(entry.Row.StartMs - now)) / 1000.0f;
                        float const to = from + float(entry.Row.EffectMs ? entry.Row.EffectMs : entry.Row.EndMs - entry.Row.StartMs) / 1000.0f;
                        if (to > 0.0f)
                            common.CooldownSec.emplace_back(std::max(0.0f, from), to);
                    }
        // Boss-through: each arrival a rite (the measured priors' amounts; the spell data's tick, duration and stack cap).
        input.BossCurve = common;
        input.BossCurve.EventSec = arrivals;
        input.BossCurve.BurstPct = rite.RiteBurstPerPlayer * toPct;
        input.BossCurve.DotTickSec = riteData.TickSec;
        input.BossCurve.DotPctPerTick = rite.RiteDotPerPlayerSec * riteData.TickSec * toPct;
        input.BossCurve.DotSec = riteData.DotSec > 0.0f ? riteData.DotSec : 44.0f;
        input.BossCurve.DotMaxStacks = riteData.MaxStacks;
        // The split: each add killed on its walk, its death a blight (the spell data's amounts).
        input.SplitCurve = common;
        for (float arrival : arrivals)
            input.SplitCurve.EventSec.push_back(arrival * 0.5f);
        input.SplitCurve.BurstPct = blight.Burst * toPct;
        input.SplitCurve.DotTickSec = blight.TickSec;
        input.SplitCurve.DotPctPerTick = blight.DotPerTick * toPct;
        input.SplitCurve.DotSec = blight.DotSec;
        input.SplitCurve.DotMaxStacks = blight.MaxStacks;

        BotTargetPlan::StrategyVerdict const verdict = BotTargetPlan::ChooseStrategy(input, BotTargetPlan::StrategyConfig());
        char const* why = verdict.Why;
        bool chosen = BotTargetPlan::KeepStrategy(strategy.Known, strategy.BossThrough, verdict, fightSec, input.MeasuredWeight,
            BotTargetPlan::HysteresisConfig(), why);
        if (board.Force == BotTargetBoard::Forced::Boss)
        {
            chosen = true;
            why = "forced_boss";
        }
        else if (board.Force == BotTargetBoard::Forced::Split)
        {
            chosen = false;
            why = "forced_split";
        }
        float const rate = input.MeasuredRatePerSec > 0.0f ? input.MeasuredWeight * input.MeasuredRatePerSec
            + (1.0f - input.MeasuredWeight) * input.PriorRatePerSec : input.PriorRatePerSec;
        bool const changed = !strategy.Known || strategy.BossThrough != chosen;
        auto curveFields = [&](BotEvent& ev, char const* prefix, BotTargetPlan::HealthCurve const& curve)
        {
            std::string const p(prefix);
            ev.Real((p + "peak_dps").c_str(), curve.PeakTakenPctPerSec / raidToPct).Real((p + "peak_at_s").c_str(), curve.PeakAtSec)
                .Real((p + "capacity_at_peak").c_str(), curve.CapacityAtPeakPctPerSec / raidToPct)
                .Real((p + "sustained_at_peak").c_str(), curve.SustainedAtPeakPctPerSec / raidToPct)
                .Real((p + "lowest_health_pct").c_str(), curve.LowestHealthPct).Real((p + "lowest_at_s").c_str(), curve.LowestAtSec)
                .Real((p + "lowest_member_pct").c_str(), curve.LowestMemberPct).UInt((p + "max_stacks").c_str(), curve.MaxStacks)
                .Real((p + "mana_out_s").c_str(), curve.ManaOutSec).Bool((p + "sustain_ok").c_str(), curve.SustainOk).Bool((p + "floor_ok").c_str(), curve.FloorOk);
        };
        auto fill = [&](BotEvent& ev)
        {
            ev.Bot(reader).By("framework").UInt("party", groupGuid.GetCounter()).UInt("encounter", encounter)
                .Str("strategy", chosen ? "boss_through" : "add_split").Str("why", why).Str("verdict", verdict.BossThrough ? "boss_through" : "add_split")
                .Str("verdict_why", verdict.Why).Real("fight_s", fightSec).Real("prior_rate", input.PriorRatePerSec)
                .Real("measured_rate", input.MeasuredRatePerSec).Real("measured_weight", input.MeasuredWeight)
                .Real("boss_health", double(boss->GetHealth())).Real("phase_adds_health", phaseAddsWork).Real("kill_work", killWork)
                .Str("horizon", early ? "intermission_end" : "kill").Real("horizon_work", input.WorkLeft)
                .Real("rate", rate).Real("kill_total_s", rate > 0.0f ? killWork / rate : 0.0)
                .Real("horizon_s", verdict.KillSec).Real("rite_rate", verdict.RiteRatePerSec).Real("rage_s", verdict.RageSec)
                .Real("margin_s", verdict.MarginSec).Real("energy", input.Energy).Real("max_energy", input.MaxEnergy)
                .Real("energy_per_s", input.EnergyPerSec).Real("energy_per_add", input.EnergyPerAdd)
                .Real("energy_at_kill", verdict.EnergyAtKill).UInt("adds_walking", input.AddsWalking).Real("arrivals", verdict.Arrivals)
                .Real("next_wave_s", nextWaveSec).Real("walk_s", walkSec)
                .Real("base_taken", baseTaken).Real("measured_taken", measuredTaken).Real("capacity", capacity)
                .Real("measured_capacity", measuredCapacity).Real("prior_capacity", priorCapacity).Real("mana_share", manaShare)
                .Real("mana_s", manaSec < 1e8f ? manaSec : -1.0f).UInt("cooldown_rows", uint32(common.CooldownSec.size()))
                .Real("rite_burst_spell", riteData.Burst).Real("rite_dot_tick_spell", riteData.DotPerTick)
                .Real("blight_burst_spell", blight.Burst).Real("blight_dot_tick_spell", blight.DotPerTick)
                .Real("raid_health_pct", raidHealthPct).Real("lowest_member_now_pct", lowestPct)
                .Real("boss_health_pct", boss->GetHealthPct()).Real("raid_max_health", maxHealth);
            curveFields(ev, "boss_", verdict.BossCurve);
            curveFields(ev, "split_", verdict.SplitCurve);
        };
        if (changed)
        {
            BotEvent ev("Group", "controller", "target_strategy");
            fill(ev);
            ev.Bool("changed", strategy.Known).Emit();
        }
        if (changed || getMSTimeDiff(strategy.LoggedMs, now) >= 5000)
        {
            strategy.LoggedMs = now;
            BotEvent ev("Group", "controller", "target_projection");
            fill(ev);
            ev.Emit();
        }
        strategy.Known = true;
        strategy.BossThrough = chosen;
        party.BossThrough = chosen;
    }
}

void BotAI::PlanTargetOrders(BotInstanceController& controller, Map* map)
{
    BotTargetPlan::Config const config;
    BotTargetPlan::Snapshot snapshot;
    snapshot.NowMs = getMSTime();

    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
        if (!group)
            continue;
        std::vector<Player*> members;
        Player* reader = nullptr;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map)
            {
                members.push_back(member);
                if (!reader && member->IsAlive() && member->IsInCombat())
                    reader = member;
            }
        if (!reader)
            continue;
        Creature* boss = nullptr;
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(reader, &boss);
        if (!policy || !boss)
            continue;

        BotTargetPlan::Party party;
        party.Guid = groupGuid;
        party.Encounter = policy->DungeonEncounterId;
        std::vector<Unit*> units;
        auto const addEnemy = [&](Creature* creature, BotTargetPlan::UnitKind kind, int32 rank)
        {
            for (BotTargetPlan::Enemy const& known : party.Enemies)
                if (known.Guid == creature->GetGUID())
                    return;
            BotTargetPlan::Enemy enemy;
            enemy.Guid = creature->GetGUID();
            enemy.Entry = creature->GetEntry();
            enemy.Name = creature->GetName();
            enemy.Kind = kind;
            enemy.Rank = rank;
            enemy.SpawnOrder = creature->GetGUID().GetCounter();
            enemy.Health = creature->GetHealth();
            enemy.MaxHealth = creature->GetMaxHealth();
            enemy.NoDamage = (kind == BotTargetPlan::UnitKind::Boss && policy->BossShieldAura && creature->HasAura(policy->BossShieldAura))
                || creature->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL);
            // A walking add held in place (a stun or root of the tactic orders) walks on when the hold ends: its time
            // left is its distance at its walking pace either way.
            if (kind == BotTargetPlan::UnitKind::Walking)
            {
                float const speed = creature->GetSpeed(MOVE_WALK);
                if (speed > 0.0f)
                    enemy.EtaSec = creature->GetExactDist2d(boss->GetHomePosition()) / speed;
            }
            party.Enemies.push_back(std::move(enemy));
            units.push_back(creature);
        };
        for (Creature* const engaged : BotEncounter::EngagedBosses(reader, *policy))
            if (engaged->IsAlive() && reader->IsValidAttackTarget(engaged))
                addEnemy(engaged, BotTargetPlan::UnitKind::Boss, 0);
        if (party.Enemies.empty())
            continue;
        for (uint32 const entry : policy->PriorityAdds)
        {
            bool const walking = Contains(policy->SpreadAdds, entry);
            std::list<Creature*> found;
            reader->GetCreatureListWithEntryInGrid(found, entry, TargetPlanSearchYards);
            for (Creature* const add : found)
            {
                if (!add->IsAlive() || !add->IsInCombat() || !reader->IsValidAttackTarget(add))
                    continue;
                // A walking add on a ledge has not come down to the floor yet: it is no one's share until it does.
                if (walking && !BotEncounter::OnArenaFloor(add))
                    continue;
                addEnemy(add, walking ? BotTargetPlan::UnitKind::Walking : BotTargetPlan::UnitKind::Priority, IndexOf(policy->PriorityAdds, entry));
            }
        }

        for (Player* const member : members)
        {
            if (!sBotMgr->IsBotLoggedIn(member->GetGUID()))
                continue;
            BotAI* const ai = AiOf(member);
            if (!ai)
                continue;
            BotTargetPlan::Dealer dealer;
            dealer.Bot = member->GetGUID();
            dealer.Name = member->GetName();
            dealer.Role = sBotLfgMgr->IsPartyTank(member) ? BotTargetPlan::MemberRole::Tank
                : sBotRotationMgr->IsPartyHealer(member) ? BotTargetPlan::MemberRole::Healer : BotTargetPlan::MemberRole::Dealer;
            if (dealer.Role == BotTargetPlan::MemberRole::Tank)
                for (Unit* const unit : units)
                    if (unit->GetVictim() == member)
                    {
                        dealer.Tanking = unit->GetGUID();
                        break;
                    }
            dealer.Alive = member->IsAlive();
            dealer.CanAct = !member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
                && !member->HasUnitFlag(UNIT_FLAG_PACIFIED);
            dealer.Ranged = ResolveCombatPosture(member) == CombatPosture::Ranged;
            dealer.RatePerSec = ai->FightDamageRate();
            float const reachYd = dealer.Ranged ? PostureReach(member, CombatPosture::Ranged) - 1.0f : 5.0f;
            if (dealer.Alive)
                for (Unit* const unit : units)
                {
                    if (!ai->IsAssistTargetInReach(unit))
                        continue;
                    float const yd = member->GetExactDist(unit);
                    dealer.Reaches.push_back({ unit->GetGUID(), yd, yd - unit->GetCombatReach() <= reachYd });
                }
            party.Dealers.push_back(std::move(dealer));
        }
        if (party.Dealers.empty())
            continue;

        // The strategy of the walking adds.
        if (WalkingAddRite const* const rite = RiteOf(policy->DungeonEncounterId))
            ChooseWalkingAddStrategy(controller, map, *rite, groupGuid, members, boss, reader, policy->DungeonEncounterId,
                snapshot.NowMs, party);
        snapshot.Parties.push_back(std::move(party));
    }

    BotTargetPlan::Lane lane = controller.TargetLane();
    lane.Sweep(snapshot, config);
    std::vector<BotOrder::Order> const plan = BotTargetPlan::Plan(snapshot, lane, config);
    lane.Commit(snapshot, plan, config);
    BotOrder::EmitChanges(controller.OrderBoard(), map);
}

Unit* BotAI::RunTargetOrder()
{
    uint32 const now = getMSTime();
    if (!me->IsInCombat() || _damageByUnit.size() > DamageByUnitCap)
    {
        _fightDamage = 0;
        _fightDamageSinceMs = 0;
        _fightHealing = 0;
        _fightHealingSinceMs = 0;
        _damageByUnit.clear();
    }

    BotOrder::OrderState state = BotOrder::OrderState::Issued;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
        {
            _targetOrder = HeldTargetOrder();
            return nullptr;
        }
        BotOrder::Order const* const order = controller->TargetLane().OpenOrderOf(me->GetGUID());
        if (!order)
        {
            _targetOrder = HeldTargetOrder();
            return nullptr;
        }
        if (_targetOrder.Id != order->Id)
        {
            _targetOrder = HeldTargetOrder();
            _targetOrder.Id = order->Id;
            _targetOrder.Target = order->Target;
            _targetOrder.Role = uint8(order->Pick.Role);
            auto const dealt = _damageByUnit.find(order->Target);
            _targetOrder.Baseline = dealt == _damageByUnit.end() ? 0 : dealt->second;
        }
        state = order->State;
    }

    Unit* const target = ObjectAccessor::GetUnit(*me, _targetOrder.Target);
    bool const hold = BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Hold;
    using Reason = BotOrder::Reason;
    Reason refusal = Reason::None;
    if (BotOrder::IsUnfired(state))
    {
        if (!me->IsAlive())
            refusal = Reason::Dead;
        else if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            refusal = Reason::Stunned;
        else if (me->HasUnitFlag(UNIT_FLAG_PACIFIED))
            refusal = Reason::Pacified;
        else if (!target || !target->IsAlive())
            refusal = Reason::TargetDead;
        else if (!hold && !IsAssistTargetInReach(target))
        {
            auto const blocked = _sightBlocked.find(target->GetGUID());
            refusal = blocked != _sightBlocked.end() ? Reason::LineOfSight : Reason::Range;
        }
        else if (!hold && CarriesNoDamageMark(target))
            refusal = Reason::Busy;
    }
    uint64 dealt = 0;
    if (auto const itr = _damageByUnit.find(_targetOrder.Target); itr != _damageByUnit.end() && itr->second > _targetOrder.Baseline)
        dealt = itr->second - _targetOrder.Baseline;

    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return nullptr;
        BotTargetPlan::Lane lane = controller->TargetLane();
        if (dealt)
            lane.ReportDamage(_targetOrder.Id, dealt, now);
        if (state == BotOrder::OrderState::Issued || refusal != Reason::None)
            lane.Ack(_targetOrder.Id, refusal, now);
        BotOrder::EmitChanges(controller->OrderBoard(), me->GetMap());
    }
    if (refusal != Reason::None)
    {
        _targetOrder = HeldTargetOrder();
        return nullptr;
    }
    _targetOrder.Accepted = true;
    return hold ? nullptr : target;
}
