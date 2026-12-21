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
#include "BotPullApproachOrders.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "Config.h"
#include "BotEventLog.h"
#include "BotEncounter.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotOutputModel.h"
#include "BotRotationMgr.h"
#include "BotTargetPlanner.h"
#include "Creature.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraDefines.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include <algorithm>
#include <list>
#include <mutex>
#include <optional>
#include <unordered_map>

namespace
{
    /// The units of an engaged encounter are searched this far from the member it is read from.
    constexpr float TargetPlanSearchYards = 150.0f;
    // A member this close to a caster's body stands next to it (a melee kick's reach with a step).
    constexpr float GuardNextToYards = 8.0f;
    /// At a chained gather with a guide stand the pack stacks on one spot (the members' wait point, then the tank): a guard
    /// caster farther from it than this (beyond its body) is outside the stacked pack, and the melee dealers stay on the
    /// pack's cleave targets instead of walking to it.
    constexpr float StandPackYards = 10.0f;
    /// At a chained gather's stand a kill-first creature farther than this from the tank (beyond its body) is outside the
    /// stacked pack's cleave: the summoner of kill-first creatures (Spirit of Hunger) is the damage dealers' priority before it.
    constexpr float StandCleaveYards = 8.0f;
    /// A stand's guard caster outside its pack gets the tagger's guard only within this of the pack.
    constexpr float StandFarGuardYards = 20.0f;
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

    /// A healer's projected gross healing a second (its effective rate over 1 - its overheal share: the capacity a heavier
    /// damage intake can use), from `bot_heal_model`.
    double ModelGrossHealing(BotOutputModel::Projection const& projection)
    {
        double const overheal = projection.HasRow ? std::clamp(projection.Fit.Overheal, 0.0, 0.9) : 0.4;
        return projection.Rate / (1.0 - overheal);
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

    /// The party's damage a second expected before a pull: the sum of its living members' projected single-target damage
    /// (`bot_dps_model`: spec, talent build, item level or primary stat) times their role's presence factor.
    float PriorRaidRate(std::vector<Player*> const& members)
    {
        double total = 0.0;
        for (Player* const member : members)
            if (member->IsAlive())
                total += sBotOutputModel->Damage(member).Rate * sBotOutputModel->DamagePresence(member);
        return float(total);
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
        std::vector<std::pair<Player*, BotOutputModel::Projection>> healers;
        // The model's rate is the boss's damage a second over a whole pull (the time on its phase adds included): over the
        // encounter's units (the boss and its phase adds, the work below) the same pull deals it that much more.
        float const priorBossRate = PriorRaidRate(members);
        input.PriorRatePerSec = priorBossRate * (1.0f + rite.PhaseAddHealthOfBoss);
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
                BotOutputModel::Projection projection = sBotOutputModel->Healing(member);
                priorCapacity += ModelGrossHealing(projection);
                if (projection.HasRow)
                {
                    overhealSum += projection.Fit.Overheal;
                    ++overhealN;
                }
                healers.push_back({ member, std::move(projection) });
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
        // A rite's cost: `bot_rite_model` (the raid's measured totals, per player), else the encounter's priors.
        BotOutputModel::RiteRow riteModel;
        bool const riteModelled = sBotOutputModel->Rite(rite.RiteSpell, riteModel) && riteModel.Players > 0.0;
        float const riteBurstPerPlayer = riteModelled ? float(riteModel.Burst / riteModel.Players) : rite.RiteBurstPerPlayer;
        float const riteDotPerPlayerSec = riteModelled ? float(riteModel.PerStackPerSec / riteModel.Players) : rite.RiteDotPerPlayerSec;
        float const riteDotSec = riteModelled && riteModel.DotSec > 0.0 ? float(riteModel.DotSec)
            : riteData.DotSec > 0.0f ? riteData.DotSec : 44.0f;

        // The healing test over the projected kill (the boss and the phase adds left, at the projected rate): the healers'
        // projected gross healing a second, each cut by its mana over the kill, against the damage taken a second besides
        // the rites, each active rite stack's rate and each rite's direct hit over the kill, every walking add arriving.
        float const projectedRate = input.MeasuredRatePerSec > 0.0f ? input.MeasuredWeight * input.MeasuredRatePerSec
            + (1.0f - input.MeasuredWeight) * input.PriorRatePerSec : input.PriorRatePerSec;
        BotTargetPlan::StrategyConfig strategyConfig;
        strategyConfig.GateOnHealing = false;
        float const killSec = projectedRate > 0.0f ? std::min(float(killWork / projectedRate), strategyConfig.MaxKillSec) : 0.0f;
        double modelHealing = 0.0;
        float lowestManaShare = 1.0f;
        for (auto const& [healer, projection] : healers)
        {
            float const share = projection.HasRow
                ? float(BotOutputModel::ManaShareOverHorizon(projection.Fit, healer->GetPower(POWER_MANA), killSec)) : 1.0f;
            lowestManaShare = std::min(lowestManaShare, share);
            modelHealing += ModelGrossHealing(projection) * share;
        }
        BotOutputModel::RiteLoad const riteLoad = BotOutputModel::LoadOfRites(arrivals, killSec, riteDotSec, riteData.MaxStacks);
        float const ritePerStack = riteDotPerPlayerSec * float(members.size());
        float const riteBurst = riteBurstPerPlayer * float(members.size());
        input.HealPerSec = std::max(measuredCapacity, float(modelHealing));
        input.TakenPerSec = killSec > 0.0f ? baseTaken + ritePerStack * float(riteLoad.MeanStacks)
            + riteBurst * float(riteLoad.Events) / killSec : 0.0f;

        // Boss-through: each arrival a rite (the measured amounts; the spell data's tick and stack cap).
        input.BossCurve = common;
        input.BossCurve.EventSec = arrivals;
        input.BossCurve.BurstPct = riteBurstPerPlayer * toPct;
        input.BossCurve.DotTickSec = riteData.TickSec;
        input.BossCurve.DotPctPerTick = riteDotPerPlayerSec * riteData.TickSec * toPct;
        input.BossCurve.DotSec = riteDotSec;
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

        BotTargetPlan::StrategyVerdict const verdict = BotTargetPlan::ChooseStrategy(input, strategyConfig);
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
        float const rate = projectedRate;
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
        if (changed)
        {
            bool const damageOk = verdict.KillSec > 0.0f && verdict.KillSec <= strategyConfig.MaxKillSec && verdict.MarginSec >= 0.0f;
            BotEvent("Group", "controller", "strategy").Bot(reader).By("framework").UInt("party", groupGuid.GetCounter())
                .UInt("encounter", encounter).Real("fight_s", fightSec)
                .Real("raid_dps", rate).Real("prior_dps", input.PriorRatePerSec).Real("prior_boss_dps", priorBossRate)
                .Real("measured_dps", input.MeasuredRatePerSec)
                .Real("measured_weight", input.MeasuredWeight).Real("boss_health", double(boss->GetHealth()))
                .Real("echo_health", phaseAddsWork).Real("kill_work", killWork).Str("phase", beforePhase ? "stage_one" : phaseAddsAlive ? "intermission" : "stage_two")
                .Real("kill_eta", killSec).Real("horizon_eta", verdict.KillSec).Real("rage_eta", verdict.RageSec)
                .Real("kill_margin", strategyConfig.KillMargin).Real("margin_s", verdict.MarginSec).Bool("damage_ok", damageOk)
                .Real("heal_ps", input.HealPerSec).Real("heal_model_ps", modelHealing).Real("heal_measured_ps", measuredCapacity)
                .UInt("healers", uint32(healers.size())).Real("mana_share_min", lowestManaShare)
                .Real("taken_ps", input.TakenPerSec).Real("base_taken_ps", baseTaken).Real("stacks", riteLoad.MeanStacks)
                .UInt("max_stacks", riteLoad.MaxStacks).UInt("rites", riteLoad.Events).Real("rite_per_stack_ps", ritePerStack)
                .Real("rite_burst", riteBurst).Bool("rite_model", riteModelled)
                .Real("margin", strategyConfig.HealMargin).Bool("heal_ok", verdict.HealOk)
                .Str("verdict", verdict.BossThrough ? "boss" : "split").Str("choice", chosen ? "boss" : "split").Str("why", why)
                .Bool("changed", strategy.Known).Emit();
        }
        // Each member's projection, once a pull: what the raid's prior is the sum of.
        if (!strategy.Projected)
        {
            strategy.Projected = true;
            for (Player* const member : members)
            {
                BotOutputModel::Projection const damage = sBotOutputModel->Damage(member);
                BotEvent ev("Group", "controller", "bot_projection");
                ev.Bot(member).By("framework").UInt("party", groupGuid.GetCounter()).UInt("encounter", encounter)
                    .UInt("spec", uint32(member->GetPrimarySpecialization())).Str("build", BotOutputModel::Store::BuildKeyOf(member))
                    .Real("item_level", member->GetAverageItemLevel()).Bool("alive", member->IsAlive())
                    .Real("dps", damage.Rate).Real("dps_spread", damage.Spread).Str("dps_source", damage.Source)
                    .Real("presence", sBotOutputModel->DamagePresence(member));
                if (sBotRotationMgr->IsPartyHealer(member))
                {
                    BotOutputModel::Projection const healing = sBotOutputModel->Healing(member);
                    ev.Real("hps", healing.Rate).Real("hps_gross", ModelGrossHealing(healing)).Real("hps_spread", healing.Spread)
                        .Str("hps_source", healing.Source).Int("mana", member->GetPower(POWER_MANA)).Int("mana_max", member->GetMaxPower(POWER_MANA));
                }
                ev.Emit();
            }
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
    std::vector<uint32> const killFirst = controller.KillFirstEntries();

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
        BotEncounter::Policy const* policy = BotEncounter::ActivePolicy(reader, &boss);
        if (!policy || !boss)
        {
            policy = nullptr;
            boss = nullptr;
        }
        // A carry (`route ... into BOSS`): the boss the party pulled with carried route creatures alive and those creatures,
        // while both fight the party. With no encounter policy the boss fight plans them: the carried creatures are the
        // priority adds (after the kill-first creatures, in the guide's carry kill order), the boss keeps the melee dealers' cleave.
        std::vector<Creature*> carried;
        Creature* carryBoss = nullptr;
        if (BotInstanceController::Run const* const run = controller.FindRun(groupGuid); run && !run->Carry.Boss.IsEmpty())
        {
            auto const fightsParty = [&](Creature const* creature)
            {
                for (Player* const member : members)
                    if (creature->IsInCombatWith(member))
                        return true;
                return false;
            };
            Creature* const b = ObjectAccessor::GetCreature(*reader, run->Carry.Boss);
            if (b && b->IsAlive() && fightsParty(b))
            {
                for (ObjectGuid const& guid : run->Carry.Carried)
                    if (Creature* const c = ObjectAccessor::GetCreature(*reader, guid); c && c->IsAlive()
                        && reader->IsValidAttackTarget(c) && fightsParty(c))
                        carried.push_back(c);
                if (!carried.empty())
                    carryBoss = b;
            }
            // The guide's kill order of the boss's carried creatures (`carry_kill`): the listed entries first, in order,
            // then the rest.
            std::vector<uint32> const order = b ? controller.CarryKillEntries(b->GetEntry()) : std::vector<uint32>();
            auto const rank = [&](Creature const* c)
            {
                auto const at = std::find(order.begin(), order.end(), c->GetEntry());
                return at == order.end() ? order.size() : std::size_t(at - order.begin());
            };
            std::stable_sort(carried.begin(), carried.end(), [&](Creature const* x, Creature const* y) { return rank(x) < rank(y); });
        }
        // A trash fight's guard casters: the creatures fighting the party whose casts heal or crowd-control
        // (`BotRotationMgr::GuardCasts`), from the first moment they fight it: retail parties keep a melee member on such a
        // caster, and a guard given only once no member stands next to it arrives after its cast began. A creature a carry
        // holds is left to it.
        std::vector<Creature*> guards;
        Creature* farGuard = nullptr;
        ObjectGuid farGuardHandler;
        if (!policy && !carryBoss)
        {
            BotTargetPlan::Lane const guardLane = controller.TargetLane();
            BotInstanceController::Run const* const guardRun = controller.FindRun(groupGuid);
            // At a guide stand (`stand chain`) the gather draws the pack onto the tank: while the tank gathers, the members
            // wait at the chain's wait point, and once the gathered pack is fought it stacks on the tank. The guard lane keeps
            // a melee dealer only on a caster inside that spot's pack; one away from it is drawn in by the gather or left to a
            // ranged kick, and the melee stay on the stacked pack's cleave targets.
            std::optional<Position> standPack;
            if (guardRun && guardRun->MapId == map->GetId() && guardRun->Chain.StandKind != BotDungeonMgr::ChainStandKind::None)
            {
                if (guardRun->Chain.ChainGathering)
                    standPack = guardRun->Chain.ChainWait;
                else if (guardRun->Chain.ChainFighting)
                    for (Player* const member : members)
                        if (member->IsAlive() && sBotLfgMgr->IsPartyTank(member))
                            standPack = member->GetPosition();
            }
            // Of the guard casters outside the stand's pack one keeps a guard: a melee kicker interrupts it so it walks into
            // the stack (the reference's tagger kicks the far Earthwhisper Tender and it follows into the stack). The one a
            // guard order already holds keeps it, else the nearest to the pack. While the stand has a tagger, that guard is
            // the tagger's alone: the other melee stay on the stack, where a far caster's neighbours would turn on them.
            bool farGuardHeld = false;
            float farGuardYd = 0.0f;
            for (Player* const member : members)
            {
                if (!member->IsAlive())
                    continue;
                for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
                {
                    Creature* const caster = reference->GetOther(member)->ToCreature();
                    if (!caster || !caster->IsAlive() || caster->GetMap() != map || caster->IsControlledByPlayer() || caster->IsDungeonBoss()
                        || std::find(guards.begin(), guards.end(), caster) != guards.end() || !reader->IsValidAttackTarget(caster)
                        || reader->GetExactDist(caster) > TargetPlanSearchYards)
                        continue;
                    if (guardRun && guardRun->Carry.Carried.count(caster->GetGUID()))
                        continue;
                    float const standYd = standPack ? standPack->GetExactDist2d(caster) - caster->GetCombatReach() : -1.0f;
                    bool const offStand = standPack && standYd > StandPackYards;
                    std::vector<uint32> const casts = BotRotationMgr::GuardCasts(caster);
                    if (std::none_of(casts.begin(), casts.end(), [&](uint32 spell)
                        {
                            SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, caster->GetMap()->GetDifficultyID());
                            return info && info->CanBeInterrupted(reader, caster);
                        }))
                        continue;
                    bool held = false;
                    for (Player* const other : members)
                        if (BotOrder::Order const* const open = guardLane.OpenOrderOf(other->GetGUID()); open && open->Target == caster->GetGUID()
                            && open->Pick.Role == BotOrder::TargetRole::Guard)
                            held = true;
                    bool covered = false;
                    for (Player* const other : members)
                        if (other->IsAlive() && !sBotRotationMgr->IsPartyHealer(other)
                            && other->GetExactDist2d(caster) - caster->GetCombatReach() <= GuardNextToYards)
                            covered = true;
                    if (!offStand)
                        guards.push_back(caster);
                    else if (!farGuard || (held && !farGuardHeld) || (held == farGuardHeld && standYd < farGuardYd))
                    {
                        farGuard = caster;
                        farGuardHeld = held;
                        farGuardYd = standYd;
                    }
                    // One row per caster and state: guard (uncovered or held), covered, or outside the stand's pack.
                    uint8 const state = offStand ? 3 : held ? 2 : covered ? 0 : 1;
                    {
                        static std::mutex lock;
                        static std::unordered_map<uint64, uint8> last;
                        std::lock_guard<std::mutex> hold(lock);
                        if (last.size() > 4096)
                            last.clear();
                        auto const [itr, fresh] = last.try_emplace(caster->GetGUID().GetRawValue(0) ^ (uint64(map->GetInstanceId()) << 40), state);
                        if (fresh || itr->second != state)
                        {
                            itr->second = state;
                            float nearestYd = 1000.0f;
                            for (Player* const other : members)
                                if (other->IsAlive() && !sBotRotationMgr->IsPartyHealer(other))
                                    nearestYd = std::min(nearestYd, other->GetExactDist2d(caster) - caster->GetCombatReach());
                            BotEvent("Group", "controller", "guard_caster").By("framework").UInt("caster_entry", caster->GetEntry())
                                .UInt("caster_guid", caster->GetGUID().GetCounter()).Str("state", state == 3 ? "off_stand" : state == 2 ? "held" : state == 1 ? "uncovered" : "covered")
                                .Real("nearest_yd", nearestYd).Real("stand_yd", standYd).UInt("instance_id", map->GetInstanceId()).Emit();
                        }
                    }
                }
            }
            // With a stand tagger the far guard is the tagger's once it is back from its tags and the caster stands within
            // `StandFarGuardYards` of the pack: a tagger given it while it tags, or sent further out, walks into the packs
            // round the caster and dies.
            if (farGuard && guardRun && !guardRun->Chain.Tagger.IsEmpty())
            {
                Player* tagger = nullptr;
                for (Player* const member : members)
                    if (member->GetGUID() == guardRun->Chain.Tagger && member->IsAlive())
                        tagger = member;
                if (tagger && !sBotDungeonMgr->ChainTagging(tagger) && farGuardYd <= StandFarGuardYards)
                    farGuardHandler = tagger->GetGUID();
                else
                    farGuard = nullptr;
            }
            if (farGuard)
                guards.push_back(farGuard);
        }
        // With no encounter engaged the party's fight is trash: the lane plans only the guide's kill-first creatures and the
        // guard casters.
        // A creature fighting the party that summons a kill-first creature (Spirit of Hunger) is the damage dealers' priority
        // after the kill-first creatures, the rest cleaved (the reference Arms Warrior single-targets it), at a gather's stand
        // or not (a patrolling one joins a pull as an add).
        std::vector<Creature*> summoners;
        uint32 atStand = 0;
        if (!policy && !carryBoss)
            for (Player* const member : members)
            {
                if (!member->IsAlive())
                    continue;
                if (BotPullApproachOrders::AtGatherStand(member))
                    ++atStand;
                for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
                    if (Creature* const creature = reference->GetOther(member)->ToCreature(); creature && creature->IsAlive()
                        && creature->GetMap() == map && !creature->IsControlledByPlayer() && reader->IsValidAttackTarget(creature)
                        && reader->GetExactDist(creature) <= TargetPlanSearchYards
                        && std::find(summoners.begin(), summoners.end(), creature) == summoners.end()
                        && BotPullApproachOrders::SummonsKillFirst(creature))
                        summoners.push_back(creature);
            }
        if (!policy && killFirst.empty() && !carryBoss && guards.empty() && summoners.empty())
            continue;

        BotTargetPlan::Party party;
        party.Guid = groupGuid;
        party.Encounter = policy ? policy->DungeonEncounterId : 0;
        party.AddShield = policy && policy->BossShieldAura != 0;
        party.Trash = !policy && !carryBoss;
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
            enemy.X = creature->GetPositionX();
            enemy.Y = creature->GetPositionY();
            enemy.CombatReach = creature->GetCombatReach();
            enemy.NoDamage = (kind == BotTargetPlan::UnitKind::Boss && policy && policy->BossShieldAura
                    && creature->HasAura(policy->BossShieldAura))
                || creature->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL);
            // A walking add held in place (a stun or root of the tactic orders) walks on when the hold ends: its time
            // left is its distance at its walking pace either way.
            if (kind == BotTargetPlan::UnitKind::Walking && boss)
            {
                float const speed = creature->GetSpeed(MOVE_WALK);
                if (speed > 0.0f)
                    enemy.EtaSec = creature->GetExactDist2d(boss->GetHomePosition()) / speed;
            }
            party.Enemies.push_back(std::move(enemy));
            units.push_back(creature);
        };
        if (!policy)
        {
            // A kill-first creature is the party's while it fights a member, or a member summoned it (a prison on it).
            auto const fightsParty = [&](Creature* creature)
            {
                Unit* const summoner = creature->IsSummon() ? creature->ToTempSummon()->GetSummonerUnit() : nullptr;
                for (Player* const member : members)
                    if (summoner == member || creature->IsInCombatWith(member))
                        return true;
                return false;
            };
            // At a gather's stand with a summoner fighting: a kill-first creature within the stack's cleave first, then the
            // summoner, then the kill-first creatures away from the stack.
            Player* standTank = nullptr;
            uint32 killFirstNear = 0, killFirstAway = 0;
            if (!summoners.empty())
                for (Player* const member : members)
                    if (member->IsAlive() && sBotLfgMgr->IsPartyTank(member))
                        standTank = member;
            for (std::size_t rank = 0; rank < killFirst.size(); ++rank)
            {
                std::list<Creature*> found;
                reader->GetCreatureListWithEntryInGrid(found, killFirst[rank], TargetPlanSearchYards);
                for (Creature* const creature : found)
                    if (creature->IsAlive() && reader->IsValidAttackTarget(creature) && fightsParty(creature))
                    {
                        bool const away = standTank && standTank->GetExactDist2d(creature) - creature->GetCombatReach() > StandCleaveYards;
                        addEnemy(creature, BotTargetPlan::UnitKind::Priority, away ? int32(killFirst.size() + 1 + rank) : int32(rank));
                        (away ? killFirstAway : killFirstNear) += 1;
                    }
            }
            // One row per party each time the stand's ranking changes: members at the stand, summoners, kill-first near and away.
            if (atStand || !summoners.empty())
            {
                static std::mutex lock;
                static std::unordered_map<uint64, uint32> last;
                uint32 const key = (std::min<uint32>(atStand, 15) << 12) | (std::min<uint32>(uint32(summoners.size()), 15) << 8)
                    | (std::min<uint32>(killFirstNear, 15) << 4) | std::min<uint32>(killFirstAway, 15);
                std::lock_guard<std::mutex> hold(lock);
                if (last.size() > 4096)
                    last.clear();
                auto const [itr, fresh] = last.try_emplace(groupGuid.GetRawValue(0), key);
                if (fresh || itr->second != key)
                {
                    itr->second = key;
                    BotEvent("Group", "controller", "stand_focus").By("framework").UInt("party", groupGuid.GetCounter())
                        .UInt("at_stand", atStand).UInt("summoners", uint32(summoners.size())).UInt("kill_first_near", killFirstNear)
                        .UInt("kill_first_away", killFirstAway).Bool("tank", standTank != nullptr).UInt("instance_id", map->GetInstanceId()).Emit();
                }
            }
            for (Creature* const summoner : summoners)
                addEnemy(summoner, BotTargetPlan::UnitKind::Priority, int32(killFirst.size()));
            for (Creature* const caster : guards)
            {
                addEnemy(caster, BotTargetPlan::UnitKind::Guard, 0);
                if (caster == farGuard && !farGuardHandler.IsEmpty())
                    for (BotTargetPlan::Enemy& enemy : party.Enemies)
                        if (enemy.Guid == caster->GetGUID())
                            enemy.Handler = farGuardHandler;
            }
            if (carryBoss)
            {
                addEnemy(carryBoss, BotTargetPlan::UnitKind::Boss, 0);
                for (std::size_t i = 0; i < carried.size(); ++i)
                    addEnemy(carried[i], BotTargetPlan::UnitKind::Priority, int32(killFirst.size() + i));
            }
            if (party.Enemies.empty())
                continue;
        }
        if (policy)
            for (Creature* const engaged : BotEncounter::EngagedBosses(reader, *policy))
                if (engaged->IsAlive() && reader->IsValidAttackTarget(engaged))
                    addEnemy(engaged, BotTargetPlan::UnitKind::Boss, 0);
        if (party.Enemies.empty())
            continue;
        for (uint32 const entry : policy ? policy->PriorityAdds : std::vector<uint32>())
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
            // On trash the tank keeps the pack: any other creature it holds counts, before a kill-first one.
            if (dealer.Role == BotTargetPlan::MemberRole::Tank && party.Trash)
                for (Unit* const attacker : member->getAttackers())
                    if (attacker->IsAlive() && attacker->GetVictim() == member
                        && std::find(units.begin(), units.end(), attacker) == units.end())
                    {
                        dealer.Tanking = attacker->GetGUID();
                        break;
                    }
            dealer.Alive = member->IsAlive();
            dealer.CanAct = !member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
                && !member->HasUnitFlag(UNIT_FLAG_PACIFIED);
            dealer.Ranged = ResolveCombatPosture(member) == CombatPosture::Ranged;
            {
                uint32 cooldownLeftMs = 0;
                uint32 cooldownMs = 0;
                dealer.Kicks = sBotRotationMgr->KickSpellOf(member, cooldownLeftMs, cooldownMs) != nullptr;
            }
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
        if (WalkingAddRite const* const rite = policy ? RiteOf(policy->DungeonEncounterId) : nullptr)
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
