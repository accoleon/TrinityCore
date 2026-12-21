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

#include "BotGatherCapacity.h"
#include "BotDungeonMgrInternal.h"
#include "BotHealPredict.h"
#include "BotInstanceController.h"
#include "BotOutputModel.h"
#include "ChallengeModeRun.h"
#include "Creature.h"
#include "CreatureGroups.h"
#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellHistory.h"
#include "Timer.h"
#include "World.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <iterator>
#include <limits>
#include <sstream>

namespace
{
    using Model = BotGatherCapacity::Model;
    using Party = BotGatherCapacity::Party;

    constexpr uint32 TRACK_MS = 1000;
    // The party's damage on n creatures stacked: n^AOE_EXP times its single-target damage (area spells full up to a few
    // targets, square-root capped past them, single-target spells on one), FOCUS_SHARE of it on the lowest creature.
    constexpr double AOE_EXP = 0.6;
    constexpr double FOCUS_SHARE = 0.3;
    // Seeds: each member's `BotOutputModel` single-target rate (boss pulls) times SEED_DAMAGE_FACTOR (the measured stack
    // damage of the +24 first stand, 5.9M a second on 16 creatures, is ~3.5x the party's summed model rate; the seed takes
    // less); the tank's damage taken that reaches its health a second per creature fighting at +24 (the +24 first stand:
    // ~286k a second from 17 creatures) scaled by the key's level multiplier; the sustain a share of the tank's maximum
    // health a second (the same stand: the tank received 150-230k of healing a second on 1.33M and died at +30..+60 s).
    constexpr double SEED_DAMAGE_FACTOR = 2.5;
    constexpr double SEED_INFLOW_PER_CREATURE = 16800.0;
    constexpr uint32 SEED_INFLOW_KEY = 24;
    constexpr double SEED_SUSTAIN_PCT = 0.15;
    constexpr double SEED_WEIGHT_SEC = 20.0;
    constexpr double MAX_WEIGHT_SEC = 120.0;
    // The tank's incoming damage counts BURST times its mean (hits come in spikes the mean hides); the kill time counts
    // KILL_MARGIN times the projection; past SIM_HORIZON_SEC a fight counts as not killed.
    constexpr double BURST = 1.3;
    constexpr double KILL_MARGIN = 1.5;
    constexpr double SIM_STEP_SEC = 0.5;
    constexpr double SIM_HORIZON_SEC = 300.0;
    // Bloodlust and its kind: 30% more damage over 40 s, while a member can cast one and the tank is not sated.
    constexpr double LUST_BONUS = 0.3;
    constexpr double LUST_SEC = 40.0;
    constexpr uint32 LUST_SPELLS[] = { 2825, 32182, 80353, 390386, 264667 };
    constexpr uint32 SATED_AURAS[] = { 57724, 57723, 80354, 264689, 390435 };
    // The sustain scale after a wipe on a chosen gather, and after a kill with the tank never below CLEAN_TANK_PCT.
    constexpr double WIPE_SCALE = 0.7;
    constexpr double MIN_SCALE = 0.2;
    constexpr double CLEAN_GROW = 1.15;
    constexpr float CLEAN_TANK_PCT = 35.0f;
    // A segment shorter than this teaches nothing; one under PRESSURE_TANK_PCT mean tank health measures the sustain the
    // party holds, as does one where the tank fell under PRESSURE_TANK_MIN_PCT (otherwise the healing only shows what was
    // needed, so it only raises the sustain).
    constexpr uint32 MIN_SEGMENT_SAMPLES = 4;
    constexpr double PRESSURE_TANK_PCT = 90.0;
    constexpr float PRESSURE_TANK_MIN_PCT = 50.0f;
    constexpr uint32 END_EMPTY_SAMPLES = 2;
    // The least distance two route pulls' creatures count as drawn together at (the creature assistance radius when larger).
    constexpr float LINK_MIN_YD = 10.0f;
    // Packs per route pull a candidate tells apart, and the key of the spawns off the route.
    constexpr uint32 UNIT_SLOTS = 16;
    constexpr uint32 MAX_ROUTE_PULL = 0xFFFFFFFFu / UNIT_SLOTS - 1;

    double AoeFactor(double n) { return n <= 1.0 ? std::max(n, 0.0) : std::pow(n, AOE_EXP); }

    struct Target { double Health; double MaxHealth; };

    struct SimResult
    {
        double KillSec = SIM_HORIZON_SEC;
        bool Killed = false;
        double DeathSec = -1.0;         // the tank's pool empties; -1: never inside the fight
        double MinPoolPct = 100.0;
        double InflowStart = 0.0;
        double InflowMean = 0.0;
        double DamageStart = 0.0;
    };

    /// One projected fight: \a targets stacked from t = 0, the party's single-target damage \a d1 (lust while \a lust), the
    /// tank's incoming `BURST * k * Σ living maximum health` against its sustain \a sustain and pool \a pool.
    SimResult Simulate(std::vector<Target> targets, double d1, double k, double sustain, double pool, bool lust)
    {
        SimResult r;
        double left = pool;
        double inflowSum = 0.0;
        uint32 steps = 0;
        double t = 0.0;
        while (t < SIM_HORIZON_SEC)
        {
            std::size_t alive = 0;
            double maxSum = 0.0;
            std::size_t low = targets.size();
            for (std::size_t i = 0; i < targets.size(); ++i)
                if (targets[i].Health > 0.0)
                {
                    ++alive;
                    maxSum += targets[i].MaxHealth;
                    if (low == targets.size() || targets[i].Health < targets[low].Health)
                        low = i;
                }
            if (!alive)
            {
                r.Killed = true;
                r.KillSec = t;
                break;
            }
            double const damage = d1 * AoeFactor(double(alive)) * (lust && t < LUST_SEC ? 1.0 + LUST_BONUS : 1.0);
            double const inflow = BURST * k * maxSum;
            if (steps == 0)
            {
                r.InflowStart = inflow;
                r.DamageStart = damage;
            }
            inflowSum += inflow;
            ++steps;
            double const spread = damage * (1.0 - FOCUS_SHARE) / double(alive) * SIM_STEP_SEC;
            for (Target& target : targets)
                if (target.Health > 0.0)
                    target.Health -= spread;
            if (targets[low].Health > 0.0)
                targets[low].Health -= damage * FOCUS_SHARE * SIM_STEP_SEC;
            left = std::min(pool, left - (inflow - sustain) * SIM_STEP_SEC);
            if (pool > 0.0)
                r.MinPoolPct = std::min(r.MinPoolPct, 100.0 * std::max(left, 0.0) / pool);
            if (left <= 0.0 && r.DeathSec < 0.0)
                r.DeathSec = t + SIM_STEP_SEC;
            t += SIM_STEP_SEC;
        }
        r.InflowMean = steps ? inflowSum / steps : 0.0;
        return r;
    }

    std::vector<Player*> Members(Player* tank)
    {
        std::vector<Player*> members;
        if (Group* const group = tank->GetGroup())
        {
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == tank->GetMap())
                    members.push_back(member);
        }
        else
            members.push_back(tank);
        return members;
    }

    bool LustReady(Player* tank, std::vector<Player*> const& members)
    {
        for (uint32 const aura : SATED_AURAS)
            if (tank->HasAura(aura))
                return false;
        for (Player* const member : members)
            if (member->IsAlive())
                for (uint32 const spell : LUST_SPELLS)
                    if (member->HasSpell(spell) && !member->GetSpellHistory()->HasCooldown(spell))
                        return true;
        return false;
    }

    /// The party's seeded single-target damage a second: Σ members' model rate times SEED_DAMAGE_FACTOR.
    double SeedDamage(std::vector<Player*> const& members, std::string& per)
    {
        std::ostringstream out;
        double sum = 0.0;
        for (Player* const member : members)
        {
            BotOutputModel::Projection const projection = sBotOutputModel->Damage(member);
            double const rate = std::max(0.0, projection.Rate) * SEED_DAMAGE_FACTOR;
            sum += rate;
            out << member->GetName() << ':' << uint32(rate / 1000.0) << "k/" << projection.Source << ' ';
        }
        per = out.str();
        return sum;
    }

    void SeedModel(Model& fit, Player* tank, uint32 keyLevel)
    {
        if (fit.Seeded)
            return;
        fit.Seeded = true;
        fit.DamageMult = 1.0;
        fit.DamageWeight = SEED_WEIGHT_SEC;
        // InflowPerHealth is seeded at the first decision, from its candidates' health (Choose).
        fit.InflowPerHealth = 0.0;
        fit.InflowWeight = 0.0;
        fit.Sustain = SEED_SUSTAIN_PCT * double(tank->GetMaxHealth());
        fit.SustainWeight = SEED_WEIGHT_SEC;
        (void)keyLevel;
    }

    double Blend(double value, double& weight, double observed, double seconds)
    {
        double const blended = (value * weight + observed * seconds) / (weight + seconds);
        weight = std::min(MAX_WEIGHT_SEC, weight + seconds);
        return blended;
    }

    char const* Fmt(double sec, char* buf, std::size_t size)
    {
        if (sec < 0.0)
            std::snprintf(buf, size, "inf");
        else
            std::snprintf(buf, size, "%.1f", sec);
        return buf;
    }
}

bool BotGatherCapacity::Choose(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run& run, uint32 chain, std::vector<uint64>& spawns,
    BotDungeonRoute::Route const* route, uint32 now)
{
    if (!route || spawns.empty())
        return false;
    Map* const map = tank->GetMap();
    Group* const group = tank->GetGroup();

    float const linkYd = std::max(LINK_MIN_YD, sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS));
    // The chain's living creatures grouped by route pull (spawns off the route last), each route pull split into its packs:
    // creatures of one formation, or within the assistance radius of each other, are one pack. A unit's key is its route
    // pull times UNIT_SLOTS plus its pack's rank by distance from the puller, so the keys run in route order.
    std::map<uint32, std::vector<Creature*>> pullCreatures;
    for (uint64 const spawn : spawns)
    {
        BotDungeonRoute::Pull const* const pull = route->PullOfSpawn(spawn);
        uint32 const number = pull ? pull->Number : MAX_ROUTE_PULL;
        auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
        for (auto it = range.first; it != range.second; ++it)
            if (Creature* const creature = it->second; creature && creature->IsAlive() && !BotDungeonMgr::FightsParty(creature, group))
                pullCreatures[number].push_back(creature);
    }
    std::map<uint32, std::vector<Creature*>> byPull;
    std::map<uint64, uint32> pullOfSpawn;
    for (auto const& [number, creatures] : pullCreatures)
    {
        std::vector<std::size_t> root(creatures.size());
        for (std::size_t i = 0; i < root.size(); ++i)
            root[i] = i;
        std::function<std::size_t(std::size_t)> const find = [&](std::size_t i) { return root[i] == i ? i : root[i] = find(root[i]); };
        auto const leader = [](Creature const* creature) -> uint64
        {
            FormationInfo const* const formation = sFormationMgr->GetFormationInfo(creature->GetSpawnId());
            return formation ? formation->LeaderSpawnId : 0;
        };
        for (std::size_t i = 0; i < creatures.size(); ++i)
            for (std::size_t j = i + 1; j < creatures.size(); ++j)
                if (creatures[i]->GetExactDist2d(creatures[j]) <= linkYd || (leader(creatures[i]) && leader(creatures[i]) == leader(creatures[j])))
                    root[find(i)] = find(j);
        std::map<std::size_t, std::vector<Creature*>> packs;
        for (std::size_t i = 0; i < creatures.size(); ++i)
            packs[find(i)].push_back(creatures[i]);
        std::vector<std::pair<float, std::vector<Creature*>>> ranked;
        for (auto& [r, pack] : packs)
        {
            float nearest = std::numeric_limits<float>::max();
            for (Creature const* const creature : pack)
                nearest = std::min(nearest, tank->GetExactDist2d(creature));
            ranked.emplace_back(nearest, std::move(pack));
        }
        std::sort(ranked.begin(), ranked.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
        for (std::size_t k = 0; k < ranked.size() && k < UNIT_SLOTS; ++k)
        {
            uint32 const key = number * UNIT_SLOTS + uint32(k);
            for (Creature* const creature : ranked[k].second)
            {
                byPull[key].push_back(creature);
                pullOfSpawn[creature->GetSpawnId()] = key;
            }
        }
    }
    if (byPull.size() < 2)
        return false;
    std::vector<uint32> order;
    for (auto const& [key, creatures] : byPull)
        order.push_back(key);

    // The pack of the pull's head is always taken (else the committed pack's units).
    std::size_t minPulls = 0;
    for (std::size_t i = 0; i < order.size() && !minPulls; ++i)
        for (Creature* const creature : byPull[order[i]])
            if (creature->GetGUID() == run.Pull.WalkHead)
                minPulls = i + 1;
    if (!minPulls)
    {
        minPulls = 1;
        for (std::size_t i = 0; i < order.size(); ++i)
            for (Creature* const creature : byPull[order[i]])
                if (std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
                    minPulls = std::max(minPulls, i + 1);
    }

    BotGatherCapacity::Board& board = controller.GatherCapacity();
    Party& party = board.Parties[run.Group];
    Model& fit = party.Fit;
    SeedModel(fit, tank, run.PullRoute.KeyLevel);
    std::vector<Player*> const members = Members(tank);
    std::string perMember;
    double const seedDamage = SeedDamage(members, perMember);
    double const d1 = seedDamage * fit.DamageMult;
    if (fit.InflowPerHealth <= 0.0)
    {
        // The seed's per-creature rate over the mean maximum health of the gather's creatures.
        double maxSum = 0.0;
        uint32 count = 0;
        for (auto const& [number, creatures] : byPull)
            for (Creature* const creature : creatures)
            {
                maxSum += double(creature->GetMaxHealth());
                ++count;
            }
        uint32 const key = run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2;
        double const perCreature = SEED_INFLOW_PER_CREATURE * ChallengeModeRun::GetLevelMultiplier(key)
            / ChallengeModeRun::GetLevelMultiplier(SEED_INFLOW_KEY);
        fit.InflowPerHealth = count && maxSum > 0.0 ? perCreature * count / maxSum : 0.0;
        fit.InflowWeight = SEED_WEIGHT_SEC;
    }
    double const sustain = fit.Sustain * fit.Scale;
    double const pool = double(tank->GetMaxHealth());
    bool const lust = LustReady(tank, members);

    // A candidate is a prefix of the route pulls closed over the creature assistance radius: a later route pull with a
    // creature that close to one of the candidate's is drawn with it (it assists, or stands where the fight is), so it
    // counts in the candidate's projection and is taken with it.
    auto const linked = [&](uint32 a, uint32 b)
    {
        for (Creature const* const x : byPull[a])
            for (Creature const* const y : byPull[b])
                if (x->GetExactDist2d(y) <= linkYd)
                    return true;
        return false;
    };
    auto const closure = [&](std::size_t p)
    {
        std::set<uint32> taken(order.begin(), order.begin() + p);
        for (bool grew = true; grew;)
        {
            grew = false;
            for (uint32 const number : order)
                if (!taken.count(number) && std::any_of(taken.begin(), taken.end(), [&](uint32 in) { return linked(in, number); }))
                {
                    taken.insert(number);
                    grew = true;
                }
        }
        return taken;
    };

    uint32 ceiling = 0;
    for (auto const& [number, creatures] : byPull)
        ceiling += uint32(creatures.size());
    std::ostringstream candidates;
    std::set<uint32> chosenSet;
    std::set<uint32> lastSet;
    SimResult chosenSim;
    SimResult chosenKill;
    double chosenSurv = -1.0;
    char const* reason = "minimum";
    uint32 creaturesAt = 0;
    for (std::size_t p = minPulls; p <= order.size(); ++p)
    {
        std::set<uint32> const taken = closure(p);
        if (taken == lastSet)
            continue;
        lastSet = taken;
        std::vector<Target> targets;
        for (uint32 const number : taken)
            for (Creature* const creature : byPull[number])
                targets.push_back({ double(creature->GetHealth()), double(creature->GetMaxHealth()) });
        SimResult const kill = Simulate(targets, d1, fit.InflowPerHealth, sustain, pool, lust);
        SimResult const margined = Simulate(targets, d1 / KILL_MARGIN, fit.InflowPerHealth, sustain, pool, lust);
        // The survival time: the tank's pool over its net loss with every creature of the candidate alive (inf: the
        // sustain covers it); the candidate passes when its kill time times KILL_MARGIN is inside it.
        double const survival = margined.InflowStart > sustain ? pool / (margined.InflowStart - sustain) : -1.0;
        bool const pass = kill.Killed && margined.Killed && margined.DeathSec < 0.0
            && (survival < 0.0 || kill.KillSec * KILL_MARGIN <= survival);
        char a[16], b[16];
        candidates << targets.size() << ':' << Fmt(kill.Killed ? kill.KillSec : -1.0, a, sizeof(a)) << '/'
            << Fmt(survival, b, sizeof(b)) << (pass ? "+" : "-") << ' ';
        bool const first = chosenSet.empty();
        if (first || pass)
        {
            chosenSet = taken;
            chosenSim = margined;
            chosenKill = kill;
            chosenSurv = survival;
            creaturesAt = uint32(targets.size());
            reason = first && !pass ? "minimum" : taken.size() == order.size() ? "full" : "capacity";
        }
        if (!pass && !first)
            break;
    }
    bool const trimmed = chosenSet.size() < order.size();
    if (trimmed)
    {
        auto const left = [&](uint64 spawn) { auto const it = pullOfSpawn.find(spawn); return it != pullOfSpawn.end() && !chosenSet.count(it->second); };
        spawns.erase(std::remove_if(spawns.begin(), spawns.end(), left), spawns.end());
        // The committed pack's creatures the gather leaves out are not this pull's: the next commit takes them.
        for (auto it = run.Pack.begin(); it != run.Pack.end();)
        {
            Creature const* const creature = map->GetCreature(*it);
            if (creature && left(creature->GetSpawnId()))
            {
                run.PackAlive.erase(*it);
                run.Pull.PackHealth.erase(*it);
                it = run.Pack.erase(it);
            }
            else
                ++it;
        }
    }

    Decision& d = party.Open;
    d = Decision();
    d.Open = true;
    d.Chain = chain;
    d.Seq = ++party.Decisions;
    d.MadeMs = now ? now : 1;
    d.Chosen = creaturesAt;
    d.Ceiling = ceiling;
    d.ProjKillSec = chosenKill.Killed ? chosenKill.KillSec : -1.0;
    d.ProjSurvSec = chosenSurv;
    d.ProjInflow = chosenKill.InflowStart / BURST;
    d.ProjDamage = chosenKill.DamageStart;
    for (uint32 const number : chosenSet)
        for (Creature* const creature : byPull[number])
            d.Creatures.insert(creature->GetGUID());
    std::ostringstream pulls;
    for (uint32 const key : chosenSet)
        pulls << (pulls.tellp() > 0 ? "," : "") << key / UNIT_SLOTS << '.' << key % UNIT_SLOTS;
    std::size_t const chosen = chosenSet.size();

    RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "decide").UInt("chain", chain).UInt("seq", d.Seq)
        .UInt("key_level", run.PullRoute.KeyLevel).Str("candidates", candidates.str()).UInt("chosen", creaturesAt).UInt("ceiling", ceiling)
        .UInt("pulls_taken", uint32(chosen)).UInt("pulls_total", uint32(order.size())).Str("route_pulls", pulls.str()).Str("reason", reason)
        .Real("proj_kill_s", d.ProjKillSec).Real("proj_survival_s", chosenSurv).Real("proj_min_pool_pct", chosenSim.MinPoolPct)
        .Real("proj_inflow", d.ProjInflow).Real("proj_damage", d.ProjDamage).Real("d1", d1).Real("damage_mult", fit.DamageMult)
        .Real("inflow_per_mhp", fit.InflowPerHealth * 1e6).Real("sustain", sustain).Real("scale", fit.Scale).Real("pool", pool)
        .Bool("lust", lust).Str("seed_damage", perMember).Emit();
    return trimmed;
}

void BotGatherCapacity::Learn(Party& party, Player* tank, BotDungeonMgr::Run& run, uint32 now)
{
    Segment& s = party.Fight;
    Model& fit = party.Fit;
    Decision& d = party.Open;
    if (s.Samples >= MIN_SEGMENT_SAMPLES && fit.Seeded)
    {
        double const seconds = double(s.Samples) * TRACK_MS / 1000.0;
        double const n = s.CountSum / s.Samples;
        double const damage = s.Removed / seconds;
        std::string per;
        double const seed = SeedDamage(Members(tank), per);
        double const health = s.HealthSum / s.Samples;
        double const inflow = s.InflowSum / s.Samples;
        double const heal = s.HealSum / s.Samples;
        double const tankPct = s.TankPctSum / s.Samples;
        if (seed > 0.0 && n >= 1.0)
            fit.DamageMult = Blend(fit.DamageMult, fit.DamageWeight, damage / (seed * AoeFactor(n)), seconds);
        if (health > 0.0)
            fit.InflowPerHealth = Blend(fit.InflowPerHealth, fit.InflowWeight, inflow / health, seconds);
        if (tankPct < PRESSURE_TANK_PCT || s.TankMinPct < PRESSURE_TANK_MIN_PCT || s.TankDied)
            fit.Sustain = Blend(fit.Sustain, fit.SustainWeight, heal, seconds);
        else if (heal > fit.Sustain)
            fit.Sustain = Blend(fit.Sustain, fit.SustainWeight, heal, seconds);
        ++fit.Segments;
        RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "learn").UInt("segment", fit.Segments)
            .Real("seconds", seconds).Real("creatures_mean", n).Real("damage", damage).Real("inflow", inflow).Real("heal", heal)
            .Real("tank_mean_pct", tankPct).Real("tank_min_pct", s.TankMinPct).Bool("tank_died", s.TankDied)
            .Real("damage_mult", fit.DamageMult).Real("inflow_per_mhp", fit.InflowPerHealth * 1e6).Real("sustain", fit.Sustain)
            .Real("scale", fit.Scale).Emit();
    }
    if (d.Open && d.FirstFightMs)
    {
        // The fight ended with the decision's creatures alive: a wipe when the tank died, else a reset.
        char const* const result = s.TankDied || !tank->IsAlive() || run.Wipe ? "wipe" : "reset";
        if (!std::strcmp(result, "wipe"))
            fit.Scale = std::max(MIN_SCALE, fit.Scale * WIPE_SCALE);
        uint32 alive = 0;
        for (ObjectGuid const& guid : d.Creatures)
            if (Creature const* const creature = tank->GetMap()->GetCreature(guid); creature && creature->IsAlive())
                ++alive;
        double const seconds = getMSTimeDiff(d.FirstFightMs, now) / 1000.0;
        RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "outcome").UInt("chain", d.Chain).UInt("seq", d.Seq)
            .Str("outcome", result).UInt("chosen", d.Chosen).UInt("ceiling", d.Ceiling).UInt("alive", alive)
            .Real("fight_s", seconds).Real("proj_kill_s", d.ProjKillSec).Real("proj_survival_s", d.ProjSurvSec)
            .Real("inflow", d.Samples ? d.InflowSum / d.Samples : 0.0).Real("proj_inflow", d.ProjInflow)
            .Real("damage", seconds > 0.0 ? d.Removed / seconds : 0.0).Real("proj_damage", d.ProjDamage)
            .Real("creatures_mean", d.Samples ? d.CountSum / d.Samples : 0.0).Real("tank_min_pct", d.TankMinPct)
            .Real("scale", fit.Scale).Emit();
        d = Decision();
    }
    s = Segment();
}

void BotGatherCapacity::Sample(Party& party, Player* tank, BotDungeonMgr::Run& run, uint32 now)
{
    Map* const map = tank->GetMap();
    Group* const group = tank->GetGroup();
    Segment& s = party.Fight;
    Decision& d = party.Open;

    std::set<Creature*> fighting;
    for (ObjectGuid const& guid : run.Pack)
        if (Creature* const creature = map->GetCreature(guid); creature && creature->IsAlive() && BotDungeonMgr::FightsParty(creature, group))
            fighting.insert(creature);
    for (Player* const member : Members(tank))
        for (Unit* const attacker : member->getAttackers())
            if (Creature* const creature = attacker->ToCreature(); creature && creature->IsAlive() && !creature->IsControlledByPlayer())
                fighting.insert(creature);

    bool const tankDead = !tank->IsAlive();
    if (!s.Open && (fighting.empty() || tankDead))
        return;
    if (!s.Open)
    {
        s = Segment();
        s.Open = true;
        s.StartMs = now ? now : 1;
    }

    // Health lost since the last sample: a creature gone or dead counts its last health.
    double removed = 0.0;
    double removedDecision = 0.0;
    for (auto it = s.LastHealth.begin(); it != s.LastHealth.end();)
    {
        Creature* const creature = map->GetCreature(it->first);
        if (!creature || !creature->IsAlive())
        {
            removed += double(it->second);
            if (d.Creatures.count(it->first))
                removedDecision += double(it->second);
            it = s.LastHealth.erase(it);
            continue;
        }
        if (!fighting.count(creature))
        {
            it = s.LastHealth.erase(it);
            continue;
        }
        if (creature->GetHealth() < it->second)
        {
            removed += double(it->second - creature->GetHealth());
            if (d.Creatures.count(it->first))
                removedDecision += double(it->second - creature->GetHealth());
        }
        it->second = creature->GetHealth();
        ++it;
    }
    double maxSum = 0.0;
    uint32 decisionFighting = 0;
    for (Creature* const creature : fighting)
    {
        s.LastHealth.emplace(creature->GetGUID(), creature->GetHealth());
        maxSum += double(creature->GetMaxHealth());
        if (d.Creatures.count(creature->GetGUID()))
            ++decisionFighting;
    }
    s.Removed += removed;

    double inflow = 0.0, heal = 0.0;
    if (sBotHealPredict->IsEnabled())
    {
        BotHealPredict::Window const window = sBotHealPredict->Read(tank->GetGUID());
        if (window.CoveredMs >= 1000)
        {
            inflow = double(window.Damage) * 1000.0 / window.CoveredMs;
            heal = double(window.Heal) * 1000.0 / window.CoveredMs;
        }
    }
    float const tankPct = tankDead ? 0.0f : tank->GetHealthPct();
    if (!fighting.empty())
    {
        ++s.Samples;
        s.Empty = 0;
        s.CountSum += double(fighting.size());
        s.HealthSum += maxSum;
        s.InflowSum += inflow;
        s.HealSum += heal;
        s.TankPctSum += tankPct;
        s.TankMinPct = std::min(s.TankMinPct, tankPct);
    }
    else
        ++s.Empty;

    if (d.Open)
    {
        if (!d.FirstFightMs && decisionFighting)
            d.FirstFightMs = now ? now : 1;
        if (d.FirstFightMs)
        {
            ++d.Samples;
            d.Removed += removedDecision;
            d.InflowSum += inflow;
            d.CountSum += double(fighting.size());
            d.TankMinPct = std::min(d.TankMinPct, tankPct);
            uint32 alive = 0;
            for (ObjectGuid const& guid : d.Creatures)
                if (Creature const* const creature = map->GetCreature(guid); creature && creature->IsAlive())
                    ++alive;
            if (!alive)
            {
                double const seconds = getMSTimeDiff(d.FirstFightMs, now) / 1000.0;
                double const standSec = run.Chain.StandAtMs && run.Chain.ChainId == d.Chain ? getMSTimeDiff(run.Chain.StandAtMs, now) / 1000.0 : -1.0;
                bool const clean = d.TankMinPct >= CLEAN_TANK_PCT;
                if (clean)
                    party.Fit.Scale = std::min(1.0, party.Fit.Scale * CLEAN_GROW);
                RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "outcome").UInt("chain", d.Chain).UInt("seq", d.Seq)
                    .Str("outcome", "kill").UInt("chosen", d.Chosen).UInt("ceiling", d.Ceiling).UInt("alive", 0)
                    .Real("fight_s", seconds).Real("kill_from_stand_s", standSec).Real("proj_kill_s", d.ProjKillSec)
                    .Real("proj_survival_s", d.ProjSurvSec).Real("inflow", d.InflowSum / d.Samples).Real("proj_inflow", d.ProjInflow)
                    .Real("damage", seconds > 0.0 ? d.Removed / seconds : 0.0).Real("proj_damage", d.ProjDamage)
                    .Real("creatures_mean", d.CountSum / d.Samples).Real("tank_min_pct", d.TankMinPct).Bool("clean", clean)
                    .Real("scale", party.Fit.Scale).Emit();
                d = Decision();
            }
        }
    }

    if (tankDead)
        s.TankDied = true;
    if (tankDead || s.Empty >= END_EMPTY_SAMPLES)
        Learn(party, tank, run, now);
}

void BotGatherCapacity::Track(BotInstanceController& controller, InstanceMap* map)
{
    Board& board = controller.GatherCapacity();
    uint32 const now = getMSTime();
    if (board.LastTrackMs && getMSTimeDiff(board.LastTrackMs, now) < TRACK_MS)
        return;
    board.LastTrackMs = now ? now : 1;
    for (auto it = board.Parties.begin(); it != board.Parties.end();)
        it = controller.FindRun(it->first) ? std::next(it) : board.Parties.erase(it);
    for (ObjectGuid const& group : controller.RunGroups())
    {
        BotDungeonMgr::Run* const run = controller.FindRun(group);
        if (!run || run->MapId != map->GetId())
            continue;
        Player* const tank = ObjectAccessor::GetPlayer(map, run->Tank);
        if (!tank || tank->GetMap() != map)
            continue;
        Party& party = board.Parties[group];
        SeedModel(party.Fit, tank, run->PullRoute.KeyLevel);
        Sample(party, tank, *run, now);
    }
}
