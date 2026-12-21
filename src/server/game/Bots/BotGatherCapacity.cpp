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
#include "BotLfgMgr.h"
#include "BotOutputModel.h"
#include "BotRotationMgr.h"
#include "ChallengeModeRun.h"
#include "CharacterDatabase.h"
#include "Creature.h"
#include "CreatureGroups.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include "World.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <iterator>
#include <limits>
#include <mutex>
#include <sstream>

namespace
{
    using Model = BotGatherCapacity::Model;
    using Party = BotGatherCapacity::Party;
    using MemberProj = BotGatherCapacity::MemberProj;
    constexpr uint32 CURVE_MAX = BotGatherCapacity::CURVE_MAX;

    constexpr uint32 TRACK_MS = 1000;
    // The party's damage on n creatures stacked: seed × M × n^a (area spells full up to a few targets, capped past them,
    // single-target spells on one), FOCUS_SHARE of it on the lowest creature. The seed curve (M = SEED_DAMAGE_MULT, a =
    // SEED_AOE_EXP) is the prior of the fit; a and M stay inside their bounds.
    constexpr double SEED_AOE_EXP = 0.6;
    constexpr double MIN_AOE_EXP = 0.2;
    constexpr double MAX_AOE_EXP = 1.0;
    constexpr double MIN_DAMAGE_MULT = 0.2;
    constexpr double MAX_DAMAGE_MULT = 3.0;
    constexpr double FOCUS_SHARE = 0.3;
    // A sample counts toward the curve when STACK_SHARE of the creatures fighting stand within STACK_YD (plus their reach) of
    // the tank; the draw ends at the first such sample with STACK_SHARE of the decision's living creatures fighting.
    constexpr float STACK_YD = 8.0f;
    constexpr double STACK_SHARE = 0.8;
    constexpr double SEED_DRAW_SEC = 13.0;
    // Seeds: each member's `BotOutputModel` single-target rate (boss pulls) times SEED_DAMAGE_FACTOR, and M (the stacked damage
    // over that rate) as the curve's prior; the share of the rows' raw incoming that reaches a member's health (the tank's
    // Stagger and absorbs; the other members take more than the reference rows a seed row carries); the party's healing
    // received a second, the healer's model rate plus SEED_SELF_HEAL_PCT of the tank's maximum health a second.
    constexpr double SEED_DAMAGE_FACTOR = 2.5;
    constexpr double SEED_DAMAGE_MULT = 1.4;
    constexpr double SEED_TANK_REACH = 0.28;
    constexpr double SEED_OTHER_REACH = 1.0;
    constexpr double SEED_SELF_HEAL_PCT = 0.12;
    // The raw incoming on the tank a creature-second at +24 when no creature of the chain has a row (scaled by the level).
    constexpr double SEED_INFLOW_PER_CREATURE = 110000.0;
    constexpr double SEED_OTHER_PER_TANK = 0.5;
    constexpr uint32 SEED_INFLOW_KEY = 24;
    constexpr double SEED_WEIGHT_SEC = 20.0;
    constexpr double MAX_WEIGHT_SEC = 120.0;
    constexpr double MAX_ENTRY_WEIGHT_SEC = 600.0;
    constexpr double MIN_ENTRY_CREATURE_SEC = 3.0;
    // A member's incoming counts BURST times its mean (hits come in spikes the mean hides); the kill time counts KILL_MARGIN
    // times the projection; past SIM_HORIZON_SEC a fight counts as not killed.
    constexpr double BURST = 1.3;
    constexpr double KILL_MARGIN = 1.5;
    constexpr double SIM_STEP_SEC = 0.5;
    constexpr double SIM_HORIZON_SEC = 300.0;
    // A ready defensive cooldown (a self aura reducing damage taken, a cooldown of at least DEFENSIVE_MIN_CD_MS) prevents its
    // reduction of the member's incoming over its duration, at most DEFENSIVE_MAX_SEC of it.
    constexpr uint32 DEFENSIVE_MIN_CD_MS = 30000;
    constexpr double DEFENSIVE_MAX_SEC = 15.0;
    constexpr double DEFENSIVE_MAX_REDUCE = 0.8;
    // Without a learned mana spend the healer spends its maximum mana over this many seconds of healing.
    constexpr double SEED_MANA_SEC = 90.0;
    // Bloodlust and its kind: 30% more damage over 40 s, while a member can cast one and the tank is not sated.
    constexpr double LUST_BONUS = 0.3;
    constexpr double LUST_SEC = 40.0;
    constexpr uint32 LUST_SPELLS[] = { 2825, 32182, 80353, 390386, 264667 };
    constexpr uint32 SATED_AURAS[] = { 57724, 57723, 80354, 264689, 390435 };
    // The healing scale after a wipe on a chosen gather, and after a kill with every member above CLEAN_MEMBER_PCT.
    constexpr double WIPE_SCALE = 0.7;
    constexpr double MIN_SCALE = 0.2;
    constexpr double CLEAN_GROW = 1.15;
    constexpr float CLEAN_MEMBER_PCT = 35.0f;
    // A segment shorter than this teaches nothing; one where the members' mean health fell under PRESSURE_PARTY_PCT or a
    // member fell under PRESSURE_MEMBER_MIN_PCT measures the healing the party holds (otherwise the healing only shows what
    // was needed, so it only raises it).
    constexpr uint32 MIN_SEGMENT_SAMPLES = 4;
    constexpr double PRESSURE_PARTY_PCT = 90.0;
    constexpr float PRESSURE_MEMBER_MIN_PCT = 50.0f;
    constexpr uint32 END_EMPTY_SAMPLES = 2;
    // The least distance two route pulls' creatures count as drawn together at (the creature assistance radius when larger).
    constexpr float LINK_MIN_YD = 10.0f;
    // The forecast of the forced route pulls ahead: made every FORECAST_MS, read while younger than FORECAST_STALE_MS.
    constexpr uint32 FORECAST_MS = 5000;
    constexpr uint32 FORECAST_STALE_MS = 15000;
    // Packs per route pull a candidate tells apart, and the key of the spawns off the route.
    constexpr uint32 UNIT_SLOTS = 16;
    constexpr uint32 MAX_ROUTE_PULL = 0xFFFFFFFFu / UNIT_SLOTS - 1;

    // ---- the entry rows (every party's) and the per-victim tally of the damage taken by source entry ----

    struct IncomingRow { double Tank = 0.0; double Other = 0.0; double Weight = 0.0; bool Learned = false; };
    std::mutex incomingLock;
    std::map<std::pair<uint32, uint32>, IncomingRow> incomingRows;   // (entry, key level)

    struct Tally { double Damage = 0.0; std::set<ObjectGuid> Sources; };
    std::mutex tallyLock;
    std::map<ObjectGuid, std::pair<uint32, std::map<uint32, Tally>>> tallies;   // victim -> (last note ms, entry -> tally)

    /// The entry's row at \a key: its own, else the nearest key's scaled by the level multipliers. False when none.
    bool LookupIncoming(uint32 entry, uint32 key, double& tank, double& other)
    {
        std::lock_guard<std::mutex> lock(incomingLock);
        auto const exact = incomingRows.find({ entry, key });
        if (exact != incomingRows.end())
        {
            tank = exact->second.Tank;
            other = exact->second.Other;
            return true;
        }
        auto const lo = incomingRows.lower_bound({ entry, 0 });
        auto best = incomingRows.end();
        uint32 bestGap = std::numeric_limits<uint32>::max();
        for (auto it = lo; it != incomingRows.end() && it->first.first == entry; ++it)
            if (uint32 const gap = it->first.second > key ? it->first.second - key : key - it->first.second; gap < bestGap)
            {
                bestGap = gap;
                best = it;
            }
        if (best == incomingRows.end())
            return false;
        double const scale = ChallengeModeRun::GetLevelMultiplier(std::max<uint32>(key, 2)) / ChallengeModeRun::GetLevelMultiplier(std::max<uint32>(best->first.second, 2));
        tank = best->second.Tank * scale;
        other = best->second.Other * scale;
        return true;
    }

    double AoeFactor(double n, double exp) { return n <= 1.0 ? std::max(n, 0.0) : std::pow(n, exp); }

    struct Target { double Health; double MaxHealth; };

    struct SimResult
    {
        double KillSec = SIM_HORIZON_SEC;
        bool Killed = false;
        double DamageStart = 0.0;
    };

    /// One projected fight from the stand: \a targets stacked from t = 0, the party's damage \a d1 on one creature times
    /// n^\a exp on n (lust while \a lust).
    SimResult Simulate(std::vector<Target> targets, double d1, double exp, bool lust)
    {
        SimResult r;
        double t = 0.0;
        bool first = true;
        while (t < SIM_HORIZON_SEC)
        {
            std::size_t alive = 0;
            std::size_t low = targets.size();
            for (std::size_t i = 0; i < targets.size(); ++i)
                if (targets[i].Health > 0.0)
                {
                    ++alive;
                    if (low == targets.size() || targets[i].Health < targets[low].Health)
                        low = i;
                }
            if (!alive)
            {
                r.Killed = true;
                r.KillSec = t;
                break;
            }
            double const damage = d1 * AoeFactor(double(alive), exp) * (lust && t < LUST_SEC ? 1.0 + LUST_BONUS : 1.0);
            if (first)
            {
                r.DamageStart = damage;
                first = false;
            }
            double const spread = damage * (1.0 - FOCUS_SHARE) / double(alive) * SIM_STEP_SEC;
            for (Target& target : targets)
                if (target.Health > 0.0)
                    target.Health -= spread;
            if (targets[low].Health > 0.0)
                targets[low].Health -= damage * FOCUS_SHARE * SIM_STEP_SEC;
            t += SIM_STEP_SEC;
        }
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

    /// The party's lust as the forced pull's plan reads it: sated, ready, on cooldown or none.
    char const* LustState(std::vector<Player*> const& members)
    {
        for (Player* const member : members)
            if (member->IsAlive())
                for (uint32 const aura : SATED_AURAS)
                    if (member->HasAura(aura))
                        return "sated";
        bool known = false;
        for (Player* const member : members)
            if (member->IsAlive())
                for (uint32 const spell : LUST_SPELLS)
                    if (member->HasSpell(spell))
                    {
                        if (!member->GetSpellHistory()->HasCooldown(spell))
                            return "ready";
                        known = true;
                    }
        return known ? "cooldown" : "none";
    }

    /// The party's seeded single-target damage a second: Σ living members' model rate times SEED_DAMAGE_FACTOR.
    double SeedDamage(std::vector<Player*> const& members, std::string* per)
    {
        std::ostringstream out;
        double sum = 0.0;
        for (Player* const member : members)
        {
            if (!member->IsAlive())
                continue;
            BotOutputModel::Projection const projection = sBotOutputModel->Damage(member);
            double const rate = std::max(0.0, projection.Rate) * SEED_DAMAGE_FACTOR;
            sum += rate;
            if (per)
                out << member->GetName() << ':' << uint32(rate / 1000.0) << "k/" << projection.Source << ' ';
        }
        if (per)
            *per = out.str();
        return sum;
    }

    Player* HealerOf(std::vector<Player*> const& members, Player* tank)
    {
        for (Player* const member : members)
            if (member != tank && member->IsAlive() && sBotRotationMgr->IsPartyHealer(member))
                return member;
        return nullptr;
    }

    /// Σ over \a member's ready defensive cooldowns of reduction × seconds (the share of a second's incoming they prevent).
    double ReadyDefensiveSec(Player* member, std::string* names)
    {
        double sum = 0.0;
        for (auto const& [id, spell] : member->GetSpellMap())
        {
            if (spell.state == PLAYERSPELL_REMOVED || spell.disabled || !spell.active)
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE);
            if (!info || info->IsPassive() || std::max(info->RecoveryTime, info->CategoryRecoveryTime) < DEFENSIVE_MIN_CD_MS)
                continue;
            int32 const durationMs = info->GetMaxDuration();
            if (durationMs <= 0)
                continue;
            double reduce = 0.0;
            for (SpellEffectInfo const& effect : info->GetEffects())
                if (effect.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN) && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER)
                    if (float const value = float(effect.CalcValue(member)); value < 0.0f)
                        reduce += -double(value) / 100.0;
            if (reduce <= 0.0 || member->GetSpellHistory()->HasCooldown(info))
                continue;
            sum += std::min(reduce, DEFENSIVE_MAX_REDUCE) * std::min(DEFENSIVE_MAX_SEC, durationMs / 1000.0);
            if (names)
                *names += std::to_string(id) + ' ';
        }
        return sum;
    }

    double HealerSeed(std::vector<Player*> const& members, Player* tank)
    {
        Player* const healer = HealerOf(members, tank);
        double const rate = healer ? std::max(0.0, sBotOutputModel->Healing(healer).Rate) : 0.0;
        return rate + SEED_SELF_HEAL_PCT * double(tank->GetMaxHealth());
    }

    void SeedModel(Model& fit, Player* tank)
    {
        if (fit.Seeded)
            return;
        fit.Seeded = true;
        fit.DamageMult = SEED_DAMAGE_MULT;
        fit.AoeExp = SEED_AOE_EXP;
        fit.DrawSec = SEED_DRAW_SEC;
        fit.DrawWeight = SEED_WEIGHT_SEC;
        fit.TankReach = SEED_TANK_REACH;
        fit.TankReachWeight = SEED_WEIGHT_SEC;
        fit.OtherReach = SEED_OTHER_REACH;
        fit.OtherReachWeight = SEED_WEIGHT_SEC;
        fit.PartyHeal = HealerSeed(Members(tank), tank);
        fit.PartyHealWeight = SEED_WEIGHT_SEC;
    }

    double Blend(double value, double& weight, double observed, double seconds, double cap = MAX_WEIGHT_SEC)
    {
        double const blended = (value * weight + observed * seconds) / (weight + seconds);
        weight = std::min(cap, weight + seconds);
        return blended;
    }

    /// Fits M and a of `y = M × n^a` to the curve's buckets (weighted least squares on the logs), the seed curve at n = 1
    /// and n = 8 as the prior.
    void FitCurve(Model& fit)
    {
        double sw = 0.0, sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
        auto const add = [&](double n, double y, double w)
        {
            if (y <= 0.0 || w <= 0.0)
                return;
            double const x = std::log(n), z = std::log(y);
            sw += w; sx += w * x; sy += w * z; sxx += w * x * x; sxy += w * x * z;
        };
        add(1.0, SEED_DAMAGE_MULT, SEED_WEIGHT_SEC);
        add(8.0, SEED_DAMAGE_MULT * std::pow(8.0, SEED_AOE_EXP), SEED_WEIGHT_SEC);
        for (uint32 n = 1; n <= CURVE_MAX; ++n)
            if (fit.CurveSec[n] > 0.0)
                add(double(n), fit.CurveDamage[n] / fit.CurveSec[n], fit.CurveSec[n]);
        double const det = sw * sxx - sx * sx;
        if (det <= 1e-9)
            return;
        double const a = (sw * sxy - sx * sy) / det;
        double const b = (sy - a * sx) / sw;
        fit.AoeExp = std::clamp(a, MIN_AOE_EXP, MAX_AOE_EXP);
        fit.DamageMult = std::clamp(std::exp(b), MIN_DAMAGE_MULT, MAX_DAMAGE_MULT);
    }

    char const* Fmt(double sec, char* buf, std::size_t size)
    {
        if (sec < 0.0)
            std::snprintf(buf, size, "inf");
        else
            std::snprintf(buf, size, "%.1f", sec);
        return buf;
    }

    bool IsTank(Player const* member, Player const* tank) { return member == tank; }

    /// The projected survival of every member against \a rawTank / \a rawOther (Σ the creatures' row rates).
    struct SurvivalProj
    {
        std::vector<MemberProj> Members;
        double Min = -1.0;              // -1: no member's pool empties
        std::size_t Weakest = 0;
        double Inflow = 0.0;            // Σ members' health loss a second (after the reach shares and the burst)
        double Heal = 0.0;
        double OomSec = -1.0;
    };

    SurvivalProj ProjectSurvival(Model const& fit, Player* tank, std::vector<Player*> const& members, double rawTank, double rawOther,
        std::map<ObjectGuid, double> const& defensiveSec)
    {
        SurvivalProj out;
        std::vector<Player*> others;
        for (Player* const member : members)
            if (member != tank && member->IsAlive())
                others.push_back(member);
        double shareSum = 0.0;
        for (Player* const member : others)
        {
            auto const it = fit.Share.find(member->GetGUID());
            shareSum += it != fit.Share.end() ? it->second : 1.0 / double(others.size());
        }
        for (Player* const member : members)
        {
            if (!member->IsAlive())
                continue;
            MemberProj p;
            p.Guid = member->GetGUID();
            p.Name = member->GetName();
            p.Role = IsTank(member, tank) ? 't' : sBotRotationMgr->IsPartyHealer(member) ? 'h' : 'd';
            if (p.Role == 't')
                p.Incoming = BURST * fit.TankReach * rawTank;
            else
            {
                auto const it = fit.Share.find(member->GetGUID());
                double const share = (it != fit.Share.end() ? it->second : 1.0 / double(others.size())) / std::max(shareSum, 1e-9);
                p.Incoming = BURST * fit.OtherReach * rawOther * share;
            }
            auto const d = defensiveSec.find(member->GetGUID());
            p.Pool = double(member->GetMaxHealth()) + (d != defensiveSec.end() ? d->second * p.Incoming : 0.0);
            out.Inflow += p.Incoming;
            out.Members.push_back(p);
        }
        // The healer's throughput holds while its mana lasts; then its part falls to its regeneration's share.
        double const heal = fit.PartyHeal * fit.Scale;
        Player* const healer = HealerOf(members, tank);
        double healerPart = 0.0, afterOom = heal, oom = -1.0;
        if (healer)
        {
            BotOutputModel::Projection const projection = sBotOutputModel->Healing(healer);
            healerPart = std::min(heal, std::max(0.0, projection.Rate));
            double const maxMana = double(healer->GetMaxPower(POWER_MANA));
            double const spend = projection.HasRow && projection.Fit.ManaSpentPerSec > 0.0 ? projection.Fit.ManaSpentPerSec : maxMana / SEED_MANA_SEC;
            double const regen = projection.HasRow && projection.Fit.ManaRegenPerSec > 0.0 ? projection.Fit.ManaRegenPerSec : 0.0;
            if (spend > regen && maxMana > 0.0)
            {
                oom = double(healer->GetPower(POWER_MANA)) / (spend - regen);
                afterOom = heal - healerPart * (1.0 - regen / spend);
            }
        }
        out.Heal = heal;
        out.OomSec = oom;
        for (std::size_t i = 0; i < out.Members.size(); ++i)
        {
            MemberProj& p = out.Members[i];
            double const share = out.Inflow > 0.0 ? p.Incoming / out.Inflow : 0.0;
            double const net1 = p.Incoming - heal * share;
            double const net2 = p.Incoming - afterOom * share;
            double survival = -1.0;
            if (net1 > 0.0)
            {
                survival = p.Pool / net1;
                if (oom >= 0.0 && survival > oom)
                    survival = net2 > 0.0 ? oom + (p.Pool - net1 * oom) / net2 : -1.0;
            }
            else if (oom >= 0.0 && net2 > 0.0)
                survival = oom + p.Pool / net2;
            p.Survival = survival;
            if (survival >= 0.0 && (out.Min < 0.0 || survival < out.Min))
            {
                out.Min = survival;
                out.Weakest = i;
            }
        }
        return out;
    }

    // The waypoint patrols that join a fight at the pack's centre before its projected end (\a fightSec; < 0: not killed, every
    // one joins): their path reaches the centre with the party's spread, and their walk until it is in reach is shorter.
    std::vector<BotDungeonDetail::PatrolJoin> PatrolJoiners(Player* tank, std::vector<ObjectGuid> const& committed,
        std::vector<Creature*> const& pack, double fightSec)
    {
        std::vector<BotDungeonDetail::PatrolJoin> out;
        if (pack.empty())
            return out;
        float x = 0.0f, y = 0.0f, z = 0.0f;
        for (Creature const* const creature : pack)
        {
            x += creature->GetPositionX() / float(pack.size());
            y += creature->GetPositionY() / float(pack.size());
            z += creature->GetPositionZ() / float(pack.size());
        }
        std::vector<BotDungeonDetail::PatrolJoin> const reaching = BotDungeonDetail::PatrolsReaching(tank, x, y, z,
            BotDungeonDetail::BOT_DUNGEON_PARTY_SPREAD_YD, [&](Creature const* creature)
            {
                return std::find(pack.begin(), pack.end(), creature) != pack.end()
                    || std::find(committed.begin(), committed.end(), creature->GetGUID()) != committed.end();
            });
        for (BotDungeonDetail::PatrolJoin const& join : reaching)
            if (fightSec < 0.0 || double(join.ReturnMs) < fightSec * 1000.0)
                out.push_back(join);
        return out;
    }

    // `spawn:entry:seconds until in reach` per joining patrol, comma separated.
    std::string JoinersText(std::vector<BotDungeonDetail::PatrolJoin> const& joined)
    {
        std::ostringstream text;
        for (BotDungeonDetail::PatrolJoin const& join : joined)
            text << (text.tellp() > 0 ? "," : "") << join.Patrol->GetSpawnId() << ':' << join.Patrol->GetEntry() << ':'
                 << join.ReturnMs / 1000;
        return text.str();
    }
}

void BotGatherCapacity::NoteIncoming(Unit const* attacker, Unit const* victim, uint64 amount)
{
    if (!attacker || !victim || !amount || !victim->IsPlayer() || !victim->GetMap() || !victim->GetMap()->IsDungeon())
        return;
    Creature const* source = attacker->ToCreature();
    if (!source || source->IsControlledByPlayer())
        return;
    if (TempSummon const* const summon = source->ToTempSummon())
        if (Unit const* const summoner = summon->GetSummonerUnit())
            if (Creature const* const owner = summoner->ToCreature(); owner && !owner->IsControlledByPlayer())
                source = owner;
    std::lock_guard<std::mutex> lock(tallyLock);
    auto& [lastMs, entries] = tallies[victim->GetGUID()];
    lastMs = getMSTime();
    Tally& tally = entries[source->GetEntry()];
    tally.Damage += double(amount);
    tally.Sources.insert(source->GetGUID());
}

void BotGatherCapacity::LoadIncoming()
{
    uint32 seeds = 0, learned = 0;
    {
        std::lock_guard<std::mutex> lock(incomingLock);
        incomingRows.clear();
        if (QueryResult result = CharacterDatabase.Query("SELECT entry, key_level, source, tank_dps, other_dps, weight_s FROM bot_gather_incoming"))
        {
            do
            {
                Field* const fields = result->Fetch();
                bool const isLearned = fields[2].GetString() == "learned";
                IncomingRow& row = incomingRows[{ fields[0].GetUInt32(), fields[1].GetUInt32() }];
                if (row.Learned && !isLearned)
                    continue;
                row.Tank = fields[3].GetDouble();
                row.Other = fields[4].GetDouble();
                row.Weight = fields[5].GetDouble();
                row.Learned = isLearned;
                ++(isLearned ? learned : seeds);
            } while (result->NextRow());
        }
    }
    BotEvent("Debug", "startup", "gather_incoming_load").By("framework").UInt("seed_rows", seeds).UInt("learned_rows", learned).Emit();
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
    SeedModel(fit, tank);
    std::vector<Player*> const members = Members(tank);
    std::string perMember;
    double const seedDamage = SeedDamage(members, &perMember);
    double const d1 = seedDamage * fit.DamageMult;
    bool const lust = LustReady(tank, members);
    uint32 const keyLevel = run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2;

    // Each creature's raw incoming from its entry's row; a creature without one takes the chain's rows' rate per maximum
    // health (else the seed's per-creature rate).
    struct Raw { double Tank = 0.0; double Other = 0.0; bool Row = false; };
    std::map<ObjectGuid, Raw> raw;
    double knownTank = 0.0, knownOther = 0.0, knownMax = 0.0;
    uint32 known = 0, unknown = 0;
    for (auto const& [key, creatures] : byPull)
        for (Creature* const creature : creatures)
        {
            Raw r;
            r.Row = LookupIncoming(creature->GetEntry(), keyLevel, r.Tank, r.Other);
            if (r.Row)
            {
                knownTank += r.Tank;
                knownOther += r.Other;
                knownMax += double(creature->GetMaxHealth());
                ++known;
            }
            else
                ++unknown;
            raw[creature->GetGUID()] = r;
        }
    if (fit.InflowPerHealth <= 0.0 && knownMax > 0.0)
        fit.InflowPerHealth = knownTank / knownMax;
    double const otherPerTank = knownTank > 0.0 ? knownOther / knownTank : SEED_OTHER_PER_TANK;
    for (auto& [guid, r] : raw)
        if (!r.Row)
            if (Creature const* const creature = map->GetCreature(guid))
            {
                double const maxHealth = double(creature->GetMaxHealth());
                double perHealth = fit.InflowPerHealth;
                if (perHealth <= 0.0)
                {
                    uint32 count = 0;
                    double maxSum = 0.0;
                    for (auto const& [k, cs] : byPull)
                        for (Creature* const c : cs)
                        {
                            maxSum += double(c->GetMaxHealth());
                            ++count;
                        }
                    perHealth = maxSum > 0.0 ? SEED_INFLOW_PER_CREATURE * ChallengeModeRun::GetLevelMultiplier(keyLevel)
                        / ChallengeModeRun::GetLevelMultiplier(SEED_INFLOW_KEY) * count / maxSum : 0.0;
                }
                r.Tank = perHealth * maxHealth;
                r.Other = r.Tank * otherPerTank;
            }

    std::map<ObjectGuid, double> defensiveSec;
    std::ostringstream defensives;
    for (Player* const member : members)
        if (member->IsAlive())
        {
            std::string names;
            double const sec = ReadyDefensiveSec(member, &names);
            defensiveSec[member->GetGUID()] = sec;
            if (sec > 0.0)
                defensives << member->GetName() << ':' << names;
        }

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
    SimResult chosenKill;
    SurvivalProj chosenSurv;
    double chosenKillSec = -1.0;
    char const* reason = "forced";
    bool chosenPass = false;
    uint32 creaturesAt = 0;
    std::string chosenJoined;
    for (std::size_t p = minPulls; p <= order.size(); ++p)
    {
        std::set<uint32> const taken = closure(p);
        if (taken == lastSet)
            continue;
        lastSet = taken;
        std::vector<Target> targets;
        std::vector<Creature*> takenCreatures;
        double rawTank = 0.0, rawOther = 0.0;
        for (uint32 const number : taken)
            for (Creature* const creature : byPull[number])
            {
                targets.push_back({ double(creature->GetHealth()), double(creature->GetMaxHealth()) });
                takenCreatures.push_back(creature);
                Raw const& r = raw[creature->GetGUID()];
                rawTank += r.Tank;
                rawOther += r.Other;
            }
        SimResult kill = Simulate(targets, d1, fit.AoeExp, lust);
        double killSec = kill.Killed ? fit.DrawSec + kill.KillSec : -1.0;
        // A waypoint patrol whose path reaches the fight before the projected kill joins it: it counts in the candidate.
        std::string joinedText;
        std::vector<BotDungeonDetail::PatrolJoin> const joined = PatrolJoiners(tank, run.Pack, takenCreatures, killSec);
        if (!joined.empty())
        {
            for (BotDungeonDetail::PatrolJoin const& join : joined)
            {
                Creature* const patrol = join.Patrol;
                targets.push_back({ double(patrol->GetHealth()), double(patrol->GetMaxHealth()) });
                double t = 0.0, o = 0.0;
                if (!LookupIncoming(patrol->GetEntry(), keyLevel, t, o))
                {
                    t = fit.InflowPerHealth * double(patrol->GetMaxHealth());
                    o = t * otherPerTank;
                }
                rawTank += t;
                rawOther += o;
            }
            kill = Simulate(targets, d1, fit.AoeExp, lust);
            killSec = kill.Killed ? fit.DrawSec + kill.KillSec : -1.0;
            joinedText = JoinersText(joined);
        }
        SurvivalProj const surv = ProjectSurvival(fit, tank, members, rawTank, rawOther, defensiveSec);
        // A candidate passes when its kill time times KILL_MARGIN is inside every member's survival time.
        bool const pass = kill.Killed && (surv.Min < 0.0 || killSec * KILL_MARGIN <= surv.Min);
        char a[16], b[16];
        candidates << targets.size() << (joined.empty() ? "" : "p") << ':' << Fmt(killSec, a, sizeof(a)) << '/' << Fmt(surv.Min, b, sizeof(b))
            << (surv.Min >= 0.0 && !surv.Members.empty() ? std::string(1, surv.Members[surv.Weakest].Role) : std::string()) << (pass ? "+" : "-") << ' ';
        bool const first = chosenSet.empty();
        if (first || pass)
        {
            chosenSet = taken;
            chosenKill = kill;
            chosenKillSec = killSec;
            chosenSurv = surv;
            chosenPass = pass;
            chosenJoined = joinedText;
            creaturesAt = uint32(targets.size());
            reason = first && !pass ? "forced" : taken.size() == order.size() ? "full" : "capacity";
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
    d.ProjKillSec = chosenKillSec;
    d.ProjDrawSec = fit.DrawSec;
    d.ProjSurvSec = chosenSurv.Min;
    d.ProjInflow = chosenSurv.Inflow / BURST;
    d.ProjDamage = chosenKill.DamageStart;
    d.Proj = chosenSurv.Members;
    d.Forced = !chosenPass;
    for (uint32 const number : chosenSet)
        for (Creature* const creature : byPull[number])
            d.Creatures.insert(creature->GetGUID());
    std::ostringstream pulls;
    for (uint32 const key : chosenSet)
        pulls << (pulls.tellp() > 0 ? "," : "") << key / UNIT_SLOTS << '.' << key % UNIT_SLOTS;
    std::ostringstream projected;
    for (MemberProj const& p : chosenSurv.Members)
    {
        char a[16];
        projected << p.Name << ':' << p.Role << ':' << uint32(p.Incoming / 1000.0) << "k:" << Fmt(p.Survival, a, sizeof(a)) << ' ';
    }
    std::size_t const chosen = chosenSet.size();
    // The plan of the cooldown lanes for this pull: a forced one spends the lust and the held cooldowns (the reserve lets
    // them go); a passing one holds them while the forecast names a forced route pull ahead.
    std::ostringstream plan;
    if (d.Forced)
        plan << "forced lust:" << LustState(members) << " reserve:release";
    else if (!party.Forecast.Pulls.empty() && party.Forecast.ComputedMs && getMSTimeDiff(party.Forecast.ComputedMs, now) < FORECAST_STALE_MS)
    {
        plan << "hold_for:";
        for (std::size_t i = 0; i < party.Forecast.Pulls.size(); ++i)
            plan << (i ? "," : "") << party.Forecast.Pulls[i];
        plan << " lust:" << LustState(members);
    }
    else
        plan << "none";

    RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "decide").UInt("chain", chain).UInt("seq", d.Seq)
        .UInt("key_level", run.PullRoute.KeyLevel).Str("candidates", candidates.str()).UInt("chosen", creaturesAt).UInt("ceiling", ceiling)
        .UInt("pulls_taken", uint32(chosen)).UInt("pulls_total", uint32(order.size())).Str("route_pulls", pulls.str()).Str("reason", reason)
        .Bool("forced", !chosenPass).Real("proj_kill_s", d.ProjKillSec).Real("proj_draw_s", fit.DrawSec).Real("proj_survival_s", chosenSurv.Min)
        .Str("weakest", chosenSurv.Min >= 0.0 && !chosenSurv.Members.empty() ? chosenSurv.Members[chosenSurv.Weakest].Name : std::string())
        .Str("members", projected.str()).Real("proj_inflow", d.ProjInflow).Real("proj_damage", d.ProjDamage).Real("d1", d1)
        .Real("damage_mult", fit.DamageMult).Real("aoe_exp", fit.AoeExp).Real("tank_reach", fit.TankReach).Real("other_reach", fit.OtherReach)
        .Real("party_heal", chosenSurv.Heal).Real("oom_s", chosenSurv.OomSec).Real("scale", fit.Scale).UInt("rows_known", known)
        .UInt("rows_unknown", unknown).Str("defensives", defensives.str()).Bool("lust", lust).Str("seed_damage", perMember)
        .Str("plan", plan.str()).Str("patrols", chosenJoined).Emit();
    return trimmed;
}

void BotGatherCapacity::Learn(Party& party, Player* tank, BotDungeonMgr::Run& run, uint32 now)
{
    Segment& s = party.Fight;
    Model& fit = party.Fit;
    Decision& d = party.Open;
    uint32 const keyLevel = run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2;
    if (s.Samples >= MIN_SEGMENT_SAMPLES && fit.Seeded)
    {
        double const seconds = double(s.Samples) * TRACK_MS / 1000.0;
        double const n = s.CountSum / s.Samples;
        double const damage = s.Removed / seconds;
        double const partyPct = s.PartyPctSum / s.Samples;

        // The curve: each stacked count's measured damage over the seed.
        for (uint32 k = 1; k <= CURVE_MAX; ++k)
            if (s.StackSec[k] > 0.0 && s.StackSeed[k] > 0.0)
            {
                fit.CurveDamage[k] += s.StackRemoved[k] / s.StackSeed[k] * s.StackSec[k];
                fit.CurveSec[k] += s.StackSec[k];
                if (fit.CurveSec[k] > MAX_WEIGHT_SEC)
                {
                    fit.CurveDamage[k] *= MAX_WEIGHT_SEC / fit.CurveSec[k];
                    fit.CurveSec[k] = MAX_WEIGHT_SEC;
                }
            }
        FitCurve(fit);

        // The reach shares: the members' health lost over the raw incoming the rows projected for the creatures fighting.
        double tankLost = 0.0, tankProj = 0.0, otherLost = 0.0, otherProj = 0.0, healSum = 0.0, otherRaw = 0.0;
        for (auto const& [guid, m] : s.Members)
        {
            healSum += m.Heal;
            if (guid == tank->GetGUID())
                tankLost += m.Lost;
            else
            {
                otherLost += m.Lost;
                otherRaw += m.Raw;
            }
        }
        for (auto const& [entry, e] : s.Entries)
        {
            double t = 0.0, o = 0.0;
            if (LookupIncoming(entry, keyLevel, t, o))
            {
                tankProj += t * e.CreatureSec;
                otherProj += o * e.CreatureSec;
            }
        }
        if (tankProj > 0.0 && tankLost > 0.0)
            fit.TankReach = Blend(fit.TankReach, fit.TankReachWeight, std::clamp(tankLost / tankProj, 0.02, 3.0), seconds);
        if (otherProj > 0.0 && otherLost > 0.0)
            fit.OtherReach = Blend(fit.OtherReach, fit.OtherReachWeight, std::clamp(otherLost / otherProj, 0.02, 3.0), seconds);
        // Each non-tank member's share of the non-tank incoming.
        if (otherRaw > 0.0)
        {
            double const w = fit.ShareWeight;
            for (auto const& [guid, m] : s.Members)
                if (guid != tank->GetGUID())
                {
                    double const prior = fit.Share.count(guid) ? fit.Share[guid] : m.Raw / otherRaw;
                    fit.Share[guid] = (prior * w + m.Raw / otherRaw * seconds) / (w + seconds);
                }
            fit.ShareWeight = std::min(MAX_WEIGHT_SEC, w + seconds);
        }
        // The healing the members received a second.
        double const heal = healSum / seconds;
        if (partyPct < PRESSURE_PARTY_PCT || s.MemberMinPct < PRESSURE_MEMBER_MIN_PCT || s.TankDied)
            fit.PartyHeal = Blend(fit.PartyHeal, fit.PartyHealWeight, heal, seconds);
        else if (heal > fit.PartyHeal)
            fit.PartyHeal = Blend(fit.PartyHeal, fit.PartyHealWeight, heal, seconds);

        // The entry rows every party reads, written back as learned.
        for (auto const& [entry, e] : s.Entries)
        {
            if (e.CreatureSec < MIN_ENTRY_CREATURE_SEC)
                continue;
            double const tankRate = e.Tank / e.CreatureSec, otherRate = e.Other / e.CreatureSec;
            // A key's first learned row starts from its seed row, else from the nearest key's (scaled) as its prior.
            double priorTank = 0.0, priorOther = 0.0;
            bool const hasPrior = LookupIncoming(entry, keyLevel, priorTank, priorOther);
            IncomingRow row;
            {
                std::lock_guard<std::mutex> lock(incomingLock);
                IncomingRow& stored = incomingRows[{ entry, keyLevel }];
                if (stored.Weight <= 0.0 && hasPrior)
                {
                    stored.Tank = priorTank;
                    stored.Other = priorOther;
                    stored.Weight = SEED_WEIGHT_SEC;
                }
                double const w = stored.Weight;
                stored.Tank = (stored.Tank * w + tankRate * e.CreatureSec) / (w + e.CreatureSec);
                stored.Other = (stored.Other * w + otherRate * e.CreatureSec) / (w + e.CreatureSec);
                stored.Weight = std::min(MAX_ENTRY_WEIGHT_SEC, w + e.CreatureSec);
                stored.Learned = true;
                row = stored;
            }
            CharacterDatabase.Execute(Trinity::StringFormat(
                "REPLACE INTO bot_gather_incoming (entry, key_level, source, tank_dps, other_dps, weight_s) VALUES ({}, {}, 'learned', {:.0f}, {:.0f}, {:.1f})",
                entry, keyLevel, row.Tank, row.Other, row.Weight).c_str());
            RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "incoming").UInt("entry", entry).UInt("key_level", keyLevel)
                .Real("creature_s", e.CreatureSec).Real("tank_dps", tankRate).Real("other_dps", otherRate)
                .Real("row_tank_dps", row.Tank).Real("row_other_dps", row.Other).Real("row_weight_s", row.Weight).Emit();
        }

        ++fit.Segments;
        std::ostringstream curve;
        for (uint32 k = 1; k <= CURVE_MAX; ++k)
            if (fit.CurveSec[k] > 0.0)
                curve << k << ':' << Trinity::StringFormat("{:.2f}", fit.CurveDamage[k] / fit.CurveSec[k]) << '/' << uint32(fit.CurveSec[k]) << ' ';
        RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "learn").UInt("segment", fit.Segments)
            .Real("seconds", seconds).Real("creatures_mean", n).Real("damage", damage).Real("party_heal_seen", heal)
            .Real("tank_lost", tankLost / seconds).Real("tank_proj_raw", tankProj / seconds).Real("other_lost", otherLost / seconds)
            .Real("other_proj_raw", otherProj / seconds).Real("party_mean_pct", partyPct).Real("member_min_pct", s.MemberMinPct)
            .Real("tank_min_pct", s.TankMinPct).Bool("tank_died", s.TankDied).Str("curve", curve.str())
            .Real("damage_mult", fit.DamageMult).Real("aoe_exp", fit.AoeExp).Real("draw_s", fit.DrawSec).Real("tank_reach", fit.TankReach)
            .Real("other_reach", fit.OtherReach).Real("party_heal", fit.PartyHeal).Real("scale", fit.Scale).Emit();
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
        std::ostringstream seen;
        for (MemberProj const& p : d.Proj)
        {
            auto const it = d.Seen.find(p.Guid);
            char a[16], b[16];
            seen << p.Name << ':' << p.Role << ':' << Fmt(p.Survival, a, sizeof(a)) << ':'
                << (it != d.Seen.end() ? uint32(it->second.MinPct) : 100u) << ':' << Fmt(it != d.Seen.end() ? it->second.DeathSec : -1.0, b, sizeof(b)) << ' ';
        }
        RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "outcome").UInt("chain", d.Chain).UInt("seq", d.Seq)
            .Str("outcome", result).UInt("chosen", d.Chosen).UInt("ceiling", d.Ceiling).UInt("alive", alive)
            .Real("fight_s", seconds).Real("draw_s", d.StackedMs ? getMSTimeDiff(d.FirstFightMs, d.StackedMs) / 1000.0 : -1.0)
            .Real("proj_kill_s", d.ProjKillSec).Real("proj_draw_s", d.ProjDrawSec).Real("proj_survival_s", d.ProjSurvSec)
            .Str("members", seen.str())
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
    std::vector<Player*> const members = Members(tank);

    // The damage each member took since the last sample, per source entry (drained even outside a fight).
    std::map<ObjectGuid, std::map<uint32, Tally>> drained;
    {
        std::lock_guard<std::mutex> lock(tallyLock);
        for (Player* const member : members)
            if (auto const it = tallies.find(member->GetGUID()); it != tallies.end())
            {
                drained[member->GetGUID()] = std::move(it->second.second);
                tallies.erase(it);
            }
        // A victim no party sampled for a while (it left its run).
        for (auto it = tallies.begin(); it != tallies.end();)
            it = getMSTimeDiff(it->second.first, now) > 10 * TRACK_MS ? tallies.erase(it) : std::next(it);
    }

    std::set<Creature*> fighting;
    for (ObjectGuid const& guid : run.Pack)
        if (Creature* const creature = map->GetCreature(guid); creature && creature->IsAlive() && BotDungeonMgr::FightsParty(creature, group))
            fighting.insert(creature);
    for (Player* const member : members)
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
    uint32 decisionFighting = 0, near = 0;
    std::map<uint32, std::set<ObjectGuid>> entryCreatures;
    for (Creature* const creature : fighting)
    {
        s.LastHealth.emplace(creature->GetGUID(), creature->GetHealth());
        maxSum += double(creature->GetMaxHealth());
        if (d.Creatures.count(creature->GetGUID()))
            ++decisionFighting;
        if (!tankDead && creature->GetExactDist2d(tank) <= STACK_YD + creature->GetCombatReach())
            ++near;
        entryCreatures[creature->GetEntry()].insert(creature->GetGUID());
    }
    s.Removed += removed;

    // Per entry: the damage on the tank and the others, and its creatures fighting (with the sources that hit a member).
    double inflowTank = 0.0;
    for (auto const& [victim, entries] : drained)
        for (auto const& [entry, tally] : entries)
        {
            EntryAcc& e = s.Entries[entry];
            (victim == tank->GetGUID() ? e.Tank : e.Other) += tally.Damage;
            s.Members[victim].Raw += victim == tank->GetGUID() ? 0.0 : tally.Damage;
            for (ObjectGuid const& source : tally.Sources)
                if (Creature const* const creature = map->GetCreature(source); creature && creature->IsAlive())
                    entryCreatures[entry].insert(source);
        }
    if (!fighting.empty())
        for (auto const& [entry, guids] : entryCreatures)
            s.Entries[entry].CreatureSec += double(guids.size()) * TRACK_MS / 1000.0;

    // Each member's health lost and healing received (`BotHealPredict` windows), its lowest health and its death.
    double partyPct = 0.0;
    uint32 counted = 0;
    for (Player* const member : members)
    {
        MemberAcc& m = s.Members[member->GetGUID()];
        double lost = 0.0, heal = 0.0;
        if (sBotHealPredict->IsEnabled())
        {
            BotHealPredict::Window const window = sBotHealPredict->Read(member->GetGUID());
            if (window.CoveredMs >= 1000)
            {
                lost = double(window.Damage) * 1000.0 / window.CoveredMs;
                heal = double(window.Heal) * 1000.0 / window.CoveredMs;
            }
        }
        float const pct = member->IsAlive() ? member->GetHealthPct() : 0.0f;
        if (!fighting.empty())
        {
            m.Lost += lost;
            m.Heal += heal;
            m.MinPct = std::min(m.MinPct, pct);
            partyPct += pct;
            ++counted;
            s.MemberMinPct = std::min(s.MemberMinPct, pct);
        }
        if (member == tank)
            inflowTank = lost;
        if (!member->IsAlive())
            m.Died = true;
        if (d.Open && d.FirstFightMs)
        {
            BotGatherCapacity::MemberSeen& seen = d.Seen[member->GetGUID()];
            seen.MinPct = std::min(seen.MinPct, pct);
            if (!member->IsAlive() && seen.DeathSec < 0.0)
                seen.DeathSec = getMSTimeDiff(d.FirstFightMs, now) / 1000.0;
        }
    }

    float const tankPct = tankDead ? 0.0f : tank->GetHealthPct();
    if (!fighting.empty())
    {
        ++s.Samples;
        s.Empty = 0;
        s.CountSum += double(fighting.size());
        s.HealthSum += maxSum;
        s.PartyPctSum += counted ? partyPct / counted : 0.0;
        s.TankPctSum += tankPct;
        s.TankMinPct = std::min(s.TankMinPct, tankPct);
        // A stacked second counts toward the curve at its creature count.
        if (!tankDead && double(near) >= STACK_SHARE * double(fighting.size()))
        {
            uint32 const k = std::min<uint32>(uint32(fighting.size()), CURVE_MAX);
            double const seed = SeedDamage(members, nullptr);
            if (seed > 0.0)
            {
                s.StackRemoved[k] += removed;
                s.StackSeed[k] += seed;
                s.StackSec[k] += TRACK_MS / 1000.0;
            }
        }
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
            d.InflowSum += inflowTank;
            d.CountSum += double(fighting.size());
            d.TankMinPct = std::min(d.TankMinPct, tankPct);
            uint32 alive = 0;
            for (ObjectGuid const& guid : d.Creatures)
                if (Creature const* const creature = map->GetCreature(guid); creature && creature->IsAlive())
                    ++alive;
            // The draw ends when most of the decision's living creatures fight and most of the fight stands on the tank.
            if (!d.StackedMs && alive && double(decisionFighting) >= STACK_SHARE * double(alive) && !fighting.empty()
                && double(near) >= STACK_SHARE * double(fighting.size()))
            {
                d.StackedMs = now ? now : 1;
                party.Fit.DrawSec = Blend(party.Fit.DrawSec, party.Fit.DrawWeight, getMSTimeDiff(d.FirstFightMs, now) / 1000.0, 1.0 * SEED_WEIGHT_SEC / 2.0);
            }
            if (!alive)
            {
                double const seconds = getMSTimeDiff(d.FirstFightMs, now) / 1000.0;
                double const standSec = run.Chain.StandAtMs && run.Chain.ChainId == d.Chain ? getMSTimeDiff(run.Chain.StandAtMs, now) / 1000.0 : -1.0;
                bool clean = true;
                std::ostringstream seen;
                for (MemberProj const& p : d.Proj)
                {
                    auto const it = d.Seen.find(p.Guid);
                    float const minPct = it != d.Seen.end() ? it->second.MinPct : 100.0f;
                    double const death = it != d.Seen.end() ? it->second.DeathSec : -1.0;
                    if (minPct < CLEAN_MEMBER_PCT)
                        clean = false;
                    char a[16], b[16];
                    seen << p.Name << ':' << p.Role << ':' << Fmt(p.Survival, a, sizeof(a)) << ':' << uint32(minPct) << ':' << Fmt(death, b, sizeof(b)) << ' ';
                }
                if (clean)
                    party.Fit.Scale = std::min(1.0, party.Fit.Scale * CLEAN_GROW);
                RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "outcome").UInt("chain", d.Chain).UInt("seq", d.Seq)
                    .Str("outcome", "kill").UInt("chosen", d.Chosen).UInt("ceiling", d.Ceiling).UInt("alive", 0)
                    .Real("fight_s", seconds).Real("draw_s", d.StackedMs ? getMSTimeDiff(d.FirstFightMs, d.StackedMs) / 1000.0 : -1.0)
                    .Real("kill_from_stand_s", standSec).Real("proj_kill_s", d.ProjKillSec).Real("proj_draw_s", d.ProjDrawSec)
                    .Real("proj_survival_s", d.ProjSurvSec).Str("members", seen.str()).Real("inflow", d.InflowSum / d.Samples).Real("proj_inflow", d.ProjInflow)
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
        SeedModel(party.Fit, tank);
        Sample(party, tank, *run, now);
        if (!party.Forecast.ComputedMs || getMSTimeDiff(party.Forecast.ComputedMs, now) >= FORECAST_MS)
            Forecast(party, tank, *run, now);
    }
}

bool BotGatherCapacity::ForcedFight(BotInstanceController& controller, ObjectGuid group, std::set<ObjectGuid> const** creatures)
{
    auto const it = controller.GatherCapacity().Parties.find(group);
    if (it == controller.GatherCapacity().Parties.end() || !it->second.Open.Open || !it->second.Open.Forced)
        return false;
    if (creatures)
        *creatures = &it->second.Open.Creatures;
    return true;
}

BotGatherCapacity::Ahead const* BotGatherCapacity::ForcedAhead(BotInstanceController& controller, ObjectGuid group)
{
    auto const it = controller.GatherCapacity().Parties.find(group);
    if (it == controller.GatherCapacity().Parties.end())
        return nullptr;
    Ahead const& ahead = it->second.Forecast;
    if (!ahead.ComputedMs || getMSTimeDiff(ahead.ComputedMs, getMSTime()) >= FORECAST_STALE_MS)
        return nullptr;
    return &ahead;
}

void BotGatherCapacity::Forecast(Party& party, Player* tank, BotDungeonMgr::Run& run, uint32 now)
{
    Ahead& ahead = party.Forecast;
    ahead.ComputedMs = now ? now : 1;
    // A chained gather takes several route pulls in one pack without the route pick (which sets the last route pull): the
    // last route pull reached is the highest one of the committed pack's creatures.
    if (BotDungeonRoute::Route const* const reached = run.PullRoute.Route.get())
        for (ObjectGuid const& guid : run.Pack)
            if (Creature const* const creature = tank->GetMap()->GetCreature(guid))
                if (BotDungeonRoute::Pull const* const pull = reached->PullOfSpawn(creature->GetSpawnId()))
                    run.PullRoute.LastPull = std::max(run.PullRoute.LastPull, pull->Number);
    ahead.FromPull = run.PullRoute.LastPull;
    ahead.Pulls.clear();
    ahead.KillSec = ahead.SurvSec = -1.0;
    BotDungeonRoute::Route const* const route = run.PullRoute.Route.get();
    Map* const map = tank->GetMap();
    Group* const group = tank->GetGroup();
    if (!route || !party.Fit.Seeded || !group)
        return;
    std::vector<Player*> const members = Members(tank);
    uint32 const keyLevel = run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2;
    Model const& fit = party.Fit;
    double const d1 = SeedDamage(members, nullptr) * fit.DamageMult;
    if (d1 <= 0.0)
        return;
    std::map<ObjectGuid, double> defensiveSec;
    for (Player* const member : members)
        if (member->IsAlive())
            defensiveSec[member->GetGUID()] = ReadyDefensiveSec(member, nullptr);
    float const linkYd = std::max(LINK_MIN_YD, sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS));
    auto const leader = [](Creature const* creature) -> uint64
    {
        FormationInfo const* const formation = sFormationMgr->GetFormationInfo(creature->GetSpawnId());
        return formation ? formation->LeaderSpawnId : 0;
    };
    std::ostringstream detail;
    // Each route pull after the last one picked, up to the next boss (the pulls of the first one's boss section): its living
    // creatures (not fighting) split into packs as the gate splits them; a pack whose kill time times KILL_MARGIN is past a
    // member's survival fails alone.
    bool sectionSet = false;
    uint32 section = 0;
    for (BotDungeonRoute::Pull const& pull : route->Pulls)
    {
        if (pull.Number <= run.PullRoute.LastPull)
            continue;
        if (!sectionSet)
        {
            sectionSet = true;
            section = pull.BossEntry;
        }
        else if (pull.BossEntry != section)
            break;
        std::vector<Creature*> creatures;
        for (uint64 const spawn : pull.Spawns)
        {
            auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
            for (auto it = range.first; it != range.second; ++it)
                if (Creature* const creature = it->second; creature && creature->IsAlive() && !BotDungeonMgr::FightsParty(creature, group))
                    creatures.push_back(creature);
        }
        if (creatures.empty())
            continue;
        std::vector<std::size_t> root(creatures.size());
        for (std::size_t i = 0; i < root.size(); ++i)
            root[i] = i;
        std::function<std::size_t(std::size_t)> const find = [&](std::size_t i) { return root[i] == i ? i : root[i] = find(root[i]); };
        for (std::size_t i = 0; i < creatures.size(); ++i)
            for (std::size_t j = i + 1; j < creatures.size(); ++j)
                if (creatures[i]->GetExactDist2d(creatures[j]) <= linkYd || (leader(creatures[i]) && leader(creatures[i]) == leader(creatures[j])))
                    root[find(i)] = find(j);
        std::map<std::size_t, std::vector<Creature*>> packs;
        for (std::size_t i = 0; i < creatures.size(); ++i)
            packs[find(i)].push_back(creatures[i]);
        for (auto const& [r, pack] : packs)
        {
            std::vector<Target> targets;
            double rawTank = 0.0, rawOther = 0.0;
            float x = 0.0f, y = 0.0f;
            for (Creature* const creature : pack)
            {
                targets.push_back({ double(creature->GetHealth()), double(creature->GetMaxHealth()) });
                double t = 0.0, o = 0.0;
                if (!LookupIncoming(creature->GetEntry(), keyLevel, t, o))
                {
                    t = fit.InflowPerHealth * double(creature->GetMaxHealth());
                    o = t * SEED_OTHER_PER_TANK;
                }
                rawTank += t;
                rawOther += o;
                x += creature->GetPositionX() / float(pack.size());
                y += creature->GetPositionY() / float(pack.size());
            }
            SimResult kill = Simulate(targets, d1, fit.AoeExp, false);
            double killSec = kill.Killed ? fit.DrawSec + kill.KillSec : -1.0;
            std::vector<BotDungeonDetail::PatrolJoin> const joined = PatrolJoiners(tank, run.Pack, pack, killSec);
            for (BotDungeonDetail::PatrolJoin const& join : joined)
            {
                Creature* const patrol = join.Patrol;
                targets.push_back({ double(patrol->GetHealth()), double(patrol->GetMaxHealth()) });
                double t = 0.0, o = 0.0;
                if (!LookupIncoming(patrol->GetEntry(), keyLevel, t, o))
                {
                    t = fit.InflowPerHealth * double(patrol->GetMaxHealth());
                    o = t * SEED_OTHER_PER_TANK;
                }
                rawTank += t;
                rawOther += o;
            }
            if (!joined.empty())
            {
                kill = Simulate(targets, d1, fit.AoeExp, false);
                killSec = kill.Killed ? fit.DrawSec + kill.KillSec : -1.0;
            }
            SurvivalProj const surv = ProjectSurvival(fit, tank, members, rawTank, rawOther, defensiveSec);
            bool const pass = kill.Killed && (surv.Min < 0.0 || killSec * KILL_MARGIN <= surv.Min);
            if (pass)
                continue;
            if (ahead.Pulls.empty())
            {
                ahead.X = x;
                ahead.Y = y;
                ahead.KillSec = killSec;
                ahead.SurvSec = surv.Min;
            }
            if (ahead.Pulls.empty() || ahead.Pulls.back() != pull.Number)
            {
                ahead.Pulls.push_back(pull.Number);
                char a[16], b[16];
                detail << pull.Number << ':' << pack.size() << ':' << Fmt(killSec, a, sizeof(a)) << '/' << Fmt(surv.Min, b, sizeof(b));
                if (!joined.empty())
                    detail << ":p" << JoinersText(joined);
                detail << ' ';
            }
        }
    }
    std::ostringstream key;
    for (uint32 const number : ahead.Pulls)
        key << number << ',';
    if (key.str() != ahead.Emitted)
    {
        ahead.Emitted = key.str();
        RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "ahead").UInt("from_pull", ahead.FromPull)
            .Str("forced_pulls", detail.str()).Real("x", ahead.X).Real("y", ahead.Y).Emit();
    }
}
